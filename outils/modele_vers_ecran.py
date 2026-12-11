#!/usr/bin/env python3
"""Convertit le modèle allégé de la bombe (OBJ) en tableau C pour la tablette.

  python3 outils/modele_vers_ecran.py
lit  boitier/bombe_lowpoly/bombe_lowpoly.obj
écrit SangFroidEcran/bombe_modele.h

Chaque pièce (bâton, bouton, LED...) est convexe : ses faces sont réorientées vers l'extérieur,
ce qui permet à la tablette d'ignorer les faces de dos au lieu de tout trier triangle par triangle.
"""
import collections, os
ICI = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(ICI, "..", "boitier", "bombe_lowpoly", "bombe_lowpoly.obj")
SORTIE = os.path.join(ICI, "..", "SangFroidEcran", "bombe_modele.h")
ECHELLE = 0.95                     # unités de l'écran par millimètre
CENTRE = (107.5, 48.73, 23.7)      # milieu du modèle, en mm

# Couleur de chaque pièce. Les LED montrent un état d'exemple (minuteur vert, barrette bariolée).
BARRETTE = [0xA855F7, 0x22C55E, 0xFACC15, 0x3B82F6, 0x26303C, 0x26303C, 0xEF4444, 0x5A1712]
def couleur(nom):
    fixe = {"dynamite": 0xC62828, "detonateur": 0x66717F, "sangle": 0x2C323C, "trappe": 0xA51D1D,
            "bouton_vert": 0x22C55E, "bouton_rouge": 0xEF4444, "bouton_bleu": 0x3B82F6,
            "bouton_jaune": 0xFACC15, "bouton_noir": 0x05070A, "molette": 0xC8D2DE,
            "buzzer": 0x10151C, "micro": 0x10151C}
    if nom in fixe: return fixe[nom]
    if nom.startswith("anneau_led_"):
        i = int(nom[-2:]); return 0xFFFFFF if i == 2 else 0x22C55E if i < 9 else 0x1E2A22
    if nom.startswith("barrette_led_"): return BARRETTE[int(nom[-1]) - 1]
    raise SystemExit("pièce inconnue : " + nom)
# Ordre de peinture : les bâtons, puis sangles et détonateur, puis tout ce qui est posé dessus.
def couche(nom): return 0 if nom == "dynamite" else 1 if nom in ("sangle", "detonateur") else 2

S, T, piece = [], [], None
for ligne in open(SOURCE, encoding="utf-8"):
    p = ligne.split()
    if not p: continue
    if p[0] == "v": S.append(tuple(float(x) for x in p[1:4]))
    elif p[0] == "g": piece = p[1]
    elif p[0] == "f": T.append((piece, [int(x.split("/")[0]) - 1 for x in p[1:4]]))

parent = list(range(len(S)))
def racine(a):
    while parent[a] != a: parent[a] = parent[parent[a]]; a = parent[a]
    return a
for _, t in T:
    parent[racine(t[0])] = racine(t[1]); parent[racine(t[1])] = racine(t[2])
pieces = collections.OrderedDict()
for nom, t in T: pieces.setdefault((nom, racine(t[0])), []).append(t)

def normale(t):
    a, b, c = (S[i] for i in t)
    u = [b[k] - a[k] for k in range(3)]; v = [c[k] - a[k] for k in range(3)]
    return [u[1]*v[2] - u[2]*v[1], u[2]*v[0] - u[0]*v[2], u[0]*v[1] - u[1]*v[0]]

triangles, table = [], []
for (nom, _), ts in pieces.items():
    pts = [S[i] for i in sorted({i for t in ts for i in t})]
    centre = [sum(p[k] for p in pts) / len(pts) for k in range(3)]
    debut = len(triangles)
    for t in ts:
        n = normale(t)
        if nom == "sangle" and abs(n[0]) > 0.9 * (n[0]**2 + n[1]**2 + n[2]**2) ** 0.5:
            continue               # flancs de la sangle retirés : ils masqueraient le bout des bâtons
        milieu = [sum(S[i][k] for i in t) / 3 - centre[k] for k in range(3)]
        vers = sum(n[k] * milieu[k] for k in range(3))
        if abs(vers) < 1e-6: vers = n[2]          # pièce plate : face vers le haut
        triangles.append(t if vers > 0 else [t[0], t[2], t[1]])
    table.append((debut, len(triangles) - debut, couche(nom), couleur(nom), centre, nom))

def ecran(p):  # mm (X longueur, Y profondeur, Z haut) -> écran (x droite, y haut, z vers le joueur)
    return ((p[0] - CENTRE[0]) * ECHELLE, (p[2] - CENTRE[2]) * ECHELLE, -(p[1] - CENTRE[1]) * ECHELLE)

with open(SORTIE, "w", encoding="utf-8") as f:
    f.write("// bombe_modele.h : le vrai boîtier de la bombe, version allégée. FICHIER GÉNÉRÉ, ne pas modifier :\n")
    f.write("// relancer outils/modele_vers_ecran.py après un changement de boitier/bombe_lowpoly/bombe_lowpoly.obj.\n")
    f.write("#pragma once\n#include <stdint.h>\n\n")
    f.write(f"const uint16_t NB_SOMMETS_BOMBE = {len(S)}, NB_TRIANGLES_BOMBE = {len(triangles)};\nconst uint8_t NB_PIECES_BOMBE = {len(table)};\n")
    f.write("static const float SOMMET_BOMBE[NB_SOMMETS_BOMBE][3] = {\n")
    for p in S: f.write("  {%.1f, %.1f, %.1f},\n" % ecran(p))
    f.write("};\nstatic const uint16_t TRIANGLE_BOMBE[NB_TRIANGLES_BOMBE][3] = {\n")
    for t in triangles: f.write("  {%d, %d, %d},\n" % tuple(t))
    f.write("};\nstruct PieceBombe { uint16_t debut, nb; uint8_t couche; uint32_t rvb; float x, y, z; };\n")
    f.write("static const PieceBombe PIECE_BOMBE[NB_PIECES_BOMBE] = {\n")
    for debut, nb, c, rvb, centre, nom in table:
        f.write("  {%d, %d, %d, 0x%06X, %.1f, %.1f, %.1f},  // %s\n" % ((debut, nb, c, rvb) + ecran(centre) + (nom,)))
    f.write("};\n")
print(len(S), "sommets,", len(triangles), "triangles,", len(table), "pièces ->", os.path.normpath(SORTIE))
