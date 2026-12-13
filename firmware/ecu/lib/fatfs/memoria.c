/****************************************************************************
 * lib/fatfs/memoria.c
 *
 *   O projeto nao usa libc (-nostdlib). Estas sao as quatro funcoes de
 *   <string.h> que o FatFs e o compilador pedem.
 *
 ****************************************************************************/

#include <stddef.h>

void *memcpy(void *dst, const void *src, size_t n)
{
  unsigned char *d = dst;
  const unsigned char *s = src;

  while (n-- > 0)
    {
      *d++ = *s++;
    }

  return dst;
}

void *memset(void *dst, int c, size_t n)
{
  unsigned char *d = dst;

  while (n-- > 0)
    {
      *d++ = (unsigned char)c;
    }

  return dst;
}

int memcmp(const void *a, const void *b, size_t n)
{
  const unsigned char *x = a;
  const unsigned char *y = b;

  for (; n > 0; n--, x++, y++)
    {
      if (*x != *y)
        {
          return *x - *y;
        }
    }

  return 0;
}

char *strchr(const char *s, int c)
{
  for (; *s != (char)c; s++)
    {
      if (*s == 0)
        {
          return 0;
        }
    }

  return (char *)s;
}
