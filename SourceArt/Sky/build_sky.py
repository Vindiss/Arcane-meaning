# Textures du ciel : nuages (jour) et etoiles (nuit), sans raccord. A lancer avec Blender en arriere-plan.
import os, bpy
import numpy as np
OUT = os.path.dirname(os.path.abspath(__file__)); N = 2048
def noise(r, slope, lo=1, hi=1e9):
    """Bruit sans raccord : spectre en puissance, donc periodique."""
    f = np.fft.fftfreq(N, 1 / N); k = np.hypot(*np.meshgrid(f, f)); k[0, 0] = 1
    S = np.exp(1j * r.uniform(0, 2 * np.pi, (N, N))) * k ** -slope * (k >= lo) * (k <= hi)
    x = np.fft.ifft2(S).real; return (x - x.mean()) / x.std()
def warp(x, a, b, s):
    i, j = np.mgrid[0:N, 0:N]; return x[(i + (a * s).astype(int)) % N, (j + (b * s).astype(int)) % N]
def smooth(x, a, b): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def save(name, rgba):
    im = bpy.data.images.new(name, N, N, alpha=True); im.alpha_mode = 'CHANNEL_PACKED'; im.pixels.foreach_set(rgba[::-1].astype('f4').ravel())
    im.filepath_raw = os.path.join(OUT, name + '.png'); im.file_format = 'PNG'; im.save()
r = np.random.default_rng(7)
# Nuages : R = epaisseur, V = lumiere sur les bords, B = voile fin en altitude.
big, a, b = noise(r, 1.75, 3), noise(r, 1.6, 3), noise(r, 1.6, 3)
c = warp(big, a, b, 22) + .16 * noise(r, 1.1, 24)
dens = smooth(c, .15, 1.5); lit = np.clip(.62 + .9 * (np.roll(c, (9, 6), (0, 1)) - c) + .25 * (1 - dens), 0, 1)
veil = smooth(warp(noise(r, 1.5, 4), a, b, 60), -.3, 2.2)
save('T_Sky_Clouds', np.dstack([dens, lit, veil, np.ones((N, N))]))
# Etoiles : surtout petites, quelques grandes colorees, plus nombreuses dans la bande laiteuse.
i, j = np.mgrid[0:N, 0:N] / N; n1, n2 = noise(r, 1.7, 2), noise(r, 1.35, 5)
d = np.abs(((i - j + .035 * n1 + .5) % 1) - .5); band = np.exp(-(d / .13) ** 2); dust = smooth(n2, -.2, 1.6)
neb = band * (1 - .75 * dust)
img = neb[..., None] * np.array([.13, .15, .24]) + (band * smooth(n1, .2, 2.) * .10)[..., None] * np.array([.75, .3, .6])
img += .018 * (1 + .3 * n1)[..., None] * np.array([.35, .5, 1.])
def star(y, x, s, col, amp):
    R = int(s * 5) + 2; yy, xx = np.mgrid[-R:R + 1, -R:R + 1]; g = np.exp(-(yy ** 2 + xx ** 2) / (2 * s * s)) * amp
    img[np.ix_((y + np.arange(-R, R + 1)) % N, (x + np.arange(-R, R + 1)) % N)] += g[..., None] * col
made = 0
while made < 15000:
    y, x = r.integers(0, N, 2)
    if r.random() > .35 + .65 * neb[y, x]: continue
    m = r.random() ** 9; t = r.random(); col = np.array([1, .78, .55]) if t < .15 else np.array([.65, .8, 1]) if t < .5 else np.ones(3)
    star(y, x, .65 + 1.5 * m, col, .22 + 1.1 * m + .25 * r.random()); made += 1
save('T_Sky_Stars', np.dstack([np.clip(img, 0, 1), np.ones((N, N))]))
