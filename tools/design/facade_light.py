"""Source lumineuse d'ambiance a 45 deg (coin haut gauche) sur la facade d'Echoflex : eclairement plus fort en
haut a gauche qui decroit vers le bas a droite (gain 1,10 -> 0,86) + reflet satine discret en bande x + y = cte.
Applique au fond seulement (boitier, serigraphie peinte), jamais au footswitch, aux jacks ni aux lentilles des LED.
Les calques de lumiere des LED (glow_*.png) recoivent le meme gain pour rester accordes au fond.
python3 tools/design/facade_light.py <dossier source (fond sans eclairage)> <dossier de sortie>"""
import sys, os, json
import numpy as np
from PIL import Image, ImageFilter

SRC, OUT = sys.argv[1], sys.argv[2]
HERE = os.path.dirname(os.path.abspath(__file__))
L = json.load(open(os.path.join(HERE, 'layout.json')))
S = 2.0
bg = Image.open(os.path.join(SRC, 'background.png')).convert('RGBA')
A = np.asarray(bg).astype(np.float32)
H, W = A.shape[:2]
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)

x0 = L['box'][0] * S; x1 = (L['box'][0] + L['box'][2]) * S
bw = x1 - x0
d = ((xx - x0) + yy) / (bw + H)                       # meme pas en x et en y : 45 deg exacts
gain = 1.10 - 0.24 * np.clip(d, 0, 1)
sheen = 12.0 * np.exp(-((d - 0.36) / 0.11) ** 2)

m = np.zeros((H, W), np.uint8)
m[:, int(x0 + 6):int(x1 - 6)] = 255                   # boitier seulement (pas les jacks sur les tranches)
mi = Image.fromarray(m)
from PIL import ImageDraw
dr = ImageDraw.Draw(mi)
fx, fy = L['foot']; fr = L['footR'] * S * 1.32       # footswitch (ecrou compris)
dr.ellipse((fx * S - fr, fy * S - fr, fx * S + fr, fy * S + fr), fill=0)
for n in ('red', 'amber', 'green'):
    cx, cy = L['leds'][n]['c']; r = (L['leds'][n]['r'] + 3) * S
    dr.ellipse((cx * S - r, cy * S - r, cx * S + r, cy * S + r), fill=0)
for (vx, vy) in ((L['box'][0] + 9, 9), ):
    pass
mk = np.asarray(mi.filter(ImageFilter.GaussianBlur(6))).astype(np.float32) / 255.0

g = 1.0 + (gain - 1.0) * mk
rgb = A[..., :3] * g[..., None] + (sheen * mk)[..., None] * (A[..., 3:4] / 255.0)
A[..., :3] = np.clip(rgb, 0, 255)
os.makedirs(OUT, exist_ok=True)
Image.fromarray(A.astype(np.uint8), 'RGBA').save(os.path.join(OUT, 'background.png'))

for n in ('red', 'amber', 'green'):
    p = os.path.join(SRC, f'glow_{n}.png')
    G = np.asarray(Image.open(p).convert('RGBA')).astype(np.float32)
    gx, gy, gw, gh = L['leds'][n]['glow']
    sx = gw * S / G.shape[1]; sy = gh * S / G.shape[0]
    py, px = np.mgrid[0:G.shape[0], 0:G.shape[1]].astype(np.float32)
    X = gx * S + px * sx; Y = gy * S + py * sy
    dd = ((X - x0) + Y) / (bw + H)
    G[..., :3] = np.clip(G[..., :3] * (1.10 - 0.24 * np.clip(dd, 0, 1))[..., None], 0, 255)
    Image.fromarray(G.astype(np.uint8), 'RGBA').save(os.path.join(OUT, f'glow_{n}.png'))
print('ok', W, H)
