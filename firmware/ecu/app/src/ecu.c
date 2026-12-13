/****************************************************************************
 * app/src/ecu.c
 *
 *   ECU FSAE, versao minima: escuta Sevcon e EMUS no CAN, grava um
 *   CSV no microSD e informa o painel (0x500).
 *
 *   NAO comanda o Sevcon: o pedal analogico segue ligado direto nele e as chaves
 *   FS1, Forward e Seat continuam fisicas.
 *
 ****************************************************************************/

#include "arduino.h"
#include "config.h"
#include "registro.h"

static registro_t g_reg;
static bool       g_sd_ok;
static char       g_header[200];

/* True uma vez a cada "period" ms. Cada tarefa guarda seu ultimo instante. */

static bool every(uint32_t *last, uint32_t period)
{
  uint32_t now = millis();

  if (now - *last < period)
    {
      return false;
    }

  *last = now;
  return true;
}

static void open_log(void)
{
  g_sd_ok = sdlogBegin(g_header);
  if (g_sd_ok)
    {
      serialPrint("SD: gravando em ");
      serialPrint(sdlogName());
      serialPrint("\n");
    }
}

/* O pedal esta ligado no Sevcon, entao a ECU pergunta a ele em vez de medir de
 * novo. Um objeto por vez: o protocolo SDO admite um pedido pendente. */

static void ask_throttle(void)
{
  static const uint16_t objects[] = { 0x2620, 0x2220 };
  static uint32_t i;
  uint8_t d[8];

  sdo_pedido_leitura(objects[i++ % 2], 0, d);
  canWrite(0x600 + SEVCON_NO, 8, d);
}

static void send_status(void)
{
  uint8_t d[8];

  registro_quadro_500(&g_reg, millis(), d);
  canWrite(0x500, 8, d);
}

static void log_line(void)
{
  char line[160];
  uint32_t n;

  n = registro_linha(&g_reg, millis(), line, sizeof(line));
  serialPrint(line);
  if (g_sd_ok && !sdlogWrite(line, n))
    {
      g_sd_ok = false;
      serialPrint("SD: erro de escrita\n");
    }
}

static void housekeeping(void)
{
  static uint32_t lost;
  uint8_t operational = 0x05;

  if (g_sd_ok && !sdlogSync())
    {
      g_sd_ok = false;
      serialPrint("SD: erro ao gravar\n");
    }

  canWrite(0x710, 1, &operational); /* heartbeat CANopen da ECU (no 0x10) */
  if (canRecover())
    {
      serialPrint("CAN: bus-off (fiacao, terminacao ou velocidade?)\n");
    }

  if (canLost() != lost)
    {
      lost = canLost();
      serialPrint("CAN: quadros perdidos\n");
    }
}

void setup(void)
{
  pinMode(PIN_LED, OUTPUT);
  serialPrint("\nECU FSAE: CAN + SD\n");

  registro_iniciar(&g_reg);
  registro_cabecalho(g_header, sizeof(g_header));
  serialPrint(g_header);

  if (canBegin(CAN_KBPS, CAN_SOMENTE_ESCUTA) < 0)
    {
      serialPrint("CAN: velocidade invalida em config.h\n");
    }

  open_log();
  if (!g_sd_ok)
    {
      serialPrint("SD: sem cartao (nova tentativa a cada 2 s)\n");
    }
}

void loop(void)
{
  static uint32_t t_ask, t_status, t_log, t_slow, t_sd;
  struct can_msg_s m;

  while (canRead(&m))
    {
      registro_can(&g_reg, m.id, m.ext, m.dlc, m.data, millis());
    }

  if (LER_ACEL_SEVCON && every(&t_ask, 50))
    {
      ask_throttle();
    }

  if (every(&t_status, 20))
    {
      send_status();
    }

  if (every(&t_log, LOG_PERIODO_MS))
    {
      log_line();
    }

  if (every(&t_slow, LOG_SYNC_MS))
    {
      housekeeping();
    }

  if (!g_sd_ok && every(&t_sd, 2000))
    {
      open_log();
    }

  /* LED: devagar = gravando; rapido = sem cartao */

  digitalWrite(PIN_LED, (millis() / (g_sd_ok ? 500 : 100)) & 1);
}
