# Sons du cœur magique : bourdonnement en boucle et tintement de cristal. Python seul, sans dépendance.
import math, os, random, struct, wave
OUT = os.path.dirname(os.path.abspath(__file__)); RATE = 44100
def save(name, data, peak):
    m = max(abs(x) for x in data)
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes(b''.join(struct.pack('<h', int(x / m * peak * 32767)) for x in data))
# Toutes les fréquences font un nombre entier de tours en 6 s : la boucle est parfaite.
L = 6; parts = [(55, .9, 1), (55.5, .6, 2), (82.5, .4, 1), (110, .45, 3), (165, .22, 2), (220.5, .12, 4), (330, .05, 5), (440.5, .03, 3)]
save('SFX_MagicHeart_Hum', [sum(a * math.sin(6.283185307 * f * i / RATE) * (.75 + .25 * math.sin(6.283185307 * k * i / RATE / L)) for f, a, k in parts) for i in range(L * RATE)], .5)
r = random.Random(3); bells = [(f * r.uniform(.995, 1.005), a, d) for f, a, d in ((1175, 1, 5), (1760, .6, 7), (2637, .45, 9), (3520, .25, 13), (4699, .15, 18))]
save('SFX_MagicHeart_Chime', [min(i / 60, 1) * sum(a * math.exp(-d * i / RATE) * math.sin(6.283185307 * f * i / RATE) for f, a, d in bells) for i in range(int(1.1 * RATE))], .6)
