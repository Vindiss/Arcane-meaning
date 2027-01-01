# Cinq propositions pour la roche qui casse, et la page d'ecoute. A lancer avec le Python de Blender (numpy).
# Les fonctions de build_cave_sounds.py sont recopiees : l'importer regenererait les sons du jeu.
import os, wave, base64, json
import numpy as np
OUT = os.path.dirname(os.path.abspath(__file__)); SR = 44100; TAU = 2 * np.pi

def band(x, lo, hi):
    f = np.fft.rfftfreq(len(x), 1 / SR); X = np.fft.rfft(x)
    return np.fft.irfft(X / (1 + (f / hi) ** 4) * ((f / lo) ** 4 / (1 + (f / lo) ** 4)), len(x))
def add(o, at, x, v=1.):
    i = int(at * SR); n = min(len(x), len(o) - i)
    if n > 0: o[i:i + n] += v * x[:n]
def env(n, attack, decay):
    t = np.arange(n) / SR; return np.minimum(t / attack, 1) * np.exp(-t / decay)
def noise(r, lo, hi, decay, attack=.0005):
    n = int((attack + decay * 7) * SR); x = band(r.standard_normal(n), lo, hi)
    return x / np.sqrt(np.mean(x ** 2)) * .35 * env(n, attack, decay)
def stone(r, f0, decay, bright=.8, count=14, attack=.0006):
    """Choc d'une pierre : beaucoup de resonances irregulieres, les aigues meurent vite (donc pas de note)."""
    n = int(decay * 7 * SR); t = np.arange(n) / SR; o = np.zeros(n)
    for m in range(count):
        ratio = 1 + m * .47 + r.uniform(-.18, .18); f = f0 * ratio
        o += r.uniform(.6, 1) * ratio ** -bright * np.sin(TAU * f * t + r.uniform(0, TAU)) * np.exp(-t / (decay * ratio ** -.7))
    return o / np.abs(o).max() * np.minimum(t / attack, 1)
def room(o, r, wet, decay, lo, hi):
    """Petite piece de pierre : quelques echos proches puis une queue courte."""
    n = int(decay * 6 * SR); ir = band(r.standard_normal(n), lo, hi) * np.exp(-np.arange(n) / SR / decay); ir[:int(.006 * SR)] = 0
    ir /= np.sqrt(np.sum(ir ** 2)); L = len(o) + n
    return o + wet * np.fft.irfft(np.fft.rfft(o, L) * np.fft.rfft(ir, L), L)[:len(o)]

def dry_crack(r):
    """Fissure seche : une rafale de petites ruptures tres rapprochees, sans grave appuye ni echo."""
    o = np.zeros(int(.34 * SR)); s = r.uniform(.92, 1.08)
    add(o, 0, stone(r, 330 * s, .02, .55), 1.); add(o, 0, noise(r, 350, 2600, .006), 1.)
    at = 0
    for c in range(7):
        at += r.uniform(.005, .017); add(o, at, stone(r, r.uniform(420, 760), .009, .5), .75 * .84 ** c); add(o, at, noise(r, 500, 2800, .003), .7 * .84 ** c)
    return room(o, r, .1, .03, 250, 2500)
def heavy_slab(r):
    """Dalle lourde : la pierre se dechire, puis le bloc bascule et retombe en deux temps."""
    o = np.zeros(int(1. * SR)); s = r.uniform(.94, 1.06); at = 0
    for c in range(16):                                                # dechirure : grincement de ruptures de plus en plus serrees
        add(o, at, stone(r, r.uniform(170, 330), .016, .8), .18 + .02 * c); at += .0062 * .95 ** c
    add(o, .065, stone(r, 82 * s, .1, .75, 18, .002), 1.25); add(o, .065, noise(r, 130, 1300, .022), .8)
    add(o, .29, stone(r, 104 * s, .07, .8, 16, .002), .7); add(o, .29, noise(r, 150, 1100, .016), .45)
    return room(o, r, .16, .07, 100, 1400)
def rubble(r):
    """Eboulis : pas de gros choc, une poignee de pierres de tailles variees qui roulent et s'arretent."""
    o = np.zeros(int(1.05 * SR))
    add(o, 0, stone(r, 240, .022, .7), .6)
    for c in range(15):
        size = r.uniform(0, 1); f0 = 210 + 620 * size ** 1.5; at = .02 + .42 * r.uniform(0, 1) ** 1.2; gap = r.uniform(.07, .13); v = (1 - .55 * size) * r.uniform(.45, .8)
        for b in range(r.integers(2, 5)):                              # chaque pierre rebondit, de plus en plus vite et bas
            add(o, at, stone(r, f0 * r.uniform(.94, 1.06), .013 + .012 * (1 - size), .7, 10), v); at += gap; gap *= .68; v *= .58
    return room(o, r, .14, .05, 180, 2200)
def compact_chunk(r):
    """Bloc compact : un seul « tok » dense et tres court."""
    o = np.zeros(int(.24 * SR)); s = r.uniform(.94, 1.06)
    add(o, 0, noise(r, 500, 2000, .003), .5)
    add(o, .003, stone(r, 175 * s, .03, 1.05, 12), 1.2); add(o, .003, stone(r, 262 * s, .018, .9, 8), .5)
    return room(o, r, .07, .025, 150, 1500)
def crack_debris(r):
    """Fissure, corps grave, petit silence, puis quelques debris bien separes."""
    o = np.zeros(int(.85 * SR)); s = r.uniform(.94, 1.06)
    add(o, 0, stone(r, 380 * s, .014, .6), .7); add(o, 0, noise(r, 400, 2400, .005), .65)
    add(o, .012, stone(r, 125 * s, .05, .85, 16, .0015), 1.15); add(o, .026, stone(r, 300 * s, .016, .7), .5)
    for c, at in enumerate((.17, .25, .31, .42, .55)):
        at += r.uniform(-.02, .02); f0 = r.uniform(280, 620); v = .68 * .84 ** c
        add(o, at, stone(r, f0, .015, .7, 10), v); add(o, at + r.uniform(.035, .06), stone(r, f0 * 1.04, .012, .7, 10), v * .5)
    return room(o, r, .2, .08, 160, 1700)

def loudness(o):
    """Niveau percu : ponderation K (ITU 1770, approchee) sur les 200 ms les plus fortes, en dB."""
    f = np.fft.rfftfreq(len(o) + SR, 1 / SR); hp = f ** 2 / (f ** 2 + 38. ** 2); sh = (1 + 1.585 * (f / 1500) ** 2) / (1 + (f / 1500) ** 2)
    x = np.fft.irfft(np.fft.rfft(o, len(o) + SR) * hp * sh, len(o) + SR); w = int(.2 * SR); c = np.cumsum(np.r_[0, x ** 2])
    return 10 * np.log10((c[w:] - c[:-w]).max() / w)
def read(path):
    with wave.open(path) as w: return np.frombuffer(w.readframes(w.getnframes()), '<i2') / 32768.
def level(o, target):
    """Amene au niveau voulu en arrondissant doucement les pointes, jamais au-dela de 0,9."""
    o = band(o, 35, 9000); g = 10 ** ((target - loudness(o)) / 20)
    for _ in range(30):
        y = .9 * np.tanh(o * g / .9); g *= 10 ** ((target - loudness(y)) / 20)
    a, f = int(.0005 * SR), int(.04 * SR); y[:a] *= np.linspace(0, 1, a); y[-f:] *= .5 + .5 * np.cos(np.linspace(0, np.pi, f))
    return y

TARGET = -17.
SAMPLES = [
    ('A', 'DryCrack', dry_crack, 11, 'Dry crack', 'Short, sharp split. No boom, almost no echo.'),
    ('B', 'HeavySlab', heavy_slab, 22, 'Heavy slab', 'The stone tears, then a big block drops and settles. The deepest one.'),
    ('C', 'Rubble', rubble, 33, 'Crumbling rubble', 'No big hit: a handful of stones tumble and stop.'),
    ('D', 'CompactChunk', compact_chunk, 44, 'Compact chunk', 'One dense, very short "tok". The most discreet.'),
    ('E', 'CrackDebris', crack_debris, 55, 'Crack and debris', 'A crack with some weight, then a few separate pieces fall.')]

if __name__ == '__main__':
    cards = []
    for letter, tag, fn, seed, title, text in SAMPLES:
        y = level(fn(np.random.default_rng(seed)), TARGET); path = os.path.join(OUT, 'RockBreak_%s_%s.wav' % (letter, tag))
        with wave.open(path, 'wb') as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(np.round(y * 32767).astype('<i2').tobytes())
        cards.append([letter, title, text, path, 1.])
    old = os.path.join(OUT, '..', 'SFX_Rock_Break_01.wav')             # lu seulement ; ramene au meme niveau dans la page
    cards.append(['Now', 'Current sound', 'The one in the game today, for comparison.', old, 10 ** ((TARGET - loudness(read(old))) / 20)])
    data = [dict(k=k, title=t, text=x, gain=g, wav=base64.b64encode(open(p, 'rb').read()).decode()) for k, t, x, p, g in cards]
    html = open(os.path.join(OUT, 'page_template.html'), encoding='utf-8').read().replace('/*DATA*/[]', json.dumps(data))
    open(os.path.join(OUT, 'listen.html'), 'w', encoding='utf-8').write(html)
