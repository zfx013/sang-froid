"""Coque arrière de la tablette de l'expert — Sang-Froid.

Tablette : Waveshare ESP32-S3-Touch-LCD-7 (version tactile, verre 192,96 x 110,76 mm).
Cotes tirées du plan officiel Waveshare (ESP32-S3-Touch-LCD-7in0_Drawing.zip) ; rien n'a été mesuré sur la
vraie tablette : vérifier les valeurs marquées « À MESURER » avant d'imprimer.

Repère : tablette vue de FACE. X = vers la droite, Y = vers le haut, origine au coin bas-gauche du verre.
         Z = 0 : dos extérieur de la coque (posé sur le plateau), Z croissant vers le verre.

La coque se visse par l'arrière sur les 4 entretoises M3 de la tablette (4 vis M3x6 ou M3x8).
La batterie (pack LiPo 34,5 x 52 x 10,2 comme celle de la bombe) se loge à gauche du circuit, vue de face.
Le câble USB-C entre par la fenêtre du dos, à droite vue de face.

Usage :  python tablette.py   → tablette_stl/ et tablette_step/
"""
import math
from pathlib import Path

import cadquery as cq

import boitier as B
from boitier import bloc, cyl, prisme_arrondi, fusion, retrait, texte

SORTIE = Path(__file__).parent

# ───────────────────────────── TABLETTE (plan Waveshare) ─────────────────────────────
VERRE = (192.96, 110.76)     # verre tactile
VERRE_R = 7.8                # rayon des coins du verre
EP_ECRAN = 5.0               # verre + dalle (TP+LCD)
H_ENTRETOISE = 16.5          # face avant du verre → sommet des entretoises M3 (5,0 + 3,5 + 8,0)   À MESURER
H_COMPOSANTS = 18.2          # face avant du verre → sommet du plus haut composant (connecteurs blancs)   À MESURER
ENTRETOISES = [(31.85, 21.58), (158.05, 21.58), (31.85, 87.23), (158.05, 87.23)]   # 126,20 x 65,65
CADRE_LCD = (12.09, 7.94, 165.72, 97.60)       # tôle de la dalle : x0, y0, largeur, hauteur
CIRCUIT = (47.29, 12.4, 106.01, 73.0)          # circuit : x0, y0 (y0 estimé à ±2 mm), largeur, hauteur
USB_Y = (43.0, 69.0)                           # zone des deux prises USB-C (bord droit du circuit, vue de face)

# ───────────────────────────── COQUE ─────────────────────────────
JEU = 0.35                   # jeu autour du verre
EP_PAROI = 1.8
EP_DOS = 2.0
GARDE = 0.8                  # air au-dessus du plus haut composant
PROF = EP_DOS + GARDE + H_COMPOSANTS            # hauteur totale de la coque (le verre affleure le bord)
Z_ENTRETOISE = PROF - H_ENTRETOISE              # dessus des bossages = sommet des entretoises
Z_DOS_LCD = PROF - EP_ECRAN
D_BOSSAGE = 9.0
D_VIS, D_TETE, H_TETE = 3.4, 6.4, 2.0           # vis M3 à tête cylindrique, noyée dans le dos
COUCHE = 0.2

# Batterie (même pack que la bombe)                                      À MESURER
BATTERIE = (35.5, 55.0, 10.4)                   # logement X, Y, épaisseur
BAT_X0 = CIRCUIT[0] - 1.5 - BATTERIE[0]         # contre le bord gauche du circuit
BAT_Y0 = (ENTRETOISES[0][1] + ENTRETOISES[2][1]) / 2 - BATTERIE[1] / 2

# Fenêtre du câble USB-C
FEN_X0 = CIRCUIT[0] + CIRCUIT[2] - 6.0
FEN_Y0, FEN_Y1 = USB_Y[0] - 4.0, USB_Y[1] + 4.0

# Béquille
BEQ_LARG, BEQ_PROF, BEQ_H, BEQ_ANGLE = 18.0, 90.0, 30.0, 20.0


def construire_coque():
    x0, y0 = -JEU - EP_PAROI, -JEU - EP_PAROI
    dx, dy = VERRE[0] + 2 * (JEU + EP_PAROI), VERRE[1] + 2 * (JEU + EP_PAROI)
    ext = prisme_arrondi(x0, y0, 0, dx, dy, PROF, VERRE_R + JEU + EP_PAROI)
    ext = ext.faces("<Z").edges().chamfer(1.2)
    vide = prisme_arrondi(-JEU, -JEU, EP_DOS, VERRE[0] + 2 * JEU, VERRE[1] + 2 * JEU, PROF, VERRE_R + JEU)
    coque = ext.cut(vide)

    plus, moins = [], []
    for x, y in ENTRETOISES:
        plus.append(cyl(x, y, D_BOSSAGE, EP_DOS - 0.1, Z_ENTRETOISE))
        moins.append(cyl(x, y, D_TETE, -1, H_TETE))
        moins.append(cyl(x, y, D_VIS, H_TETE + COUCHE, Z_ENTRETOISE + 1))     # opercule d'une couche à percer

    # logement de la batterie : quatre équerres basses
    bx, by, (bl, bh, _) = BAT_X0, BAT_Y0, BATTERIE
    h = 5.0
    for cx, cy, sx, sy in ((bx, by, 1, 1), (bx + bl, by, -1, 1), (bx, by + bh, 1, -1), (bx + bl, by + bh, -1, -1)):
        plus.append(bloc(min(cx, cx + sx * 9) - (1.4 if sx > 0 else 0), cy - (1.4 if sy > 0 else 0), EP_DOS - 0.1,
                         9 + 1.4, 1.4, h))
        plus.append(bloc(cx - (1.4 if sx > 0 else 0), min(cy, cy + sy * 9) - (1.4 if sy > 0 else 0), EP_DOS - 0.1,
                         1.4, 9 + 1.4, h))

    # fenêtre du câble USB-C : dos et flanc droit ouverts
    moins.append(bloc(FEN_X0, FEN_Y0, -1, VERRE[0] + JEU + EP_PAROI + 2 - FEN_X0, FEN_Y1 - FEN_Y0, PROF - 3.0 + 1))
    # accès aux boutons RESET et BOOT par le chant du bas (pointe de stylo)
    zb = PROF - 8.5 + 1.0
    for xb in (CIRCUIT[0] + CIRCUIT[2] - 48.1, CIRCUIT[0] + CIRCUIT[2] - 59.2):
        moins.append(cq.Workplane("XZ").workplane(offset=JEU - 1).center(xb, zb).circle(1.8).extrude(EP_PAROI + 2))
    # aération discrète au-dessus du module radio et du régulateur
    for i in range(7):
        moins.append(prisme_arrondi(70.0 + i * 9.0, 97.0, -1, 3.0, 9.0, EP_DOS + 2, 1.4))

    # dos gravé (lu tablette retournée autour de son axe vertical)
    p = B.PROF_GRAVURE
    cxm = (BAT_X0 + BATTERIE[0] + FEN_X0) / 2 + 6
    for txt, taille, y in (("MANUEL DE L'EXPERT", 9.0, 78.0), ("SANG-FROID", 17.0, 58.0),
                           ("NE PAS MONTRER AU DÉMINEUR.", 5.5, 39.0), ("EN CAS DE DOUTE : CRIER PLUS FORT.", 5.0, 28.0)):
        moins.append(texte(txt, taille, (cxm, y, p), (-1, 0, 0), (0, 0, -1), prof=p + 0.2))
    return retrait(fusion(coque, plus), moins)


def construire_bequille():
    """Pied en coin : la tablette se pose dans la fente, inclinée de BEQ_ANGLE vers l'arrière. À imprimer en 2 exemplaires, sur le flanc."""
    fente = PROF + 1.2
    p = bloc(0, 0, 0, BEQ_LARG, BEQ_PROF, BEQ_H)
    f = bloc(-1, 0, 0, BEQ_LARG + 2, fente, 80).rotate((0, 0, 0), (1, 0, 0), -BEQ_ANGLE).translate((0, 12.0, 4.0 + fente * math.sin(math.radians(BEQ_ANGLE))))
    p = p.cut(f)
    coin = (cq.Workplane("YZ").polyline([(58.0, BEQ_H + 1), (BEQ_PROF + 1, BEQ_H + 1), (BEQ_PROF + 1, 7.0)]).close()
            .extrude(BEQ_LARG + 2).translate((-1, 0, 0)))
    p = p.cut(coin)
    p = p.cut(bloc(-1, -1, 19.0, BEQ_LARG + 2, 9.0, BEQ_H))          # lèvre avant basse : ne cache pas l'écran
    evide = (cq.Workplane("YZ").polyline([(47.0, 5.0), (82.0, 5.0), (61.0, 22.0), (52.0, 22.0)]).close()
             .extrude(BEQ_LARG + 2).translate((-1, 0, 0)))
    p = p.cut(evide)                                                  # allègement
    return p


def mocks():
    """Volumes fictifs de la tablette et de la batterie, pour le contrôle d'interférences."""
    m = {}
    m["verre"] = prisme_arrondi(0, 0, PROF - 1.8, VERRE[0], VERRE[1], 1.8, VERRE_R)
    cx, cy, cl, ch = CADRE_LCD
    m["dalle"] = bloc(cx, cy, Z_DOS_LCD, cl, ch, EP_ECRAN - 1.8)
    px, py, pl, ph = CIRCUIT
    m["circuit"] = bloc(px, py, PROF - H_COMPOSANTS, pl, ph, H_COMPOSANTS - EP_ECRAN)
    m["entretoises"] = fusion(cyl(*ENTRETOISES[0], 5.5, Z_ENTRETOISE, Z_DOS_LCD), [cyl(x, y, 5.5, Z_ENTRETOISE, Z_DOS_LCD) for x, y in ENTRETOISES[1:]])
    m["batterie"] = bloc(BAT_X0 + 0.5, BAT_Y0 + 1.5, EP_DOS, 34.5, 52.0, 10.2)
    return m


def exporter(P):
    stl, step = SORTIE / "tablette_stl", SORTIE / "tablette_step"
    stl.mkdir(exist_ok=True)
    step.mkdir(exist_ok=True)
    for nom, piece in P.items():
        if nom == "bequille":                                         # couchée sur le flanc
            piece = piece.rotate((0, 0, 0), (0, 1, 0), 90)
            bb = piece.val().BoundingBox()
            piece = piece.translate((-bb.xmin, -bb.ymin, -bb.zmin))
        cq.exporters.export(piece, str(stl / f"{nom}.stl"), tolerance=0.02, angularTolerance=0.15)
        cq.exporters.export(piece, str(step / f"{nom}.step"))
        bb = piece.val().BoundingBox()
        print(f"{nom:18s} {bb.xlen:6.1f} x {bb.ylen:6.1f} x {bb.zlen:5.1f} mm   volume {piece.val().Volume() / 1000:6.1f} cm3")


if __name__ == "__main__":
    P = {"coque_tablette": construire_coque(), "bequille": construire_bequille()}
    exporter(P)
    for nom, m in mocks().items():
        v = P["coque_tablette"].intersect(m).val().Volume()
        print(f"controle coque x {nom:12s}: {v:7.1f} mm3")
    M = mocks()
    for a, b in (("batterie", "circuit"), ("batterie", "entretoises"), ("batterie", "dalle")):
        print(f"controle {a} x {b}: {M[a].intersect(M[b]).val().Volume():7.1f} mm3")
