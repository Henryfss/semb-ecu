// Testa no PC a parte que nao depende do STM32:  make test
#include <stdio.h>
#include <string.h>

#include "registro.h"

static int falhas, total;
#define CONFERE(c) do { total++; if (!(c)) { falhas++; printf("FALHA linha %d: %s\n", __LINE__, #c); } } while (0)

int main(void) {
    registro_t r;
    registro_iniciar(&r);
    char buf[200];

    // Sevcon
    uint8_t q381[] = { 45, 0, 0x40, 0x06, 0, 0, 0, 0 };   // 45 C, 1600/16 = 100,0 Nm
    CONFERE(registro_can(&r, 0x381, false, 8, q381, 1000));
    CONFERE(r.valor[S_TMOTOR] == 45 && r.valor[S_TORQUE] == 1000);
    uint8_t q381n[] = { 0xF6, 0xFF, 0xC0, 0xFF };          // -10 C, -64/16 = -4,0 Nm
    registro_can(&r, 0x381, false, 4, q381n, 1000);
    CONFERE(r.valor[S_TMOTOR] == -10 && r.valor[S_TORQUE] == -40);
    uint8_t q481[] = { 0x40, 0x07, 30 };                   // 1856/16 = 116,0 V, 30 C
    CONFERE(registro_can(&r, 0x481, false, 3, q481, 1000));
    CONFERE(r.valor[S_VCAP] == 1160 && r.valor[S_TINV] == 30);
    uint8_t q444[] = { 0xB8, 0x0B, 0, 0 };                 // 3000 rpm
    CONFERE(registro_can(&r, 0x444, false, 4, q444, 1000) && r.valor[S_RPM] == 3000);
    uint8_t q701[] = { 0x05 };
    CONFERE(registro_can(&r, 0x701, false, 1, q701, 1000) && r.valor[S_NMT] == 5);
    uint8_t q081[] = { 0x10, 0x52, 0, 0, 0, 0, 0, 0 };
    CONFERE(registro_can(&r, 0x081, false, 8, q081, 1000) && r.valor[S_EMCY] == 0x5210);
    CONFERE(!registro_can(&r, 0x381, false, 2, q381, 1000));   // curto demais: ignora

    // Acelerador por SDO. 2220h = 227/256 V = 886 mV; 2620h: 32766 = 100 %
    uint8_t sdo[] = { 0x4B, 0x20, 0x22, 0x00, 0xE3, 0x00, 0, 0 };
    CONFERE(registro_can(&r, 0x581, false, 8, sdo, 1000) && r.valor[S_ACEL_MV] == 886);
    uint8_t ped[] = { 0x4B, 0x20, 0x26, 0x00, 0xFE, 0x7F, 0, 0 };
    CONFERE(registro_can(&r, 0x581, false, 8, ped, 1000) && r.valor[S_PEDAL] == 100);
    ped[4] = 0xFF;                            // 32767 tambem e 100
    CONFERE(registro_can(&r, 0x581, false, 8, ped, 1000) && r.valor[S_PEDAL] == 100);
    ped[4] = 0x00; ped[5] = 0xC0;             // -16384 = re, meio curso
    CONFERE(registro_can(&r, 0x581, false, 8, ped, 1000) && r.valor[S_PEDAL] == -50);
    uint8_t d[8];
    registro_quadro_500(&r, 1000, d);         // o painel nao mostra negativo
    CONFERE(d[1] == 0 && d[4] == 0);
    ped[5] = 0x40;                            // 16384 = meio curso
    CONFERE(registro_can(&r, 0x581, false, 8, ped, 1000) && r.valor[S_PEDAL] == 50);
    uint8_t sdo_outro[] = { 0x4B, 0x00, 0x51, 0x00, 1, 2, 0, 0 };
    CONFERE(!registro_can(&r, 0x581, false, 8, sdo_outro, 1000));
    uint8_t sdo_erro[] = { 0x80, 0x20, 0x22, 0x00, 0, 0, 2, 6 };   // abort: nao grava
    CONFERE(!registro_can(&r, 0x581, false, 8, sdo_erro, 1000));

    // EMUS
    uint8_t e1[] = { 130 };                   // 2,00 + 1,30 = 3,30 V
    CONFERE(registro_can(&r, 0x19B50001, true, 1, e1, 1000) && r.valor[S_VCEL_MIN] == 3300);
    uint8_t e8[] = { 0, 135 };                // 35 C
    CONFERE(registro_can(&r, 0x19B50008, true, 2, e8, 1000) && r.valor[S_TCEL_MAX] == 35);
    uint8_t e5[] = { 0, 0, 0, 0, 0, 0, 87 };
    CONFERE(registro_can(&r, 0x19B50500, true, 7, e5, 1000) && r.valor[S_SOC] == 87);
    CONFERE(!registro_can(&r, 0x19B60001, true, 1, e1, 1000));   // outra base

    // CSV
    size_t n = registro_cabecalho(buf, sizeof buf);
    CONFERE(n == strlen(buf) && buf[n - 1] == '\n');
    registro_linha(&r, 1200, buf, sizeof buf);
    printf("linha: %s", buf);
    CONFERE(strcmp(buf, "1200,50,886,3000,-40,-10,1160,30,5,21008,87,3300,35,18\n") == 0);
    registro_linha(&r, 2000, buf, sizeof buf);   // 1 s depois: so NMT e EMCY ficam
    printf("velha: %s", buf);
    CONFERE(strcmp(buf, "2000,,,,,,,,5,21008,,,,18\n") == 0);
    CONFERE(registro_valido(&r, S_NMT, 2500) && !registro_valido(&r, S_NMT, 2501));
    char curto[10];
    n = registro_linha(&r, 2000, curto, sizeof curto);   // nao estoura o buffer
    CONFERE(n == 9 && curto[9] == '\0');

    // Quadros enviados
    registro_quadro_500(&r, 1200, d);
    CONFERE(d[1] == 50 && d[4] == 0);
    registro_quadro_500(&r, 2000, d);         // Sevcon parou de responder: 0 % e falha
    CONFERE(d[1] == 0 && d[4] == 4);
    sdo_pedido_leitura(0x2220, 0, d);
    CONFERE(d[0] == 0x40 && d[1] == 0x20 && d[2] == 0x22 && d[3] == 0 && d[4] == 0);

    printf("%d verificacoes, %d falhas\n", total, falhas);
    return falhas != 0;
}
