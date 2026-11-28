# ICONES DA VERSAO 7 (Central K, Salvos C e Busca A; proposta aprovada em
# 28/11/2026, /home/claude/proposta-ch/index.html, objeto IC e MIC/CEL/LUPA).
#
# Traco de 1,75 numa grade de 24, pontas e cantos redondos, branco (a cor vem
# do gfx_icone). Os nove desenhados na proposta (bri, mov, vid, trl, qua, syn,
# hora, cor, edi) saem dos paths dela; o "4K" da Qualidade e o texto de verdade
# (Inter ExtraBold 7,6) convertido em contorno aqui, para o PNG nao depender da
# fonte da maquina. Os demais atalhos da Central nao foram redesenhados: saem
# do desenho ws_ de sempre com o MESMO traco de 1,75 (a regra "o mesmo peso em
# todos"), sem o traco fino de detalhe.
#   python3 tools/v7/icones.py   -> deploy/app/art/icones/v7_*.{svg,png}
import os, re, subprocess, sys

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
DEST = os.path.join(RAIZ, "deploy", "app", "art", "icones")
INTER_XB = "/usr/share/fonts/opentype/inter/Inter-ExtraBold.otf"

def texto4k():
    # text x=12 y=15.4 text-anchor=middle font-size=7.6 font-weight=800
    from fontTools.ttLib import TTFont
    from fontTools.pens.svgPathPen import SVGPathPen
    from fontTools.pens.transformPen import TransformPen
    f = TTFont(INTER_XB); gs = f.getGlyphSet(); cmap = f.getBestCmap()
    upm = f["head"].unitsPerEm; s = 7.6 / upm
    larg = sum(gs[cmap[ord(c)]].width for c in "4K") * s
    x = 12 - larg / 2; partes = []
    for c in "4K":
        g = gs[cmap[ord(c)]]; p = SVGPathPen(gs)
        g.draw(TransformPen(p, (s, 0, 0, -s, x, 15.4)))
        partes.append(p.getCommands()); x += g.width * s
    return '<path d="%s" fill="#fff" stroke="none"/>' % " ".join(partes)

IC = {
 "bri": '<circle cx="12" cy="12" r="3.75"/><path d="M12 3v1.75M12 19.25V21M3 12h1.75M19.25 12H21M5.64 5.64l1.24 1.24M17.12 17.12l1.24 1.24M5.64 18.36l1.24-1.24M17.12 6.88l1.24-1.24"/>',
 "mov": '<path d="M3.5 8.5h8M2.5 12h9M3.5 15.5h8"/><path d="M15 7l5 5-5 5"/>',
 "vid": '<rect x="3.5" y="3.5" width="12" height="12" rx="3"/><rect x="8.5" y="8.5" width="12" height="12" rx="3" fill="#fff" fill-opacity=".22"/>',
 "trl": '<rect x="3" y="5" width="18" height="14" rx="3"/><path d="M10.25 9.25v5.5L15 12z" fill="#fff"/>',
 "qua": '<rect x="2.5" y="5.5" width="19" height="13" rx="3"/>' + "@4K@",
 "syn": '<path d="M4 9.5v5h3.5L12 18V6L7.5 9.5z"/><path d="M15.5 9.2a4 4 0 0 1 0 5.6M18 6.8a7.5 7.5 0 0 1 0 10.4"/>',
 "hora": '<circle cx="12" cy="12" r="8.75"/><path d="M12 7.25V12l3.25 2"/>',
 "cor": '<circle cx="12" cy="12" r="8.75"/><path d="M12 3.25a8.75 8.75 0 0 0 0 17.5z" fill="#fff"/>',
 "edi": '<rect x="3.5" y="3.5" width="7" height="7" rx="2"/><rect x="13.5" y="3.5" width="7" height="7" rx="2"/><rect x="3.5" y="13.5" width="7" height="7" rx="2"/><path d="M17 14v6M14 17h6"/>',
}
# Busca A: MIC e CEL com traco 2,2; a LUPA do campo com 2,4 (a proposta).
BUSCA = {
 "mic": (2.2, '<rect x="9" y="3" width="6" height="11" rx="3"/><path d="M5 11a7 7 0 0 0 14 0M12 18v3"/>'),
 "cel": (2.2, '<rect x="7" y="2.5" width="10" height="19" rx="2.5"/><path d="M11 18.5h2"/>'),
 "lupa": (2.4, '<circle cx="10.5" cy="10.5" r="6.5"/><path d="M15.5 15.5 21 21"/>'),
}

def svg(corpo, traco=1.75):
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 24 24" fill="none" '
            f'stroke="#fff" stroke-width="{traco}" stroke-linecap="round" stroke-linejoin="round">{corpo}</svg>')

def ws_uniforme(nome):
    # O ws_ de sempre com um traco so: tira os stroke-width e as opacidades dos
    # detalhes (a regra do mesmo peso); o resto do desenho fica como esta.
    t = open(os.path.join(DEST, f"ws_{nome}.svg")).read()
    corpo = re.sub(r"^<svg[^>]*>|</svg>\s*$", "", t.strip())
    corpo = re.sub(r'\s(stroke-width|opacity|stroke-opacity)="[^"]*"', "", corpo)
    return corpo

def gravar(nome, conteudo):
    s = os.path.join(DEST, f"v7_{nome}.svg"); p = os.path.join(DEST, f"v7_{nome}.png")
    open(s, "w").write(conteudo + "\n")
    subprocess.run(["rsvg-convert", "-w", "128", "-h", "128", "-o", p, s], check=True)

def main():
    feitos = []
    k4 = texto4k()
    for n, c in IC.items():
        gravar(n, svg(c.replace("@4K@", k4))); feitos.append(n)
    for n, (tr, c) in BUSCA.items():
        gravar(n, svg(c, tr)); feitos.append(n)
    # Os atalhos da Central que nao tem desenho proprio na proposta.
    sys.path.insert(0, os.path.join(RAIZ, "tools", "v7"))
    for n in sys.argv[1:] or ATALHOS:
        if os.path.exists(os.path.join(DEST, f"ws_{n}.svg")):
            gravar(n, svg(ws_uniforme(n))); feitos.append(n)
        else:
            print("sem ws_ para", n, file=sys.stderr)
    print(len(feitos), "icones:", " ".join(feitos))

# Os icones do catalogo da Central (centrallista.c, sem o "aj_") e os das abas
# dos Salvos, que a versao 7 desenha no mesmo traco.
ATALHOS = """monitor-play sparkles audio-lines list-video gauge sparkle list-ordered rotate-cw quote
move-horizontal pause captions thumbs-up clapperboard film moon sun-dim palette layers image wand
maximize-2 clock alarm-clock activity eye badge-check bookmark bell calendar users folders""".split()

if __name__ == "__main__":
    main()
