#!/usr/bin/env python3
"""Gera as capturas de terminal (SVG) usadas no README.

Cada captura executa comandos reais do `hist` (e do `testes`/`bench`) numa
pasta temporária e desenha a saída, com as cores ANSI, como uma janela de
terminal. Rode a partir da raiz do projeto, depois de `make`:

    python3 scripts/gerar_capturas.py

As imagens são gravadas em docs/imagens/.
"""

import html
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DESTINO = os.path.join(RAIZ, "docs", "imagens")

# Aparência da janela.
FONTE = "SFMono-Regular, Menlo, Consolas, 'DejaVu Sans Mono', 'Liberation Mono', monospace"
TAM_FONTE = 14
LARG_CHAR = 8.4
ALT_LINHA = 20
MARGEM = 16
BARRA = 34
FUNDO = "#1e1e2e"
TEXTO = "#cdd6f4"
PROMPT = "#89b4fa"
CORES = {30: "#45475a", 31: "#f38ba8", 32: "#a6e3a1", 33: "#f9e2af",
         34: "#89b4fa", 35: "#f5c2e7", 36: "#94e2d5", 37: "#bac2de"}

ANSI = re.compile(r"\x1b\[([0-9;]*)m")


def segmentos(linha):
    """Divide uma linha em (texto, cor, reverso) seguindo os códigos ANSI."""
    cor, reverso, pos = TEXTO, False, 0
    for m in ANSI.finditer(linha):
        if m.start() > pos:
            yield linha[pos:m.start()], cor, reverso
        for codigo in (int(c) for c in (m.group(1) or "0").split(";") if c):
            if codigo == 0:
                cor, reverso = TEXTO, False
            elif codigo == 7:
                reverso = True
            elif codigo == 27:
                reverso = False
            elif codigo == 39:
                cor = TEXTO
            elif codigo in CORES:
                cor = CORES[codigo]
        pos = m.end()
    if pos < len(linha):
        yield linha[pos:], cor, reverso


def visivel(linha):
    return len(ANSI.sub("", linha))


def desenhar(titulo, linhas):
    """Devolve o SVG de uma janela de terminal com as linhas dadas."""
    colunas = max([visivel(l) for l in linhas] + [60])
    largura = int(colunas * LARG_CHAR + 2 * MARGEM)
    altura = int(BARRA + len(linhas) * ALT_LINHA + 2 * MARGEM - 4)

    partes = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{largura}" height="{altura}" '
        f'viewBox="0 0 {largura} {altura}" font-family="{FONTE}" font-size="{TAM_FONTE}">',
        f'<rect width="{largura}" height="{altura}" rx="10" fill="{FUNDO}"/>',
        f'<rect width="{largura}" height="{BARRA}" rx="10" fill="#181825"/>',
        f'<rect y="{BARRA - 10}" width="{largura}" height="10" fill="#181825"/>',
        '<circle cx="20" cy="17" r="6" fill="#ff5f57"/>',
        '<circle cx="40" cy="17" r="6" fill="#febc2e"/>',
        '<circle cx="60" cy="17" r="6" fill="#28c840"/>',
        f'<text x="{largura / 2}" y="22" fill="#9399b2" font-size="13" '
        f'text-anchor="middle">{html.escape(titulo)}</text>',
    ]

    for i, linha in enumerate(linhas):
        y = BARRA + MARGEM + i * ALT_LINHA + TAM_FONTE - 2
        col = 0
        for texto, cor, reverso in segmentos(linha):
            if not texto:
                continue
            x = MARGEM + col * LARG_CHAR
            larg = len(texto) * LARG_CHAR
            frente = cor
            if reverso:
                partes.append(f'<rect x="{x:.1f}" y="{y - TAM_FONTE + 1}" width="{larg:.1f}" '
                              f'height="{ALT_LINHA - 2}" fill="{cor}"/>')
                frente = FUNDO
            # textLength fixa a largura de cada trecho, para que colunas e
            # realces fiquem alinhados mesmo se a fonte do leitor variar.
            partes.append(f'<text x="{x:.1f}" y="{y}" fill="{frente}" xml:space="preserve" '
                          f'textLength="{larg:.1f}" lengthAdjust="spacingAndGlyphs">'
                          f'{html.escape(texto)}</text>')
            col += len(texto)

    partes.append("</svg>")
    return "\n".join(partes) + "\n"


def executar(comandos, pasta, ambiente):
    """Executa cada comando e devolve as linhas '$ comando' seguidas da saída."""
    linhas = []
    for exibido, real in comandos:
        if exibido:
            if linhas:
                linhas.append("")
            linhas.append(f"\x1b[34m$\x1b[0m {exibido}")
        if real is None:
            continue
        saida = subprocess.run(real, shell=True, cwd=pasta, env=ambiente,
                               capture_output=True, text=True)
        texto = (saida.stdout + saida.stderr).rstrip("\n")
        if texto:
            linhas.extend(texto.split("\n"))
    return linhas


def preparar(pasta):
    """Cria os arquivos de exemplo usados nas capturas."""
    def escrever(nome, linhas):
        with open(os.path.join(pasta, nome), "w", encoding="utf-8") as f:
            f.write("\n".join(linhas) + "\n")

    escrever("p1.txt", ["titulo", "item", "item", "item"])
    escrever("p2.txt", ["item", "item", "item", "titulo"])

    original = [f"linha {i:03d}: registro original do relatório" for i in range(1, 151)]
    reescrito = [f"linha {i:03d}: conteúdo totalmente reescrito" for i in range(1, 151)]
    escrever("h1.txt", original)
    escrever("h2.txt", reescrito)
    escrever("h3.txt", original + ["linha 151: anexo"])


# Cada captura: (arquivo, título da janela, comandos). Um comando é um par
# (texto exibido, comando executado); None em um dos lados omite aquela parte.
H = "./hist"
CAPTURAS = [
    ("ajuda.svg", "hist ajuda", [
        ("./hist ajuda", f"{H} ajuda"),
    ]),
    ("salvar_log.svg", "hist salvar / log", [
        ("printf 'Lista de compras\\n\\narroz\\nfeijão\\ncafé\\n' > notas.txt",
         "printf 'Lista de compras\\n\\narroz\\nfeijão\\ncafé\\n' > notas.txt"),
        ('./hist salvar notas.txt "versão inicial"', f'{H} salvar notas.txt "versão inicial"'),
        ("printf 'Lista de compras\\n\\narroz integral\\nfeijão\\ncafé\\naçúcar\\n' > notas.txt",
         "printf 'Lista de compras\\n\\narroz integral\\nfeijão\\ncafé\\naçúcar\\n' > notas.txt"),
        ('./hist salvar notas.txt "arroz integral e açúcar"',
         f'{H} salvar notas.txt "arroz integral e açúcar"'),
        ("./hist log notas.txt", f"{H} log notas.txt"),
    ]),
    ("diff_caractere.svg", "hist diff --caractere --cor", [
        ("./hist diff notas.txt 1 2 --caractere --cor", f"{H} diff notas.txt 1 2 --caractere --cor"),
    ]),
    ("diff_algoritmos.svg", "hist diff: lcs × patience", [
        (None, f"{{ cp p1.txt p.txt && {H} salvar p.txt v1 && cp p2.txt p.txt && {H} salvar p.txt v2; }}"
               " > /dev/null"),
        ("./hist diff p.txt 1 2 --cor", f"{H} diff p.txt 1 2 --cor"),
        ("./hist diff p.txt 1 2 --algoritmo patience --cor",
         f"{H} diff p.txt 1 2 --algoritmo patience --cor"),
    ]),
    ("blame_restaurar.svg", "hist blame / restaurar", [
        ("./hist blame notas.txt", f"{H} blame notas.txt"),
        ("./hist restaurar notas.txt 1", f"{H} restaurar notas.txt 1"),
        ("cat notas.txt", "cat notas.txt"),
    ]),
    ("estatisticas.svg", "hist estatisticas", [
        (None, f"for i in 1 2 3; do cp h$i.txt h.txt && {H} salvar h.txt v$i; done > /dev/null"),
        ("./hist estatisticas h.txt", f"{H} estatisticas h.txt"),
    ]),
    ("otimizar_comprimir.svg", "hist otimizar / comprimir", [
        ("./hist otimizar h.txt", f"{H} otimizar h.txt"),
        ("./hist comprimir h.txt", f"{H} comprimir h.txt"),
        ("./hist log h.txt", f"{H} log h.txt"),
    ]),
    ("testes.svg", "testes (GoogleTest)", [
        ("./testes --gtest_brief=1",
         f"{shlex.quote(os.path.join(RAIZ, 'testes'))} --gtest_brief=1 --gtest_color=yes | grep -v '^Running main'"),
    ]),
    ("bench.svg", "bench", [
        ("./bench", shlex.quote(os.path.join(RAIZ, "bench"))),
    ]),
]


def main():
    for exe in ("hist", "testes", "bench"):
        if not os.path.exists(os.path.join(RAIZ, exe)):
            sys.exit(f"Executável '{exe}' não encontrado: rode 'make' antes.")

    os.makedirs(DESTINO, exist_ok=True)
    pasta = tempfile.mkdtemp(prefix="hist-capturas-")
    try:
        shutil.copy(os.path.join(RAIZ, "hist"), pasta)
        preparar(pasta)
        ambiente = dict(os.environ, LC_ALL="C.UTF-8", LANG="C.UTF-8")
        for nome, titulo, comandos in CAPTURAS:
            linhas = executar(comandos, pasta, ambiente)
            with open(os.path.join(DESTINO, nome), "w", encoding="utf-8") as f:
                f.write(desenhar(titulo, linhas))
            print(f"docs/imagens/{nome}: {len(linhas)} linhas")
    finally:
        shutil.rmtree(pasta)


if __name__ == "__main__":
    main()
