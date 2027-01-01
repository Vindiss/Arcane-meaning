# Sons de l'ascenseur : bouton, pose, grille, choc, treuil en boucle. Python seul, sans dépendance.
import math, os, random, struct, wave
OUT = os.path.dirname(os.path.abspath(__file__)); RATE = 44100; T = math.tau
def save(name, data, peak):
    m = max(abs(x) for x in data)
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes(b''.join(struct.pack('<h', int(x / m * peak * 32767)) for x in data))
def hit(out, at, parts, noise, nd, r, vol=1, cut=.25):
    """Coup : partiels amortis et bruit filtré court."""
    i0 = int(at * RATE); low = 0
    for i in range(min(int(1.2 * RATE), len(out) - i0)):
        t = i / RATE; low += (r.uniform(-1, 1) - low) * cut
        out[i0 + i] += vol * min(i / 30, 1) * (sum(a * math.exp(-d * t) * math.sin(T * f * t) for f, a, d in parts) + noise * low * math.exp(-nd * t))
metal = lambda b: [(b, 1, 16), (b * 2.76, .5, 24), (b * 5.4, .25, 34), (b * 8.9, .12, 50)]
r = random.Random(5)
o = [0] * int(.35 * RATE); hit(o, 0, [(900, .5, 90), (320, 1, 60)], 1.5, 120, r); hit(o, .09, [(1400, .4, 110), (240, .8, 70)], 1, 150, r, .7); save('SFX_Elevator_Press', o, .6)
o = [0] * int(1.1 * RATE); hit(o, 0, metal(210), 2, 60, r)
for k in range(5): hit(o, .18 + k * .09, metal(900 + k * 35), .8, 160, r, .22)      # vis qu'on serre
hit(o, .68, metal(160), 2, 50, r, .9); save('SFX_Elevator_Place', o, .75)
o = [0] * int(1.5 * RATE)
for k in range(17): hit(o, k * .062 + r.uniform(0, .02), metal(r.uniform(420, 760)), 1.2, 130, r, r.uniform(.12, .3))   # la grille cliquette
hit(o, 1.08, metal(130), 2.4, 40, r, 1); save('SFX_Elevator_Gate', o, .7)
o = [0] * int(1.6 * RATE); hit(o, 0, [(52, 2, 9), (88, 1, 12)] + metal(118), 3, 22, r, 1, .08); hit(o, .16, metal(150), 1.6, 40, r, .5); hit(o, .33, metal(205), 1, 60, r, .25); save('SFX_Elevator_Clunk', o, .85)
# Treuil : grondement, cliquet régulier et bois qui grince. Nombre entier de cycles en 6 s : la boucle est propre.
L = 6; N = L * RATE; o = [0.0] * N; low = 0
ns = [r.uniform(-1, 1) for _ in range(N)]
for i in list(range(N - RATE, N)) + list(range(N)):
    low += (ns[i] - low) * .02; t = i / RATE
    o[i] = low * 2.2 * (1 + .3 * math.sin(T * t * 1.5)) + .16 * math.sin(T * 41 * t) + .09 * math.sin(T * 82.5 * t + math.sin(T * t * .5))
def ring(at, parts, noise, nd, vol):
    b = [0] * int(.5 * RATE); hit(b, 0, parts, noise, nd, r, vol)
    for i, x in enumerate(b): o[(int(at * RATE) + i) % N] += x
for k in range(24): ring(k * .25, metal(340 if k % 2 else 300), .8, 110, .09)
for at, f, d in ((.7, 310, .5), (2.3, 260, .7), (4.1, 345, .45), (5.0, 290, .6)):      # grincements
    ph = 0
    for i in range(int(d * RATE)):
        a = i / (d * RATE); ph += f * (1 + .25 * a + .03 * math.sin(T * 17 * a)) / RATE
        o[(int(at * RATE) + i) % N] += .1 * math.sin(math.pi * a) ** 2 * ((ph % 1) * 2 - 1) * (.6 + .4 * math.sin(T * 60 * a))
save('SFX_Elevator_Move', o, .6)
