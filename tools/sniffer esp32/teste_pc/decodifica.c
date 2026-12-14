/*
 * decodifica.c - roda o MESMO decode.c do sniffer, só que no PC.
 *
 * Serve para duas coisas:
 *   1) provar que a decodificação não depende do ESP32 (requisito para portar
 *      para o STM32): ./decodifica --teste
 *   2) decodificar depois um log CSV capturado da serial:
 *      ./decodifica < log.csv
 *
 * Compilar (no WSL, a partir de firmware/sniffer-esp32):
 *   make -C teste_pc
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "decode.h"
#include "od_sevcon.h"

static int falhas = 0;

static void imprimir(const can_quadro_t *q)
{
    char csv[64], txt[400];
    dec_csv(q, csv, sizeof csv);
    if (dec_texto(q, txt, sizeof txt)) printf("%s  ->  %s\n", csv, txt);
    else { dec_palpite(q, txt, sizeof txt); printf("%s  ->  (desconhecido) %s\n", csv, txt); }
}

static void resumo(void)
{
    char linha[400];
    for (unsigned i = 0; dec_resumo(i, linha, sizeof linha); i++) printf("# %s\n", linha);
}

/* Confere que o texto decodificado contém 'trecho' */
static void conferir(const can_quadro_t *q, const char *trecho)
{
    char txt[400];
    if (!dec_texto(q, txt, sizeof txt)) dec_palpite(q, txt, sizeof txt);
    if (strstr(txt, trecho) == NULL) {
        printf("FALHOU: esperava \"%s\" em \"%s\"\n", trecho, txt);
        falhas++;
    }
}

static can_quadro_t quadro(uint64_t t, uint32_t id, uint8_t ext, uint8_t dlc, const char *hex)
{
    can_quadro_t q;
    memset(&q, 0, sizeof q);
    q.t_us = t;
    q.id = id;
    q.ext = ext;
    q.dlc = dlc;
    for (int i = 0; i < dlc && hex[2 * i]; i++) {
        unsigned b;
        sscanf(hex + 2 * i, "%2x", &b);
        q.dados[i] = (uint8_t)b;
    }
    return q;
}

static int teste(void)
{
    dec_iniciar();
    printf("== quadros de exemplo (valores inventados, layout do .dcf) ==\n");

    can_quadro_t q[] = {
        quadro(1000,   0x701, 0, 1, "00"),               /* boot-up */
        quadro(2000,   0x000, 0, 2, "0100"),             /* NMT start todos */
        quadro(20000,  0x080, 0, 0, ""),                 /* SYNC */
        quadro(20100,  0x181, 0, 8, "E8FF100000002000"), /* Id alvo -1.5 A; Iq alvo 1 A; Id 0; Iq 2 A */
        quadro(20200,  0x281, 0, 6, "4000C0FF8000"),     /* Ud 4 V; Uq -4 V; mod 50 % */
        quadro(20300,  0x381, 0, 8, "1900A00000802000"), /* T1 25 C; torque 10 Nm; cutback 1.0; L 1.9 uH */
        quadro(20400,  0x481, 0, 7, "A8061EE803F4FF"),   /* 106.5 V; 30 C; 100.0 %; -12 A */
        quadro(20500,  0x444, 0, 8, "D2040000E8030000"), /* 1234 rpm; alvo 1000 rpm */
        quadro(40000,  0x080, 0, 0, ""),
        quadro(500000, 0x701, 0, 1, "05"),               /* heartbeat operational */
        quadro(600000, 0x601, 0, 8, "4000510300000000"), /* DVT lê 5100:03 */
        quadro(600400, 0x581, 0, 8, "4B005103A8060000"), /* resposta 106.5 V */
        quadro(700000, 0x601, 0, 8, "2F00590102000000"), /* escreve 5900:01 = 2 */
        quadro(700300, 0x581, 0, 8, "8000590122000008"), /* abort: estado */
        quadro(800000, 0x081, 0, 8, "1032050102030405"), /* EMCY 0x3210 */
        quadro(900000, 0x710, 0, 1, "05"),               /* heartbeat da ECU (fora do .dcf) */
        quadro(900500, 0x19B50001, 1, 8, "0102030405060708"), /* EMUS? */
        quadro(950000, 0x181, 0, 4, "00000000"),         /* DLC errado */
    };
    for (size_t i = 0; i < sizeof q / sizeof q[0]; i++) {
        imprimir(&q[i]);
        dec_registrar(&q[i]);
    }
    printf("\n== resumo ==\n");
    resumo();

    conferir(&q[0], "boot-up");
    conferir(&q[1], "Start");
    conferir(&q[3], "Target Id=-1.50 A");
    conferir(&q[3], "Iq=2.00 A");
    conferir(&q[4], "Uq=-4.00 V");
    conferir(&q[4], "Voltage modulation=50.0 %");
    conferir(&q[5], "Torque actual value=10.00 Nm");
    conferir(&q[5], "Drive torque voltage cutback factor=1.0000");
    conferir(&q[6], "Capacitor Voltage=106.50 V");
    conferir(&q[6], "Heatsink Temperature=30 DegC");
    conferir(&q[6], "Target torque=100.0 % of peak");
    conferir(&q[6], "Actual AC Motor Current=-12 A");
    conferir(&q[7], "Velocity=1234 RPM");
    conferir(&q[9], "Operational");
    conferir(&q[10], "SDO le 0x5100:03 Capacitor Voltage");
    conferir(&q[11], "= 106.50 V");
    conferir(&q[12], "SDO escreve 0x5900:01 Node ID = 2");
    conferir(&q[13], "estado do dispositivo");
    conferir(&q[14], "sobretensao");
    conferir(&q[15], "heartbeat do no=16");
    conferir(&q[16], "29 bits");
    conferir(&q[17], "ATENCAO: DLC=4");

    char csv[64];
    dec_csv(&q[3], csv, sizeof csv);
    if (strcmp(csv, "20100,181,8,E8FF100000002000") != 0) {
        printf("FALHOU: csv = %s\n", csv);
        falhas++;
    }
    /* buffer pequeno não pode estourar */
    char peq[8];
    dec_texto(&q[5], peq, sizeof peq);
    if (strlen(peq) != sizeof peq - 1) { printf("FALHOU: corte do buffer\n"); falhas++; }

    printf("\n%s (%d falhas). Tabela: %d objetos do .dcf, node %d, %d kbit/s\n",
           falhas ? "TESTE FALHOU" : "TESTE OK", falhas, OD_N_OBJS, OD_NODE_ID, OD_KBPS);
    return falhas ? 1 : 0;
}

/* Lê "t_us,id,dlc,dados" da entrada padrão e decodifica cada linha */
static int decodificar_log(void)
{
    char linha[512];
    dec_iniciar();
    while (fgets(linha, sizeof linha, stdin)) {
        if (linha[0] == '#' || linha[0] == 't' || linha[0] == '\r' || linha[0] == '\n') continue;
        char *campo[4];
        int n = 0;
        for (char *p = strtok(linha, ",\r\n"); p && n < 4; p = strtok(NULL, ",\r\n")) campo[n++] = p;
        if (n < 3) continue;
        can_quadro_t q;
        memset(&q, 0, sizeof q);
        q.t_us = strtoull(campo[0], NULL, 10);
        q.id = (uint32_t)strtoul(campo[1], NULL, 16);
        q.ext = strlen(campo[1]) > 3;
        q.dlc = (uint8_t)atoi(campo[2]);
        if (q.dlc > 8) q.dlc = 8;
        if (n == 4 && campo[3][0] == 'R') q.rtr = 1;
        else if (n == 4) {
            for (int i = 0; i < q.dlc && campo[3][2 * i] && campo[3][2 * i + 1]; i++) {
                unsigned b;
                sscanf(campo[3] + 2 * i, "%2x", &b);
                q.dados[i] = (uint8_t)b;
            }
        }
        imprimir(&q);
        dec_registrar(&q);
    }
    printf("\n");
    resumo();
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--teste") == 0) return teste();
    return decodificar_log();
}
