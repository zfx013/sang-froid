// bombe3d.h : maquette 3D de la bombe, dessinée par un petit moteur de rendu maison
// (rotation, perspective, faces pleines ombrées) dans une image que LVGL affiche.
// Elle tourne toute seule et se fait pivoter au doigt. Inclus par interface.h.
#pragma once
#include <lvgl.h>
#include <math.h>

const int L3D = 400, H3D = 280;
struct {
  lv_draw_buf_t* tampon = nullptr;  // image RGB565, créée une fois pour toutes
  lv_obj_t* canvas = nullptr;       // nul quand la maquette n'est pas à l'écran
  float lacet = 0.6f, tangage = 0.8f;
  uint32_t image = 0, touche = 0;
  float sL = 0, cL = 1, sT = 0, cT = 1;
  float echelle = 680.0f;           // zoom de la perspective
  int decalY = -4;                  // décalage vertical de l'image
  bool anime = true;
} vue3d;

struct P3 { float x, y, z; };
struct P2 { int x, y; };

static uint16_t c565(uint32_t rvb, float k = 1.0f) {
  int r = (int)(((rvb >> 16) & 255) * k), v = (int)(((rvb >> 8) & 255) * k), b = (int)((rvb & 255) * k);
  r = r > 255 ? 255 : r; v = v > 255 ? 255 : v; b = b > 255 ? 255 : b;
  return (uint16_t)(((r & 0xF8) << 8) | ((v & 0xFC) << 3) | (b >> 3));
}
static inline uint16_t* ligne3d(int y) { return (uint16_t*)(vue3d.tampon->data + (uint32_t)y * vue3d.tampon->header.stride); }
static void trait3d(int x0, int x1, int y, uint16_t c) {  // segment horizontal, coupé aux bords
  if (y < 0 || y >= H3D) return;
  if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
  if (x0 < 0) x0 = 0;
  if (x1 >= L3D) x1 = L3D - 1;
  uint16_t* l = ligne3d(y);
  for (int x = x0; x <= x1; x++) l[x] = c;
}
static void triangle3d(P2 a, P2 b, P2 c, uint16_t coul) {
  if (a.y > b.y) { P2 t = a; a = b; b = t; }
  if (b.y > c.y) { P2 t = b; b = c; c = t; }
  if (a.y > b.y) { P2 t = a; a = b; b = t; }
  if (c.y == a.y) { trait3d(min(a.x, min(b.x, c.x)), max(a.x, max(b.x, c.x)), a.y, coul); return; }
  for (int y = a.y; y <= c.y; y++) {
    float xl = a.x + (float)(c.x - a.x) * (y - a.y) / (c.y - a.y);
    float xc = y < b.y ? a.x + (float)(b.x - a.x) * (y - a.y) / (b.y - a.y)
                       : (c.y == b.y ? b.x : b.x + (float)(c.x - b.x) * (y - b.y) / (c.y - b.y));
    trait3d((int)lroundf(xl), (int)lroundf(xc), y, coul);
  }
}
static void segment3d(P2 a, P2 b, uint16_t c, int epais = 1) {
  int dx = abs(b.x - a.x), dy = -abs(b.y - a.y), sx = a.x < b.x ? 1 : -1, sy = a.y < b.y ? 1 : -1, err = dx + dy;
  for (;;) {
    for (int e = 0; e < epais; e++) trait3d(a.x, a.x + epais - 1, a.y + e, c);
    if (a.x == b.x && a.y == b.y) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; a.x += sx; }
    if (e2 <= dx) { err += dx; a.y += sy; }
  }
}

static P3 tourner3d(P3 p) {  // lacet autour de l'axe vertical, puis bascule vers le spectateur
  float x = p.x * vue3d.cL + p.z * vue3d.sL, z = -p.x * vue3d.sL + p.z * vue3d.cL;
  return {x, p.y * vue3d.cT - z * vue3d.sT, p.y * vue3d.sT + z * vue3d.cT};
}
static const float DIST3D = 560.0f;
static P2 projeter3d(P3 p) {
  P3 r = tourner3d(p);
  float k = vue3d.echelle / (DIST3D - r.z);
  return {L3D / 2 + (int)lroundf(r.x * k), H3D / 2 + vue3d.decalY - (int)lroundf(r.y * k)};
}
// Une face regarde-t-elle le spectateur ? normale et centre dans le repère de la bombe.
static bool visible3d(P3 normale, P3 centre, float* lumiere = nullptr) {
  P3 n = tourner3d(normale), c = tourner3d(centre);
  if (lumiere) {
    float l = n.x * 0.25f + n.y * 0.75f + n.z * 0.61f;
    *lumiere = 0.45f + 0.55f * (l > 0 ? l : 0);
  }
  return n.x * (0 - c.x) + n.y * (0 - c.y) + n.z * (DIST3D - c.z) > 0;
}
// Disque posé sur un plan (u et v : les deux directions du plan).
static void disque3d(P3 c, float r, P3 u, P3 v, uint16_t coul) {
  P2 centre = projeter3d(c), avant = {0, 0}, premier = {0, 0};
  for (int i = 0; i <= 12; i++) {
    float a = i * 0.5236f, ca = cosf(a) * r, sa = sinf(a) * r;
    P2 p = projeter3d({c.x + u.x * ca + v.x * sa, c.y + u.y * ca + v.y * sa, c.z + u.z * ca + v.z * sa});
    if (i == 0) premier = p;
    else triangle3d(centre, avant, p, coul);
    avant = p;
  }
  (void)premier;
}

void dessinerBombe3d() {
  const float LX = 100, LY = 30, LZ = 52;  // demi-dimensions du boîtier
  const P3 X = {1, 0, 0}, Y = {0, 1, 0}, Z = {0, 0, 1};
  vue3d.sL = sinf(vue3d.lacet); vue3d.cL = cosf(vue3d.lacet);
  vue3d.sT = sinf(vue3d.tangage); vue3d.cT = cosf(vue3d.tangage);
  uint16_t fond = c565(0x0A0E14);
  for (int y = 0; y < H3D; y++) { uint16_t* l = ligne3d(y); for (int x = 0; x < L3D; x++) l[x] = fond; }

  // Boîtier : 6 faces, seules celles tournées vers nous sont peintes.
  static const int8_t FACE[6][4][3] = {
    {{-1, 1, -1}, {1, 1, -1}, {1, 1, 1}, {-1, 1, 1}},     {{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}},
    {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}},     {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1}},
    {{1, -1, -1}, {1, -1, 1}, {1, 1, 1}, {1, 1, -1}},     {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}}};
  static const int8_t NORMALE[6][3] = {{0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {1, 0, 0}, {-1, 0, 0}};
  bool vue[6];
  for (int f = 0; f < 6; f++) {
    P3 n = {(float)NORMALE[f][0], (float)NORMALE[f][1], (float)NORMALE[f][2]};
    float lum;
    vue[f] = visible3d(n, {n.x * LX, n.y * LY, n.z * LZ}, &lum);
    if (!vue[f]) continue;
    P2 q[4];
    for (int i = 0; i < 4; i++) q[i] = projeter3d({FACE[f][i][0] * LX, FACE[f][i][1] * LY, FACE[f][i][2] * LZ});
    uint16_t c = c565(f == 0 ? 0x3A4658 : 0x2B3545, lum);
    triangle3d(q[0], q[1], q[2], c);
    triangle3d(q[0], q[2], q[3], c);
    for (int i = 0; i < 4; i++) segment3d(q[i], q[(i + 1) % 4], c565(0x6B7C92));
  }

  if (vue[0]) {  // dessus : anneau, barrette, boutons, molette
    const float h = LY + 0.5f;
    disque3d({-55, h, 0}, 40, X, Z, c565(0x10151C));
    disque3d({-55, h, 0}, 26, X, Z, c565(0x3A4658));
    for (int i = 0; i < 12; i++) {
      float a = i * 0.5236f;
      disque3d({-55 + sinf(a) * 33, h + 0.5f, -cosf(a) * 33}, 4.5f, X, Z, c565(i == 2 ? 0xFFFFFF : i < 9 ? 0x22C55E : 0x1E2A22));
    }
    P2 b0 = projeter3d({8, h, -40}), b1 = projeter3d({94, h, -40}), b2 = projeter3d({94, h, -26}), b3 = projeter3d({8, h, -26});
    triangle3d(b0, b1, b2, c565(0x10151C));
    triangle3d(b0, b2, b3, c565(0x10151C));
    static const uint32_t LED[8] = {0xA855F7, 0x22C55E, 0xFACC15, 0x3B82F6, 0x26303C, 0x26303C, 0xEF4444, 0x5A1712};
    for (int i = 0; i < 8; i++) disque3d({14.0f + i * 10.6f, h + 0.5f, -33}, 4, X, Z, c565(LED[i]));
    static const float BX[5] = {14, 30, 46, 30, 76}, BZ[5] = {18, 4, 18, 32, 18};
    static const uint32_t BC[5] = {0xEF4444, 0x22C55E, 0x3B82F6, 0xFACC15, 0x05070A};
    for (int i = 0; i < 5; i++) {
      disque3d({BX[i], h, BZ[i]}, 8, X, Z, c565(0x10151C));
      disque3d({BX[i], h + 5, BZ[i]}, 6.5f, X, Z, c565(BC[i]));
    }
    disque3d({-55, h, 0}, 13, X, Z, c565(0x10151C));          // molette, au centre de l'anneau
    disque3d({-55, h + 12, 0}, 11, X, Z, c565(0xC8D2DE));
    disque3d({-55, h + 12.5f, -6}, 2.2f, X, Z, c565(0xFF4D3D));
  }
  if (vue[2]) {  // face avant : les 4 fils, départs en haut, arrivées en bas
    static const uint32_t FIL[4] = {0xEF4444, 0xF8FAFC, 0x05070A, 0xFACC15};
    for (int i = 0; i < 4; i++) {
      float x = -45.0f + i * 30;
      uint16_t c = c565(FIL[i]);
      disque3d({x, 14, LZ + 0.5f}, 6, X, Y, c565(0x10151C));
      disque3d({x, -14, LZ + 0.5f}, 6, X, Y, c565(0x10151C));
      P2 a = projeter3d({x, 14, LZ + 1}), m = projeter3d({x + 3, 0, LZ + 11}), b = projeter3d({x, -14, LZ + 1});
      segment3d(a, m, c, 3);
      segment3d(m, b, c, 3);
      disque3d({x, 14, LZ + 1}, 3.5f, X, Y, c);
      disque3d({x, -14, LZ + 1}, 3.5f, X, Y, c);
    }
  }
}

static void surGlisser3d(lv_event_t*) {
  lv_indev_t* doigt = lv_indev_active();
  if (!doigt) return;
  lv_point_t v;
  lv_indev_get_vect(doigt, &v);
  vue3d.lacet += v.x * 0.012f;
  vue3d.tangage = constrain(vue3d.tangage + v.y * 0.008f, 0.2f, 1.4f);
  vue3d.touche = millis();
}

lv_obj_t* creerBombe3d(lv_obj_t* parent, int x, int y) {
  if (!vue3d.tampon) vue3d.tampon = lv_draw_buf_create(L3D, H3D, LV_COLOR_FORMAT_RGB565, 0);
  if (!vue3d.tampon) return nullptr;
  vue3d.canvas = lv_canvas_create(parent);
  lv_canvas_set_draw_buf(vue3d.canvas, vue3d.tampon);
  lv_obj_set_pos(vue3d.canvas, x, y);
  lv_obj_add_flag(vue3d.canvas, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(vue3d.canvas, surGlisser3d, LV_EVENT_PRESSING, nullptr);
  vue3d.anime = true;
  vue3d.echelle = 680.0f;
  vue3d.decalY = -4;
  vue3d.lacet = 0.6f;
  vue3d.tangage = 0.8f;
  dessinerBombe3d();
  return vue3d.canvas;
}
// ---------------------------------------------------------------------------
// Les méchants : personnages en volumes simples (sphères, boîtes, pyramides), triés du plus loin
// au plus près puis peints avec un éclairage par facette. Reconstruits à chaque image pour animer
// la bouche et les sourcils.
// ---------------------------------------------------------------------------
enum : uint8_t { M_GILLES, M_ALU, M_KEVIN, M_MAMIE, M_PIGEON, NB_MECHANTS };
enum : uint8_t { HUMEUR_MAUVAISE, HUMEUR_HILARE, HUMEUR_FURIEUSE };
struct Facette { P3 a, b, c; uint32_t rvb; };
static const uint16_t MAX_FACETTES = 760;
static Facette maille[MAX_FACETTES];
static uint16_t nbFacettes = 0, ordreFacettes[MAX_FACETTES];
static float profondeur[MAX_FACETTES];

static void facette(P3 a, P3 b, P3 c, uint32_t rvb) {
  if (nbFacettes < MAX_FACETTES) maille[nbFacettes++] = {a, b, c, rvb};
}
static void quad3d(P3 a, P3 b, P3 c, P3 d, uint32_t rvb) { facette(a, b, c, rvb); facette(a, c, d, rvb); }
// Boîte centrée en c ; roulis = rotation autour de l'axe avant-arrière (pour les sourcils).
static void boite3d(P3 c, float lx, float ly, float lz, uint32_t rvb, float roulis = 0) {
  P3 v[8];
  float cr = cosf(roulis), sr = sinf(roulis);
  for (int i = 0; i < 8; i++) {
    float x = (i & 1 ? lx : -lx) / 2, y = (i & 2 ? ly : -ly) / 2, z = (i & 4 ? lz : -lz) / 2;
    v[i] = {c.x + x * cr - y * sr, c.y + x * sr + y * cr, c.z + z};
  }
  quad3d(v[0], v[1], v[3], v[2], rvb); quad3d(v[4], v[5], v[7], v[6], rvb);
  quad3d(v[0], v[1], v[5], v[4], rvb); quad3d(v[2], v[3], v[7], v[6], rvb);
  quad3d(v[0], v[2], v[6], v[4], rvb); quad3d(v[1], v[3], v[7], v[5], rvb);
}
static void sphere3d(P3 c, float rx, float ry, float rz, uint32_t rvb, int tranches = 10, int anneaux = 6) {
  for (int i = 0; i < anneaux; i++) {
    float p0 = -1.5708f + 3.1416f * i / anneaux, p1 = -1.5708f + 3.1416f * (i + 1) / anneaux;
    for (int j = 0; j < tranches; j++) {
      float a0 = 6.2832f * j / tranches, a1 = 6.2832f * (j + 1) / tranches;
      P3 q[4] = {{c.x + rx * cosf(p0) * sinf(a0), c.y + ry * sinf(p0), c.z + rz * cosf(p0) * cosf(a0)},
                 {c.x + rx * cosf(p0) * sinf(a1), c.y + ry * sinf(p0), c.z + rz * cosf(p0) * cosf(a1)},
                 {c.x + rx * cosf(p1) * sinf(a1), c.y + ry * sinf(p1), c.z + rz * cosf(p1) * cosf(a1)},
                 {c.x + rx * cosf(p1) * sinf(a0), c.y + ry * sinf(p1), c.z + rz * cosf(p1) * cosf(a0)}};
      quad3d(q[0], q[1], q[2], q[3], rvb);
    }
  }
}
// Pyramide à base carrée : pointe vers le haut (chapeau) ou vers l'avant (bec).
static void pyramide3d(P3 base, float demi, P3 pointe, uint32_t rvb, bool versAvant) {
  P3 b[4];
  for (int i = 0; i < 4; i++) {
    float u = (i == 0 || i == 3) ? -demi : demi, w = i < 2 ? -demi : demi;
    b[i] = versAvant ? P3{base.x + u, base.y + w, base.z} : P3{base.x + u, base.y, base.z + w};
  }
  for (int i = 0; i < 4; i++) facette(b[i], b[(i + 1) % 4], pointe, rvb);
  quad3d(b[0], b[1], b[2], b[3], rvb);
}

static void construireMechant(uint8_t qui, uint8_t humeur, bool boucheOuverte) {
  static const uint32_t PEAU[NB_MECHANTS] = {0xE8B08A, 0xF0C8A0, 0xF2C9A5, 0xEBC3A4, 0x7C8A9E};
  static const uint32_t HABIT[NB_MECHANTS] = {0xFFE100, 0x3F5F3A, 0x2563EB, 0xE879A8, 0x9AA5B5};
  const uint32_t peau = PEAU[qui], blanc = 0xFFFFFF, noir = 0x0A0A0A;
  nbFacettes = 0;
  boite3d({0, -110, 0}, 176, 60, 84, HABIT[qui]);                          // épaules
  boite3d({0, -70, 0}, 46, 24, 46, qui == M_PIGEON ? 0x6D4AA8 : peau);     // cou
  sphere3d({0, 0, 0}, 56, 62, 54, peau);                                   // tête
  float sourcil = humeur == HUMEUR_FURIEUSE ? 0.65f : humeur == HUMEUR_HILARE ? -0.25f : 0.4f;
  float ecart = qui == M_PIGEON ? 30 : 22;
  for (int s = -1; s <= 1; s += 2) {
    float loucherie = qui == M_ALU ? (s < 0 ? -5.0f : 4.0f) : 0;           // Tonton Alu a un œil qui part
    if (qui == M_MAMIE) boite3d({s * ecart, 12, 49}, 30, 28, 4, 0x1F2937); // monture des lunettes
    boite3d({s * ecart, 12, 52}, 18, qui == M_ALU ? 22 : 16, 6, qui == M_PIGEON ? 0xF59E0B : blanc);
    boite3d({s * ecart + loucherie, 11, 56}, 7, 8, 4, noir);
    boite3d({s * ecart, 29, 54}, 26, 6, 6, qui == M_MAMIE ? 0xC9CED6 : 0x2A1A0E, s * sourcil);
  }
  if (qui == M_PIGEON) {
    pyramide3d({0, -6, 50}, 14, {0, -14, 108}, 0xF59E0B, true);            // bec
    if (boucheOuverte) pyramide3d({0, -18, 50}, 11, {0, -40, 98}, 0xD97706, true);
  } else {
    boite3d({0, -6, 57}, 12, 16, 10, 0xC98F6E);                            // nez
    float largeur = humeur == HUMEUR_HILARE ? 46 : 34, hauteur = boucheOuverte ? (humeur == HUMEUR_HILARE ? 28 : 16) : 6;
    boite3d({0, -30, 51}, largeur, hauteur, 6, qui == M_MAMIE ? 0xB91C4B : 0x2A0508);
    if (boucheOuverte && qui == M_KEVIN) boite3d({0, -24, 54}, 28, 5, 3, 0xDDE3EA);  // bagues
  }
  switch (qui) {
    case M_GILLES:  // gilet jaune à bandes, casquette plate, moustache
      boite3d({0, -98, 43}, 178, 8, 4, 0xC8D0D8);
      boite3d({0, -122, 43}, 178, 8, 4, 0xC8D0D8);
      boite3d({0, -19, 56}, 52, 11, 8, 0x5A3A1A);
      boite3d({0, 58, 0}, 108, 16, 104, 0x30363F);
      boite3d({0, 52, 58}, 72, 6, 30, 0x30363F);
      break;
    case M_ALU:  // chapeau pointu en papier d'aluminium
      pyramide3d({0, 44, 0}, 54, {0, 132, 0}, 0xC9D2DB, false);
      break;
    case M_KEVIN:  // casquette à l'envers, boutons
      boite3d({0, 56, 0}, 114, 24, 110, 0xDC2626);
      boite3d({0, 48, -66}, 72, 6, 38, 0xDC2626);
      boite3d({-34, -14, 44}, 5, 5, 4, 0xDC2626);
      boite3d({36, -4, 42}, 5, 5, 4, 0xDC2626);
      break;
    case M_MAMIE:  // permanente grise et chignon
      sphere3d({0, 26, -14}, 60, 52, 52, 0xC9CED6, 8, 5);
      sphere3d({0, 84, -12}, 24, 22, 24, 0xC9CED6, 8, 4);
      break;
    default:  // le pigeon : crête de plumes
      pyramide3d({0, 52, -6}, 16, {0, 86, -22}, 0x5F6B7D, false);
      break;
  }
}

static int comparerFacettes(const void* a, const void* b) {
  float d = profondeur[*(const uint16_t*)a] - profondeur[*(const uint16_t*)b];
  return d < 0 ? -1 : d > 0 ? 1 : 0;
}
// Dessine le méchant dans l'image 3D. Il tourne la tête de gauche à droite et parle.
void dessinerMechant3d(uint8_t qui, uint8_t humeur, bool parle, uint32_t t) {
  static P2 projete[MAX_FACETTES][3];
  static float lumiere[MAX_FACETTES];
  vue3d.echelle = 700.0f;
  vue3d.decalY = 14 + (humeur == HUMEUR_HILARE ? (int)(4 * sinf(t / 55.0f)) : 0);  // il se marre : il est secoué
  vue3d.lacet = 0.5f * sinf(t / 800.0f) + (humeur == HUMEUR_FURIEUSE ? 0.06f * sinf(t / 40.0f) : 0);
  vue3d.tangage = 0.1f + 0.05f * sinf(t / 1300.0f);
  vue3d.sL = sinf(vue3d.lacet); vue3d.cL = cosf(vue3d.lacet);
  vue3d.sT = sinf(vue3d.tangage); vue3d.cT = cosf(vue3d.tangage);
  construireMechant(qui, humeur, parle && (t / 130) % 2);
  uint16_t fond = c565(0x1A0B2E);
  for (int y = 0; y < H3D; y++) { uint16_t* l = ligne3d(y); for (int x = 0; x < L3D; x++) l[x] = (y & 3) == 3 ? c565(0x150925) : fond; }
  for (uint16_t i = 0; i < nbFacettes; i++) {
    P3 a = tourner3d(maille[i].a), b = tourner3d(maille[i].b), c = tourner3d(maille[i].c);
    P3 u = {b.x - a.x, b.y - a.y, b.z - a.z}, v = {c.x - a.x, c.y - a.y, c.z - a.z};
    P3 n = {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
    float norme = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
    if (norme < 0.001f) norme = 0.001f;
    if (n.z < 0) norme = -norme;  // la facette est éclairée du côté où on la voit
    float l = (n.x * 0.3f + n.y * 0.6f + n.z * 0.74f) / norme;
    lumiere[i] = 0.5f + 0.5f * (l > 0 ? l : 0);
    profondeur[i] = (a.z + b.z + c.z) / 3;
    ordreFacettes[i] = i;
    float ka = vue3d.echelle / (DIST3D - a.z), kb = vue3d.echelle / (DIST3D - b.z), kc = vue3d.echelle / (DIST3D - c.z);
    projete[i][0] = {L3D / 2 + (int)lroundf(a.x * ka), H3D / 2 + vue3d.decalY - (int)lroundf(a.y * ka)};
    projete[i][1] = {L3D / 2 + (int)lroundf(b.x * kb), H3D / 2 + vue3d.decalY - (int)lroundf(b.y * kb)};
    projete[i][2] = {L3D / 2 + (int)lroundf(c.x * kc), H3D / 2 + vue3d.decalY - (int)lroundf(c.y * kc)};
  }
  qsort(ordreFacettes, nbFacettes, sizeof(uint16_t), comparerFacettes);
  for (uint16_t k = 0; k < nbFacettes; k++) {
    uint16_t i = ordreFacettes[k];
    triangle3d(projete[i][0], projete[i][1], projete[i][2], c565(maille[i].rvb, lumiere[i]));
  }
}
// Crée l'image 3D pour l'appel visio (elle partage son tampon avec la maquette de la bombe).
lv_obj_t* creerMechant3d(lv_obj_t* parent, int x, int y) {
  if (!vue3d.tampon) vue3d.tampon = lv_draw_buf_create(L3D, H3D, LV_COLOR_FORMAT_RGB565, 0);
  if (!vue3d.tampon) return nullptr;
  lv_obj_t* canvas = lv_canvas_create(parent);
  lv_canvas_set_draw_buf(canvas, vue3d.tampon);
  lv_obj_set_pos(canvas, x, y);
  return canvas;
}

// À appeler à chaque tour de boucle : fait tourner la maquette quand on ne la touche pas.
void animerBombe3d(uint32_t t) {
  if (!vue3d.canvas || !vue3d.anime || t - vue3d.image < 45) return;
  vue3d.image = t;
  if (t - vue3d.touche > 1500) vue3d.lacet += 0.014f;
  dessinerBombe3d();
  lv_obj_invalidate(vue3d.canvas);
}
