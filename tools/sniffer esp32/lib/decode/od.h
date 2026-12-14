/*
 * od.h - tipos do dicionário de objetos (Object Dictionary) CANopen.
 *
 * Os DADOS (nomes, escalas, mapeamento dos PDOs) ficam em od_sevcon.c, que é
 * GERADO a partir do .dcf por tools/dcf2c.py. Este arquivo só diz o formato.
 * Sem nenhuma dependência de hardware: compila igual no ESP32, no STM32 e no PC.
 */
#ifndef OD_H
#define OD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Códigos de tipo de dado do CiA 301 (campo DataType do .dcf) */
enum {
    OD_BOOL   = 0x01, OD_INT8   = 0x02, OD_INT16  = 0x03, OD_INT32  = 0x04,
    OD_UINT8  = 0x05, OD_UINT16 = 0x06, OD_UINT32 = 0x07, OD_REAL32 = 0x08,
    OD_TEXTO  = 0x09, OD_OCTETS = 0x0A, OD_DOMAIN = 0x0F, OD_INT24  = 0x10,
    OD_INT64  = 0x15, OD_UINT24 = 0x16, OD_UINT64 = 0x1B
};

/* Um objeto do dicionário (índice:sub-índice) */
typedef struct {
    uint16_t    indice;
    uint8_t     sub;
    uint8_t     tipo;       /* OD_INT16, OD_UINT32... */
    float       escala;     /* valor físico = valor bruto * escala */
    const char *nome;       /* ParameterName do .dcf */
    const char *unidade;    /* "" quando o .dcf não informa */
} od_obj_t;

/* Uma entrada do mapeamento de um PDO: qual objeto ocupa quantos bits */
typedef struct {
    uint16_t indice;
    uint8_t  sub;
    uint8_t  bits;
} od_map_t;

/* Um PDO: COB-ID e o que vai dentro dos 8 bytes */
typedef struct {
    uint16_t cob_id;
    uint8_t  tx;            /* 1 = TPDO (o Sevcon transmite), 0 = RPDO (recebe) */
    uint8_t  num;           /* 1..5 */
    uint8_t  ativo;         /* 0 = bit 31 do COB-ID ligado (PDO desabilitado) */
    uint8_t  tipo_tx;       /* 1..240 = síncrono, 254/255 = por evento */
    uint16_t evento_ms;     /* event timer (0 = sem) */
    uint8_t  n_map;
    od_map_t map[8];
} od_pdo_t;

/* Parâmetros de comunicação do nó */
typedef struct {
    const char *arquivo;        /* nome do .dcf de origem */
    uint8_t     node_id;
    uint16_t    kbps;
    uint16_t    cob_sync;
    uint8_t     sync_produtor;  /* 1 = o próprio nó gera o SYNC */
    uint32_t    sync_periodo_us;
    uint16_t    cob_emcy;
    uint16_t    cob_sdo_req;    /* cliente -> nó (0x600 + N) */
    uint16_t    cob_sdo_resp;   /* nó -> cliente (0x580 + N) */
    uint16_t    heartbeat_ms;
    uint8_t     mestre_nmt;
} od_disp_t;

extern const od_disp_t OD_DISP;
extern const od_pdo_t  OD_PDOS[];
extern const od_obj_t  OD_OBJS[];   /* ordenado por (indice, sub) */

/* Procura um objeto (busca binária). Devolve NULL se não estiver no .dcf. */
const od_obj_t *od_buscar(uint16_t indice, uint8_t sub);

#ifdef __cplusplus
}
#endif

#endif
