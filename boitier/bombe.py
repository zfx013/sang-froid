#!/usr/bin/env python3
"""Sang-Froid, version « dynamite » : faisceau de trois bâtons + détonateur à trappe.

Régénérer :  python bombe.py      (sorties dans ./bombe_stl et ./bombe_step)
Dépendances : pip install cadquery ; ce script réutilise les éléments de façade de boitier.py.

Repère (bombe posée, en jeu) :
  X = longueur de la cuve, de gauche à droite pour le démineur (les bouts de bâtons dépassent de part et d'autre)
  Y = profondeur, 0 = bord du détonateur côté joueur
  Z = hauteur, 0 = dessous de la cuve

Pièces et couleurs conseillées :
  cuve (rouge)             corps en forme de bâtons, porte la carte et la batterie, vis par dessous
  detonateur (noir/kaki)   pupitre + jupe, imprimé façade contre le plateau
  bout_dynamite x6 (rouge) bouts de bâtons, imprimés debout, collés aux extrémités de la cuve
  sangle_gauche/droite (noir)
  cadre_trappe, trappe (jaune)   la trappe pivote sur un bout de filament de 1,75 mm
  plaque_fils (blanc/jaune)      fond du compartiment des fils
  diffuseurs (blanc ou translucide), brides
"""
import math
from pathlib import Path

import cadquery as cq

import boitier as B
from boitier import bloc, cyl, prisme_arrondi, fusion, retrait, texte, bride

# ───────────────────────────── PARAMÈTRES ─────────────────────────────

R = 18.0                 # rayon d'un bâton
PAS = 36.0               # entraxe des bâtons (tangents)
L = 215.0                # longueur de la cuve et du détonateur (plateau de 220 mm)
L_BOUT = 24.0            # longueur d'un bout de bâton
H_JUPE = 22.0            # hauteur du détonateur au-dessus de la cuve
EP = 1.6                 # parois
EP_BOUT = 2.4            # parois d'extrémité de la cuve
EP_FOND = 1.6
EP_FACADE = B.EP_FACADE
JEU = B.JEU

C45 = math.sqrt(0.5)
ZA = R * C45             # hauteur de l'axe des bâtons (dessous aplati à 45° : s'imprime sans support)
ZR = 2 * ZA              # plan de joint cuve / détonateur
W = 2 * (PAS + R * C45)  # largeur du détonateur
YC = W / 2
H = ZR + H_JUPE
Z_FI = H - EP_FACADE

# Implantation de la façade
B.LONGUEUR, B.LARGEUR, B.HAUTEUR, B.Z_FI = L, W, H, Z_FI
B.BOUTONS_CENTRE, B.BOUTONS_ECART, B.BOUTON_NOIR = (36.0, 66.0), 14.0, (70.0, 66.0)
B.ANNEAU = (112.0, 66.5)
B.ANNEAU_TRAIT_CARDINAL = 3.0
B.ENCODEUR = (176.0, 68.0)
B.BARRETTE = (183.0, 20.0)
B.BUZZER = (72.0, 48.0)
B.MICRO = (201.0, 76.0)
B.MICRO_ETIQUETTE = "CHUT !"

# Compartiment des fils, sous la trappe
OX0, OX1 = 29.0, 139.0       # distance entre les deux rangées de prises : 110 mm (À ADAPTER à tes fils)
OY0, OY1 = 9.0, 37.0
COMP_PROF = 14.0             # profondeur sous la face intérieure de la façade
PRISES_Y = (32.75, 26.25, 19.75, 13.25)   # prises 1 à 4 (et A à D en face), de l'arrière vers l'avant
PRISE_PROF = 7.0             # axe des prises sous la face intérieure de la façade
PILASTRE = B.PRISE_LONG

# Trappe
CADRE_H = 5.2
CADRE_APPUI = 3.0            # hauteur de la feuillure où repose la trappe
AXE_Y, AXE_Z = 6.5, 2.9      # charnière côté joueur ; axe au-dessus de la façade
AXE_D = 2.1                  # perçage pour un bout de filament de 1,75 mm
TALON = 2.0                  # butée : la trappe s'arrête ouverte vers 120°

# Vis d'assemblage cuve / détonateur (M3x12 par dessous)
PLOTS = [(14.0, 44.0), (14.0, W - 8.5), (L - 14.0, W - 8.5), (L - 14.0, 8.5)]
PLOT_SIEGE = 6.0             # épaisseur de matière sous la tête de vis

# Carte FireBeetle montée à l'envers (composants vers le bas, broches vers le haut), USB-C vers l'arrière
CARTE_X = 112.0
CARTE_GARDE = 6.0
CARTE_Y1 = W - 1.0
USB_LARG, USB_HAUT = 13.5, 8.5

BATTERIE_ORIGINE = (24.0, 39.0)

# Fixation des bouts de bâtons : un tenon rainuré traverse la paroi de la cuve, un peigne le verrouille
TENON_R = 10.5
TENON_GORGE = 1.2            # profondeur de la rainure
PEIGNE_EP = 2.0
TENON_LONG = EP_BOUT + PEIGNE_EP + 0.3 + 2.0

# Pions de centrage du cadre de trappe (bouts de filament de 1,75 mm)
PIONS_CADRE = [(OX0 - 6.0, 16.5), (OX0 - 6.0, 29.5), (OX1 + 6.0, 16.5), (OX1 + 6.0, 29.5)]

SORTIE = Path(__file__).resolve().parent


def cylx(y, z, r, x0, x1):
    return cq.Workplane("YZ").workplane(offset=x0).center(y, z).circle(r).extrude(x1 - x0)


def lobes(dr, x0, x1, z0, z1):
    """Section « trois bâtons côte à côte », dilatée de dr, limitée à z0..z1."""
    s = bloc(x0, YC - PAS, z0, x1 - x0, 2 * PAS, z1 - z0)
    for k in (-1, 0, 1):
        s = s.union(cylx(YC + k * PAS, ZA, R + dr, x0, x1))
    return s.intersect(bloc(x0, -40, z0, x1 - x0, W + 80, z1 - z0))


# ───────────────────────────── CUVE ─────────────────────────────

Z_CARTE = EP_FOND + CARTE_GARDE              # face composants du circuit (tournée vers le bas)
CARTE_X0 = CARTE_X - B.CARTE[0] / 2
CARTE_Y0 = CARTE_Y1 - B.CARTE[1]
BAT_Z = EP_FOND + B.BATTERIE[2] + 0.6


def fentes_bouts(x0, x1):
    """Fentes des languettes des bouts de bâtons dans une paroi d'extrémité."""
    f = []
    for k in (-1, 0, 1):
        y = YC + k * PAS
        anneau = cylx(y, ZA, R + 1.0, x0, x1).cut(cylx(y, ZA, R - 1.85, x0 - 1, x1 + 1))
        f.append(anneau.intersect(bloc(x0, y - R - 2, ZA - 3.1, x1 - x0, 2 * R + 4, 6.2)))
    return f


def construire_cuve():
    cuve = lobes(0, 0, L, 0, ZR).cut(lobes(-EP, EP_BOUT, L - EP_BOUT, EP_FOND, ZR + 1))
    plus, moins = [], []
    for x, y in PLOTS:
        plus.append(cyl(x, y, 9.0, EP_FOND, ZR))
        moins.append(cyl(x, y, B.D_TETE_M3, -1, ZR - PLOT_SIEGE))
        moins.append(cyl(x, y, B.D_PASSAGE_M3, ZR - PLOT_SIEGE + B.COUCHE, ZR + 1))
    # carte : colonnettes à téton dans les 4 trous
    for dx, dy in B.CARTE_TROUS:
        x, y = CARTE_X0 + dx, CARTE_Y0 + dy
        plus.append(cyl(x, y, 4.0, EP_FOND, Z_CARTE))
        plus.append(cyl(x, y, B.CARTE_D_TETON, Z_CARTE, Z_CARTE + B.EP_PCB + 2.0))
        xn = x - 5.0 if dx < B.CARTE[0] / 2 else x
        plus.append(bloc(xn, y - 1.5, EP_FOND, 5.0, 3.0, Z_CARTE - EP_FOND))
    # passage de la fiche USB-C dans le flanc arrière (la prise est sous le circuit)
    z_usb = Z_CARTE - 1.6
    moins.append(bloc(CARTE_X - USB_LARG / 2, W - 2.0, max(EP_FOND + 0.5, z_usb - USB_HAUT / 2),
                      USB_LARG, 12.0, USB_HAUT))
    # batterie
    bx, by = BATTERIE_ORIGINE
    dx, dy, _ = B.BATTERIE
    h = 7.0
    cadre = bloc(bx - 1.6, by - 1.6, EP_FOND, dx + 3.2, dy + 3.2, h).cut(bloc(bx, by, EP_FOND - 1, dx, dy, h + 2))
    cadre = cadre.cut(bloc(bx + dx - 10.0, by - 3, EP_FOND - 1, 10.0, 4.0, h + 2))           # sortie des fils
    cadre = cadre.cut(bloc(bx + dx / 2 - 6, by - 3, EP_FOND - 1, 12.0, dy + 6, h + 2))        # prise des doigts
    plus.append(cadre)
    for s in (-1, 1):
        xc, yc = bx + dx / 2 + s * B.BAT_ENTRAXE / 2, by + dy * 0.3
        plus.append(cyl(xc, yc, B.BOSSAGE_D, EP_FOND, BAT_Z))
        moins.append(cyl(xc, yc, B.D_AVANT_TROU, EP_FOND + 1.0, BAT_Z + 1))
    moins += fentes_bouts(-1, EP_BOUT - 0.1) + fentes_bouts(L - EP_BOUT + 0.1, L + 1)
    for k in (-1, 0, 1):
        moins.append(cylx(YC + k * PAS, ZA, TENON_R + 0.25, -1, EP_BOUT + 0.1))
        moins.append(cylx(YC + k * PAS, ZA, TENON_R + 0.25, L - EP_BOUT - 0.1, L + 1))
    # flancs gravés (la profondeur suit le bombé : 0,3 à 0,9 mm)
    bombe_y = R - R * C45
    moins.append(texte("DANGER  -  EXPLOSIF  -  TNT", 11.0, (L / 2, -bombe_y + 0.9, ZA), (1, 0, 0), (0, -1, 0), prof=1.5))
    moins.append(texte("FRAGILE  -  HAUT  -  BAS  -  PEU IMPORTE", 11.0, (L / 2, W + bombe_y - 0.9, ZA), (-1, 0, 0), (0, 1, 0), prof=1.5))
    # dessous gravé (vu de dessous, le haut du texte est vers Y = 0)
    for txt, taille, y in (("SI VOUS LISEZ CECI,", 9.0, 30.0), ("COUREZ.", 16.0, 48.0),
                           ("SANG-FROID  -  MODÈLE SF-01", 6.0, 68.0)):
        moins.append(texte(txt, taille, (L / 2, y, B.PROF_GRAVURE), (1, 0, 0), (0, 0, -1), prof=B.PROF_GRAVURE + 0.2))
    return retrait(fusion(cuve, plus), moins)


# ───────────────────────────── DÉTONATEUR ─────────────────────────────

Z_COMP = Z_FI - COMP_PROF - 1.4      # dessous des traverses du compartiment
Z_PRISE = Z_FI - PRISE_PROF


def compartiment():
    h = Z_FI - Z_COMP
    plus = [bloc(OX0 - PILASTRE, EP - 0.5, Z_COMP, PILASTRE, OY1 + 1.6 - EP + 0.5, h),     # pilastre des départs
            bloc(OX1, EP - 0.5, Z_COMP, PILASTRE, OY1 + 1.6 - EP + 0.5, h),                # pilastre des arrivées
            bloc(OX0, EP - 0.5, Z_COMP, OX1 - OX0, OY0 - EP + 0.5, h),                     # paroi avant
            bloc(OX0, OY1, Z_COMP, OX1 - OX0, 1.6, h)]                                     # paroi arrière
    for i in range(4):                                                                     # traverses portant la plaque
        xb = OX0 + (i + 0.5) * (OX1 - OX0) / 4
        plus.append(bloc(xb - 2.0, OY0 - 0.5, Z_COMP, 4.0, OY1 - OY0 + 1.0, 1.4))
    moins = [bloc(OX0, OY0, Z_COMP + 1.4, OX1 - OX0, OY1 - OY0, H - Z_COMP)]               # ouverture + volume
    s, lv = B.PRISE_SECTION, B.PRISE_LEVRE
    for y in PRISES_Y:
        moins.append(bloc(OX0 - PILASTRE - 1, y - s / 2, Z_PRISE - s / 2, PILASTRE + 1 - lv, s, s))
        moins.append(cylx(y, Z_PRISE, B.PRISE_D_BROCHE / 2, OX0 - lv - 0.5, OX0 + 0.5))
        moins.append(bloc(OX1 + lv, y - s / 2, Z_PRISE - s / 2, PILASTRE + 1 - lv, s, s))
        moins.append(cylx(y, Z_PRISE, B.PRISE_D_BROCHE / 2, OX1 - 0.5, OX1 + lv + 0.5))
    return plus, moins


def decor_detonateur():
    g = []
    zc = ZR + 9.5
    g.append(B.texte_avant("SANG-FROID", 15.0, L / 2, zc))
    z0, hb, larg = ZR + 3.5, 12.0, 6.0
    for i in range(18):
        x0 = 8.0 + i * 12.0
        if 62.0 < x0 + (larg + hb) / 2 < L - 62.0 or x0 + larg + hb > L - 6.0:
            continue
        g.append(cq.Workplane("XZ").workplane(offset=-B.PROF_GRAVURE)
                 .polyline([(x0, z0), (x0 + larg, z0), (x0 + larg + hb, z0 + hb), (x0 + hb, z0 + hb)])
                 .close().extrude(B.PROF_GRAVURE + 0.2))
    g.append(B.texte_arriere("NE PAS SECOUER.  NI ÉTERNUER.", 10.0, L / 2, zc))
    return g


def construire_detonateur():
    ext = prisme_arrondi(0, 0, ZR, L, W, H - ZR, 3.0).faces(">Z").edges().chamfer(2.5)
    det = ext.cut(prisme_arrondi(EP, EP, ZR - 1, L - 2 * EP, W - 2 * EP, Z_FI - ZR + 1, 1.0))
    plus, moins, grav = [], [], []
    for x, y in PLOTS:
        col = cyl(x, y, B.PLOT_D, ZR + 0.2, Z_FI)
        xa = 0.0 if x < L / 2 else x
        if 12.0 < y < W - 12.0:      # plot de milieu de paroi : raccord à la paroi d'extrémité seulement
            raccord = bloc(xa, y - B.PLOT_D / 2, ZR + 0.2, L - x if x > L / 2 else x, B.PLOT_D, Z_FI - ZR - 0.2)
        else:
            ya = 0.0 if y < W / 2 else y
            raccord = bloc(xa, ya, ZR + 0.2, L - x if x > L / 2 else x, W - y if y > W / 2 else y, Z_FI - ZR - 0.2)
        plus.append(col.union(raccord.intersect(ext)))
        moins.append(cyl(x, y, B.D_AVANT_TROU, ZR - 1, ZR + 15))
    for f in (B.boutons, B.encodeur, B.anneau, B.barrette, B.buzzer, B.micro):
        p, m, g = f()
        plus += p
        moins += m
        grav += g
    p, m = compartiment()
    plus += p
    moins += m
    # languettes de centrage qui descendent de 3 mm dans la cuve
    # (deux blocs par languette : raccord à la paroi au-dessus du joint, doigt de 3 mm en dessous)
    y_int = 3.03 + JEU                       # bord intérieur du rebord de la cuve
    x_int = EP_BOUT + JEU

    def languette(x0, y0, dx, dy, x1, y1, dx1, dy1):
        plus.append(bloc(x0, y0, ZR + 0.2, dx, dy, Z_FI - ZR - 0.2))       # raccord
        plus.append(bloc(x1, y1, ZR - 3.0, dx1, dy1, Z_FI - ZR + 3.0))     # doigt
    for x in (60.0, 155.0):
        languette(x - 0.8, W - y_int - 1.6, 1.6, y_int + 1.6 - EP + 0.5, x - 0.8, W - y_int - 1.6, 1.6, 1.6)
    for x in (165.0, 182.0):
        languette(x - 0.8, EP - 0.5, 1.6, y_int + 1.6 - EP + 0.5, x - 0.8, y_int, 1.6, 1.6)
    # butées qui empêchent les peignes de verrouillage des bouts de remonter
    lb = EP_BOUT + PEIGNE_EP + 0.4 - EP + 0.5
    for y in (52.0, 75.0):
        plus.append(bloc(EP - 0.5, y - 0.8, ZR + 0.3, lb, 1.6, Z_FI - ZR - 0.3))
    for y in (32.0, 47.0):
        plus.append(bloc(L - EP + 0.5 - lb, y - 0.8, ZR + 0.3, lb, 1.6, Z_FI - ZR - 0.3))
    for x, y in PIONS_CADRE:
        moins.append(cyl(x, y, 2.0, H - 4.0, H + 1))
    det = retrait(fusion(det, plus), moins)
    det = retrait(det, grav + decor_detonateur())
    incrust = None
    for g in grav:
        incrust = g if incrust is None else incrust.union(g)
    return det, incrust.intersect(ext)


# ───────────────────────────── TRAPPE ─────────────────────────────

CX0, CX1 = OX0 - 10.0, OX1 + 10.0            # emprise du cadre
CY0, CY1 = 4.0, 41.0
TX0, TX1 = OX0 - 2.0 + 0.3, OX1 + 2.0 - 0.3  # emprise de la trappe
X_POIGNEE = (OX0 + OX1) / 2


def construire_cadre():
    c = fusion(bloc(CX0, CY0, H, 8.0, CY1 - CY0, CADRE_H), [
        bloc(CX0 + 8.0, OY0, H, 2.0, CY1 - OY0, CADRE_APPUI),
        bloc(CX1 - 8.0, CY0, H, 8.0, CY1 - CY0, CADRE_H),
        bloc(CX1 - 10.0, OY0, H, 2.0, CY1 - OY0, CADRE_APPUI),
        bloc(CX0, CY1 - 2.0, H, CX1 - CX0, 2.0, CADRE_H),
        bloc(CX0 + 8.0, OY1, H, CX1 - CX0 - 16.0, 2.0, CADRE_APPUI)])
    c = c.cut(cylx(AXE_Y, H + AXE_Z, AXE_D / 2, CX0 - 1, CX1 + 1))
    c = c.cut(bloc(X_POIGNEE - 9.0, CY1 - 2.5, H + CADRE_APPUI, 18.0, 3.0, CADRE_H))   # encoche pour le doigt
    for x, y in PIONS_CADRE:
        c = c.cut(cyl(x, y, 2.0, H - 1, H + 3.0))
    return c


def construire_trappe():
    r = CADRE_H - AXE_Z
    t = cylx(AXE_Y, H + AXE_Z, r, TX0, TX1)
    t = t.union(bloc(TX0, AXE_Y - TALON, H + AXE_Z, TX1 - TX0, TALON, r))                     # talon de butée
    t = t.union(bloc(TX0, AXE_Y, H + CADRE_APPUI, TX1 - TX0, CY1 - 2.0 - 0.6 - AXE_Y, CADRE_H - CADRE_APPUI))
    t = t.union(bloc(X_POIGNEE - 8.0, CY1 - 2.7, H + CADRE_APPUI, 16.0, 2.4, CADRE_H - CADRE_APPUI))  # poignée
    t = t.cut(cylx(AXE_Y, H + AXE_Z, AXE_D / 2 + 0.05, TX0 - 1, TX1 + 1))
    p = B.PROF_GRAVURE
    xm, ym = (TX0 + TX1) / 2, (AXE_Y + CY1) / 2
    t = t.cut(texte("NE PAS OUVRIR", 15.0, (xm, ym, H + CADRE_H - p), (1, 0, 0), (0, 0, 1), prof=p + 0.2))
    t = t.cut(texte("TROP TARD.", 15.0, (xm, ym, H + CADRE_APPUI + p), (-1, 0, 0), (0, 0, -1), prof=p + 0.2))
    return t


def construire_plaque_fils():
    """Fond du compartiment, posé sur les traverses : repères des prises et conseil avisé."""
    z0 = Z_COMP + 1.4
    pl = bloc(OX0 + 0.25, OY0 + 0.25, z0, OX1 - OX0 - 0.5, OY1 - OY0 - 0.5, 1.2)
    zt = z0 + 1.2 - 0.5
    for y, a, b in zip(PRISES_Y, "1234", "ABCD"):
        pl = pl.cut(texte(a, 5.5, (OX0 + 5.0, y, zt), (1, 0, 0), (0, 0, 1), prof=0.7))
        pl = pl.cut(texte(b, 5.5, (OX1 - 5.0, y, zt), (1, 0, 0), (0, 0, 1), prof=0.7))
    xm = (OX0 + OX1) / 2
    pl = pl.cut(texte("DANS LE DOUTE :", 7.0, (xm, 28.5, zt), (1, 0, 0), (0, 0, 1), prof=0.7))
    pl = pl.cut(texte("LE ROUGE.", 11.0, (xm, 17.5, zt), (1, 0, 0), (0, 0, 1), prof=0.7))
    return pl


# ───────────────────────────── BOUTS DE BÂTONS ET SANGLES ─────────────────────────────

def construire_bout():
    """Bout de bâton, fond fermé en X = 0, épaulement en X = L_BOUT (contre la cuve), axe en Y = 0."""
    plat = bloc(-1, -R - 1, 0, L_BOUT + 5, 2 * R + 2, ZA + R + 1)
    b = cylx(0, ZA, R, 0, L_BOUT).intersect(plat).faces("<X").edges().chamfer(1.5)
    ri, rt = R - 1.6, TENON_R - 3.0
    xc = L_BOUT - 0.5 - (ri - rt)                    # départ du cône à 45° qui referme le bâton sans support
    cone = cq.Workplane("XY").newObject([cq.Solid.makeCone(ri, rt, ri - rt, cq.Vector(xc, 0, ZA), cq.Vector(1, 0, 0))])
    vide = cylx(0, ZA, ri, 2.0, xc).union(cone).union(cylx(0, ZA, rt, L_BOUT - 0.6, L_BOUT + TENON_LONG + 1))
    b = b.cut(vide.intersect(bloc(0, -R, 1.6, L_BOUT + 20, 2 * R, 2 * R)))
    b = b.cut(cylx(0, ZA, 1.6, -1, 3))                                           # trou de mèche (ficelle)
    b = b.cut(cylx(0, ZA, 10.5, -1, 0.6).cut(cylx(0, ZA, 9.0, -2, 1)))           # cercle décoratif
    tenon = cylx(0, ZA, TENON_R, L_BOUT, L_BOUT + TENON_LONG).cut(cylx(0, ZA, rt, L_BOUT - 1, L_BOUT + TENON_LONG + 1))
    x_g = L_BOUT + EP_BOUT
    tenon = tenon.cut(cylx(0, ZA, TENON_R + 1, x_g, x_g + PEIGNE_EP + 0.3).cut(
        cylx(0, ZA, TENON_R - TENON_GORGE, x_g - 1, x_g + PEIGNE_EP + 1.3)))
    langues = cylx(0, ZA, R, L_BOUT, L_BOUT + 2.2).cut(cylx(0, ZA, R - 1.6, L_BOUT - 1, L_BOUT + 3))
    return b.union(tenon).union(langues.intersect(bloc(L_BOUT - 1, -R - 1, ZA - 2.8, 4, 2 * R + 2, 5.6)))


def construire_peigne():
    """Peigne glissé par le haut dans les rainures des trois tenons, contre la paroi d'extrémité (côté X = 0)."""
    x0 = EP_BOUT + 0.15
    pg = bloc(x0, -10, EP_FOND + 0.3, PEIGNE_EP, W + 20, ZR - 0.6 - EP_FOND).intersect(
        lobes(-EP - 0.4, x0, x0 + PEIGNE_EP, EP_FOND + 0.3, ZR - 0.3))
    rg = TENON_R - TENON_GORGE + 0.25
    for k in (-1, 0, 1):
        y = YC + k * PAS
        pg = pg.cut(cylx(y, ZA, rg, x0 - 1, x0 + PEIGNE_EP + 1))
        pg = pg.cut(bloc(x0 - 1, y - rg, 0, PEIGNE_EP + 2, 2 * rg, ZA))
    # largeur limitée à l'ouverture du haut de la cuve (les bâtons se referment au-dessus de leur axe),
    # sinon le peigne ne peut pas descendre
    demi = PAS + math.sqrt((R - EP - 0.4) ** 2 - (ZR - ZA) ** 2) - 0.4
    return pg.intersect(bloc(x0 - 1, YC - demi, 0, PEIGNE_EP + 2, 2 * demi, ZR + 1))


SANGLE_LARG, SANGLE_EP, SANGLE_JEU = 16.0, 2.2, 0.25


def construire_sangle(mot, vers_la_droite):
    """Sangle autour des trois bouts de bâtons (enveloppe convexe), extrudée de 0 à SANGLE_LARG en X."""
    def enveloppe(d, x0, x1):
        s = bloc(x0, YC - PAS, -d, x1 - x0, 2 * PAS, ZA + R + 2 * d)
        for k in (-1, 1):
            s = s.union(cylx(YC + k * PAS, ZA, R + d, x0, x1))
        return s.intersect(bloc(x0, -40, -d, x1 - x0, W + 80, ZA + R + 2 * d))
    s = enveloppe(SANGLE_JEU + SANGLE_EP, 0, SANGLE_LARG).cut(enveloppe(SANGLE_JEU, -1, SANGLE_LARG + 1))
    z = ZA + R + SANGLE_JEU + SANGLE_EP
    xdir = (0, -1, 0) if vers_la_droite else (0, 1, 0)
    return s.cut(texte(mot, 13.0, (SANGLE_LARG / 2, YC, z - B.PROF_GRAVURE), xdir, (0, 0, 1), prof=B.PROF_GRAVURE + 0.2))


# ───────────────────────────── EXPORT ─────────────────────────────

def poser(piece, retourner=False, debout=False):
    if retourner:
        piece = piece.rotate((0, 0, 0), (1, 0, 0), 180)
    if debout:
        piece = piece.rotate((0, 0, 0), (0, 1, 0), -90)
    bb = piece.val().BoundingBox()
    return piece.translate((-bb.xmin, -bb.ymin, -bb.zmin))


def construire_tout():
    det, incrust = construire_detonateur()
    yb = B.barrette_y_bossages()
    return {
        "cuve": construire_cuve(),
        "detonateur": det,
        "incrustations_facade": incrust,
        "bout_dynamite": construire_bout(),
        "peigne_bouts": construire_peigne(),
        "sangle_gauche": construire_sangle("TNT", False),
        "sangle_droite": construire_sangle("BOUM", True),
        "cadre_trappe": construire_cadre(),
        "trappe": construire_trappe(),
        "plaque_fils": construire_plaque_fils(),
        "diffuseur_anneau": B.construire_diffuseur_anneau(),
        "diffuseur_barrette": B.construire_diffuseur_barrette(),
        "bride_anneau": bride(2 * B.ANNEAU_R_BOSS),
        "bride_barrette": bride(yb[1] - yb[0]),
        "bride_batterie": bride(B.BAT_ENTRAXE),
    }


ORIENTATION = {"detonateur": dict(retourner=True), "incrustations_facade": dict(retourner=True),
               "trappe": dict(retourner=True), "plaque_fils": dict(retourner=True),
               "bout_dynamite": dict(debout=True), "peigne_bouts": dict(debout=True), "sangle_gauche": dict(debout=True), "sangle_droite": dict(debout=True)}


def assemblage(P):
    """Pièces en position de jeu : liste de (nom, pièce)."""
    a = [(n, P[n]) for n in ("cuve", "detonateur", "incrustations_facade", "cadre_trappe", "trappe", "plaque_fils",
                             "diffuseur_anneau", "diffuseur_barrette")]
    for k in (-1, 0, 1):
        g = P["bout_dynamite"].translate((-L_BOUT, YC + k * PAS, 0))
        d = P["bout_dynamite"].rotate((0, 0, 0), (0, 0, 1), 180).translate((L + L_BOUT, YC + k * PAS, 0))
        a += [("bout_dynamite", g), ("bout_dynamite", d)]
    a.append(("peigne_bouts", P["peigne_bouts"]))
    a.append(("peigne_bouts", P["peigne_bouts"].mirror("YZ", (L / 2, 0, 0))))
    a.append(("sangle_gauche", P["sangle_gauche"].translate((-2.0 - SANGLE_LARG, 0, 0))))
    a.append(("sangle_droite", P["sangle_droite"].translate((L + 2.0, 0, 0))))
    return a


def exporter(P):
    stl, step = SORTIE / "bombe_stl", SORTIE / "bombe_step"
    stl.mkdir(exist_ok=True)
    step.mkdir(exist_ok=True)
    for nom, piece in P.items():
        if nom == "incrustations_facade":
            bb = P["detonateur"].rotate((0, 0, 0), (1, 0, 0), 180).val().BoundingBox()
            pret = piece.rotate((0, 0, 0), (1, 0, 0), 180).translate((-bb.xmin, -bb.ymin, -bb.zmin))
        else:
            pret = poser(piece, **ORIENTATION.get(nom, {}))
        cq.exporters.export(pret, str(stl / f"{nom}.stl"), tolerance=0.02, angularTolerance=0.15)
        cq.exporters.export(pret, str(step / f"{nom}.step"))
        bb = pret.val().BoundingBox()
        print(f"{nom:22s} {bb.xlen:6.1f} x {bb.ylen:6.1f} x {bb.zlen:5.1f} mm   volume {pret.val().Volume() / 1000:6.1f} cm3")
    tout = cq.Compound.makeCompound([piece.val() for _, piece in assemblage(P)])
    tout.exportStl(str(stl / "apercu_assemblage.stl"), 0.04, 0.2)


if __name__ == "__main__":
    exporter(construire_tout())
