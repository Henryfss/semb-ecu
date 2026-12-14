#!/usr/bin/env python3
"""
dcf2c.py - gera a tabela C do dicionário de objetos a partir do .dcf do Sevcon.

Uso (a partir de firmware/sniffer-esp32):
    python3 tools/dcf2c.py ../../docs/ref/circe-ms2223-sevcon.dcf lib/decode

Gera lib/decode/od_sevcon.h e lib/decode/od_sevcon.c. NÃO edite esses dois
arquivos à mão: mude o .dcf (ou este script) e rode de novo.

Opção --minimo: inclui só os objetos mapeados nos PDOs (tabela pequena, para
caber folgado nos 128 KB de flash do STM32G431KB).

O .dcf é um arquivo INI (CiA 306). Cada objeto é uma seção:
    [6071]        objeto simples (sub-índice 0)
    [4600sub5]    sub-índice 5 do objeto 4600h
As linhas ";SEVCONFIELD SCALING=0.0625" e ";SEVCONFIELD UNITS=A" são
extensões da Sevcon e dão a escala e a unidade de cada objeto.
"""
import os
import re
import sys

TIPOS_SUPORTADOS = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09,
                    0x0A, 0x0F, 0x10, 0x15, 0x16, 0x1B}
NOMES_GENERICOS = {"number of entries", "largest sub-index supported",
                   "highest sub-index supported"}


def ler_dcf(caminho):
    secoes, atual = {}, None
    with open(caminho, encoding="latin-1") as f:
        for linha in f:
            linha = linha.rstrip("\r\n")
            m = re.match(r"^\[(.+)\]$", linha)
            if m:
                atual = m.group(1)
                secoes[atual] = {}
                continue
            if atual is None:
                continue
            if linha.startswith(";SEVCONFIELD "):
                k, _, v = linha[13:].partition("=")
                secoes[atual]["#" + k.strip()] = v.strip()
            elif "=" in linha and not linha.startswith(";"):
                k, _, v = linha.partition("=")
                secoes[atual][k.strip()] = v.strip()
    return secoes


def numero(texto, node_id):
    """Converte '0x181', '500' ou '$NODEID+0x180' em inteiro."""
    if texto is None or texto == "":
        return None
    t = texto.replace(" ", "").upper().replace("$NODEID", str(node_id))
    try:
        return sum(int(parte, 0) for parte in t.split("+"))
    except ValueError:
        return None


def valor(secoes, nome, node_id):
    s = secoes.get(nome, {})
    v = s.get("ParameterValue")
    if v is None or v == "":
        v = s.get("DefaultValue")
    return numero(v, node_id)


def texto_c(s):
    """String ASCII segura para C (troca acentos/símbolos por '?' e '-')."""
    s = s.replace("\x96", "-").replace("\\", "/").replace('"', "'")
    return "".join(c if 32 <= ord(c) < 127 else "?" for c in s).strip()


def float_c(x):
    """1 -> '1.0f', 0.0625 -> '0.0625f' (em C, '1f' não é um número válido)."""
    s = "%.9g" % x
    if "." not in s and "e" not in s:
        s += ".0"
    return s + "f"


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    minimo = "--minimo" in sys.argv
    if len(args) != 2:
        print(__doc__)
        sys.exit(1)
    dcf, pasta = args
    secoes = ler_dcf(dcf)

    node_id = numero(secoes.get("DeviceComissioning", {}).get("NodeID"), 0)
    kbps = numero(secoes.get("DeviceComissioning", {}).get("Baudrate"), 0)
    if node_id is None:
        node_id = valor(secoes, "5900sub1", 0)
    if not kbps:
        kbps = {0: 1000, 1: 500, 2: 250, 3: 125, 4: 100, 5: 50, 6: 20, 7: 10}[
            valor(secoes, "5900sub2", node_id)]

    # ---- objetos de comunicação ----
    cob_sync = valor(secoes, "1005", node_id) or 0x80
    periodo_sync = valor(secoes, "1006", node_id) or 0
    cob_emcy = valor(secoes, "1014", node_id) or (0x80 + node_id)
    sdo_req = valor(secoes, "1200sub1", node_id) or (0x600 + node_id)
    sdo_resp = valor(secoes, "1200sub2", node_id) or (0x580 + node_id)
    hb_ms = valor(secoes, "1017", node_id) or 0
    mestre = valor(secoes, "5800", node_id) or 0

    # ---- PDOs ----
    pdos, mapeados = [], set()
    for base_com, tx in ((0x1800, 1), (0x1400, 0)):
        for i in range(512):
            com = "%X" % (base_com + i)
            if com not in secoes:
                break
            cob = valor(secoes, com + "sub1", node_id)
            tipo_tx = valor(secoes, com + "sub2", node_id) or 0
            evento = valor(secoes, com + "sub5", node_id) or 0
            mapa = "%X" % (base_com + 0x200 + i)
            n = valor(secoes, mapa + "sub0", node_id) or 0
            entradas = []
            for sub in range(1, n + 1):
                v = valor(secoes, "%ssub%X" % (mapa, sub), node_id) or 0
                idx, sb, bits = v >> 16, (v >> 8) & 0xFF, v & 0xFF
                entradas.append((idx, sb, bits))
                mapeados.add((idx, sb))
            pdos.append(dict(cob=cob & 0x7FF, ativo=0 if cob & 0x80000000 else 1,
                             tx=tx, num=i + 1, tipo_tx=tipo_tx, evento=evento,
                             mapa=entradas))

    # ---- dicionário de objetos ----
    objs = []
    for nome_sec, s in secoes.items():
        m = re.match(r"^([0-9A-Fa-f]{4})(?:sub([0-9A-Fa-f]+))?$", nome_sec)
        if not m or "DataType" not in s:
            continue
        idx = int(m.group(1), 16)
        sub = int(m.group(2), 16) if m.group(2) else 0
        tipo = numero(s["DataType"], node_id)
        if tipo not in TIPOS_SUPORTADOS:
            continue
        if minimo and (idx, sub) not in mapeados:
            continue
        nome = s.get("ParameterName", "")
        if m.group(2) and nome.lower() in NOMES_GENERICOS:
            pai = secoes.get("%04X" % idx, {}).get("ParameterName", "")
            nome = pai + ": " + nome
        try:
            escala = float(s.get("#SCALING", "1") or "1")
        except ValueError:
            escala = 1.0
        objs.append((idx, sub, tipo, escala, texto_c(nome),
                     texto_c(s.get("#UNITS", ""))))
    objs.sort()

    origem = os.path.basename(dcf)
    descricao = texto_c(secoes.get("FileInfo", {}).get("Description", ""))
    data = secoes.get("FileInfo", {}).get("ModificationDate", "")
    aviso = ("/* GERADO por tools/dcf2c.py a partir de %s (DVT, %s).\n"
             " * NAO EDITE: mude o .dcf e rode o script de novo. */\n" % (origem, data))

    with open(os.path.join(pasta, "od_sevcon.h"), "w", newline="\n") as h:
        h.write(aviso)
        h.write("#ifndef OD_SEVCON_H\n#define OD_SEVCON_H\n\n")
        h.write("#define OD_NODE_ID  %d      /* [DeviceComissioning] NodeID */\n" % node_id)
        h.write("#define OD_KBPS     %d    /* [DeviceComissioning] Baudrate */\n" % kbps)
        h.write("#define OD_N_PDOS   %d\n" % len(pdos))
        h.write("#define OD_N_OBJS   %d\n" % len(objs))
        h.write("\n#endif\n")

    with open(os.path.join(pasta, "od_sevcon.c"), "w", newline="\n") as c:
        c.write(aviso)
        c.write('#include "od.h"\n#include "od_sevcon.h"\n\n')
        c.write("const od_disp_t OD_DISP = {\n")
        c.write('    "%s", /* %s */\n' % (texto_c(origem), descricao))
        c.write("    %d, %d,\n" % (node_id, kbps))
        c.write("    0x%03X, %d, %du, /* SYNC: COB-ID, Sevcon produz (1005h bit 30), periodo (1006h) */\n"
                % (cob_sync & 0x7FF, 1 if cob_sync & 0x40000000 else 0, periodo_sync))
        c.write("    0x%03X,          /* EMCY (1014h) */\n" % (cob_emcy & 0x7FF))
        c.write("    0x%03X, 0x%03X,   /* SDO pedido (cliente->Sevcon), resposta (1200h) */\n"
                % (sdo_req & 0x7FF, sdo_resp & 0x7FF))
        c.write("    %d,            /* heartbeat do Sevcon em ms (1017h) */\n" % hb_ms)
        c.write("    %d,              /* 1 = Sevcon e mestre NMT (5800h) */\n" % mestre)
        c.write("};\n\n")

        c.write("const od_pdo_t OD_PDOS[OD_N_PDOS] = {\n")
        for p in pdos:
            mapa = ", ".join("{0x%04X, 0x%02X, %d}" % e for e in p["mapa"]) or "{0, 0, 0}"
            c.write("    { 0x%03X, %d, %d, %d, %3d, %5d, %d, { %s } }, /* %s%d */\n"
                    % (p["cob"], p["tx"], p["num"], p["ativo"], p["tipo_tx"], p["evento"],
                       len(p["mapa"]), mapa, "TPDO" if p["tx"] else "RPDO", p["num"]))
        c.write("};\n\n")

        c.write("const od_obj_t OD_OBJS[OD_N_OBJS] = {\n")
        for idx, sub, tipo, escala, nome, unid in objs:
            c.write('    { 0x%04X, 0x%02X, 0x%02X, %s, "%s", "%s" },\n'
                    % (idx, sub, tipo, float_c(escala), nome, unid))
        c.write("};\n")

    print("node_id=%d kbps=%d pdos=%d objetos=%d -> %s"
          % (node_id, kbps, len(pdos), len(objs), pasta))


if __name__ == "__main__":
    main()
