import base64, segno, sys
proj = sys.argv[1]; saida = sys.argv[2]
URL = "https://ecln14.github.io/contra-senha_web/"
W, H = 1240, 1748   # A6 em 300 dpi
VERDE_CLARO, VERDE_MEDIO, TEXTO = "#c9e9dc", "#94c3b1", "#2f5a4e"

def b64(caminho): return base64.b64encode(open(caminho, "rb").read()).decode()
logo = b64(f"{proj}/assets/logo.png")
fontes = {w: b64(f"{proj}/assets/fontes/Poppins-{n}.ttf") for w, n in [(400,"Regular"),(600,"SemiBold"),(700,"Bold")]}

qr = segno.make(URL, error="m")
mat = list(qr.matrix)
n = len(mat)
lado_qr = 600
mod = lado_qr / n
qx, qy = (W - lado_qr) / 2, 720
quadrados = "".join(
    f'<rect x="{qx + c*mod:.2f}" y="{qy + l*mod:.2f}" width="{mod+0.6:.2f}" height="{mod+0.6:.2f}"/>'
    for l, linha in enumerate(mat) for c, v in enumerate(linha) if v)

css = "".join(f"@font-face{{font-family:P;font-weight:{w};src:url(data:font/ttf;base64,{d})}}" for w, d in fontes.items())
logo_w = 900; logo_h = logo_w * 400 / 1490

svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">
<style>{css} text{{font-family:P,Poppins,sans-serif;fill:{TEXTO}}}</style>
<rect width="{W}" height="{H}" fill="#ffffff"/>
<rect width="{W}" height="330" fill="{VERDE_CLARO}"/>
<image href="data:image/png;base64,{logo}" x="{(W-logo_w)/2}" y="{(330-logo_h)/2}" width="{logo_w}" height="{logo_h}"/>
<text x="{W/2}" y="455" text-anchor="middle" font-size="64" font-weight="700">Consegue criar a</text>
<text x="{W/2}" y="535" text-anchor="middle" font-size="64" font-weight="700">senha perfeita?</text>
<text x="{W/2}" y="615" text-anchor="middle" font-size="34" font-weight="400">12 regras, um foguete e o relógio correndo.</text>
<rect x="{qx-50}" y="{qy-50}" width="{lado_qr+100}" height="{lado_qr+100}" rx="40" fill="#ffffff" stroke="{VERDE_MEDIO}" stroke-width="12"/>
<g fill="{TEXTO}">{quadrados}</g>
<rect x="{(W-620)/2}" y="1430" width="620" height="96" rx="48" fill="{TEXTO}"/>
<text x="{W/2}" y="1494" text-anchor="middle" font-size="40" font-weight="700" style="fill:#ffffff">Aponte a câmera e jogue</text>
<text x="{W/2}" y="1590" text-anchor="middle" font-size="30" font-weight="600">ecln14.github.io/contra-senha_web</text>
<rect y="{H-100}" width="{W}" height="100" fill="{VERDE_CLARO}"/>
<text x="{W/2}" y="{H-40}" text-anchor="middle" font-size="26" font-weight="400">Criado por Eraldo, Gabriella e Laís · PIF · CESAR School</text>
</svg>'''
open(saida, "w").write(svg)
print("modulos", n)
