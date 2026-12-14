# O PlatformIO compila todos os arquivos do LVGL, inclusive os que nao servem aqui e dao erro:
# - assembly so para ARM (Helium e Neon);
# - C++ (driver TFT_eSPI e ThorVG), desligado no lv_conf.h e nao usado pelo painel.
# Este script, chamado pelo platformio.ini, tira esses arquivos da lista.
Import("env")  # noqa: F821


def ignora(env, no):
    return None


for padrao in ("*/blend/helium/*.S", "*/blend/neon/*.S", "*/lvgl/src/*.cpp"):
    env.AddBuildMiddleware(ignora, padrao)  # noqa: F821
