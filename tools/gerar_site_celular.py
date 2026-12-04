#!/usr/bin/env python3
# Gera src/celular_site.inc a partir de site/celular/ (World 03/12/2026, Etapa 10).
#
# O site "Digitar pelo celular" (template v2, aprovado em 03/12 13:05) vem em
# pecas: comum.css (com as fontes Inter em data: — a CSP libera font-src
# data:), comum.js, os logos (img-src data:) e as tres paginas com os
# marcadores @@...@@ e {{...}}. Aqui as pecas viram strings C; celular.c monta
# cada pagina na abertura (sem teto fixo de buffer) e preenche os {{...}}.
# Rodar de novo depois de mudar qualquer arquivo de site/celular/.
import base64, os, sys
raiz = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
d = os.path.join(raiz, 'site', 'celular')
def ler(n, b=False):
    with open(os.path.join(d, n), 'rb') as f: c = f.read()
    return c if b else c.decode('utf-8')
b64 = lambda n: base64.b64encode(ler(n, True)).decode()
css = ler('comum.css').replace('@@FONT_R@@', b64('f/Regular.woff2')).replace('@@FONT_B@@', b64('f/Bold.woff2'))
pecas = [('SITE_CSS', css), ('SITE_JS', ler('comum.js')), ('SITE_LOGO_H', b64('f/hor.png')), ('SITE_LOGO_S', b64('f/sim.png')),
         ('SITE_PRINCIPAL', ler('principal.src.html')), ('SITE_ENVIADO', ler('enviado.src.html')), ('SITE_EXPIROU', ler('expirou.src.html'))]
def lit(s):
    out = []
    for linha in s.encode('utf-8').split(b'\n'):
        for i in range(0, max(len(linha), 1), 2000):
            p = linha[i:i+2000]
            e = ''.join(chr(c) if 32 <= c < 127 and c not in (34, 92, 63) else '\\%03o' % c for c in p)
            out.append('"' + e + '"')
        out.append('"\\n"')
    return '\n  '.join(out[:-1])
with open(os.path.join(raiz, 'src', 'celular_site.inc'), 'w') as f:
    f.write('// GERADO por tools/gerar_site_celular.py a partir de site/celular/. Nao editar a mao.\n')
    for nome, s in pecas:
        f.write('static const char %s[] =\n  %s;\n' % (nome, lit(s)))
    # As frases {{T:...}} das paginas, para a varredura de i18n achar (e o
    # idioma_*.h traduzir): a TV troca cada uma por i18n(frase) na montagem.
    import re
    frases = sorted(set(re.findall(r'\{\{T:([^}]*)\}\}', ''.join(s for _, s in pecas))))
    f.write('const char *i18n(const char *s);\n__attribute__((unused)) static void siteFrases(void) {\n')
    for fr in frases:
        f.write('  (void)i18n("%s");\n' % fr.replace('\\', '\\\\').replace('"', '\\"'))
    f.write('}\n')
print('ok', sum(len(s) for _, s in pecas), 'bytes')
