// Configuracao do LVGL 9.2: so o que o painel usa. O resto fica no padrao da biblioteca.
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16
#define LV_USE_OS LV_OS_NONE
#define LV_MEM_SIZE (64 * 1024U)
#define LV_DEF_REFR_PERIOD 33
#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL 1
#define LV_USE_ASSERT_MALLOC 1

#define LV_DRAW_SW_COMPLEX 1
#define LV_USE_DRAW_SW_ASM LV_DRAW_SW_ASM_NONE
#define LV_FONT_MONTSERRAT_14 1     // exigida como fonte padrao
#define LV_TXT_ENC LV_TXT_ENC_UTF8

#define LV_BUILD_EXAMPLES 0
#define LV_USE_DEMO_WIDGETS 0

#endif
