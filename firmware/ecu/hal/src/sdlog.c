/****************************************************************************
 * hal/src/sdlog.c
 *
 *   Arquivo de log no cartao microSD, sobre o FatFs.
 *
 ****************************************************************************/

#include "ff.h"
#include "sdlog.h"

static FATFS g_fs;
static FIL   g_file;
static char  g_name[] = "ECU000.CSV";

bool sdlogWrite(const char *text, uint32_t len)
{
  UINT written;

  return f_write(&g_file, text, len, &written) == FR_OK && written == len;
}

bool sdlogSync(void)
{
  return f_sync(&g_file) == FR_OK;
}

const char *sdlogName(void)
{
  return g_name;
}

bool sdlogBegin(const char *header)
{
  uint32_t len = 0;
  FRESULT ret;
  int n;

  f_mount(0, "", 0); /* desmonta, se for uma nova tentativa */
  if (f_mount(&g_fs, "", 1) != FR_OK)
    {
      return false;
    }

  for (n = 0; n < 1000; n++)
    {
      g_name[3] = '0' + n / 100;
      g_name[4] = '0' + n / 10 % 10;
      g_name[5] = '0' + n % 10;

      ret = f_open(&g_file, g_name, FA_WRITE | FA_CREATE_NEW);
      if (ret == FR_OK)
        {
          while (header[len] != 0)
            {
              len++;
            }

          return sdlogWrite(header, len) && sdlogSync();
        }

      if (ret != FR_EXIST)
        {
          return false;
        }
    }

  return false;
}
