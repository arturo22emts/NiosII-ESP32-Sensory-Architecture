/*-----------------------------------------------------------------------*/
/* Low level disk I/O module adaptado para Nios II (Altera Avalon SPI)   */
/*-----------------------------------------------------------------------*/

#include "ff.h"
#include "diskio.h"
#include "system.h"
#include "altera_avalon_spi_regs.h"
#include "altera_avalon_pio_regs.h"
#include "io.h"
#include <unistd.h>
#include <stdio.h>

#define CMD0   (0)
#define CMD8   (8)
#define CMD16  (16)
#define CMD17  (17) /* Single Block Read */
#define CMD24  (24) /* Single Block Write */
#define CMD55  (55)
#define ACMD41 (0x80 | 41)

/* ======================================================================
 * FUNCIONES PUENTE CON EL HARDWARE DE LA FPGA
 * ====================================================================== */

static BYTE xchg_spi (BYTE dat) {
    long timeout = 100000;
    while (!(IORD_ALTERA_AVALON_SPI_STATUS(SPI_SD_BASE) & ALTERA_AVALON_SPI_STATUS_TRDY_MSK)) {
        if (--timeout == 0) return 0xFF;
    }
    IOWR_ALTERA_AVALON_SPI_TXDATA(SPI_SD_BASE, dat);
    timeout = 100000;
    while (!(IORD_ALTERA_AVALON_SPI_STATUS(SPI_SD_BASE) & ALTERA_AVALON_SPI_STATUS_RRDY_MSK)) {
        if (--timeout == 0) return 0xFF;
    }
    return IORD_ALTERA_AVALON_SPI_RXDATA(SPI_SD_BASE);
}

static void CS_LOW(void) { IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, 0); }

static void CS_HIGH(void) {
    IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, 1);
    xchg_spi(0xFF);
}

static BYTE send_cmd (BYTE cmd, DWORD arg) {
    BYTE n, res;
    if (cmd & 0x80) {
        cmd &= 0x7F;
        res = send_cmd(CMD55, 0);
        if (res > 1) return res;
    }
    xchg_spi(0xFF);
    xchg_spi(0x40 | cmd);
    xchg_spi((BYTE)(arg >> 24));
    xchg_spi((BYTE)(arg >> 16));
    xchg_spi((BYTE)(arg >> 8));
    xchg_spi((BYTE)arg);
    n = 0x01;
    if (cmd == CMD0) n = 0x95;
    if (cmd == CMD8) n = 0x87;
    xchg_spi(n);
    if (cmd == 12) xchg_spi(0xFF);
    n = 10;
    do { res = xchg_spi(0xFF); } while ((res & 0x80) && --n);
    return res;
}

/* ======================================================================
 * FUNCIONES REQUERIDAS POR FATFS
 * ====================================================================== */

DSTATUS disk_status (BYTE pdrv) { return (pdrv == 0) ? 0 : STA_NOINIT; }

DSTATUS disk_initialize (BYTE pdrv) {
    BYTE n, ty, ocr[4];
    long timeout;

    if (pdrv != 0) return STA_NOINIT;
    usleep(10000);
    CS_HIGH();
    for (n = 10; n; n--) xchg_spi(0xFF);

    CS_LOW();
    ty = 0;
    if (send_cmd(CMD0, 0) == 1) {
        if (send_cmd(CMD8, 0x1AA) == 1) {
            for (n = 0; n < 4; n++) ocr[n] = xchg_spi(0xFF);
            if (ocr[2] == 0x01 && ocr[3] == 0xAA) {
                timeout = 10000;
                while (send_cmd(ACMD41, 1UL << 30) && --timeout) { usleep(100); }
                if (timeout > 0 && send_cmd(58, 0) == 0) {
                    for (n = 0; n < 4; n++) ocr[n] = xchg_spi(0xFF);
                    ty = (ocr[0] & 0x40) ? 2 : 1;
                }
            }
        }
    }
    CS_HIGH();

    if (ty) {
        CS_LOW();
        send_cmd(CMD16, 512);
        CS_HIGH();
        return 0;
    }
    return STA_NOINIT;
}

DRESULT disk_read (BYTE pdrv, BYTE *buff, LBA_t sector, UINT count) {
    long timeout;
    BYTE token;

    if (pdrv != 0 || count == 0) return RES_PARERR;

    /* Nota: Para FatFs, a veces count > 1. Este bucle maneja múltiples sectores. */
    for (UINT c = 0; c < count; c++) {
        CS_LOW();
        if (send_cmd(CMD17, sector + c) == 0) {
            timeout = 200000;
            do {
                token = xchg_spi(0xFF);
            } while (token != 0xFE && --timeout);

            if (token == 0xFE) {
                for (int i = 0; i < 512; i++) buff[(c * 512) + i] = xchg_spi(0xFF);
                xchg_spi(0xFF); xchg_spi(0xFF); /* CRC */
                CS_HIGH();
                continue; /* Sector leído con éxito, pasa al siguiente */
            }
        }
        CS_HIGH();
        return RES_ERROR;
    }
    return RES_OK;
}

/* === ¡NUEVO!: FUNCIÓN DE ESCRITURA === */
DRESULT disk_write (BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count) {
    long timeout;
    BYTE resp;

    if (pdrv != 0 || count == 0) return RES_PARERR;

    for (UINT c = 0; c < count; c++) {
        CS_LOW();
        if (send_cmd(CMD24, sector + c) == 0) {  /* CMD24: Escribir sector único */
            xchg_spi(0xFF); /* Byte dummy */
            xchg_spi(0xFE); /* Token de inicio de datos */

            /* Enviar los 512 bytes */
            for (int i = 0; i < 512; i++) {
                xchg_spi(buff[(c * 512) + i]);
            }

            xchg_spi(0xFF); /* CRC (ignorado en modo SPI por defecto) */
            xchg_spi(0xFF);

            /* Recibir respuesta de la SD */
            resp = xchg_spi(0xFF);
            if ((resp & 0x1F) != 0x05) { /* 0x05 = Datos aceptados */
                CS_HIGH();
                return RES_ERROR;
            }

            /* Esperar a que la SD termine de escribir en su memoria flash (busy wait) */
            timeout = 500000;
            while (xchg_spi(0xFF) == 0 && --timeout);

            if (timeout == 0) {
                CS_HIGH();
                return RES_ERROR;
            }
            CS_HIGH();
        } else {
            CS_HIGH();
            return RES_ERROR;
        }
    }
    return RES_OK;
}

/* === ¡NUEVO!: FUNCIÓN DE CONTROL DE E/S === */
DRESULT disk_ioctl (BYTE pdrv, BYTE cmd, void *buff) {
    if (pdrv != 0) return RES_PARERR;
    DRESULT res = RES_ERROR;

    CS_LOW();
    if (cmd == CTRL_SYNC) {
        /* Asegura que la tarjeta no esté ocupada antes de continuar */
        long timeout = 500000;
        while (xchg_spi(0xFF) == 0 && --timeout);
        res = (timeout > 0) ? RES_OK : RES_ERROR;
    } else {
        /* Otros comandos ignorados por simplicidad, pero devuelven OK para no bloquear FatFs */
        res = RES_OK;
    }
    CS_HIGH();
    return res;
}

/* === ¡NUEVO!: FECHA Y HORA FALSAS (Necesario para FatFs) === */
DWORD get_fattime (void) {
    /* Devuelve una fecha estática: 1 de Enero de 2024, 00:00:00 */
    /* Si no pones esto, FatFs fallará al intentar poner la fecha de creación del archivo */
    return ((DWORD)(2024 - 1980) << 25) | ((DWORD)1 << 21) | ((DWORD)1 << 16) | 0;
}
