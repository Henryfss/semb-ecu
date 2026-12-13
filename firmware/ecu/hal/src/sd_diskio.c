/****************************************************************************
 * hal/src/sd_diskio.c
 *
 *   Cartao microSD em modo SPI: funcoes disk_* que o FatFs (lib/fatfs) pede.
 *   Aceita SD v1, SDHC e SDXC formatado em FAT32.
 *
 ****************************************************************************/

#include <stdbool.h>

#include "ff.h"
#include "diskio.h"

#include "arduino.h"
#include "stm32_spi.h"

#define CMD0 0
#define CMD8 8
#define CMD12 12
#define CMD16 16
#define CMD17 17
#define CMD18 18
#define CMD24 24
#define CMD25 25
#define CMD55 55
#define CMD58 58
#define ACMD41 (0x80 | 41)

static DSTATUS estado = STA_NOINIT;
static bool bloco; /* SDHC/SDXC endereca por bloco de 512; SD v1 por byte */

static bool espera_livre(uint32_t ms)
{
  uint32_t t = millis();
  do
    {
      if (stm32_spi1_transfer(0xFF) == 0xFF)
        return true;
    }
  while (millis() - t < ms);
  return false;
}

static void solta(void)
{
  digitalWrite(PIN_SD_CS, HIGH);
  stm32_spi1_transfer(0xFF);
}

static bool seleciona(void)
{
  digitalWrite(PIN_SD_CS, LOW);
  stm32_spi1_transfer(0xFF);
  if (espera_livre(500))
    return true;
  solta();
  return false;
}

static uint8_t comando(uint8_t cmd, uint32_t arg)
{
  if (cmd & 0x80)
    { /* ACMDn = CMD55 + CMDn */
      cmd &= 0x7F;
      uint8_t r = comando(CMD55, 0);
      if (r > 1)
        return r;
    }
  if (cmd != CMD12)
    {
      solta();
      if (!seleciona())
        return 0xFF;
    }
  stm32_spi1_transfer(0x40 | cmd);
  stm32_spi1_transfer((uint8_t)(arg >> 24));
  stm32_spi1_transfer((uint8_t)(arg >> 16));
  stm32_spi1_transfer((uint8_t)(arg >> 8));
  stm32_spi1_transfer((uint8_t)arg);
  stm32_spi1_transfer(cmd == CMD0   ? 0x95
                      : cmd == CMD8 ? 0x87
                                    : 0x01); /* CRC so vale nesses dois */
  if (cmd == CMD12)
    stm32_spi1_transfer(0xFF);
  uint8_t r, n = 10;
  do
    {
      r = stm32_spi1_transfer(0xFF);
    }
  while ((r & 0x80) && --n);
  return r;
}

static bool recebe(BYTE *buf, UINT n)
{
  uint32_t t = millis();
  uint8_t tk;
  do
    {
      tk = stm32_spi1_transfer(0xFF);
    }
  while (tk == 0xFF && millis() - t < 200);
  if (tk != 0xFE)
    return false;
  while (n--)
    *buf++ = stm32_spi1_transfer(0xFF);
  stm32_spi1_transfer(0xFF);
  stm32_spi1_transfer(0xFF); /* CRC, ignorado */
  return true;
}

static bool envia(const BYTE *buf, uint8_t token)
{
  if (!espera_livre(500))
    return false;
  stm32_spi1_transfer(token);
  if (token == 0xFD)
    return true; /* fim de escrita multipla */
  for (int i = 0; i < 512; i++)
    stm32_spi1_transfer(buf[i]);
  stm32_spi1_transfer(0xFF);
  stm32_spi1_transfer(0xFF);
  return (stm32_spi1_transfer(0xFF) & 0x1F) == 0x05; /* "dados aceitos" */
}

DSTATUS disk_status(BYTE drv) { return drv ? STA_NOINIT : estado; }

DSTATUS disk_initialize(BYTE drv)
{
  if (drv)
    return STA_NOINIT;
  pinMode(PIN_SD_CS, OUTPUT);
  stm32_spi1_init(
      SPI_DIV64); /* 250 kHz: o cartao exige ate 400 kHz na partida */
  solta();
  for (int i = 0; i < 10; i++)
    stm32_spi1_transfer(0xFF); /* 80 pulsos de relogio com CS alto */
  estado = STA_NOINIT;
  bloco = false;
  if (comando(CMD0, 0) == 1)
    {
      uint32_t t = millis();
      if (comando(CMD8, 0x1AA) == 1)
        { /* SD v2 */
          uint8_t ocr[4];
          for (int i = 0; i < 4; i++)
            ocr[i] = stm32_spi1_transfer(0xFF);
          if (ocr[2] == 0x01 && ocr[3] == 0xAA)
            {
              while (millis() - t < 1000 && comando(ACMD41, 1u << 30))
                {
                }
              if (millis() - t < 1000 && comando(CMD58, 0) == 0)
                {
                  for (int i = 0; i < 4; i++)
                    ocr[i] = stm32_spi1_transfer(0xFF);
                  bloco = ocr[0] & 0x40;
                  estado = 0;
                }
            }
        }
      else
        { /* SD v1 */
          while (millis() - t < 1000 && comando(ACMD41, 0))
            {
            }
          if (millis() - t < 1000 && comando(CMD16, 512) == 0)
            estado = 0;
        }
    }
  solta();
  if (!estado)
    stm32_spi1_init(SPI_DIV4); /* 4 MHz */
  return estado;
}

DRESULT disk_read(BYTE drv, BYTE *buf, LBA_t setor, UINT n)
{
  if (drv || !n)
    return RES_PARERR;
  if (estado & STA_NOINIT)
    return RES_NOTRDY;
  if (!bloco)
    setor *= 512;
  if (n == 1)
    {
      if (comando(CMD17, (uint32_t)setor) == 0 && recebe(buf, 512))
        n = 0;
    }
  else if (comando(CMD18, (uint32_t)setor) == 0)
    {
      do
        {
          if (!recebe(buf, 512))
            break;
          buf += 512;
        }
      while (--n);
      comando(CMD12, 0);
    }
  solta();
  return n ? RES_ERROR : RES_OK;
}

DRESULT disk_write(BYTE drv, const BYTE *buf, LBA_t setor, UINT n)
{
  if (drv || !n)
    return RES_PARERR;
  if (estado & STA_NOINIT)
    return RES_NOTRDY;
  if (!bloco)
    setor *= 512;
  if (n == 1)
    {
      if (comando(CMD24, (uint32_t)setor) == 0 && envia(buf, 0xFE))
        n = 0;
    }
  else if (comando(CMD25, (uint32_t)setor) == 0)
    {
      do
        {
          if (!envia(buf, 0xFC))
            break;
          buf += 512;
        }
      while (--n);
      if (!envia(0, 0xFD))
        n = 1;
    }
  solta();
  return n ? RES_ERROR : RES_OK;
}

DRESULT disk_ioctl(BYTE drv, BYTE cmd, void *buf)
{
  (void)buf;
  if (drv)
    return RES_PARERR;
  if (estado & STA_NOINIT)
    return RES_NOTRDY;
  if (cmd == CTRL_SYNC)
    {
      bool ok = seleciona();
      solta();
      return ok ? RES_OK : RES_ERROR;
    }
  return RES_PARERR;
}
