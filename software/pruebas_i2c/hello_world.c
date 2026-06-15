/*
 * Lector Triple: SHT31, ADXL345 y MAX30102 guiado por Timer de Hardware
 * + Inyección de datos biométricos a Memoria Compartida para BIOPROTEC 2.0
 * (Versión Clínica - Sincronizada a 200ms) - V2.0 CON MUTEX
 */

#include <stdio.h>
#include <unistd.h>
#include "system.h"
#include "altera_avalon_i2c.h"
#include "sys/alt_irq.h"
#include "altera_avalon_timer_regs.h"
#include "io.h"
#include <altera_avalon_mutex.h> // NUEVO: Librería del Mutex

#define SHT31_ADDR    0x44
#define ADXL345_ADDR  0x53
#define MAX30102_ADDR 0x57

/* ==========================================
 * ESTRUCTURA DE LA MEMORIA COMPARTIDA (V 2.0)
 * ========================================== */
typedef struct {
    volatile unsigned int contador_muestras; // Reemplaza a bandera_datos_listos
    float temperatura;
    float humedad;
    short accel_x;
    short accel_y;
    short accel_z;
    // --- DATOS BIOMÉTRICOS ---
    unsigned int ppg_rojo; // Fotopletismografía LED Rojo
    unsigned int ppg_ir;   // Fotopletismografía LED Infrarrojo
} BioprotecData;

// Apuntamos a la dirección base de la memoria compartida
volatile BioprotecData* memoria_compartida = (BioprotecData*) SHARED_MEMORY_BASE;

volatile int timer_flag = 0;

// ==========================================
// RUTINA DE SERVICIO DE INTERRUPCIÓN (ISR)
// ==========================================
static void timer_isr(void* context) {
    IOWR_ALTERA_AVALON_TIMER_STATUS(TIMER_0_BASE, 0); // Bajar bandera del hardware
    timer_flag = 1;
}

int main()
{
    printf("Iniciando SoC BIOPROTEC 2.0: Sensores Ambientales, Cinematicos y Biometricos...\n");

    // ==========================================
    // INICIALIZACIÓN DEL MUTEX Y MEMORIA
    // ==========================================
    // Abrir el dispositivo Mutex de Hardware
    alt_mutex_dev* mutex = altera_avalon_mutex_open(MUTEX_0_NAME);
    if (!mutex) {
        printf("[ERROR] Core 1 no pudo acceder al Mutex. Revisa Qsys/Platform Designer.\n");
        return -1;
    }

    // Inicializar el contador en 0 de forma segura
    altera_avalon_mutex_lock(mutex, 1);
    memoria_compartida->contador_muestras = 0;
    altera_avalon_mutex_unlock(mutex);


    // ==========================================
    // 1. ABRIR LOS PERIFÉRICOS I2C
    // ==========================================
    ALT_AVALON_I2C_DEV_t *i2c_sht;
    ALT_AVALON_I2C_DEV_t *i2c_adxl;
    ALT_AVALON_I2C_DEV_t *i2c_max;

    i2c_sht  = alt_avalon_i2c_open(I2C_0_NAME);
    i2c_adxl = alt_avalon_i2c_open(I2C_1_NAME);
    i2c_max  = alt_avalon_i2c_open(I2C_2_NAME);

    if (i2c_sht == NULL || i2c_adxl == NULL || i2c_max == NULL) {
        printf("Error: Fallo critico abriendo los modulos I2C. Revisa el hardware.\n");
        return -1;
    }

    alt_avalon_i2c_master_target_set(i2c_sht, SHT31_ADDR);
    alt_avalon_i2c_master_target_set(i2c_adxl, ADXL345_ADDR);
    alt_avalon_i2c_master_target_set(i2c_max, MAX30102_ADDR);

    // ==========================================
    // 2. SECUENCIAS DE INICIALIZACIÓN
    // ==========================================

    // --- A. Encendido ADXL345 ---
    alt_u8 init_adxl[2] = {0x2D, 0x08};
    alt_avalon_i2c_master_tx(i2c_adxl, init_adxl, 2, ALT_AVALON_I2C_NO_INTERRUPTS);
    usleep(15000);

    // --- B. Encendido Clínico MAX30102 ---
    printf("Configurando MAX30102 (SpO2, Promediado por Hardware)...\n");

    // Soft Reset (Registro 0x09 = 0x40)
    alt_u8 max_reset[2] = {0x09, 0x40};
    alt_avalon_i2c_master_tx(i2c_max, max_reset, 2, ALT_AVALON_I2C_NO_INTERRUPTS);
    usleep(20000);

    // 1. Configuración de FIFO: Promediar 8 muestras y activar Rollover (Registro 0x08 = 0x70)
    alt_u8 max_fifo[2] = {0x08, 0x70};
    alt_avalon_i2c_master_tx(i2c_max, max_fifo, 2, ALT_AVALON_I2C_NO_INTERRUPTS);

    // 2. Modo SpO2 (Rojo + Infrarrojo) (Registro 0x09 = 0x03)
    alt_u8 max_mode[2] = {0x09, 0x03};
    alt_avalon_i2c_master_tx(i2c_max, max_mode, 2, ALT_AVALON_I2C_NO_INTERRUPTS);

    // 3. Configuración ADC: 50 muestras/seg y pulso de luz largo para más precisión (Registro 0x0A = 0x23)
    alt_u8 max_spo2[2] = {0x0A, 0x23};
    alt_avalon_i2c_master_tx(i2c_max, max_spo2, 2, ALT_AVALON_I2C_NO_INTERRUPTS);

    // 4. Corriente de los LEDs (Subimos a ~9mA para penetrar mejor la piel)
    alt_u8 max_led1[2] = {0x0C, 0x2F};
    alt_avalon_i2c_master_tx(i2c_max, max_led1, 2, ALT_AVALON_I2C_NO_INTERRUPTS);
    alt_u8 max_led2[2] = {0x0D, 0x2F};
    alt_avalon_i2c_master_tx(i2c_max, max_led2, 2, ALT_AVALON_I2C_NO_INTERRUPTS);

    // 5. Limpiar punteros del FIFO antes de arrancar
    alt_u8 clear_pointers[4] = {0x04, 0x00, 0x00, 0x00};
    alt_avalon_i2c_master_tx(i2c_max, clear_pointers, 4, ALT_AVALON_I2C_NO_INTERRUPTS);


    // --- Buffers compartidos ---
    alt_u8 cmd_sht[2] = {0x24, 0x00};
    alt_u8 cmd_adxl[1] = {0x32};
    alt_u8 cmd_max[1] = {0x07}; // Registro FIFO Data del MAX30102

    alt_u8 rx_sht[6];
    alt_u8 rx_adxl[6];
    alt_u8 rx_max[6];

    // Variables locales para cachear lecturas antes del Mutex
    float temp_local = 0.0, hum_local = 0.0;
    short x_local = 0, y_local = 0, z_local = 0;
    unsigned int ppg_rojo_local = 0, ppg_ir_local = 0;

    // ==========================================
    // 3. CONFIGURACIÓN E INICIO DEL TIMER
    // ==========================================
    alt_ic_isr_register(TIMER_0_IRQ_INTERRUPT_CONTROLLER_ID, TIMER_0_IRQ, timer_isr, NULL, 0);

    IOWR_ALTERA_AVALON_TIMER_CONTROL(TIMER_0_BASE,
        ALTERA_AVALON_TIMER_CONTROL_ITO_MSK |
        ALTERA_AVALON_TIMER_CONTROL_CONT_MSK |
        ALTERA_AVALON_TIMER_CONTROL_START_MSK
    );

    printf("Todo configurado. Iniciando recoleccion Multicore (200ms)...\n\n");

    // ==========================================
    // BUCLE PRINCIPAL (Productor)
    // ==========================================
    while (1)
    {
        if (timer_flag == 1)
        {
            timer_flag = 0;

            // --- LECTURA DEL SHT31 ---
            alt_avalon_i2c_master_tx(i2c_sht, cmd_sht, 2, ALT_AVALON_I2C_NO_INTERRUPTS);
            usleep(15000); // Retardo por hardware del sensor
            if (alt_avalon_i2c_master_rx(i2c_sht, rx_sht, 6, ALT_AVALON_I2C_NO_INTERRUPTS) == ALT_AVALON_I2C_SUCCESS) {
                alt_u16 temp_raw = (rx_sht[0] << 8) | rx_sht[1];
                alt_u16 hum_raw  = (rx_sht[3] << 8) | rx_sht[4];

                temp_local = -45.0 + (175.0 * ((float)temp_raw / 65535.0));
                hum_local = 100.0 * ((float)hum_raw / 65535.0);

                int t_ent = (int)temp_local; int t_dec = (int)((temp_local - t_ent) * 100);
                printf("[SHT31] Temp: %d.%02d C || ", t_ent, t_dec);
            }

            // --- LECTURA DEL ADXL345 ---
            alt_avalon_i2c_master_tx(i2c_adxl, cmd_adxl, 1, ALT_AVALON_I2C_NO_INTERRUPTS);
            if (alt_avalon_i2c_master_rx(i2c_adxl, rx_adxl, 6, ALT_AVALON_I2C_NO_INTERRUPTS) == ALT_AVALON_I2C_SUCCESS) {
                x_local = (rx_adxl[1] << 8) | rx_adxl[0];
                y_local = (rx_adxl[3] << 8) | rx_adxl[2];
                z_local = (rx_adxl[5] << 8) | rx_adxl[4];

                printf("[ADXL] X:%6d Y:%6d Z:%6d || ", x_local, y_local, z_local);
            }

            // --- LECTURA DEL MAX30102 ---
            alt_avalon_i2c_master_tx(i2c_max, cmd_max, 1, ALT_AVALON_I2C_NO_INTERRUPTS);
            if (alt_avalon_i2c_master_rx(i2c_max, rx_max, 6, ALT_AVALON_I2C_NO_INTERRUPTS) == ALT_AVALON_I2C_SUCCESS) {
                // Extraer y enmascarar a 18-bits (arquitectura interna del sensor)
                ppg_rojo_local = ((rx_max[0] << 16) | (rx_max[1] << 8) | rx_max[2]) & 0x03FFFF;
                ppg_ir_local   = ((rx_max[3] << 16) | (rx_max[4] << 8) | rx_max[5]) & 0x03FFFF;

                printf("[MAX30102] Rojo: %6u | IR: %6u\n", ppg_rojo_local, ppg_ir_local);

                // TRUCO VITAL: VACIAR LA MEMORIA DEL SENSOR
                alt_avalon_i2c_master_tx(i2c_max, clear_pointers, 4, ALT_AVALON_I2C_NO_INTERRUPTS);
            } else {
                printf("[MAX30102] Error\n");
            }

            // ========================================================
            // --- SECCIÓN CRÍTICA: ESCRITURA SEGURA EN RAM COMPARTIDA ---
            // ========================================================
            altera_avalon_mutex_lock(mutex, 1); // Bloquea el bus

            memoria_compartida->temperatura = temp_local;
            memoria_compartida->humedad = hum_local;
            memoria_compartida->accel_x = x_local;
            memoria_compartida->accel_y = y_local;
            memoria_compartida->accel_z = z_local;
            memoria_compartida->ppg_rojo = ppg_rojo_local;
            memoria_compartida->ppg_ir = ppg_ir_local;

            // Incrementamos el contador para avisar a Core 2 y Core 3 de nuevos datos
            memoria_compartida->contador_muestras++;

            altera_avalon_mutex_unlock(mutex); // Libera el bus
        }
    }

    return 0;
}
