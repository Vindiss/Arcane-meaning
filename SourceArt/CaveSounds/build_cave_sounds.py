# Sons de grotte : pas sur la roche, roche qui casse, coups sur un coeur. A lancer avec le Python de Blender (numpy).
import os, sys, wave
import numpy as np
OUT = os.path.dirname(os.path.abspath(__file__)); SR = 44100; TAU = 2 * np.pi

def band(x, lo, hi):
    """Filtre passe-bande doux (Fourier)."""
    f = np.fft.rfftfreq(len(x), 1 / SR); X = np.fft.rfft(x)
    return np.fft.irfft(X / (1 + (f / hi) ** 4) * ((f / max(lo, 1)) ** 4 / (1 + (f / max(lo, 1)) ** 4)), len(x))
def add(o, at, x, v=1.):
    i = int(at * SR); n = min(len(x), len(o) - i); o[i:i + n] += v * x[:n]
def env(n, attack, decay):
    t = np.arange(n) / SR; return np.minimum(t / attack, 1) * np.exp(-t / decay)
def knock(r, lo, hi, decay, dur=.25, attack=.0006):
    n = int(dur * SR); return band(r.standard_normal(n), lo, hi) * env(n, attack, decay)
def thump(f0, f1, decay, dur=.5, attack=.002):
    """Coup grave dont la hauteur tombe vite."""
    n = int(dur * SR); t = np.arange(n) / SR; f = f1 + (f0 - f1) * np.exp(-t / .025)
    return np.sin(TAU * np.cumsum(f) / SR) * env(n, attack, decay)
def modes(r, freqs, decay, dur, attack=.001):
    n = int(dur * SR); t = np.arange(n) / SR
    return sum(a * np.sin(TAU * f * t + r.uniform(0, 6)) * np.exp(-t / (decay * d)) for f, a, d in freqs) * np.minimum(t / attack, 1)
def cave(o, r, wet, decay=.16, hi=1800):
    """Petite reverberation de grotte."""
    n = int(decay * 4 * SR); ir = band(r.standard_normal(n), 120, hi) * np.exp(-np.arange(n) / SR / decay); ir[:int(.012 * SR)] = 0
    ir /= np.sqrt(np.sum(ir ** 2)); L = len(o) + n; w = np.fft.irfft(np.fft.rfft(o, L) * np.fft.rfft(ir, L), L)[:len(o)]
    return o + wet * w
def save(name, o, peak):
    f = int(.03 * SR); o = o.copy(); o[-f:] *= np.linspace(1, 0, f); o = o / np.abs(o).max() * peak
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((o * 32767).astype('<i2').tobytes())
    X = np.abs(np.fft.rfft(o)) ** 2; fr = np.fft.rfftfreq(len(o), 1 / SR); c = np.cumsum(np.abs(o) ** 2)
    print(name, 'centre %.0f Hz' % (np.sum(X * fr) / X.sum()), 'mediane %.0f Hz' % fr[np.searchsorted(np.cumsum(X), X.sum() / 2)],
          '90%% energie en %.0f ms' % (1000 * np.searchsorted(c, c[-1] * .9) / SR))

# Pas : talon sec sur la pierre, puis pointe du pied plus legere. Peu de bruit continu : c'est lui qui faisait « sable ».
for k in range(8):
    r = np.random.default_rng(100 + k); o = np.zeros(int(.42 * SR)); s = r.uniform(.9, 1.12)
    add(o, 0, thump(190 * s, 92 * s, .022, .2), .75)
    add(o, 0, knock(r, 500, 1900 * s, .007), 1.5)
    add(o, 0, modes(r, [(430 * s, .5, 1), (815 * s, .4, .7), (1370 * s, .22, .5)], .018, .15), .55)
    toe = r.uniform(.075, .115)
    add(o, toe, knock(r, 700, 2400 * s, .006), r.uniform(.45, .8)); add(o, toe, thump(230 * s, 130 * s, .014, .12), .3)
    for g in range(r.integers(0, 3)):                                  # un ou deux gravillons, pas toujours
        add(o, toe + r.uniform(.02, .12), knock(r, 1500, 3800, .003, .05), r.uniform(.08, .2))
    save('SFX_Step_Rock_%02d' % (k + 1), cave(o, r, .22, .09), .7)

# Roche qui casse : choc grave, craquement sourd, puis quelques morceaux qui tombent.
for k in range(6):
    r = np.random.default_rng(200 + k); o = np.zeros(int(1.1 * SR)); s = r.uniform(.86, 1.14)
    add(o, 0, thump(125 * s, 52 * s, .085, .6), 1.25)
    add(o, 0, knock(r, 90, 620 * s, .032, .4), 2.2)
    add(o, .004, modes(r, [(168 * s, .6, 1), (287 * s, .45, .8), (466 * s, .25, .5)], .05, .3), .5)
    for c in range(r.integers(3, 6)): add(o, r.uniform(.015, .09), knock(r, 180, r.uniform(700, 1200), .009, .1), r.uniform(.5, 1.))
    for c in range(r.integers(5, 10)):
        at = .12 + .5 * r.uniform(0, 1) ** 1.6; v = r.uniform(.15, .45) * (1 - at)
        add(o, at, thump(r.uniform(130, 260), r.uniform(85, 150), .018, .12), v); add(o, at, knock(r, 200, 1000, .008, .1), v)
    save('SFX_Rock_Break_%02d' % (k + 1), cave(o, r, .3, .15, 1100), .85)

# Coeur de minerai : coup sourd et cristal grave, feutre, sans tintement aigu.
for k in range(6):
    r = np.random.default_rng(300 + k); o = np.zeros(int(1.5 * SR)); b = (98, 110, 123.5, 104, 116.5, 92.5)[k]
    add(o, 0, thump(150, 62, .07, .5), .9); add(o, 0, knock(r, 120, 800, .018, .3), 1.1)
    add(o, 0, modes(r, [(b, .9, 1.2), (b * 1.006, .5, 1.1), (b * 2.02, .55, .8), (b * 2.97, .32, .55), (b * 4.16, .16, .35), (b * 5.43, .07, .22)], .3, 1.45, .004), .6)
    save('SFX_Heart_Hit_%02d' % (k + 1), cave(o, r, .28, .2, 900), .8)
