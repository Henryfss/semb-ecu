"""Converte teste_pc/telas/*.ppm em PNG e simula o sol sobre a tela.

Uso: python tools/telas_png.py [imagem_antiga.png]      (precisa de: pip install pillow)

Modelo do sol (ESTIMATIVA, nao medida): o vidro devolve parte da luz ambiente por igual,
  reflexo [cd/m2] = iluminancia [lux] x refletancia / pi
e isso se soma ao que a tela emite. Contraste = (branco + reflexo) / (preto + reflexo).
"""
import math
import pathlib
import sys
from PIL import Image, ImageDraw

RAIZ = pathlib.Path(__file__).resolve().parent.parent
BRILHO = 345.0          # cd/m2, especificacao da Waveshare
PRETO = 0.4             # cd/m2, suposto (contraste proprio da ordem de 800:1)
REFLETANCIA = 0.05      # suposta: vidro sem antirreflexo


def lin(c):
    c /= 255
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def srgb(v):
    v = max(0.0, min(1.0, v))
    return round(255 * (12.92 * v if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055))


def reflexo(lux):
    return lux * REFLETANCIA / math.pi


def emite(rgb):
    r, g, b = map(lin, rgb)
    return PRETO + BRILHO * (0.2126 * r + 0.7152 * g + 0.0722 * b)


def contraste(a, b, lux):
    x, y = sorted((emite(a) + reflexo(lux), emite(b) + reflexo(lux)))
    return y / x


def no_sol(im, lux):
    k = reflexo(lux)
    # o olho se adapta ao ambiente: normaliza pelo branco da tela somado ao reflexo
    tab = [srgb((lin(i) * BRILHO + PRETO + k) / (BRILHO + PRETO + k)) for i in range(256)]
    return im.convert('RGB').point(tab * 3)


if __name__ == '__main__':
    telas = RAIZ / 'teste_pc' / 'telas'
    saida = RAIZ / 'imagens'
    saida.mkdir(exist_ok=True)
    for p in sorted(telas.glob('*.ppm')):
        Image.open(p).save(saida / f'{p.stem}.png')
    if len(sys.argv) > 1:
        lux = 20000
        a = no_sol(Image.open(sys.argv[1]), lux)
        b = no_sol(Image.open(telas / 'sol-rodando.ppm'), lux)
        j = Image.new('RGB', (1640, 480), 'white')
        j.paste(a, (0, 0))
        j.paste(b, (840, 0))
        j.save(saida / 'comparacao-no-sol.png')
    PARES = {
        'preto no branco (tema sol)': ((0, 0, 0), (255, 255, 255)),
        'branco no azul-escuro (antigo)': ((255, 255, 255), (5, 15, 51)),
        'rotulo na asa (antigo)': ((180, 200, 245), (15, 47, 130)),
        'anel cheio x trilho (antigo)': ((111, 214, 255), (28, 63, 150)),
        'anel cheio x fundo (tema sol)': ((0, 38, 179), (255, 255, 255)),
    }
    print(f'{"":34}' + ''.join(f'{x:>12}' for x in ('capo 2k', 'sombra 20k', 'sol 100k')))
    for n, (x, y) in PARES.items():
        print(f'{n:34}' + ''.join(f'{contraste(x, y, l):11.1f}:1'[:12].rjust(12) for l in (2000, 20000, 100000)))
