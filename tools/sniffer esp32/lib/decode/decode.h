/*
 * decode.h - decodificação CANopen do Sevcon Gen4, SEM acesso a hardware.
 *
 * Entra um quadro CAN já recebido (can_quadro_t) e sai texto. Não chama
 * nenhuma função do ESP32 nem do STM32 e não usa printf/malloc: só C99 puro.
 * Por isso o mesmo decode.c compila no ESP32 (sniffer), no STM32G431 (ECU)
 * e no PC (teste_pc/).
 *
 * A tabela de nomes, escalas e mapeamento dos PDOs vem do .dcf, através do
 * arquivo gerado od_sevcon.c (ver tools/dcf2c.py).
 */
#ifndef DECODE_H
#define DECODE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Um quadro CAN clássico, do jeito que a camada de hardware entrega */
typedef struct {
    uint64_t t_us;      /* instante da recepção, em µs desde que ligou */
    uint32_t id;        /* 11 bits (padrão) ou 29 bits (estendido) */
    uint8_t  ext;       /* 1 = ID estendido de 29 bits */
    uint8_t  rtr;       /* 1 = remote frame (pedido, sem dados) */
    uint8_t  dlc;       /* 0..8 bytes de dados */
    uint8_t  dados[8];
} can_quadro_t;

/* Que tipo de mensagem CANopen é, segundo o .dcf */
typedef enum {
    DEC_DESCONHECIDO = 0,
    DEC_NMT,            /* 0x000: comando de estado (start/stop/pre-op/reset) */
    DEC_SYNC,           /* 0x080: "tique" que dispara os PDOs síncronos */
    DEC_EMCY,           /* 0x080+N: falha (emergency) */
    DEC_TPDO,           /* dado de processo que o Sevcon transmite */
    DEC_RPDO,           /* dado de processo que o Sevcon recebe */
    DEC_SDO_REQ,        /* 0x600+N: alguém (DVT) lendo/escrevendo um objeto */
    DEC_SDO_RESP,       /* 0x580+N: resposta do Sevcon */
    DEC_HEARTBEAT       /* 0x700+N: "estou vivo" + estado NMT */
} dec_tipo_t;

/* Prepara as tabelas de IDs conhecidos a partir do .dcf e zera contadores */
void dec_iniciar(void);

/* Zera só os contadores (tecla 'r') */
void dec_zerar(void);

/* Classifica o quadro. Se for PDO, *pdo_idx recebe a posição em OD_PDOS. */
dec_tipo_t dec_classificar(const can_quadro_t *q, int *pdo_idx);

/* Linha CSV "t_us,id,dlc,dados" (sem quebra de linha). Devolve o tamanho. */
size_t dec_csv(const can_quadro_t *q, char *buf, size_t tam);

/* Cabeçalho do CSV */
const char *dec_csv_cabecalho(void);

/* Texto decodificado: nome do objeto e valor. Devolve 0 se o ID não está
 * no .dcf (desconhecido). */
size_t dec_texto(const can_quadro_t *q, char *buf, size_t tam);

/* Palpite para um ID que não está no .dcf (ex.: "heartbeat do nó 16"). */
size_t dec_palpite(const can_quadro_t *q, char *buf, size_t tam);

/* Contabiliza o quadro (contagem, período, último valor) por ID */
void dec_registrar(const can_quadro_t *q);

/* Resumo, uma linha por chamada (i = 0, 1, 2...). Devolve 0 quando acabou.
 * Assim não precisa de um buffer grande para o resumo inteiro. */
size_t dec_resumo(unsigned i, char *buf, size_t tam);

#ifdef __cplusplus
}
#endif

#endif
