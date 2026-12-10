#!/usr/bin/env python3
"""Boîtier imprimable de la « bombe » Sang-Froid (modèle paramétrique CadQuery).

Régénérer :  python boitier.py            (sorties dans ./stl et ./step)
Dépendance : pip install cadquery

Repère du modèle (boîtier posé, en jeu) :
  X = longueur, de gauche à droite pour le démineur
  Y = profondeur, 0 = bord côté joueur, LARGEUR = face arrière (prises des fils, USB)
  Z = hauteur, 0 = dessous du fond, HAUTEUR = dessus de la façade

Pièces :
  coque             façade + parois, imprimée façade contre le plateau, sans supports
  trappe            capot à charnière qui cache les fils (axe : filament de 1,75 mm)
  fond              plaque vissée (4 vis M3x10), porte la carte et la batterie
  diffuseur_anneau  pastilles translucides des 12 LED de l'horloge
  diffuseur_barrette
  bride_*           barrettes de maintien vissées (M3x6)
  gabarit_test      petite pièce pour valider les ajustements avant la grande impression

Toutes les cotes sont en millimètres. Les cotes marquées « À MESURER » viennent de
fiches techniques ou de photos : vérifie-les au pied à coulisse avant d'imprimer.
"""
import math
from pathlib import Path

import cadquery as cq

# ───────────────────────────── PARAMÈTRES ─────────────────────────────

# Enveloppe
LONGUEUR = 200.0
LARGEUR = 100.0
HAUTEUR = 60.0
RAYON_COIN = 16.0        # gros arrondis : allure de jouet
EP_PAROI = 2.0
EP_FACADE = 2.4
EP_FOND = 2.0
CHANFREIN = 2.5          # arête façade/parois (un chanfrein s'imprime proprement sur le plateau)
JEU = 0.3                # jeu général entre pièces imprimées

# Visserie (M3 vissée directement dans le plastique)
D_AVANT_TROU = 2.6       # 2.6 pour visser dans le PLA ; 4.0 pour des inserts laiton M3
D_PASSAGE_M3 = 3.4
D_TETE_M3 = 6.2          # lamage pour tête cylindrique
PLOT_D = 8.5
PLOT_RETRAIT = 9.5       # distance de l'axe des plots aux parois extérieures
FOND_BOSSAGE = 3.0       # surépaisseur du fond autour des vis
LAMAGE_PROF = 3.2
COUCHE = 0.2             # hauteur de couche : opercule sacrificiel au fond des lamages (à percer avec la vis)
BRIDE_EP = 2.0
BRIDE_LARGEUR = 8.0
BOSSAGE_D = 7.0

# Gravures
PROF_GRAVURE = 0.6
POLICE = "/System/Library/Fonts/Supplemental/Impact.ttf"   # lettrage épais, style cartoon

# Boutons poussoirs (PBS-110, filetage 7 mm)                         À MESURER
D_BOUTON = 7.3
BOUTONS_CENTRE = (40.0, 52.0)
BOUTONS_ECART = 14.0     # distance du centre du losange à chaque bouton
BOUTON_NOIR = (82.0, 52.0)

# Encodeur EC11 (canon M7)                                            À MESURER
D_ENCODEUR = 7.3
ENCODEUR = (176.0, 74.0)
ENCODEUR_CRANS = 20

# Anneau 12 LED                                                       À MESURER
ANNEAU = (128.0, 44.0)
ANNEAU_D_EXT = 36.8      # géométrie Adafruit #1643 (ta photo a les mêmes proportions)
ANNEAU_D_INT = 23.3
ANNEAU_R_LED = 14.75     # rayon du cercle passant par le centre des LED
ANNEAU_FENETRE_D = 5.8
ANNEAU_TRAIT_CARDINAL = 4.5   # longueur des graduations 3 h, 6 h, 9 h
EP_PCB = 1.6
H_LED = 1.6              # hauteur d'une LED 5050 au-dessus du circuit

# Barrette 8 LED                                                      À MESURER
BARRETTE = (100.0, 84.0)     # centre de la rangée de LED
BARRETTE_LONG = 51.1         # longueur du circuit (géométrie Adafruit #1426)
BARRETTE_LARG = 10.2         # largeur du circuit
BARRETTE_PAS = 6.35          # entraxe de deux LED voisines
BARRETTE_DECALAGE = 1.27     # distance entre l'axe des LED et l'axe du circuit (LED vers l'arrière)
BARRETTE_FENETRE_LARG = 6.4

# Diffuseurs
DIFF_EP = 0.6            # voile entre la façade et les LED
DIFF_PEAU = 0.8          # épaisseur translucide en surface
DIFF_JEU = 0.25

# Buzzer passif rond                                                  À MESURER
BUZZER = (96.0, 15.0)
BUZZER_D = 12.0
BUZZER_H_COL = 6.0

# Micro Grove Sound Sensor v1.7                                       À MESURER
# Cotes tirées du fichier Eagle Seeed de la v1.6 ; circuit vu côté composants, origine au centre.
MICRO = (27.0, 80.0)         # centre de la capsule, donc de la grille en façade
MICRO_CAPSULE_DECALAGE = (4.19, 4.83)   # position de la capsule par rapport au centre du circuit
MICRO_CAPSULE_D = 9.7
MICRO_CAPSULE_H = 4.5
MICRO_OREILLES_Y = 10.0      # les deux trous de fixation Ø2,2 sont en (0 ; ±10)
MICRO_D_TETON = 1.9
MICRO_ETIQUETTE = "MICRO"
MICRO_GARDE = 18.0           # distance façade → face composants (connecteur Grove vertical de 8,1 + câble)

# Prises des fils : boîtiers Dupont femelles 1 broche, collés dans la paroi arrière
PRISE_SECTION = 2.75         # boîtier de 2,54 + jeu
PRISE_LONG = 11.0            # longueur de canal (le boîtier fait 14 mm et dépasse à l'intérieur)
PRISE_LEVRE = 0.8            # butée côté extérieur
PRISE_D_BROCHE = 1.8         # trou par lequel entre la broche mâle
PRISES_X_DEPARTS = 55.0      # colonne 1 à 4
PRISES_X_ARRIVEES = 145.0    # colonne A à D
PRISES_Z = (44.0, 34.0, 24.0, 14.0)

# Trappe à charnière qui cache les fils (axe = un bout de filament de 1,75 mm)
TRAPPE_X = (38.0, 162.0)
TRAPPE_PROF = 30.0           # place des boucles de fils derrière la paroi
TRAPPE_Z = (4.0, 50.5)
TRAPPE_EP = 2.0
CHARN_Y = 4.5                # axe : distance à la paroi arrière
CHARN_Z = 4.0                # axe : distance sous le plan de la façade
CHARN_R = 4.0
CHARN_D_AXE = 2.2
CHARN_PATTES = ((44.0, 54.0), (95.0, 105.0), (146.0, 156.0))      # sur la coque
CHARN_CHARNONS = ((54.5, 94.5), (105.5, 145.5))                   # sur la trappe
VERROU_Z = 12.0              # bossages de fermeture (clic) sur les joues de la trappe
VERROU_Y = 3.0
PILASTRE_LARG = 12.0

# Carte FireBeetle 2 ESP32-E, USB-C vers l'arrière                    À MESURER
CARTE = (25.4, 60.0)
CARTE_X = 100.0              # axe de la carte
CARTE_GARDE = 10.0           # hauteur libre sous le circuit (broches mâles vers le bas : 8,5 mm)
CARTE_TROUS = [(1.7, 1.7), (23.7, 1.7), (1.7, 58.3), (23.7, 58.3)]   # trous Ø2,0 (fichier STEP DFRobot)
CARTE_D_TETON = 1.8
CARTE_JEU_USB = 0.3          # la prise USB-C dépasse du circuit de 1,5 mm et entre dans l'ouverture de la paroi
USB_LARG = 13.5
USB_HAUT = 9.0

# Batterie LiPo 103450 (10 x 34 x 50 + circuit de protection)
BATTERIE = (35.5, 55.0, 10.4)  # logement X, Y, hauteur (pack : 34,5 x 52 x 10,2 max)
BATTERIE_ORIGINE = (22.0, 22.0)

SORTIE = Path(__file__).resolve().parent

# ───────────────────────────── OUTILS ─────────────────────────────

Z_FI = HAUTEUR - EP_FACADE   # face intérieure de la façade


def bloc(x0, y0, z0, dx, dy, dz):
    return cq.Workplane("XY").box(dx, dy, dz, centered=False).translate((x0, y0, z0))


def cyl(x, y, d, z0, z1):
    return cq.Workplane("XY").workplane(offset=z0).center(x, y).circle(d / 2).extrude(z1 - z0)


def prisme_arrondi(x0, y0, z0, dx, dy, dz, r):
    return bloc(x0, y0, z0, dx, dy, dz).edges("|Z").fillet(r)


def texte(txt, taille, origine, xdir, normale, prof=PROF_GRAVURE, halign="center", valign="center"):
    """Volume de texte partant de `origine` et s'étendant de `prof` selon `normale`."""
    plan = cq.Plane(origin=origine, xDir=xdir, normal=normale)
    return cq.Workplane(plan).text(txt, taille, prof, combine=False, fontPath=POLICE,
                                   halign=halign, valign=valign)


def texte_dessus(txt, taille, x, y, **kw):
    return texte(txt, taille, (x, y, HAUTEUR - PROF_GRAVURE), (1, 0, 0), (0, 0, 1),
                 prof=PROF_GRAVURE + 0.2, **kw)


def texte_arriere(txt, taille, x, z, **kw):
    return texte(txt, taille, (x, LARGEUR - PROF_GRAVURE, z), (-1, 0, 0), (0, 1, 0),
                 prof=PROF_GRAVURE + 0.2, **kw)


def texte_avant(txt, taille, x, z, **kw):
    return texte(txt, taille, (x, PROF_GRAVURE, z), (1, 0, 0), (0, -1, 0),
                 prof=PROF_GRAVURE + 0.2, **kw)


def trait_dessus(x0, y0, x1, y1, larg):
    """Trait gravé sur la façade entre deux points."""
    dx, dy = x1 - x0, y1 - y0
    long = math.hypot(dx, dy)
    t = bloc(0, -larg / 2, HAUTEUR - PROF_GRAVURE, long, larg, PROF_GRAVURE + 0.2)
    return t.rotate((0, 0, 0), (0, 0, 1), math.degrees(math.atan2(dy, dx))).translate((x0, y0, 0))


def polygone_dessus(points):
    return (cq.Workplane("XY").workplane(offset=HAUTEUR - PROF_GRAVURE)
            .polyline(points).close().extrude(PROF_GRAVURE + 0.2))


def fusion(base, pieces):
    for p in pieces:
        base = base.union(p)
    return base


def retrait(base, pieces):
    for p in pieces:
        base = base.cut(p)
    return base


def polaire(cx, cy, r, angle_deg):
    a = math.radians(angle_deg)
    return cx + r * math.cos(a), cy + r * math.sin(a)


def bossage(x, y, hauteur):
    """Bossage sous la façade recevant une vis M3x6 (renvoie matière, perçage)."""
    plein = cyl(x, y, BOSSAGE_D, Z_FI - hauteur, Z_FI)
    trou = cyl(x, y, D_AVANT_TROU, Z_FI - hauteur - 1, Z_FI + EP_FACADE - 1.2)
    return plein, trou


def bride(entraxe):
    """Barrette de maintien à deux trous M3."""
    long = entraxe + BRIDE_LARGEUR
    b = prisme_arrondi(-long / 2, -BRIDE_LARGEUR / 2, 0, long, BRIDE_LARGEUR, BRIDE_EP, BRIDE_LARGEUR / 2 - 0.5)
    for s in (-1, 1):
        b = b.cut(cyl(s * entraxe / 2, 0, D_PASSAGE_M3, -1, BRIDE_EP + 1))
    return b


# ───────────────────────────── ÉLÉMENTS DE FAÇADE ─────────────────────────────
# Chaque fonction renvoie (matière à ajouter, volumes à retirer, gravures).

def boutons():
    cx, cy = BOUTONS_CENTRE
    e = BOUTONS_ECART
    pos = [(cx, cy + e), (cx + e, cy), (cx, cy - e), (cx - e, cy), BOUTON_NOIR]   # vert, rouge, bleu, jaune, noir
    return [], [cyl(x, y, D_BOUTON, Z_FI - 1, HAUTEUR + 1) for x, y in pos], []


def encodeur():
    x, y = ENCODEUR
    grav = []
    for i in range(ENCODEUR_CRANS):
        a = 90 + i * 360 / ENCODEUR_CRANS
        long = 3.2 if i % 5 == 0 else 2.0
        grav.append(trait_dessus(*polaire(x, y, 12.5, a), *polaire(x, y, 12.5 + long, a), 0.9))
    return [], [cyl(x, y, D_ENCODEUR, Z_FI - 1, HAUTEUR + 1)], grav


ANNEAU_H_COL = DIFF_EP + H_LED + EP_PCB          # façade → dos du circuit
ANNEAU_R_BOSS = ANNEAU_D_EXT / 2 + JEU + 1.6 + BOSSAGE_D / 2 + 0.2
ANNEAU_ANGLE_BRIDE = 45.0


def anneau(avec_gravures=True):
    cx, cy = ANNEAU
    r_in = ANNEAU_D_EXT / 2 + JEU
    col = cyl(cx, cy, 2 * (r_in + 1.6), Z_FI - ANNEAU_H_COL + 0.2, Z_FI).cut(
        cyl(cx, cy, 2 * r_in, Z_FI - ANNEAU_H_COL - 1, Z_FI + 0.01))
    for a in (0, 90):          # encoches aux 4 points cardinaux (restes de languettes de découpe du circuit)
        col = col.cut(bloc(cx - r_in - 3, cy - 2.75, Z_FI - ANNEAU_H_COL - 1, 2 * r_in + 6, 5.5, ANNEAU_H_COL + 1)
                      .rotate((cx, cy, 0), (cx, cy, 1), a))
    plus, moins, grav = [col], [], []
    for a in (ANNEAU_ANGLE_BRIDE, ANNEAU_ANGLE_BRIDE + 180):
        p, t = bossage(*polaire(cx, cy, ANNEAU_R_BOSS, a), ANNEAU_H_COL)
        plus.append(p)
        moins.append(t)
    for i in range(12):
        a = 90 - 30 * i
        moins.append(cyl(*polaire(cx, cy, ANNEAU_R_LED, a), ANNEAU_FENETRE_D, Z_FI - 1, HAUTEUR + 1))
        if not avec_gravures:
            continue
        if i == 0:      # repère « 12 h » : triangle pointé vers le cadran
            grav.append(polygone_dessus([(cx - 3.2, cy + 28.0), (cx + 3.2, cy + 28.0), (cx, cy + 22.0)]))
        else:
            long, larg = (ANNEAU_TRAIT_CARDINAL, 1.6) if i % 3 == 0 else (3.0, 1.1)
            grav.append(trait_dessus(*polaire(cx, cy, 22.0, a), *polaire(cx, cy, 22.0 + long, a), larg))
    return plus, moins, grav


BARRETTE_FENETRE_LONG = 7 * BARRETTE_PAS + 6.0
BARRETTE_H_COL = DIFF_EP + H_LED + EP_PCB
BARRETTE_X_BRIDE = 8.0       # décalage en X de la bride par rapport au centre (sous les LED 5 et 6, éteintes)


def barrette_cadre():
    """Position du circuit : (x0, y0, x1, y1). Les LED sont décalées vers l'arrière du circuit."""
    cx, cy = BARRETTE
    yc = cy - BARRETTE_DECALAGE
    return (cx - BARRETTE_LONG / 2 - JEU, yc - BARRETTE_LARG / 2 - JEU,
            cx + BARRETTE_LONG / 2 + JEU, yc + BARRETTE_LARG / 2 + JEU)


def barrette_y_bossages():
    _, y0, _, y1 = barrette_cadre()
    return y0 - 1.6 - BOSSAGE_D / 2 - 0.2, y1 + 1.6 + BOSSAGE_D / 2 + 0.2


def barrette(avec_gravures=True):
    cx, cy = BARRETTE
    x0, y0, x1, y1 = barrette_cadre()
    z0 = Z_FI - BARRETTE_H_COL + 0.2
    h = Z_FI - z0
    plus = [bloc(x0 - 1.6, y0 - 1.6, z0, x1 - x0 + 3.2, 1.6, h),      # deux rails le long du circuit
            bloc(x0 - 1.6, y1, z0, x1 - x0 + 3.2, 1.6, h)]
    for xa in (x0 - 1.6, x1):                                           # butées d'extrémité (fils au milieu)
        plus.append(bloc(xa, y0 - 1.6, z0, 1.6, 4.0, h))
        plus.append(bloc(xa, y1 - 2.4, z0, 1.6, 4.0, h))
    moins = [bloc(cx - BARRETTE_FENETRE_LONG / 2, cy - BARRETTE_FENETRE_LARG / 2, Z_FI - 1,
                  BARRETTE_FENETRE_LONG, BARRETTE_FENETRE_LARG, EP_FACADE + 2)]
    for yb in barrette_y_bossages():
        p, t = bossage(cx + BARRETTE_X_BRIDE, yb, BARRETTE_H_COL)
        plus.append(p)
        moins.append(t)
    grav = []
    if avec_gravures:
        def x_led(i):
            return cx + (i - 3.5) * BARRETTE_PAS
        haut, bas = cy + BARRETTE_FENETRE_LARG / 2 + 1.6, cy - BARRETTE_FENETRE_LARG / 2 - 1.6
        d = BARRETTE_PAS / 2 - 0.6
        grav += [trait_dessus(x_led(0) - d, haut, x_led(2) + d, haut, 0.9),
                 texte_dessus("MODULES", 5.0, x_led(1), haut + 3.4),
                 trait_dessus(x_led(3) - d, bas, x_led(3) + d, bas, 0.9),
                 texte_dessus("SÉRIE", 5.0, x_led(3), bas - 3.6),
                 trait_dessus(x_led(6) - d, haut, x_led(7) + d, haut, 0.9),
                 texte_dessus("ERREURS", 5.0, x_led(6.5), haut + 3.4)]
    return plus, moins, grav


def grille(x, y, d_trou=1.8, r=3.4):
    trous = [cyl(x, y, d_trou, Z_FI - 1, HAUTEUR + 1)]
    for i in range(6):
        trous.append(cyl(*polaire(x, y, r, 60 * i), d_trou, Z_FI - 1, HAUTEUR + 1))
    return trous


def buzzer(pos=None):
    x, y = pos or BUZZER
    r_in = BUZZER_D / 2 + 0.15
    col = cyl(x, y, 2 * (r_in + 1.6), Z_FI - BUZZER_H_COL, Z_FI).cut(cyl(x, y, 2 * r_in, Z_FI - BUZZER_H_COL - 1, Z_FI + 0.01))
    col = col.cut(bloc(x - 1.5, y - r_in - 2, Z_FI - BUZZER_H_COL - 1, 3.0, 2 * r_in + 4, BUZZER_H_COL - 1))  # fentes de serrage
    return [col], grille(x, y), []


def micro_centre_carte():
    return MICRO[0] - MICRO_CAPSULE_DECALAGE[0], MICRO[1] - MICRO_CAPSULE_DECALAGE[1]


def micro(avec_gravures=True):
    """Circuit parallèle à la façade, composants vers la façade. La capsule est sous un conduit
    acoustique ; le circuit s'enfile sur deux tétons par ses trous de fixation."""
    x, y = MICRO
    bx, by = micro_centre_carte()
    plus, moins = [], grille(x, y)
    h_conduit = MICRO_GARDE - MICRO_CAPSULE_H - 1.0          # s'arrête 1 mm au-dessus de la capsule
    r = MICRO_CAPSULE_D / 2 + 0.3
    plus.append(cyl(x, y, 2 * (r + 1.2), Z_FI - h_conduit, Z_FI).cut(cyl(x, y, 2 * r, Z_FI - h_conduit - 1, Z_FI + 0.01)))
    z_appui = Z_FI - MICRO_GARDE
    # colonnes à cheval sur les oreilles du circuit, décalées pour dégager la capsule
    for s, (xa, xb) in ((1, (-3.5, 1.0)), (-1, (-2.5, 2.5))):
        ya, yb = sorted((s * (MICRO_OREILLES_Y - 1.0), s * (MICRO_OREILLES_Y + 3.5)))
        plus.append(bloc(bx + xa, by + ya, z_appui, xb - xa, yb - ya, MICRO_GARDE))
        plus.append(cyl(bx, by + s * MICRO_OREILLES_Y, MICRO_D_TETON, z_appui - EP_PCB - 2.5, z_appui))
    grav = [texte_dessus(MICRO_ETIQUETTE, 5.0, x, y + 9.5)] if avec_gravures else []
    return plus, moins, grav


def prises(x_axe, y_ext=LARGEUR, z_bas=8.0):
    """Pilastre vertical adossé à la paroi arrière, percé de 4 canaux pour boîtiers Dupont femelles."""
    pil = bloc(x_axe - PILASTRE_LARG / 2, y_ext - PRISE_LONG, z_bas, PILASTRE_LARG, PRISE_LONG - EP_PAROI + 0.5,
               Z_FI - z_bas)
    moins = []
    for z in PRISES_Z:
        moins.append(bloc(x_axe - PRISE_SECTION / 2, y_ext - PRISE_LONG - 1, z - PRISE_SECTION / 2,
                          PRISE_SECTION, PRISE_LONG + 1 - PRISE_LEVRE, PRISE_SECTION))
        broche = (cq.Workplane("XZ").workplane(offset=-(y_ext + 1)).center(x_axe, z)
                  .circle(PRISE_D_BROCHE / 2).extrude(PRISE_LEVRE + 2))
        moins.append(broche)
    return [pil], moins


def decor_facade():
    g = [texte_dessus("SANG-FROID", 11.0, 46.0, 13.5)]
    # triangle d'avertissement
    cx, cy, c = 176.0, 27.0, 26.0
    h = c * math.sqrt(3) / 2
    ext = [(cx - c / 2, cy - h / 3), (cx + c / 2, cy - h / 3), (cx, cy + 2 * h / 3)]
    k = 0.62
    inte = [(cx + (px - cx) * k, cy + (py - cy) * k) for px, py in ext]
    tri = polygone_dessus(ext).cut(
        cq.Workplane("XY").workplane(offset=HAUTEUR - 2).polyline(inte).close().extrude(4))
    g.append(tri)
    g.append(polygone_dessus([(cx - 1.3, cy + 5.5), (cx + 1.3, cy + 5.5), (cx + 0.8, cy - 0.5), (cx - 0.8, cy - 0.5)]))
    g.append(cyl(cx, cy - 2.8, 2.0, HAUTEUR - PROF_GRAVURE, HAUTEUR + 0.2))
    return g


def decor_parois():
    """Gravures des parois : bande de danger à l'avant, repères des prises à l'arrière, stries de prise en main."""
    g = []
    z0, hb, pas, larg = 22.0, 16.0, 18.0, 9.0
    for i in range(8):
        x0 = 28.0 + i * pas
        if 72.0 < x0 + larg / 2 + hb / 2 < 128.0:
            continue                                # place du mot central
        g.append(cq.Workplane("XZ").workplane(offset=-PROF_GRAVURE)
                 .polyline([(x0, z0), (x0 + larg, z0), (x0 + larg + hb, z0 + hb), (x0 + hb, z0 + hb)])
                 .close().extrude(PROF_GRAVURE + 0.2))
    for z in (z0 - 3.0, z0 + hb + 2.0):
        g.append(bloc(24.0, -0.2, z, 152.0, PROF_GRAVURE + 0.2, 1.0))
    g.append(texte_avant("DANGER", 15.0, LONGUEUR / 2, z0 + hb / 2))
    for x, noms in ((PRISES_X_DEPARTS, "1234"), (PRISES_X_ARRIVEES, "ABCD")):
        cote = 1 if x < LONGUEUR / 2 else -1        # repère du côté intérieur des deux colonnes
        for z, nom in zip(PRISES_Z, noms):
            g.append(texte_arriere(nom, 7.5, x + cote * 7.5, z))
    for x_face in (0.0, LONGUEUR):                   # stries sous les paumes
        for k in range(6):
            y = LARGEUR / 2 - 15.0 + k * 6.0 - 1.0
            g.append(bloc(x_face - 0.8 if x_face else -0.2, y, 12.0, 1.0, 2.0, 36.0))
    return g


# ───────────────────────────── COQUE ─────────────────────────────

PLOTS = [(PLOT_RETRAIT, PLOT_RETRAIT), (LONGUEUR - PLOT_RETRAIT, PLOT_RETRAIT),
         (PLOT_RETRAIT, LARGEUR - PLOT_RETRAIT), (LONGUEUR - PLOT_RETRAIT, LARGEUR - PLOT_RETRAIT)]
Z_PLOT_BAS = EP_FOND + FOND_BOSSAGE + 0.2
Z_CARTE = EP_FOND + CARTE_GARDE              # dessous du circuit de la carte
CARTE_Y1 = LARGEUR - EP_PAROI - CARTE_JEU_USB          # petit côté USB, contre la paroi arrière
CARTE_Y0 = CARTE_Y1 - CARTE[1]
CARTE_X0 = CARTE_X - CARTE[0] / 2


def enveloppe():
    e = prisme_arrondi(0, 0, EP_FOND, LONGUEUR, LARGEUR, HAUTEUR - EP_FOND, RAYON_COIN)
    return e.faces(">Z").edges().chamfer(CHANFREIN)


def cavite(jeu=0.0, z0=EP_FOND, z1=None):
    z1 = Z_FI if z1 is None else z1
    e = EP_PAROI + jeu
    return prisme_arrondi(e, e, z0, LONGUEUR - 2 * e, LARGEUR - 2 * e, z1 - z0, RAYON_COIN - e)


def construire_coque():
    ext = enveloppe()
    coque = ext.cut(cavite())
    plus, moins, grav = [], [], []
    for x, y in PLOTS:
        xa, ya = (0.0 if x < LONGUEUR / 2 else x), (0.0 if y < LARGEUR / 2 else y)
        angle = bloc(xa, ya, Z_PLOT_BAS, PLOT_RETRAIT, PLOT_RETRAIT, Z_FI - Z_PLOT_BAS).intersect(ext)
        plus.append(cyl(x, y, PLOT_D, Z_PLOT_BAS, Z_FI).union(angle))
        moins.append(cyl(x, y, D_AVANT_TROU, Z_PLOT_BAS - 1, Z_PLOT_BAS + 14))
    for f in (boutons, encodeur, anneau, barrette, buzzer, micro):
        p, m, g = f()
        plus += p
        moins += m
        grav += g
    for x in (PRISES_X_DEPARTS, PRISES_X_ARRIVEES):
        p, m = prises(x)
        plus += p
        moins += m
    p, m = charniere_coque()
    plus += p
    moins += m
    # passage du câble USB-C, ouvert vers le bas
    z_usb = Z_CARTE + EP_PCB + 1.6
    moins.append(bloc(CARTE_X - USB_LARG / 2, LARGEUR - EP_PAROI - 1, EP_FOND - 1,
                      USB_LARG, EP_PAROI + 2, z_usb + USB_HAUT / 2 - EP_FOND + 1))
    grav_facade = grav + decor_facade()
    coque = fusion(coque, plus)
    coque = retrait(coque, moins)
    coque = retrait(coque, grav_facade + decor_parois())
    # incrustations de façade, pour une impression bicolore (AMS / changement de filament)
    incrust = None
    for g in grav_facade:
        incrust = g if incrust is None else incrust.union(g)
    incrust = incrust.intersect(ext)
    return coque, incrust


# ───────────────────────────── TRAPPE ─────────────────────────────

def profil_yz(points, xa, xb):
    """Prisme d'axe X défini par un profil (y, z)."""
    return cq.Workplane("YZ").workplane(offset=xa).polyline(points).close().extrude(xb - xa)


def cyl_x(y, z, d, xa, xb):
    return cq.Workplane("YZ").workplane(offset=xa).center(y, z).circle(d / 2).extrude(xb - xa)


AXE_Y = LARGEUR + CHARN_Y
AXE_Z = HAUTEUR - CHARN_Z


def charniere_coque():
    """Pattes de charnière (elles partent du plateau à l'impression) et montants latéraux de la trappe."""
    W, H = LARGEUR, HAUTEUR
    plus, moins = [], []
    for xa, xb in CHARN_PATTES:
        plus.append(profil_yz([(W - 0.5, H), (W + 8.5, H), (W + 8.5, H - 5.0), (W + 5.0, H - 8.5), (W - 0.5, H - 8.5)], xa, xb))
    moins.append(cyl_x(AXE_Y, AXE_Z, CHARN_D_AXE, CHARN_PATTES[0][0] - 1, CHARN_PATTES[-1][1] + 1))
    for x_int, sens in ((TRAPPE_X[0] - 0.6, -1), (TRAPPE_X[1] + 0.6, 1)):
        xa = x_int - 2.0 if sens < 0 else x_int
        plus.append(bloc(xa, W - 0.5, 8.0, 2.0, 6.0, H - 8.0))
        moins.append(cyl_x(W + VERROU_Y, VERROU_Z, 2.2, xa - 1, xa + 3))
    return plus, moins


def construire_trappe():
    """Capot des fils, modélisé fermé. S'imprime face extérieure contre le plateau, sans supports."""
    W, H, e = LARGEUR, HAUTEUR, TRAPPE_EP
    xa, xb = TRAPPE_X
    zb, zt = TRAPPE_Z
    y0, y1 = W + 0.5, W + TRAPPE_PROF
    # face extérieure, gravée d'abord (tête de mort de dessin animé et avertissement)
    t = bloc(xa, y1 - e, zb, xb - xa, e, zt - zb)
    pr = PROF_GRAVURE + 0.2

    def plan(x, z):
        return cq.Workplane(cq.Plane(origin=(x, y1 - PROF_GRAVURE, z), xDir=(-1, 0, 0), normal=(0, 1, 0)))
    tete = plan(132.0, 30.0).center(0, 3).circle(10.0).extrude(pr).union(plan(132.0, 30.0).center(0, -7).rect(12.0, 8.0).extrude(pr))
    for u in (-4.2, 4.2):
        tete = tete.cut(plan(132.0, 30.0).center(u, 3.5).circle(3.0).extrude(pr))
    tete = tete.cut(plan(132.0, 30.0).polyline([(0, 0.2), (-1.6, -3.0), (1.6, -3.0)]).close().extrude(pr))
    for u in (-3.0, 0.0, 3.0):
        tete = tete.cut(plan(132.0, 30.0).center(u, -9.0).rect(1.0, 4.5).extrude(pr))
    t = t.cut(tete)
    for txt, z in (("NE PAS", 39.5), ("OUVRIR !", 27.5)):
        t = t.cut(texte(txt, 10.5, (79.0, y1 - PROF_GRAVURE, z), (-1, 0, 0), (0, 1, 0), prof=pr))
    for z in (zb, zt - e):
        t = t.union(bloc(xa, y0, z, xb - xa, y1 - y0, e))               # dessus et dessous
    for x in (xa, xb - e):
        t = t.union(bloc(x, y0, zb, e, y1 - y0, zt - zb))               # joues
    for ca, cb in CHARN_CHARNONS:
        bras = profil_yz([(AXE_Y, zt - 0.1), (AXE_Y, H), (AXE_Y + CHARN_R, H), (AXE_Y + CHARN_R + (H - zt), zt)], ca, cb)
        t = t.union(bras).union(cyl_x(AXE_Y, AXE_Z, 2 * CHARN_R, ca, cb))
        t = t.cut(cyl_x(AXE_Y, AXE_Z, CHARN_D_AXE, ca - 1, cb + 1))
    # passage du câble USB : on peut recharger trappe fermée
    z_usb = Z_CARTE + EP_PCB + 1.6 + USB_HAUT / 2 + 2.5
    t = t.cut(bloc(CARTE_X - 10.0, y0 - 1, zb - 1, 20.0, TRAPPE_PROF + 2, z_usb - zb + 1))
    # bossages de fermeture (petits cylindres arrondis par un chanfrein)
    for x, sens in ((xa, -1), (xb, 1)):
        xa_b, xb_b = sorted((x, x + sens * 0.9))
        t = t.union(cyl_x(W + VERROU_Y, VERROU_Z, 2.0, xa_b, xb_b))
    return t


def trappe_ouverte(trappe, angle):
    return trappe.rotate((0, AXE_Y, AXE_Z), (1, AXE_Y, AXE_Z), angle)


# ───────────────────────────── FOND ─────────────────────────────

def berceau_carte():
    """Supports de la carte sur le fond (renvoie matière, perçages)."""
    plus, moins = [], []
    x0, x1, y0, y1 = CARTE_X0, CARTE_X0 + CARTE[0], CARTE_Y0, CARTE_Y1
    z_sup = Z_CARTE                 # appui sous le circuit
    z_guide = Z_CARTE + EP_PCB + 1.5
    if CARTE_TROUS:
        for dx, dy in CARTE_TROUS:
            plus.append(cyl(x0 + dx, y0 + dy, 4.0, EP_FOND, z_sup))
            # nervure vers l'extérieur de la carte : raidit la colonnette sans gêner les broches
            xn = x0 + dx - 5.0 if dx < CARTE[0] / 2 else x0 + dx
            plus.append(bloc(xn, y0 + dy - 1.5, EP_FOND, 5.0, 3.0, z_sup - EP_FOND))
            plus.append(cyl(x0 + dx, y0 + dy, CARTE_D_TETON, z_sup, z_sup + EP_PCB + 2.0))   # téton à écraser au fer
    else:
        for sx, xa in ((-1, x0), (1, x1)):
            for sy, ya in ((-1, y0), (1, y1)):
                # appui de 3 x 3 mm sous l'angle du circuit
                plus.append(bloc(xa if sx < 0 else xa - 3.0, ya if sy < 0 else ya - 3.0, EP_FOND, 3.0, 3.0, z_sup - EP_FOND))
                # guide latéral
                plus.append(bloc(xa - 2.0 - JEU if sx < 0 else xa + JEU, ya if sy < 0 else ya - 6.0, EP_FOND,
                                 2.0, 6.0, z_guide - EP_FOND))
            # butée du petit côté avant (antenne) ; à l'arrière, c'est la paroi qui arrête la carte
            plus.append(bloc(xa if sx < 0 else xa - 5.0, y0 - 2.0 - JEU, EP_FOND, 5.0, 2.0, z_guide - EP_FOND))
    return plus, moins


BAT_Z = EP_FOND + BATTERIE[2] + 0.6          # dessus des bossages de la bride de batterie
BAT_ENTRAXE = BATTERIE[0] + 2 * 1.6 + BOSSAGE_D + 0.4


def logement_batterie():
    bx, by = BATTERIE_ORIGINE
    dx, dy, _ = BATTERIE
    h = 7.0
    cadre = bloc(bx - 1.6, by - 1.6, EP_FOND, dx + 3.2, dy + 3.2, h).cut(bloc(bx, by, EP_FOND - 1, dx, dy, h + 2))
    cadre = cadre.cut(bloc(bx + dx - 10.0, by + dy - 1, EP_FOND - 1, 10.0, 4.0, h + 2))      # sortie des fils
    cadre = cadre.cut(bloc(bx + dx / 2 - 6, by - 3, EP_FOND - 1, 12.0, dy + 6, h + 2))        # prise des doigts
    plus, moins = [cadre], []
    for s in (-1, 1):
        xc = bx + dx / 2 + s * BAT_ENTRAXE / 2
        yc = by + dy * 0.3
        plus.append(cyl(xc, yc, BOSSAGE_D, EP_FOND, BAT_Z))
        moins.append(cyl(xc, yc, D_AVANT_TROU, EP_FOND + 1.0, BAT_Z + 1))
    return plus, moins


def construire_fond():
    fond = prisme_arrondi(0, 0, 0, LONGUEUR, LARGEUR, EP_FOND, RAYON_COIN).faces("<Z").edges().chamfer(1.0)
    interieur = cavite(jeu=JEU, z0=EP_FOND - 1, z1=EP_FOND + 20)
    plus, moins = [], []
    for x, y in PLOTS:
        plus.append(cyl(x, y, PLOT_D + 1.0, EP_FOND, EP_FOND + FOND_BOSSAGE).intersect(interieur))
        moins.append(cyl(x, y, D_TETE_M3, -1, LAMAGE_PROF))
        moins.append(cyl(x, y, D_PASSAGE_M3, LAMAGE_PROF + COUCHE, EP_FOND + FOND_BOSSAGE + 1))
    # rebord de centrage, par tronçons (libère les plots, le pilastre et la carte)
    e, t, h = EP_PAROI + JEU, 1.6, 3.0
    for xa, xb in ((22, 178),):
        plus.append(bloc(xa, e, EP_FOND, xb - xa, t, h))
    for xa, xb in ((22, 44), (66, 82), (118, 134), (156, 178)):
        plus.append(bloc(xa, LARGEUR - e - t, EP_FOND, xb - xa, t, h))
    for xa in (e, LONGUEUR - e - t):
        plus.append(bloc(xa, 22, EP_FOND, t, LARGEUR - 44, h))
    for f in (berceau_carte, logement_batterie):
        p, m = f()
        plus += p
        moins += m
    # logements de patins adhésifs et plaque signalétique gravée dessous
    for x, y in ((30, 24), (LONGUEUR - 30, 24), (30, LARGEUR - 24), (LONGUEUR - 30, LARGEUR - 24)):
        moins.append(cyl(x, y, 10.5, -1, 0.6))
    # (vu de dessous, le haut du texte est vers Y = 0)
    for txt, taille, y in (("SANG-FROID", 10.0, 38.0), ("MODÈLE SF-01  -  3,7 V  1800 mAh", 6.0, 50.0),
                           ("NE PAS OUVRIR", 7.0, 62.0)):
        moins.append(texte(txt, taille, (LONGUEUR / 2, y, PROF_GRAVURE), (1, 0, 0), (0, 0, -1),
                           prof=PROF_GRAVURE + 0.2))
    fond = fusion(fond, plus)
    return retrait(fond, moins)


# ───────────────────────────── DIFFUSEURS ─────────────────────────────

def construire_diffuseur_anneau():
    cx, cy = ANNEAU
    z0 = Z_FI - DIFF_EP
    d = cyl(cx, cy, ANNEAU_D_EXT, z0, Z_FI).cut(cyl(cx, cy, ANNEAU_D_INT, z0 - 1, Z_FI + 1))
    for i in range(12):
        x, y = polaire(cx, cy, ANNEAU_R_LED, 90 - 30 * i)
        dp = ANNEAU_FENETRE_D - 2 * DIFF_JEU
        d = d.union(cyl(x, y, dp, Z_FI, HAUTEUR))
        d = d.cut(cyl(x, y, dp - 1.8, z0 - 1, HAUTEUR - DIFF_PEAU))
    return d


def construire_diffuseur_barrette():
    cx, cy = BARRETTE
    x0, y0, x1, y1 = barrette_cadre()
    z0 = Z_FI - DIFF_EP
    lg, la = BARRETTE_FENETRE_LONG - 2 * DIFF_JEU, BARRETTE_FENETRE_LARG - 2 * DIFF_JEU
    d = bloc(x0 + 0.2, y0 + 0.2, z0, x1 - x0 - 0.4, y1 - y0 - 0.4, DIFF_EP)
    d = d.union(bloc(cx - lg / 2, cy - la / 2, Z_FI, lg, la, EP_FACADE))
    d = d.cut(bloc(cx - lg / 2 + 0.9, cy - la / 2 + 0.9, z0 - 1, lg - 1.8, la - 1.8, 1 + DIFF_EP + EP_FACADE - DIFF_PEAU))
    return d


# ───────────────────────────── GABARIT DE TEST ─────────────────────────────

def construire_gabarit():
    """Morceau de façade avec un exemplaire de chaque ajustement, à imprimer en 20 min avant la coque."""
    gx0, gy0, gdx = 70.0, 20.0, 88.0
    gy1 = LARGEUR
    piece = bloc(gx0, gy0, Z_FI, gdx, gy1 - gy0, EP_FACADE)
    piece = piece.union(bloc(gx0, gy1 - EP_PAROI, Z_FI - 16, gdx, EP_PAROI, 16))     # bout de paroi arrière
    plus, moins = [], []
    for f in (lambda: anneau(False), lambda: barrette(False), lambda: buzzer((84.0, 58.0))):
        p, m, _ = f()
        plus += p
        moins += m
    zs = (Z_FI - 5.0, Z_FI - 11.0)
    pil = bloc(PRISES_X_ARRIVEES - 6, gy1 - PRISE_LONG, Z_FI - 16, 12, PRISE_LONG - EP_PAROI + 0.5, 16)
    plus.append(pil)
    for z in zs:
        moins.append(bloc(PRISES_X_ARRIVEES - PRISE_SECTION / 2, gy1 - PRISE_LONG - 1, z - PRISE_SECTION / 2,
                          PRISE_SECTION, PRISE_LONG + 1 - PRISE_LEVRE, PRISE_SECTION))
        moins.append(cq.Workplane("XZ").workplane(offset=-(gy1 + 1)).center(PRISES_X_ARRIVEES, z)
                     .circle(PRISE_D_BROCHE / 2).extrude(PRISE_LEVRE + 2))
    moins.append(cyl(gx0 + 7, gy0 + 7, D_BOUTON, Z_FI - 1, HAUTEUR + 1))             # trou bouton / encodeur
    piece = fusion(piece, plus)
    piece = retrait(piece, moins)
    limite = bloc(gx0, gy0, 0, gdx, gy1 - gy0, HAUTEUR)
    return piece.intersect(limite)


# ───────────────────────────── EXPORT ─────────────────────────────

def a_plat_retourne(piece):
    """Retourne une pièce modélisée « en jeu » pour l'imprimer façade contre le plateau."""
    p = piece.rotate((0, 0, 0), (1, 0, 0), 180)
    bb = p.val().BoundingBox()
    return p.translate((-bb.xmin, -bb.ymin, -bb.zmin))


def au_plateau(piece):
    bb = piece.val().BoundingBox()
    return piece.translate((-bb.xmin, -bb.ymin, -bb.zmin))


def construire_tout():
    coque, incrust = construire_coque()
    return {
        "coque": coque,
        "incrustations_facade": incrust,
        "fond": construire_fond(),
        "diffuseur_anneau": construire_diffuseur_anneau(),
        "diffuseur_barrette": construire_diffuseur_barrette(),
        "bride_anneau": bride(2 * ANNEAU_R_BOSS),
        "bride_barrette": bride(barrette_y_bossages()[1] - barrette_y_bossages()[0]),
        "bride_batterie": bride(BAT_ENTRAXE),
        "trappe": construire_trappe(),
        "gabarit_test": construire_gabarit(),
    }


RETOURNEES = {"coque", "incrustations_facade", "gabarit_test"}


def exporter(pieces):
    stl, step = SORTIE / "stl", SORTIE / "step"
    stl.mkdir(exist_ok=True)
    step.mkdir(exist_ok=True)
    for nom, piece in pieces.items():
        if nom == "incrustations_facade":
            # même repère que la coque retournée, pour se superposer dans le trancheur
            bb = pieces["coque"].rotate((0, 0, 0), (1, 0, 0), 180).val().BoundingBox()
            pret = piece.rotate((0, 0, 0), (1, 0, 0), 180).translate((-bb.xmin, -bb.ymin, -bb.zmin))
        elif nom in RETOURNEES:
            pret = a_plat_retourne(piece)
        elif nom == "trappe":
            pret = au_plateau(piece.rotate((0, 0, 0), (1, 0, 0), -90))
        else:
            pret = au_plateau(piece)
        cq.exporters.export(pret, str(stl / f"{nom}.stl"), tolerance=0.02, angularTolerance=0.15)
        cq.exporters.export(pret, str(step / f"{nom}.step"))
        bb = pret.val().BoundingBox()
        print(f"{nom:22s} {bb.xlen:6.1f} x {bb.ylen:6.1f} x {bb.zlen:5.1f} mm   volume {pret.val().Volume() / 1000:6.1f} cm3")
    # assemblage en position de jeu (contrôle visuel, import en CAO)
    asm = cq.Assembly(name="sang_froid")
    couleurs = {"coque": (0.13, 0.13, 0.14), "fond": (0.13, 0.13, 0.14), "incrustations_facade": (1.0, 0.75, 0.0),
                "diffuseur_anneau": (0.95, 0.95, 0.95), "diffuseur_barrette": (0.95, 0.95, 0.95),
                "trappe": (0.85, 0.1, 0.1)}
    for nom, c in couleurs.items():
        asm.add(pieces[nom], name=nom, color=cq.Color(*c))
    asm.save(str(step / "assemblage.step"))


if __name__ == "__main__":
    exporter(construire_tout())
