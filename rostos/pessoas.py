# pessoas.py PASTA : mistura e deforma as cabecas base em seis pessoas (malha .tri -> pN.tri). Eixos: x esquerda, y cima, z frente; origem na altura dos olhos.
import numpy as np, sys
P = sys.argv[1]
def le(a):
    b = open(f"{P}/{a}.tri", "rb").read(); nv, nt = np.frombuffer(b, np.int32, 2); e = np.frombuffer(b, np.float32, 2, 8)
    return np.frombuffer(b, np.float32, nv * 3, 16).reshape(-1, 3).astype(float), np.frombuffer(b, np.int32, nt * 3, 16 + nv * 12).reshape(-1, 3), float(e[0])
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def g(x, c, s): return np.exp(-((x - c) / s) ** 2)
H, TH, EH = le("homem"); M, _, _ = le("mulher")
# base, mistura com a feminina (negativo = tracos mais marcados), e deformacoes em mm
# ear = abano da orelha; tip = ponta do nariz para cima; fore = testa inclinada para tras; quad = queixo quadrado; age = sulcos e bolsas
GENTE = [
    dict(b="escultura", f=0, jaw=1, cheek=2.0, noseL=1, noseW=1.5, hump=1.5, brow=2.0, chin=0, lip=.5, fat=-1, wide=0, long=0, ear=0, tip=0, fore=1, quad=0, age=.3),
    dict(b="homem", f=.40, jaw=-1, cheek=1.8, noseL=-.8, noseW=3.0, hump=-1.4, brow=-.4, chin=-.6, lip=2.0, fat=1.6, wide=.8, long=-3.0, ear=3.0, tip=1.6, fore=-1, quad=0, age=0),
    dict(b="escultura", f=0, jaw=4.5, cheek=-.5, noseL=3.0, noseW=3.2, hump=1.4, brow=1.4, chin=-1.2, lip=-.6, fat=6.5, wide=4.0, long=0, ear=1.5, tip=-1.5, fore=2, quad=0, age=1.),
    dict(b="homem", f=-.30, jaw=4.5, cheek=2.6, noseL=.2, noseW=4.4, hump=-1.6, brow=2.2, chin=1.6, lip=3.0, fat=1.2, wide=2.0, long=1.0, ear=-1, tip=.4, fore=-1, quad=3, age=.35),
    dict(b="anim", f=0, jaw=.5, cheek=3.4, noseL=3.6, noseW=-.8, hump=3.4, brow=2.4, chin=3.2, lip=-1.0, fat=-4.5, wide=-2.0, long=5.0, ear=1.0, tip=-1.8, fore=3, quad=1, age=.6),
    dict(b="homem", f=.50, jaw=-3.8, cheek=0, noseL=.8, noseW=-1.6, hump=-.8, brow=-1.2, chin=-1.0, lip=.6, fat=-1.0, wide=-2.6, long=1.5, ear=2.0, tip=1.4, fore=-1, quad=-1, age=0)]
for i, q in enumerate(GENTE):
    v, t, ex = (H, TH, EH) if q["b"] == "homem" else le(q["b"]); v = v.copy(); x, y, z = v.T; ax = np.abs(x); sx = np.sign(x)
    olho = g(ax, .033, .019) * g(y, 0, .013) * ss(-.01, .01, z); boca = g(y, -.072, .010) * ss(.034, .024, ax) * ss(-.02, .0, z)
    if q["f"]: d = (H - M) * -q["f"]; v += d * ((1 - np.clip(1.6 * olho, 0, 1)) * (1 - np.clip(1.4 * boca, 0, 1)) * ss(-.19, -.12, y))[:, None]
    d = np.zeros_like(v); fr = ss(-.04, .0, z); cab = ss(-.135, -.105, y); mm = .001
    d[:, 0] += sx * mm * q["jaw"] * g(y, -.082, .030) * g(z, -.040, .042) * ss(.02, .05, ax)                         # angulo da mandibula
    d[:, 0] += sx * mm * q["cheek"] * g(y, -.030, .014) * g(ax, .062, .018) * g(z, -.02, .03)                          # malar
    d[:, 2] += mm * q["cheek"] * .8 * g(y, -.028, .013) * g(ax, .044, .015) * fr
    nz = ss(.022, .012, ax) * ss(-.056, -.046, y) * ss(.008, -.012, y) * ss(.012, .026, z)
    d[:, 2] += mm * q["noseL"] * nz * g(y, -.036, .016); d[:, 1] -= mm * q["noseL"] * .6 * nz * g(y, -.038, .012)       # ponta do nariz
    d[:, 0] += sx * mm * q["noseW"] * ss(.030, .016, ax) * g(y, -.041, .012) * ss(.010, .022, z) * ss(.002, .012, ax)
    d[:, 2] += mm * q["hump"] * g(ax, 0, .007) * g(y, -.013, .008) * fr                                                 # dorso
    d[:, 2] += mm * 1.6 * q["brow"] * g(ax, .024, .024) * g(y, .017, .008) * fr                                         # supercilio
    d[:, 2] += mm * 1.6 * q["chin"] * g(ax, 0, .020) * g(y, -.104, .013) * fr; d[:, 1] -= mm * q["chin"] * g(ax, 0, .022) * ss(-.095, -.110, y) * fr * cab
    d[:, 2] += mm * q["lip"] * (g(y, -.066, .0035) + g(y, -.079, .004)) * ss(.026, .010, ax) * fr
    fa = q["fat"] * mm; d[:, 0] += sx * fa * 1.5 * g(y, -.075, .028) * g(z, -.022, .036) * ss(.015, .05, ax); d[:, 2] += fa * 1.0 * g(y, -.062, .022) * g(ax, .043, .014) * fr   # bochecha
    d[:, 1] -= fa * 2.0 * g(y, -.116, .016) * g(z, -.030, .032) * ss(.06, .03, ax); d[:, 0] += sx * fa * .8 * ss(-.105, -.135, y)                                            # papada e pescoco
    d[:, 0] += x * .013 * q["wide"] * ss(-.14, -.09, y) * (1 - .9 * olho) * ss(.018, .04, ax)
    lg = q["long"] * mm; d[:, 1] += lg * ss(.022, .10, y) * 1.4; d[:, 1] -= lg * .9 * ss(-.080, -.105, y) * cab
    d[:, 0] += sx * mm * q["ear"] * ss(.066, .080, ax) * g(y, -.018, .034) * ss(-.055, -.025, z) * ss(.012, -.004, z); d[:, 1] += mm * q["tip"] * nz * g(y, -.040, .014)
    d[:, 2] -= mm * q["fore"] * 1.5 * ss(.022, .080, y) * fr; d[:, 0] += sx * mm * q["quad"] * g(ax, .020, .012) * g(y, -.104, .014) * ss(.0, .04, z)
    def risco(ax0, y0, ax1, y1, w):                                                                                     # sulco entre dois pontos
        u = np.clip(((ax - ax0) * (ax1 - ax0) + (y - y0) * (y1 - y0)) / ((ax1 - ax0) ** 2 + (y1 - y0) ** 2), 0, 1); return np.exp(-((ax - ax0 - u * (ax1 - ax0)) ** 2 + (y - y0 - u * (y1 - y0)) ** 2) / w ** 2) * fr
    ag = q["age"] * mm; d[:, 2] += ag * (-2.0 * risco(.020, -.046, .034, -.072, .0032) + 1.6 * risco(.030, -.046, .042, -.066, .006) - 1.4 * risco(.034, -.082, .036, -.100, .004) + 1.7 * g(ax, .033, .011) * g(y, -.0185, .0045) * fr)
    d *= (1 - np.clip(1.5 * olho, 0, 1))[:, None]; v += d
    # alinha o centro do olho em x com o padrao do jogo
    v[:, 0] += np.sign(v[:, 0]) * (.0329 - ex) * ss(.004, .02, np.abs(v[:, 0])) * ss(.075, .045, np.abs(v[:, 0]))
    with open(f"{P}/p{i}.tri", "wb") as f: np.array([len(v), len(t)], np.int32).tofile(f); np.array([.0329, .0120], np.float32).tofile(f); v.astype(np.float32).tofile(f); t.astype(np.int32).tofile(f)
    print("pessoa", i, len(v), len(t))
