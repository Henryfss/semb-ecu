// Ajustes da bancada. Mudou algo aqui? Recompile (make) e grave de novo.
#pragma once

// ---- CAN ----
#define CAN_KBPS 500            // precisa bater com Sevcon e EMUS (o sniffer confirma)
#define SEVCON_NO 1             // node ID do Sevcon (0x701 = heartbeat do no 1)
#define CAN_SOMENTE_ESCUTA 0    // 1 = nao transmite nada nem da ACK (para so espiar o barramento)
#define LER_ACEL_SEVCON 1       // 1 = pergunta o acelerador ao Sevcon por SDO (2620h e 2220h).
                                // Use 0 com o DVT conectado por CAN: os dois usariam o mesmo canal.

// ---- Registro ----
#define LOG_PERIODO_MS 100      // uma linha do CSV a cada 100 ms
#define LOG_SYNC_MS 1000        // grava de fato no cartao a cada 1 s (perde no maximo 1 s)
