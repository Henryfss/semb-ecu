# Sessao de depuracao da ECU. Use com "make debug" (antes, "make openocd" em
# outro terminal). O gdb fala com o OpenOCD na porta 3333, e o OpenOCD fala com o
# chip pelo ST-Link, usando SWD.

set pagination off
target extended-remote localhost:3333
monitor reset halt
load
monitor reset halt

# Para no comeco da aplicacao, com o hardware ja iniciado por init()
tbreak setup
continue

echo \nParado em setup(). Experimente:\n
echo   break log_line              para a cada linha do CSV\n
echo   break fdcan1_it0_handler    para quando chega um quadro CAN\n
echo   continue | next | step | bt\n
echo   print g_ticks               milissegundos desde a partida\n
echo   print g_reg                 ultimos valores recebidos\n
echo   info registers\n\n
