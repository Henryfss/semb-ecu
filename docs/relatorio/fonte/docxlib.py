# Monta o .docx a partir do modelo do Trabalho 7 (mesmos estilos, capa e cabecalho).
import os, re, shutil, struct, zipfile
from xml.sax.saxutils import escape as esc

def png_size(p):
    b = open(p, 'rb').read(64)
    if b[:8] == b'\x89PNG\r\n\x1a\n':
        return struct.unpack('>II', b[16:24])
    from PIL import Image
    return Image.open(p).size

class Doc:
    def __init__(s, mod):
        s.mod = mod
        s.body = []
        s.imgs = []          # (rid, nome, caminho)
        s.nfig = s.ntab = s.neq = 0
        s.did = 200

    # ---------- texto ----------
    def runs(s, t, extra=''):
        out = []
        for part in re.split(r'(`[^`]+`|\*\*[^*]+\*\*|\[\[[^\]]+\]\])', t):
            if not part:
                continue
            if part.startswith('`'):
                out.append(f'<w:r><w:rPr><w:rStyle w:val="VerbatimChar"/>{extra}</w:rPr><w:t xml:space="preserve">{esc(part[1:-1])}</w:t></w:r>')
            elif part.startswith('**'):
                out.append(f'<w:r><w:rPr><w:b/>{extra}</w:rPr><w:t xml:space="preserve">{esc(part[2:-2])}</w:t></w:r>')
            elif part.startswith('[['):
                out.append(f'<w:r><w:rPr><w:highlight w:val="yellow"/>{extra}</w:rPr><w:t xml:space="preserve">{esc(part[2:-2])}</w:t></w:r>')
            else:
                out.append(f'<w:r>{"<w:rPr>"+extra+"</w:rPr>" if extra else ""}<w:t xml:space="preserve">{esc(part)}</w:t></w:r>')
        return ''.join(out)

    def H1(s, t):
        s.body.append(f'<w:p><w:pPr><w:pStyle w:val="Ttulo1"/></w:pPr>{s.runs(t)}</w:p>')
    def H2(s, t):
        s.body.append(f'<w:p><w:pPr><w:pStyle w:val="Ttulo2"/></w:pPr>{s.runs(t)}</w:p>')
    def P(s, t):
        s.body.append(f'<w:p><w:pPr><w:pStyle w:val="Corpodetexto"/><w:jc w:val="both"/></w:pPr>{s.runs(t)}</w:p>')
    def ITEM(s, t):
        # item com travessao e recuo, sem lista numerada
        s.body.append(f'<w:p><w:pPr><w:pStyle w:val="Corpodetexto"/><w:spacing w:after="80"/><w:ind w:left="709" w:hanging="284"/><w:jc w:val="both"/></w:pPr>{s.runs("–\t" + t)}</w:p>')
    def PAGEBREAK(s):
        s.body.append('<w:p><w:r><w:br w:type="page"/></w:r></w:p>')

    # ---------- figuras ----------
    def FIG(s, path, legenda, larg_cm=15.0, fonte='Fonte: Autoria própria (2026).'):
        s.nfig += 1
        n = s.nfig
        w, h = png_size(path)
        cx = int(larg_cm * 360000); cy = int(cx * h / w)
        maxcy = int(21.5 * 360000)
        if cy > maxcy:
            cy = maxcy; cx = int(cy * w / h)
        ext = os.path.splitext(path)[1].lower().lstrip('.')
        ext = 'jpeg' if ext == 'jpg' else ext
        rid = f'rIdF{n}'
        nome = f'fig{n:02d}.{ "jpg" if ext=="jpeg" else ext}'
        s.imgs.append((rid, nome, path))
        s.did += 2
        s.body.append(f'<w:p><w:pPr><w:pStyle w:val="Legenda1"/><w:keepNext/></w:pPr>{s.runs(f"Figura {n} – {legenda}")}</w:p>')
        s.body.append(
            f'<w:p><w:pPr><w:pStyle w:val="Figura"/><w:keepNext/></w:pPr><w:r><w:rPr><w:noProof/></w:rPr><w:drawing>'
            f'<wp:inline distT="0" distB="0" distL="0" distR="0"><wp:extent cx="{cx}" cy="{cy}"/><wp:effectExtent l="0" t="0" r="0" b="0"/>'
            f'<wp:docPr id="{s.did}" name="Figura {n}"/><wp:cNvGraphicFramePr><a:graphicFrameLocks xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main" noChangeAspect="1"/></wp:cNvGraphicFramePr>'
            f'<a:graphic xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main"><a:graphicData uri="http://schemas.openxmlformats.org/drawingml/2006/picture">'
            f'<pic:pic xmlns:pic="http://schemas.openxmlformats.org/drawingml/2006/picture"><pic:nvPicPr><pic:cNvPr id="{s.did+1}" name="{nome}"/><pic:cNvPicPr><a:picLocks noChangeAspect="1" noChangeArrowheads="1"/></pic:cNvPicPr></pic:nvPicPr>'
            f'<pic:blipFill><a:blip r:embed="{rid}"/><a:stretch><a:fillRect/></a:stretch></pic:blipFill>'
            f'<pic:spPr bwMode="auto"><a:xfrm><a:off x="0" y="0"/><a:ext cx="{cx}" cy="{cy}"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom><a:noFill/></pic:spPr>'
            f'</pic:pic></a:graphicData></a:graphic></wp:inline></w:drawing></w:r></w:p>')
        s.body.append(f'<w:p><w:pPr><w:pStyle w:val="Fonte"/></w:pPr>{s.runs(fonte)}</w:p>')
        return n

    def FIGVAZIA(s, legenda, aviso):
        s.nfig += 1
        n = s.nfig
        s.body.append(f'<w:p><w:pPr><w:pStyle w:val="Legenda1"/><w:keepNext/></w:pPr>{s.runs(f"Figura {n} – {legenda}")}</w:p>')
        s.body.append(f'<w:p><w:pPr><w:jc w:val="center"/><w:pBdr><w:top w:val="dashed" w:sz="6" w:space="12" w:color="808080"/><w:left w:val="dashed" w:sz="6" w:space="4" w:color="808080"/><w:bottom w:val="dashed" w:sz="6" w:space="12" w:color="808080"/><w:right w:val="dashed" w:sz="6" w:space="4" w:color="808080"/></w:pBdr><w:spacing w:before="600" w:after="600"/></w:pPr>{s.runs("[[" + aviso + "]]")}</w:p>')
        s.body.append(f'<w:p><w:pPr><w:pStyle w:val="Fonte"/></w:pPr>{s.runs("Fonte: Autoria própria (2026).")}</w:p>')
        return n

    # ---------- tabelas ----------
    def TAB(s, legenda, cab, linhas, larg, fonte='Fonte: Autoria própria (2026).', tam=20):
        s.ntab += 1
        n = s.ntab
        tot = sum(larg)
        dx = [int(9071 * x / tot) for x in larg]
        dx[-1] = 9071 - sum(dx[:-1])
        def cel(t, w, head):
            sh = '<w:shd w:val="clear" w:color="auto" w:fill="D9D9D9"/>' if head else ''
            rp = f'<w:sz w:val="{tam}"/><w:szCs w:val="{tam}"/>' + ('<w:b/>' if head else '')
            ps = ''.join(f'<w:p><w:pPr><w:pStyle w:val="Compact"/><w:keepNext/><w:spacing w:before="20" w:after="20" w:line="240" w:lineRule="auto"/><w:jc w:val="left"/></w:pPr>{s.runs(x, rp)}</w:p>' for x in str(t).split('\n'))
            return f'<w:tc><w:tcPr><w:tcW w:w="{w}" w:type="dxa"/>{sh}<w:vAlign w:val="center"/></w:tcPr>{ps}</w:tc>'
        b = '<w:tblBorders>' + ''.join(f'<w:{k} w:val="single" w:sz="4" w:space="0" w:color="000000"/>' for k in ('top','left','bottom','right','insideH','insideV')) + '</w:tblBorders>'
        x = [f'<w:p><w:pPr><w:pStyle w:val="Legenda1"/><w:keepNext/></w:pPr>{s.runs(f"Tabela {n} – {legenda}")}</w:p>']
        x.append(f'<w:tbl><w:tblPr><w:tblW w:w="9071" w:type="dxa"/><w:jc w:val="center"/>{b}<w:tblLayout w:type="fixed"/><w:tblCellMar><w:left w:w="70" w:type="dxa"/><w:right w:w="70" w:type="dxa"/></w:tblCellMar></w:tblPr><w:tblGrid>' + ''.join(f'<w:gridCol w:w="{w}"/>' for w in dx) + '</w:tblGrid>')
        x.append('<w:tr><w:trPr><w:tblHeader/><w:cantSplit/></w:trPr>' + ''.join(cel(c, w, True) for c, w in zip(cab, dx)) + '</w:tr>')
        for l in linhas:
            x.append('<w:tr><w:trPr><w:cantSplit/></w:trPr>' + ''.join(cel(c, w, False) for c, w in zip(l, dx)) + '</w:tr>')
        x.append('</w:tbl>')
        x.append(f'<w:p><w:pPr><w:pStyle w:val="Fonte"/></w:pPr>{s.runs(fonte)}</w:p>')
        s.body.append(''.join(x))
        return n

    # ---------- equacao numerada (mesmo arranjo do modelo) ----------
    def EQ(s, texto):
        s.neq += 1
        def mr(t):
            return f'<m:r><m:rPr><m:sty m:val="p"/></m:rPr><w:rPr><w:rFonts w:ascii="Cambria Math" w:hAnsi="Cambria Math"/></w:rPr><m:t xml:space="preserve">{esc(t)}</m:t></m:r>'
        m = ''
        for p in re.split(r'(\S+?_\{[^}]*\})', texto):
            g = re.fullmatch(r'(\S+?)_\{([^}]*)\}', p)
            if g:
                m += f'<m:sSub><m:e>{mr(g.group(1))}</m:e><m:sub>{mr(g.group(2))}</m:sub></m:sSub>'
            elif p:
                m += mr(p)
        nil = '<w:tcBorders><w:top w:val="nil"/><w:left w:val="nil"/><w:bottom w:val="nil"/><w:right w:val="nil"/></w:tcBorders><w:vAlign w:val="center"/>'
        s.body.append(
            '<w:tbl><w:tblPr><w:tblW w:w="9071" w:type="dxa"/><w:jc w:val="center"/><w:tblBorders><w:top w:val="nil"/><w:left w:val="nil"/><w:bottom w:val="nil"/><w:right w:val="nil"/><w:insideH w:val="nil"/><w:insideV w:val="nil"/></w:tblBorders><w:tblLayout w:type="fixed"/></w:tblPr>'
            '<w:tblGrid><w:gridCol w:w="850"/><w:gridCol w:w="7371"/><w:gridCol w:w="850"/></w:tblGrid><w:tr><w:trPr><w:jc w:val="center"/></w:trPr>'
            f'<w:tc><w:tcPr><w:tcW w:w="850" w:type="dxa"/>{nil}</w:tcPr><w:p><w:pPr><w:spacing w:line="240" w:lineRule="auto"/></w:pPr></w:p></w:tc>'
            f'<w:tc><w:tcPr><w:tcW w:w="7371" w:type="dxa"/>{nil}</w:tcPr><w:p><w:pPr><w:pStyle w:val="Corpodetexto"/><w:spacing w:before="120" w:after="120" w:line="240" w:lineRule="auto"/><w:ind w:firstLine="0"/><w:jc w:val="center"/></w:pPr><m:oMathPara><m:oMathParaPr><m:jc m:val="center"/></m:oMathParaPr><m:oMath>{m}</m:oMath></m:oMathPara></w:p></w:tc>'
            f'<w:tc><w:tcPr><w:tcW w:w="850" w:type="dxa"/>{nil}</w:tcPr><w:p><w:pPr><w:spacing w:line="240" w:lineRule="auto"/><w:jc w:val="right"/></w:pPr><w:r><w:t>({s.neq})</w:t></w:r></w:p></w:tc></w:tr></w:tbl>')
        return s.neq

    # ---------- codigo ----------
    def CODE(s, texto):
        for l in texto.strip('\n').split('\n'):
            l = l.rstrip() or ' '
            s.body.append(f'<w:p><w:pPr><w:pStyle w:val="SourceCode"/><w:spacing w:before="0" w:after="0"/></w:pPr><w:r><w:t xml:space="preserve">{esc(l)}</w:t></w:r></w:p>')
        s.body.append('<w:p><w:pPr><w:spacing w:after="0" w:line="120" w:lineRule="auto"/></w:pPr></w:p>')

    # ---------- montagem ----------
    def salvar(s, saida, capa_trocas, titulo):
        d = s.mod
        x = open(os.path.join(d, 'word', 'document.xml'), encoding='utf-8').read()
        i = x.index('<w:body>') + len('<w:body>')
        head = x[:i]
        ps = re.findall(r'<w:p [^>]*>.*?</w:p>', x[i:], re.S)
        k = next(j for j, p in enumerate(ps) if '<w:sectPr' in p)
        capa = ''.join(ps[:k + 1])
        for a, b in capa_trocas:
            assert capa.count(a) == 1, a
            capa = capa.replace(a, b)
        sect = re.findall(r'<w:sectPr[^>]*>.*?</w:sectPr>', x, re.S)[-1]
        doc = head + capa + ''.join(s.body) + sect + '</w:body></w:document>'
        rels = open(os.path.join(d, 'word', '_rels', 'document.xml.rels'), encoding='utf-8').read()
        manter = re.findall(r'<Relationship [^>]*/>', rels)
        manter = [r for r in manter if 'relationships/image' not in r or 'image1.png' in r]
        manter += [f'<Relationship Id="{rid}" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/image" Target="media/{nome}"/>' for rid, nome, _ in s.imgs]
        rels = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">' + ''.join(manter) + '</Relationships>'
        ct = open(os.path.join(d, '[Content_Types].xml'), encoding='utf-8').read()
        if 'Extension="jpg"' not in ct:
            ct = ct.replace('<Default Extension="png"', '<Default Extension="jpg" ContentType="image/jpeg"/><Default Extension="png"')
        core = open(os.path.join(d, 'docProps', 'core.xml'), encoding='utf-8').read()
        core = re.sub(r'<dc:title>.*?</dc:title>', f'<dc:title>{esc(titulo)}</dc:title>', core)
        if os.path.exists(saida):
            os.remove(saida)
        z = zipfile.ZipFile(saida, 'w', zipfile.ZIP_DEFLATED)
        for raiz, _, arqs in os.walk(d):
            for a in arqs:
                p = os.path.join(raiz, a)
                rel = os.path.relpath(p, d).replace('\\', '/')
                if rel.startswith('word/media/') and rel != 'word/media/image1.png':
                    continue
                if rel == 'word/document.xml':
                    z.writestr(rel, doc)
                elif rel == 'word/_rels/document.xml.rels':
                    z.writestr(rel, rels)
                elif rel == '[Content_Types].xml':
                    z.writestr(rel, ct)
                elif rel == 'docProps/core.xml':
                    z.writestr(rel, core)
                else:
                    z.write(p, rel)
        for _, nome, p in s.imgs:
            z.write(p, 'word/media/' + nome)
        z.close()
