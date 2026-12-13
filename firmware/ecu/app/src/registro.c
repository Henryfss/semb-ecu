#include "registro.h"

#include <string.h>

#include "config.h"

#define VALIDADE_MS                                                            \
  500u // sem receber por mais que isso, o campo sai vazio no CSV
#define VALIDADE_NMT_MS 1500u // heartbeat do Sevcon: 1 a cada 500 ms (1017h)
#define EMUS_BASE 0x19B50000u // base 0x19B5 do EMUS, IDs de 29 bits

static int16_t i16(const uint8_t *b) { return (int16_t)(b[0] | b[1] << 8); }
static int32_t i32(const uint8_t *b)
{
  return (int32_t)((uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16
                   | (uint32_t)b[3] << 24);
}

static void guarda(registro_t *r, sinal_t s, int32_t v, uint32_t t)
{
  r->valor[s] = v;
  r->quando[s] = t;
  r->visto[s] = true;
}

void registro_iniciar(registro_t *r) { memset(r, 0, sizeof *r); }

bool registro_can(registro_t *r, uint32_t id, bool ext, uint8_t dlc,
                  const uint8_t *b, uint32_t t)
{
  r->quadros++;
  if (ext)
    {
      if ((id & 0xFFFF0000u) != EMUS_BASE)
        return false;
      switch (id & 0xFFFFu)
        {
          case 0x0001: // tensoes das celulas: byte 0 = minima, 0,01 V com base
                       // 2,00 V
            if (dlc < 1)
              return false;
            guarda(r, S_VCEL_MIN, (200 + b[0]) * 10, t);
            return true;
          case 0x0008: // temperaturas das celulas: byte 1 = maxima, base -100 C
            if (dlc < 2)
              return false;
            guarda(r, S_TCEL_MAX, (int32_t)b[1] - 100, t);
            return true;
          case 0x0500: // estado de carga: byte 6 = SOC em %
            if (dlc < 7)
              return false;
            guarda(r, S_SOC, b[6], t);
            return true;
        }
      return false;
    }
  switch (id)
    {
      case 0x381: // TPDO3: temperatura do motor (4600h:03), torque (4602h:0C) x
                  // 0,0625 Nm
        if (dlc < 4)
          return false;
        guarda(r, S_TMOTOR, i16(b), t);
        guarda(r, S_TORQUE, i16(b + 2) * 10 / 16, t);
        return true;
      case 0x481: // TPDO4: tensao do capacitor (5100h:03) x 0,0625 V,
                  // dissipador (5100h:04)
        if (dlc < 3)
          return false;
        guarda(r, S_VCAP, (uint16_t)i16(b) * 10 / 16, t);
        guarda(r, S_TINV, (int8_t)b[2], t);
        return true;
      case 0x444: // TPDO5: rotacao (606Ch)
        if (dlc < 4)
          return false;
        guarda(r, S_RPM, i32(b), t);
        return true;
      case 0x700 + SEVCON_NO: // heartbeat
        if (dlc < 1)
          return false;
        guarda(r, S_NMT, b[0], t);
        return true;
      case 0x080 + SEVCON_NO: // EMCY
        if (dlc < 2)
          return false;
        guarda(r, S_EMCY, (uint16_t)i16(b), t);
        return true;
      case 0x580 + SEVCON_NO: // resposta SDO: so interessam os dois objetos do
                              // acelerador, ambos de 16 bits
        if (dlc < 6 || (b[0] & 0xE0) != 0x40 || b[3] != 0x00)
          return false;
        if (i16(b + 1) == 0x2620) // 32767 = 100 % para frente; negativo = re
          {
            guarda(r, S_PEDAL, i16(b + 4) * 100 / 32766, t);
            return true;
          }
        if (i16(b + 1) == 0x2220) // 1/256 V
          {
            guarda(r, S_ACEL_MV, i16(b + 4) * 1000 / 256, t);
            return true;
          }
        return false;
    }
  return false;
}

bool registro_valido(const registro_t *r, sinal_t s, uint32_t agora)
{
  uint32_t limite = s == S_NMT ? VALIDADE_NMT_MS : VALIDADE_MS;

  return r->visto[s] && agora - r->quando[s] <= limite;
}

// ---- texto sem printf (o printf da newlib ocupa muita flash) ----
typedef struct
{
  char *p;
  size_t livre;
  size_t n;
} saida_t;

static void poe(saida_t *s, const char *t)
{
  while (*t)
    {
      if (s->livre > 1)
        {
          *s->p++ = *t;
          s->livre--;
          s->n++;
        }
      t++;
    }
  if (s->livre)
    *s->p = '\0';
}

static void poe_int(saida_t *s, int32_t v)
{
  char b[12], *q = b + sizeof b;
  uint32_t u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
  *--q = '\0';
  do
    {
      *--q = (char)('0' + u % 10);
      u /= 10;
    }
  while (u);
  if (v < 0)
    *--q = '-';
  poe(s, q);
}

static const char CABECALHO[]
    = "t_ms,pedal_pct,acel_mV,rpm,torque_Nm_x10,t_motor_C,vcap_V_x10,"
      "t_inversor_C,nmt,emcy,soc_pct,vcel_min_mV,tcel_max_C,quadros_can\n";

size_t registro_cabecalho(char *buf, size_t tam)
{
  saida_t s = { buf, tam, 0 };
  poe(&s, CABECALHO);
  return s.n;
}

size_t registro_linha(const registro_t *r, uint32_t agora, char *buf,
                      size_t tam)
{
  static const sinal_t ORDEM[]
      = { S_PEDAL, S_ACEL_MV, S_RPM, S_TORQUE,   S_TMOTOR,  S_VCAP,
          S_TINV,  S_NMT,     S_EMCY, S_SOC, S_VCEL_MIN, S_TCEL_MAX };
  saida_t s = { buf, tam, 0 };
  poe_int(&s, (int32_t)agora);
  for (unsigned i = 0; i < sizeof ORDEM / sizeof *ORDEM; i++)
    {
      poe(&s, ",");
      // EMCY fica no log mesmo antigo: e o ultimo erro visto. O resto some se
      // parar de chegar.
      if (ORDEM[i] == S_EMCY ? r->visto[S_EMCY]
                             : registro_valido(r, ORDEM[i], agora))
        poe_int(&s, r->valor[ORDEM[i]]);
    }
  poe(&s, ",");
  poe_int(&s, (int32_t)r->quadros);
  poe(&s, "\n");
  return s.n;
}

void registro_quadro_500(const registro_t *r, uint32_t agora, uint8_t d[8])
{
  // Os demais bytes (TS, RTD, APPS2, freio) ficam em zero: ainda nao sao lidos
  memset(d, 0, 8);
  if (!registro_valido(r, S_PEDAL, agora))
    {
      d[4] = 1 << 2; // falha do pedal: sem leitura
      return;
    }
  int32_t p = r->valor[S_PEDAL];
  d[1] = (uint8_t)(p < 0 ? 0 : p > 100 ? 100 : p);
}

void sdo_pedido_leitura(uint16_t indice, uint8_t sub, uint8_t d[8])
{
  memset(d, 0, 8);
  d[0] = 0x40; // "initiate upload"
  d[1] = (uint8_t)indice;
  d[2] = (uint8_t)(indice >> 8);
  d[3] = sub;
}
