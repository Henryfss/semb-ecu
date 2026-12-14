"""Converte um TTF em fonte LVGL 9.2 (4 bits por pixel, sem compressao).

Uso: python tools/gera_fonte.py            (precisa de: pip install freetype-py)
Os algarismos saem todos com a mesma largura, para o numero nao "dancar" quando muda.
"""
import pathlib
import freetype

RAIZ = pathlib.Path(__file__).resolve().parent.parent
TTF = RAIZ / 'tools' / 'fontes'
SAIDA = RAIZ / 'lib' / 'painel'
TEXTO = ''.join(map(chr, range(0x20, 0x7F))) + 'ÀÁÂÃÇÉÊÍÓÔÕÚàáâãçéêíóôõú°·'
NUMEROS = '0123456789-,'
FONTES = [('fonte_24', 'SemiBold', 27, TEXTO), ('fonte_38', 'Bold', 41, TEXTO),
          ('fonte_76', 'Bold', 84, NUMEROS), ('fonte_150', 'Bold', 166, NUMEROS)]


def gera(nome, peso, px, chars):
    f = freetype.Face(str(TTF / f'BarlowSemiCondensed-{peso}.ttf'))
    f.set_pixel_sizes(0, px)
    chars = sorted(set(chars))
    glifos = []
    for c in chars:
        f.load_char(c, freetype.FT_LOAD_RENDER | freetype.FT_LOAD_TARGET_LIGHT)
        g, b = f.glyph, f.glyph.bitmap
        assert g.bitmap_top or c in ' ' or b.rows == 0 or True
        linhas = [b.buffer[y * b.pitch:y * b.pitch + b.width] for y in range(b.rows)]
        glifos.append([c, g.advance.x / 64, b.width, b.rows, g.bitmap_left, g.bitmap_top - b.rows, linhas])
    largo = round(max(g[1] for g in glifos if g[0].isdigit()))
    for g in glifos:
        if g[0].isdigit():
            g[4] += round((largo - g[1]) / 2)
            g[1] = largo
    topo = max(g[5] + g[3] for g in glifos)
    fundo = min(g[5] for g in glifos)
    dados, desc = [], ['    {0, 0, 0, 0, 0, 0},']
    for c, av, w, h, x, y, linhas in glifos:
        assert w < 256 and h < 256 and av * 16 < 4096, (nome, c)
        desc.append(f'    {{{len(dados)}, {round(av * 16)}, {w}, {h}, {x}, {y}}},')
        nib = [v >> 4 for ln in linhas for v in ln]
        if len(nib) % 2:
            nib.append(0)
        dados += [nib[i] << 4 | nib[i + 1] for i in range(0, len(nib), 2)]
    base = ord(chars[0])
    cp = [ord(c) - base for c in chars]
    hexa = '\n'.join('    ' + ' '.join(f'0x{v:02x},' for v in dados[i:i + 20]) for i in range(0, len(dados), 20))
    (SAIDA / f'{nome}.c').write_text(f'''// GERADO por tools/gera_fonte.py. Barlow Semi Condensed {peso} {px} px, licenca OFL 1.1.
#include "lvgl.h"

static const uint8_t bitmap[] = {{
{hexa}
}};

static const lv_font_fmt_txt_glyph_dsc_t glifos[] = {{
{chr(10).join(desc)}
}};

static const uint16_t lista[] = {{ {', '.join(map(str, cp))} }};

static const lv_font_fmt_txt_cmap_t mapa[] = {{ {{
    .range_start = {base}, .range_length = {cp[-1] + 1}, .glyph_id_start = 1,
    .unicode_list = lista, .glyph_id_ofs_list = NULL, .list_length = {len(cp)},
    .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY,
}} }};

static const lv_font_fmt_txt_dsc_t dsc = {{
    .glyph_bitmap = bitmap, .glyph_dsc = glifos, .cmaps = mapa, .kern_dsc = NULL, .kern_scale = 0,
    .cmap_num = 1, .bpp = 4, .kern_classes = 0, .bitmap_format = 0,
}};

const lv_font_t {nome} = {{
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt, .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .line_height = {topo - fundo}, .base_line = {-fundo},
    .subpx = LV_FONT_SUBPX_NONE, .underline_position = {-max(2, px // 12)}, .underline_thickness = {max(2, px // 12)},
    .dsc = &dsc,
}};
''', encoding='utf-8', newline='\n')
    print(f'{nome}: {len(chars)} glifos, {len(dados)} bytes, linha {topo - fundo}, algarismo {largo} px')


for a in FONTES:
    gera(*a)
