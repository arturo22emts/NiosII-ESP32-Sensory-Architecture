
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "system.h"
#include "ff.h"
#include "diskio.h"
#include <altera_avalon_mutex.h> // NUEVO: Librería del Mutex

#define MAX_FILAS_POR_ARCHIVO 5000
#define LIMITE_ESPACIO_MB 10

/* ==========================================
 * ESTRUCTURA DE LA MEMORIA COMPARTIDA
 * (Debe ser idéntica a la del Core 1)
 * ========================================== */
typedef struct {
    volatile unsigned int contador_muestras; // Reemplaza a bandera_datos_listos
    float temperatura;
    float humedad;
    short accel_x;
    short accel_y;
    short accel_z;
    unsigned int ppg_rojo;
    unsigned int ppg_ir;
} BioprotecData;

volatile BioprotecData* memoria_compartida = (BioprotecData*) SHARED_MEMORY_BASE;

/* Objetos FatFs */
FATFS fs;
FIL fil;
FRESULT f_res;
UINT bw;

/* Variables de Control */
int contador_archivos = 0;
int contador_filas = 0;
char nombre_archivo[32];
char linea_csv[128];

/* Función para verificar espacio libre en la SD */
int verificar_espacio_seguro() {
    DWORD fre_clust;
    FATFS *fs_ptr;

    f_res = f_getfree("", &fre_clust, &fs_ptr);
    if (f_res == FR_OK) {
        /* Calcular espacio libre en MB */
        /* fre_sect = fre_clust * fs_ptr->csize; (Sectores de 512 bytes) */
        DWORD free_mb = (fre_clust * fs_ptr->csize) / 2048;

        if (free_mb < LIMITE_ESPACIO_MB) {
            printf("[ALERTA] Espacio critico en SD: %lu MB restantes.\n", free_mb);
            return 0; // No hay espacio seguro
        }
        return 1; // Espacio OK
    }
    return 0; // Error al leer
}

void abrir_nuevo_archivo() {
    sprintf(nombre_archivo, "LOG_%03d.CSV", contador_archivos);
    f_res = f_open(&fil, nombre_archivo, FA_WRITE | FA_CREATE_ALWAYS);
    if (f_res == FR_OK) {
        printf("[SD] Archivo %s creado.\n", nombre_archivo);
        /* Escribir Cabecera CSV */
        const char* cabecera = "Temp(C),Hum(%),Accel_X,Accel_Y,Accel_Z,PPG_Rojo,PPG_IR\n";
        f_write(&fil, cabecera, strlen(cabecera), &bw);
        f_sync(&fil); /* Forzar guardado de cabecera */
    } else {
        printf("[ERROR SD] No se pudo crear %s\n", nombre_archivo);
    }
}

int main(void) {
    usleep(2000000); // Esperar estabilización del hardware
    printf("\n=== CORE 2: Modulo de Almacenamiento Bioprotec Iniciado ===\n");

    /* ==========================================
     * INICIALIZACIÓN DEL MUTEX
     * ========================================== */
    unsigned int ultimo_contador_leido = 0;

    alt_mutex_dev* mutex = altera_avalon_mutex_open(MUTEX_0_NAME);
    if (!mutex) {
        printf("[ERROR CRITICO] Core 2 fallo al abrir Mutex. Halt.\n");
        while(1);
    }

    /* 1. Montar Sistema de Archivos */
    f_res = f_mount(&fs, "", 1);
    if (f_res != FR_OK) {
        printf("[ERROR CRITICO] Fallo el montaje SD. Halt.\n");
        while(1);
    }

    /* 2. Verificación inicial de espacio */
    if (!verificar_espacio_seguro()) {
        /* Aquí podrías encender un LED conectado a un PIO */
        while(1);
    }

    /* 3. Iniciar primer archivo */
    abrir_nuevo_archivo();

    printf("[SD] Sistema en espera de datos desde Core 1...\n");

    /* ==========================================
     * BUCLE PRINCIPAL (Consumidor Seguro)
     * ========================================== */
    while(1) {
        int hay_datos_nuevos = 0;
        float temp, hum;
        short ax, ay, az;
        unsigned int ppg_r, ppg_ir;

        // --- SECCIÓN CRÍTICA: LECTURA SEGURA ---
        altera_avalon_mutex_lock(mutex, 1);

        if (memoria_compartida->contador_muestras != ultimo_contador_leido) {
            // Copiar datos rápido al caché local del procesador
            temp = memoria_compartida->temperatura;
            hum  = memoria_compartida->humedad;
            ax   = memoria_compartida->accel_x;
            ay   = memoria_compartida->accel_y;
            az   = memoria_compartida->accel_z;
            ppg_r  = memoria_compartida->ppg_rojo;
            ppg_ir = memoria_compartida->ppg_ir;

            ultimo_contador_leido = memoria_compartida->contador_muestras;
            hay_datos_nuevos = 1;
        }

        altera_avalon_mutex_unlock(mutex);
        // ---------------------------------------

        // Si extrajimos datos, procesamos el CSV y escribimos en la SD
        // (Esto se hace AFUERA del Mutex para no bloquear el bus durante la lenta escritura a la SD)
        if (hay_datos_nuevos) {
            /* Como el Nios II tiny puede no soportar %f en sprintf, usamos enteros */
            int t_ent = (int)temp; int t_dec = (int)((temp - t_ent) * 100);
            int h_ent = (int)hum;  int h_dec = (int)((hum - h_ent) * 100);

            sprintf(linea_csv, "%d.%02d,%d.%02d,%d,%d,%d,%u,%u\n",
                    t_ent, t_dec, h_ent, h_dec, ax, ay, az, ppg_r, ppg_ir);

            f_write(&fil, linea_csv, strlen(linea_csv), &bw);
            contador_filas++;

            /* Para evitar corrupción en caso de apagón repentino, sincronizamos
               la memoria flash de la SD cada 10 muestras */
            if (contador_filas % 10 == 0) {
                f_sync(&fil);
            }

            /* Logica de rotación de archivos */
            if (contador_filas >= MAX_FILAS_POR_ARCHIVO) {
                printf("[SD] Archivo %s lleno. Cerrando y verificando espacio...\n", nombre_archivo);
                f_close(&fil);

                if (!verificar_espacio_seguro()) {
                    printf("[ALERTA] Espacio agotado. Deteniendo recolección.\n");
                    while(1); // Halt del sistema o activar PIO de alarma
                }

                contador_archivos++;
                contador_filas = 0;
                abrir_nuevo_archivo();
            }
        }
    }

    return 0;
}
