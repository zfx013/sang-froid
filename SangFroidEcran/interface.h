// interface.h : tous les écrans de l'expert, dessinés avec LVGL.
// Les fonctions de rappel ne font que noter ce qui est demandé (écran, page, choix) ;
// l'écran est reconstruit ensuite, dans rafraichirInterface(), appelée par la boucle principale.
#pragma once
#include <lvgl.h>
#include "etat.h"

LV_FONT_DECLARE(police_16)
LV_FONT_DECLARE(police_20)
LV_FONT_DECLARE(police_20g)
LV_FONT_DECLARE(police_26g)
LV_FONT_DECLARE(police_36g)
LV_FONT_DECLARE(police_64g)
LV_FONT_DECLARE(emoji_170)
#define P16 (&police_16)
#define P20 (&police_20)
#define P20G (&police_20g)
#define P26G (&police_26g)
#define P36G (&police_36g)
#define P64G (&police_64g)

// --- Palette ---
const uint32_t FOND = 0x0A0E14, PANNEAU = 0x151B24, PANNEAU2 = 0x1F2835, TRAIT = 0x2F3B4B;
const uint32_t ENCRE = 0xF2F5F8, DISCRET = 0x93A1B3, SOMBRE = 0x0A0E14;
const uint32_t CHAUD = 0xFF4D3D, FROID = 0x38BDF8, OR = 0xFFC53D, VERT_OK = 0x34D399;
const uint32_t TEINTE[NB_COULEURS] = {0xEF4444, 0x22C55E, 0x3B82F6, 0xFACC15, 0xA855F7, 0xF8FAFC};
const uint32_t ENCRE_SUR[NB_COULEURS] = {0xFFFFFF, 0x06240F, 0xFFFFFF, 0x2A1F00, 0xFFFFFF, 0x0A0E14};
const uint32_t TEINTE_FIL[NB_FILS] = {0xEF4444, 0xF8FAFC, 0x05070A, 0xFACC15};
const uint32_t ENCRE_FIL[NB_FILS] = {0xFFFFFF, 0x0A0E14, 0xFFFFFF, 0x2A1F00};
const char* const NOM_FIL_COURT[NB_FILS] = {"ROUGE", "BLANC", "NOIR", "JAUNE"};
const char* const TITRE_DEPART[NB_DEPARTS] = {"EN ORDRE", "MÉLANGÉ", "EN VRAC"};
const char* const DETAIL_DEPART[NB_DEPARTS] = {"les 4 sur leur couleur", "1 à 3 sur leur couleur", "aucun sur sa couleur"};
const char* const TEXTE_ACTION[NB_ACTIONS] = {"Appuie sur le bouton NOIR", "Appuie sur la molette", "Fais un grand bruit", "Ne touche à rien"};

#include "bombe3d.h"

// --- Navigation ---
enum Ecran : uint8_t { E_ACCUEIL, E_MODES, E_BRIEFING, E_JEU, E_FIN, E_TUTO, E_REGLAGES, E_SCORES, E_NOMS, E_AUCUN = 255 };
enum PageJeu : uint8_t { PG_BOMBE, PG_BOUTONS, PG_FILS, PG_COFFRE, PG_ALERTES, NB_PAGES_JEU };
const char* const NOM_ECRAN[] = {"ACCUEIL", "MODES", "BRIEFING", "JEU", "FIN", "TUTO", "REGLAGES", "SCORES", "NOMS"};
Ecran ecran = E_AUCUN, ecranDemande = E_ACCUEIL;
uint8_t pageJeu = PG_BOMBE, pageTuto = 0;
const uint8_t NB_PAGES_TUTO = 6;
bool pageARefaire = false, confirmerAbandon = false;
uint8_t selTemoin[NB_MODULES] = {255, 255, 255}, selSerie = 255, selDepart = 255;  // choix du manuel guidé
uint8_t etatBriefing = 0;  // 0 = prêt, 1 = armement en cours, 2 = la bombe n'a pas répondu

// Objets à mettre à jour sans tout reconstruire (remis à zéro à chaque changement d'écran).
struct {
  lv_obj_t *statut, *statutTexte, *boutonArmer, *texteArmer;
  lv_obj_t *temps, *erreur[MAX_ERREURS], *alerte, *jauge, *jaugeTexte, *nav[NB_PAGES_JEU], *navEtat[NB_PAGES_JEU];
  lv_obj_t *zone, *voile, *voileTitre, *voileTexte, *voileBarre, *abandon;
  lv_obj_t *valeurDuree, *champ[2], *clavier;
  lv_obj_t *panne, *panneTitre, *panneTexte, *panneBarre, *bande[6];
  lv_obj_t *alertePanneau, *alerteTitre, *alerteTexte, *alerteBarre;
  lv_obj_t *pirate, *pirateBarre, *verrou[5], *trans, *transTexte, *avatar, *direct, *raccrocher, *raccrocherTexte;
} ui;

// SMS de KELVIN : le n° 0 s'affiche en haut de l'écran, les autres servent au spam.
const uint8_t NB_NOTIFS = 10;
struct Notif {
  lv_obj_t *obj, *texte;
  int16_t x0, y0;
  bool visible;
  uint32_t fin;
};
Notif notif[NB_NOTIFS] = {};

// ---------------------------------------------------------------------------
// Briques de base
// ---------------------------------------------------------------------------
lv_obj_t* boite(lv_obj_t* parent, int x, int y, int l, int h, uint32_t fond, int rayon = 14) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, l, h);
  lv_obj_set_style_bg_color(o, lv_color_hex(fond), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(o, rayon, 0);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}
void bordure(lv_obj_t* o, uint32_t couleur, int epaisseur = 2) {
  lv_obj_set_style_border_color(o, lv_color_hex(couleur), 0);
  lv_obj_set_style_border_width(o, epaisseur, 0);
  lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0);
}
lv_obj_t* texte(lv_obj_t* parent, const lv_font_t* police, uint32_t couleur, const char* s) {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, police, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(couleur), 0);
  lv_label_set_text(l, s);
  return l;
}
lv_obj_t* texteA(lv_obj_t* parent, int x, int y, const lv_font_t* police, uint32_t couleur, const char* s) {
  lv_obj_t* l = texte(parent, police, couleur, s);
  lv_obj_set_pos(l, x, y);
  return l;
}
// Texte sur plusieurs lignes, dans une largeur donnée.
lv_obj_t* paragraphe(lv_obj_t* parent, int x, int y, int largeur, const lv_font_t* police, uint32_t couleur, const char* s) {
  lv_obj_t* l = texteA(parent, x, y, police, couleur, s);
  lv_obj_set_width(l, largeur);
  lv_obj_set_style_text_line_space(l, 4, 0);
  return l;
}
lv_obj_t* bouton(lv_obj_t* parent, int x, int y, int l, int h, const char* s, const lv_font_t* police, uint32_t fond, uint32_t encre,
                 lv_event_cb_t rappel, intptr_t donnee = 0) {
  lv_obj_t* b = boite(parent, x, y, l, h, fond);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(b, lv_color_darken(lv_color_hex(fond), 70), LV_STATE_PRESSED);
  lv_obj_set_style_opa(b, LV_OPA_40, LV_STATE_DISABLED);
  if (rappel) lv_obj_add_event_cb(b, rappel, LV_EVENT_CLICKED, (void*)donnee);
  if (s) lv_obj_center(texte(b, police, encre, s));
  return b;
}
// Étiquette pleine à la couleur d'un voyant, avec son nom.
lv_obj_t* pastille(lv_obj_t* parent, int x, int y, int l, int h, uint8_t couleur, const lv_font_t* police = P16, const char* s = nullptr) {
  lv_obj_t* p = boite(parent, x, y, l, h, TEINTE[couleur], 10);
  lv_obj_center(texte(p, police, ENCRE_SUR[couleur], s ? s : NOM_COULEUR[couleur]));
  return p;
}
// Étiquette à la couleur d'un fil ; un fil "AUCUN" est dessiné barré.
lv_obj_t* pastilleFil(lv_obj_t* parent, int x, int y, int l, int h, uint8_t fil, bool avecNom) {
  if (fil == AUCUN) {
    lv_obj_t* p = boite(parent, x, y, l, h, PANNEAU, 8);
    bordure(p, DISCRET, 2);
    lv_obj_center(texte(p, avecNom ? P16 : P16, DISCRET, avecNom ? "DÉBRANCHÉ" : LV_SYMBOL_CLOSE));
    return p;
  }
  lv_obj_t* p = boite(parent, x, y, l, h, TEINTE_FIL[fil], 8);
  if (fil == F_NOIR) bordure(p, DISCRET, 2);
  if (avecNom) lv_obj_center(texte(p, P16, ENCRE_FIL[fil], NOM_FIL_COURT[fil]));
  return p;
}

lv_obj_t* nouvelEcran(uint32_t fond = FOND, uint32_t fondBas = FOND) {
  memset(&ui, 0, sizeof(ui));
  vue3d.canvas = nullptr;
  ecranRetourne = false;
  memset(notif, 0, sizeof(notif));
  lv_obj_t* scr = lv_obj_create(NULL);
  lv_obj_remove_style_all(scr);
  lv_obj_set_style_bg_color(scr, lv_color_hex(fond), 0);
  lv_obj_set_style_bg_grad_color(scr, lv_color_hex(fondBas), 0);
  lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_VER, 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
  return scr;
}

// --- Rappels ---
static void surAller(lv_event_t* e) { ecranDemande = (Ecran)(intptr_t)lv_event_get_user_data(e); }
static void surMode(lv_event_t* e) {
  modeChoisi = (uint8_t)(intptr_t)lv_event_get_user_data(e);
  sauverReglages();
  ecranDemande = E_NOMS;
}
static void surArmer(lv_event_t*) {
  if (!bombe.liaison) return;
  envoyerCommande(CMD_ARMER);
  etatBriefing = 1;
}
static void surPage(lv_event_t* e) {
  pageJeu = (uint8_t)(intptr_t)lv_event_get_user_data(e);
  pageARefaire = true;
  dernierToucher = millis();
}
static void surChoix(lv_event_t* e) {  // manuel guidé : type de question * 16 + réponse
  uint8_t v = (uint8_t)(intptr_t)lv_event_get_user_data(e), type = v >> 4, rep = v & 15;
  if (type == 0 && pageJeu >= PG_BOUTONS && pageJeu <= PG_COFFRE) selTemoin[pageJeu - PG_BOUTONS] = rep;
  else if (type == 1) selSerie = rep;
  else if (type == 2) selDepart = rep;
  pageARefaire = true;
  dernierToucher = millis();
}
static void surTuto(lv_event_t* e) {
  int sens = (int)(intptr_t)lv_event_get_user_data(e);
  pageTuto = (uint8_t)constrain((int)pageTuto + sens, 0, NB_PAGES_TUTO - 1);
  ecranDemande = E_TUTO;
}
static void surAbandon(lv_event_t* e) {
  int v = (int)(intptr_t)lv_event_get_user_data(e);  // 0 = demander, 1 = oui, 2 = non
  if (v == 1) envoyerCommande(CMD_ARRETER);
  confirmerAbandon = v == 0;
  pageARefaire = true;
  dernierToucher = millis();
}
static void surVoile(lv_event_t*) {  // écran en veille ou batterie à plat
  uint32_t t = millis();
  if (batterie < SEUIL_PLAT) {
    batterie += GAIN_TAPE;
  } else {
    batterie -= COUT_REVEIL;
    if (batterie < 0) batterie = 0;
    allume = batterie >= SEUIL_PLAT;
  }
  dernierToucher = t;
}
static void surVeille(lv_event_t*) {
  if (modes[modeChoisi].batterie) allume = false;
}

// Bandeau du haut des écrans secondaires : retour + titre.
void enTete(lv_obj_t* scr, const char* titre, Ecran retour = E_ACCUEIL) {
  bouton(scr, 16, 14, 150, 52, LV_SYMBOL_LEFT "  Retour", P20G, PANNEAU2, ENCRE, surAller, retour);
  bool longTitre = strlen(titre) > 19;  // le titre se centre dans la place laissée par le bouton
  lv_obj_t* t = texte(scr, longTitre ? P26G : P36G, ENCRE, titre);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 83, longTitre ? 24 : 18);
}

// Dessin de la barrette de 8 voyants avec ses légendes (tutoriel et aide-mémoire).
void schemaBarrette(lv_obj_t* parent, int x, int y) {
  const uint8_t demo[4] = {VIOLET, VERT, JAUNE, BLEU};
  const char* const marque[4] = {"1", "2", "3", "S"};
  const char* const legende[4] = {"Boutons", "Fils", "Coffre", "Spécial"};
  const int pas = 72;
  texteA(parent, x + 6, y, P16, DISCRET, "VOYANTS DE LA BOMBE");
  lv_obj_t* support = boite(parent, x, y + 26, 8 * pas + 10, 70, 0x05070A, 14);
  bordure(support, TRAIT, 2);
  for (uint8_t i = 0; i < 8; i++) {
    uint32_t c = i < 4 ? TEINTE[demo[i]] : i >= 6 ? 0x5A1712 : 0x1A212B;
    lv_obj_t* led = boite(support, 16 + i * pas, 11, 48, 48, c, 24);
    if (i < 4) {
      lv_obj_set_style_shadow_color(led, lv_color_hex(c), 0);
      lv_obj_set_style_shadow_width(led, 18, 0);
      lv_obj_set_style_shadow_opa(led, LV_OPA_60, 0);
      lv_obj_center(texte(led, P20G, ENCRE_SUR[demo[i]], marque[i]));
      lv_obj_t* l = texteA(parent, x + 16 + i * pas - 16, y + 104, P16, i == 3 ? OR : ENCRE, legende[i]);
      lv_obj_set_width(l, 80);
      lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    } else if (i >= 6) {
      lv_obj_center(texte(led, P16, 0xFF8A80, LV_SYMBOL_CLOSE));
    }
  }
  lv_obj_t* l = texteA(parent, x + 16 + 6 * pas - 10, y + 104, P16, CHAUD, "Erreurs");
  lv_obj_set_width(l, pas + 68);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
}

// ---------------------------------------------------------------------------
// Accueil
// ---------------------------------------------------------------------------
static void tournerArc(void* o, int32_t v) { lv_arc_set_rotation((lv_obj_t*)o, v); }

void construireAccueil() {
  lv_obj_t* scr = nouvelEcran();
  for (uint8_t i = 0; i < 2; i++) {
    int d = i ? 268 : 336;
    lv_obj_t* a = lv_arc_create(scr);
    lv_obj_remove_style(a, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(a, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(a, d, d);
    lv_obj_set_pos(a, 235 - d / 2, 200 - d / 2);
    lv_arc_set_bg_angles(a, 0, 360);
    lv_arc_set_angles(a, 0, i ? 80 : 120);
    lv_obj_set_style_arc_width(a, 3, LV_PART_MAIN);
    lv_obj_set_style_arc_color(a, lv_color_hex(TRAIT), LV_PART_MAIN);
    lv_obj_set_style_arc_width(a, 9, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(a, lv_color_hex(i ? FROID : CHAUD), LV_PART_INDICATOR);
    lv_anim_t an;
    lv_anim_init(&an);
    lv_anim_set_var(&an, a);
    lv_anim_set_exec_cb(&an, tournerArc);
    lv_anim_set_values(&an, i ? 360 : 0, i ? 0 : 360);
    lv_anim_set_duration(&an, i ? 11000 : 7000);
    lv_anim_set_repeat_count(&an, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&an);
  }
  lv_obj_align(texte(scr, P64G, CHAUD, "SANG"), LV_ALIGN_CENTER, -165, -76);
  lv_obj_align(texte(scr, P64G, FROID, "FROID"), LV_ALIGN_CENTER, -165, -6);
  lv_obj_align(texte(scr, P16, DISCRET, "Désamorçage coopératif · 2 joueurs"), LV_ALIGN_TOP_MID, -165, 388);

  ui.statut = boite(scr, 85, 424, 300, 38, PANNEAU, 19);
  ui.statutTexte = texte(ui.statut, P16, DISCRET, "");
  lv_obj_center(ui.statutTexte);

  bouton(scr, 470, 34, 300, 112, LV_SYMBOL_PLAY "   JOUER", P36G, CHAUD, 0xFFFFFF, surAller, E_MODES);
  bouton(scr, 470, 166, 300, 80, "COMMENT JOUER", P20G, PANNEAU2, ENCRE, surAller, E_TUTO);
  bouton(scr, 470, 262, 300, 80, LV_SYMBOL_SETTINGS "   RÉGLAGES", P20G, PANNEAU2, ENCRE, surAller, E_REGLAGES);
  bouton(scr, 470, 358, 300, 80, LV_SYMBOL_LIST "   SCORES", P20G, PANNEAU2, ENCRE, surAller, E_SCORES);
  lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

// ---------------------------------------------------------------------------
// Choix de la mission
// ---------------------------------------------------------------------------
uint8_t nbModules(uint8_t masque) {
  uint8_t n = 0;
  for (uint8_t m = 0; m < NB_MODULES; m++)
    if (masque & (1 << m)) n++;
  return n;
}

void construireModes() {
  lv_obj_t* scr = nouvelEcran();
  enTete(scr, "CHOISIS TA MISSION");
  const char* const accroche[NB_MODES] = {"Pour découvrir", "Le vrai jeu", "Sous pression", "Tes réglages"};
  for (uint8_t i = 0; i < NB_MODES; i++) {
    const Mode& m = modes[i];
    lv_obj_t* c = bouton(scr, 16 + i * 194, 92, 186, 372, nullptr, P16, PANNEAU, ENCRE, surMode, i);
    bordure(c, i == modeChoisi ? m.teinte : TRAIT, i == modeChoisi ? 3 : 2);
    lv_obj_set_style_clip_corner(c, true, 0);
    boite(c, 0, 0, 186, 8, m.teinte, 0);
    lv_obj_align(texte(c, P26G, m.teinte, m.nom), LV_ALIGN_TOP_MID, 0, 26);
    lv_obj_align(texte(c, P16, DISCRET, accroche[i]), LV_ALIGN_TOP_MID, 0, 62);
    for (uint8_t n = 0; n < 3; n++)  // difficulté : 1 à 3 points
      boite(c, 66 + n * 20, 92, 14, 14, n <= (i == MODE_PERSO ? 0 : i) ? m.teinte : TRAIT, 7);
    char ligne[6][40];
    snprintf(ligne[0], 40, "%u min", m.dureeS / 60);
    snprintf(ligne[1], 40, "%u module%s", nbModules(m.modules), nbModules(m.modules) > 1 ? "s" : "");
    snprintf(ligne[2], 40, m.alertes ? "Alertes" : "Sans alerte");
    snprintf(ligne[3], 40, m.guide ? "Manuel guidé" : "Manuel complet");
    snprintf(ligne[4], 40, m.batterie ? "Batterie limitée" : "Batterie infinie");
    snprintf(ligne[5], 40, m.pannes ? "Sabotages" : "Sans sabotage");
    for (uint8_t n = 0; n < 6; n++) {
      bool dur = (n == 2 && m.alertes) || (n == 3 && !m.guide) || (n == 4 && m.batterie) || (n == 5 && m.pannes);
      lv_obj_align(texte(c, n == 0 ? P26G : P16, n == 0 ? ENCRE : dur ? OR : ENCRE, ligne[n]), LV_ALIGN_TOP_MID, 0, n == 0 ? 122 : 142 + n * 29);
    }
    lv_obj_align(texte(c, P16, m.teinte, i == MODE_PERSO ? "voir Réglages" : m.multiplicateur == 1 ? "score × 1" : m.multiplicateur == 2 ? "score × 2" : "score × 3"),
                 LV_ALIGN_BOTTOM_MID, 0, -18);
  }
  lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

// ---------------------------------------------------------------------------
// Noms de l'équipe (pour le classement)
// ---------------------------------------------------------------------------
static void surChamp(lv_event_t* e) {
  lv_obj_t* champ = lv_event_get_target_obj(e);
  for (uint8_t i = 0; i < 2; i++) {
    if (ui.champ[i] == champ) lv_obj_add_state(ui.champ[i], LV_STATE_FOCUSED);
    else lv_obj_remove_state(ui.champ[i], LV_STATE_FOCUSED);
  }
  lv_keyboard_set_textarea(ui.clavier, champ);
}
void copierNom(char* dest, lv_obj_t* champ, const char* defaut) {
  const char* s = lv_textarea_get_text(champ);
  while (*s == ' ') s++;
  strlcpy(dest, *s ? s : defaut, LONGUEUR_NOM + 1);
}
static void surNomsValides(lv_event_t*) {
  if (!ui.champ[0]) return;
  // Touche OK du clavier : on passe d'abord au second champ s'il est encore vide.
  if (lv_keyboard_get_textarea(ui.clavier) == ui.champ[0] && lv_textarea_get_text(ui.champ[1])[0] == 0) {
    lv_obj_remove_state(ui.champ[0], LV_STATE_FOCUSED);
    lv_obj_add_state(ui.champ[1], LV_STATE_FOCUSED);
    lv_keyboard_set_textarea(ui.clavier, ui.champ[1]);
    return;
  }
  copierNom(nomDemineur, ui.champ[0], "DEMINEUR");
  copierNom(nomExpert, ui.champ[1], "EXPERT");
  sauverReglages();
  ecranDemande = E_BRIEFING;
}
// Clavier AZERTY réduit : lettres, quelques chiffres, effacer, espace, valider.
static const char* const TOUCHES[] = {"A", "Z", "E", "R", "T", "Y", "U", "I", "O", "P", LV_SYMBOL_BACKSPACE, "\n",
                                      "Q", "S", "D", "F", "G", "H", "J", "K", "L", "M", "\n",
                                      "W", "X", "C", "V", "B", "N", "-", "1", "2", "3", "\n",
                                      " ", LV_SYMBOL_OK, ""};
static lv_buttonmatrix_ctrl_t LARGEURS[33];  // rempli dans construireNoms()

void construireNoms() {
  lv_obj_t* scr = nouvelEcran();
  enTete(scr, "QUI ÊTES-VOUS, AGENTS ?", E_MODES);
  const char* const role[2] = {"DÉMINEUR (tient la bombe)", "EXPERT (lit cet écran)"};
  const uint32_t teinte[2] = {CHAUD, FROID};
  const char* const nom[2] = {nomDemineur, nomExpert};
  for (uint8_t i = 0; i < 2; i++) {
    texteA(scr, 20 + i * 318, 78, P16, teinte[i], role[i]);
    lv_obj_t* c = lv_textarea_create(scr);
    lv_obj_set_pos(c, 16 + i * 318, 102);
    lv_obj_set_size(c, 302, 60);
    lv_textarea_set_one_line(c, true);
    lv_textarea_set_max_length(c, LONGUEUR_NOM);
    lv_textarea_set_placeholder_text(c, "Ton nom");
    lv_textarea_set_text(c, nom[i]);
    lv_obj_set_style_text_font(c, P26G, 0);
    lv_obj_set_style_bg_color(c, lv_color_hex(PANNEAU), 0);
    lv_obj_set_style_border_color(c, lv_color_hex(TRAIT), 0);
    lv_obj_set_style_border_color(c, lv_color_hex(teinte[i]), LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(c, 3, 0);
    lv_obj_add_event_cb(c, surChamp, LV_EVENT_CLICKED, nullptr);
    ui.champ[i] = c;
  }
  bouton(scr, 652, 102, 132, 60, "OK  " LV_SYMBOL_RIGHT, P26G, VERT_OK, SOMBRE, surNomsValides);
  ui.clavier = lv_keyboard_create(scr);
  lv_obj_set_size(ui.clavier, 800, 300);
  lv_obj_align(ui.clavier, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_text_font(ui.clavier, P20G, 0);
  lv_obj_set_style_text_font(ui.clavier, P20G, LV_PART_ITEMS);
  lv_obj_set_style_bg_color(ui.clavier, lv_color_hex(FOND), 0);
  for (uint8_t i = 0; i < 33; i++) LARGEURS[i] = (lv_buttonmatrix_ctrl_t)(i == 10 ? 6 : i == 31 ? 10 : 4);
  lv_keyboard_set_map(ui.clavier, LV_KEYBOARD_MODE_TEXT_UPPER, TOUCHES, LARGEURS);
  lv_keyboard_set_mode(ui.clavier, LV_KEYBOARD_MODE_TEXT_UPPER);
  lv_obj_add_event_cb(ui.clavier, surNomsValides, LV_EVENT_READY, nullptr);
  lv_obj_add_state(ui.champ[0], LV_STATE_FOCUSED);
  lv_keyboard_set_textarea(ui.clavier, ui.champ[0]);
  lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

// ---------------------------------------------------------------------------
// Briefing avant l'armement
// ---------------------------------------------------------------------------
void carteRole(lv_obj_t* scr, int x, uint32_t teinte, const char* role, const char* quoi, const char* detail) {
  lv_obj_t* c = boite(scr, x, 88, 376, 262, PANNEAU);
  bordure(c, teinte, 2);
  texteA(c, 22, 18, P26G, teinte, role);
  paragraphe(c, 22, 60, 332, P20G, ENCRE, quoi);
  paragraphe(c, 22, 126, 332, P16, DISCRET, detail);
}
void majBriefing() {
  if (!ui.boutonArmer) return;
  const char* s = etatBriefing == 1 ? "ARMEMENT…" : !bombe.liaison ? "BOMBE INTROUVABLE" : etatBriefing == 2 ? "PAS DE RÉPONSE, RÉESSAYER" : "ARMER LA BOMBE";
  lv_label_set_text(ui.texteArmer, s);
  if (bombe.liaison && etatBriefing != 1) lv_obj_remove_state(ui.boutonArmer, LV_STATE_DISABLED);
  else lv_obj_add_state(ui.boutonArmer, LV_STATE_DISABLED);
}
// Échange les deux joueurs : pour rejouer en inversant les rôles sans retaper les noms.
static void surEchangerRoles(lv_event_t*) {
  if (etatBriefing == 1) return;  // armement en cours
  char tampon[LONGUEUR_NOM + 1];
  strlcpy(tampon, nomDemineur, sizeof(tampon));
  strlcpy(nomDemineur, nomExpert, sizeof(nomDemineur));
  strlcpy(nomExpert, tampon, sizeof(nomExpert));
  sauverReglages();
  ecranDemande = E_BRIEFING;
}
void construireBriefing() {
  lv_obj_t* scr = nouvelEcran();
  char titre[32];
  snprintf(titre, sizeof(titre), "MISSION %s", modes[modeChoisi].nom);
  enTete(scr, titre, E_NOMS);
  carteRole(scr, 16, CHAUD, nomDemineur[0] ? nomDemineur : "DÉMINEUR", "Tu tiens la bombe.\nTu ne regardes pas cet écran.",
            "Avant l'armement, regarde comment tes 4 fils sont branchés et retiens-le : sur leur couleur ou non ?\n"
            "Ensuite, décris les couleurs des voyants à l'expert.");
  carteRole(scr, 408, FROID, nomExpert[0] ? nomExpert : "EXPERT", "Tu lis le manuel sur cet écran.\nTu ne regardes pas la bombe.",
            modes[modeChoisi].guide ? "Demande les couleurs des voyants, touche-les sur l'écran, puis dicte au démineur ce qu'il doit faire."
                                    : "Demande les couleurs des voyants, cherche la bonne ligne dans les tables, puis dicte les gestes au démineur.");
  ui.boutonArmer = bouton(scr, 16, 368, 540, 92, nullptr, P36G, CHAUD, 0xFFFFFF, surArmer);
  bouton(scr, 572, 368, 212, 92, LV_SYMBOL_REFRESH "  ÉCHANGER\nLES RÔLES", P20G, PANNEAU2, ENCRE, surEchangerRoles);
  ui.texteArmer = texte(ui.boutonArmer, P26G, 0xFFFFFF, "");
  lv_obj_center(ui.texteArmer);
  majBriefing();
  lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

// ---------------------------------------------------------------------------
// Partie : pages du manuel
// ---------------------------------------------------------------------------
const int L_ZONE = 630, H_ZONE = 396;

// Rangée de 6 couleurs à toucher (manuel guidé).
void choixCouleur(lv_obj_t* z, int y, const char* question, uint8_t type, uint8_t choisi) {
  texteA(z, 16, y, P20G, ENCRE, question);
  for (uint8_t c = 0; c < NB_COULEURS; c++) {
    lv_obj_t* b = bouton(z, 16 + c * 101, y + 30, 92, 50, NOM_COULEUR[c], P16, TEINTE[c], ENCRE_SUR[c], surChoix, type * 16 + c);
    if (choisi == c) bordure(b, 0xFFFFFF, 4);
    else if (choisi != 255) lv_obj_set_style_opa(b, LV_OPA_50, 0);
    if (c == BLANC && choisi == c) bordure(b, OR, 4);
  }
}

void pageBombe(lv_obj_t* z) {
  texteA(z, 16, 12, P26G, ENCRE, "Lire la bombe");
  schemaBarrette(z, 22, 52);
  lv_obj_t* p = boite(z, 16, 196, 598, 92, PANNEAU);
  texteA(p, 16, 12, P16, DISCRET, "VOYANT SPÉCIAL (le 4e)");
  texteA(p, 16, 46, P20G, ENCRE, "CHAUD");
  const uint8_t chaud[3] = {ROUGE, JAUNE, VIOLET}, froid[3] = {VERT, BLEU, BLANC};
  for (uint8_t i = 0; i < 3; i++) pastille(p, 100 + i * 62, 42, 56, 34, chaud[i], P16, " ");
  texteA(p, 312, 46, P20G, ENCRE, "FROID");
  for (uint8_t i = 0; i < 3; i++) pastille(p, 396 + i * 62, 42, 56, 34, froid[i], P16, " ");
  paragraphe(z, 16, 304, 598, P16, DISCRET,
             modes[modeChoisi].batterie ? "3 erreurs = explosion. Chaque erreur accélère le minuteur.\nTouche la batterie, en haut, pour mettre l'écran en veille."
                                        : "3 erreurs = explosion. Chaque erreur accélère le minuteur.\nL'anneau de la bombe montre le temps qui reste.");
}

void pageBoutons(lv_obj_t* z, bool guide) {
  if (!guide) {
    texteA(z, 16, 10, P20G, ENCRE, "VOYANT 1  " LV_SYMBOL_RIGHT "  appuie sur les boutons de gauche à droite");
    for (uint8_t c = 0; c < NB_COULEURS; c++) {
      int y = 44 + c * 49;
      pastille(z, 16, y, 108, 42, c, P16);
      texteA(z, 132, y + 10, P20, DISCRET, LV_SYMBOL_RIGHT);
      for (uint8_t i = 0; i < LONGUEUR_BOUTONS; i++) pastille(z, 160 + i * 115, y, 106, 42, REGLE_BOUTONS[c][i], P16);
    }
    lv_obj_t* n = boite(z, 16, 342, 598, 44, 0x2A2206, 10);
    lv_obj_center(texte(n, P16, OR, "Voyant spécial FROID (vert, bleu, blanc) : lis de DROITE à GAUCHE"));
    return;
  }
  choixCouleur(z, 10, "Couleur du VOYANT 1 ?", 0, selTemoin[M_BOUTONS]);
  choixCouleur(z, 102, "Couleur du VOYANT SPÉCIAL (le 4e) ?", 1, selSerie);
  lv_obj_t* r = boite(z, 16, 198, 598, 186, PANNEAU);
  if (selTemoin[M_BOUTONS] == 255 || selSerie == 255) {
    lv_obj_center(texte(r, P20, DISCRET, "Demande ces deux couleurs au démineur."));
    return;
  }
  texteA(r, 16, 14, P20G, ENCRE, "Fais appuyer sur les boutons dans cet ordre :");
  for (uint8_t i = 0; i < LONGUEUR_BOUTONS; i++) {
    uint8_t b = boutonAttendu(selTemoin[M_BOUTONS], selSerie, i);
    char num[4];
    snprintf(num, sizeof(num), "%u", i + 1);
    texteA(r, 74 + i * 145, 50, P20G, DISCRET, num);
    pastille(r, 16 + i * 145, 80, 131, 84, b, P20G);
  }
}

void pageFils(lv_obj_t* z, bool guide) {
  if (!guide) {
    texteA(z, 16, 8, P16, ENCRE, "VOYANT 2 + fils AU DÉPART  " LV_SYMBOL_RIGHT "  la prise de chaque fil, puis NOIR");
    for (uint8_t d = 0; d < NB_DEPARTS; d++) {
      int x = 138 + d * 164;
      lv_obj_t* col = boite(z, x - 8, 34, 158, 322, PANNEAU, 10);
      texteA(col, 8, 6, P16, OR, TITRE_DEPART[d]);
      for (uint8_t f = 0; f < NB_FILS; f++) pastilleFil(col, 8 + f * 36, 30, 32, 16, f, false);
      for (uint8_t c = 0; c < NB_COULEURS; c++)
        for (uint8_t f = 0; f < NB_FILS; f++) pastilleFil(col, 8 + f * 36, 58 + c * 44, 32, 34, REGLE_FILS[c][d][f], false);
    }
    for (uint8_t c = 0; c < NB_COULEURS; c++) pastille(z, 16, 92 + c * 44, 104, 34, c, P16);
    texteA(z, 16, 44, P16, DISCRET, "fil " LV_SYMBOL_RIGHT);
    texteA(z, 16, 364, P16, DISCRET, LV_SYMBOL_CLOSE " = débranché.  Au départ, fils sur leur couleur : 4 / 1 à 3 / aucun.");
    return;
  }
  choixCouleur(z, 8, "Couleur du VOYANT 2 ?", 0, selTemoin[M_FILS]);
  texteA(z, 16, 98, P20G, ENCRE, "À l'armement, les fils étaient…");
  for (uint8_t d = 0; d < NB_DEPARTS; d++) {
    lv_obj_t* b = bouton(z, 16 + d * 204, 126, 190, 62, nullptr, P16, PANNEAU2, ENCRE, surChoix, 2 * 16 + d);
    lv_obj_align(texte(b, P20G, selDepart == d ? OR : ENCRE, TITRE_DEPART[d]), LV_ALIGN_TOP_MID, 0, 7);
    lv_obj_align(texte(b, P16, DISCRET, DETAIL_DEPART[d]), LV_ALIGN_BOTTOM_MID, 0, -7);
    if (selDepart == d) bordure(b, OR, 3);
  }
  lv_obj_t* r = boite(z, 16, 200, 598, 186, PANNEAU);
  if (selTemoin[M_FILS] == 255 || selDepart == 255) {
    lv_obj_center(texte(r, P20, DISCRET, "Demande ces deux informations au démineur."));
    return;
  }
  texteA(r, 16, 10, P16, DISCRET, "LE FIL…");
  texteA(r, 16, 104, P16, DISCRET, "…VA SUR LA PRISE");
  for (uint8_t f = 0; f < NB_FILS; f++) {
    int x = 16 + f * 145;
    pastilleFil(r, x, 34, 131, 38, f, true);
    lv_obj_t* fl = texteA(r, x + 56, 76, P20, DISCRET, LV_SYMBOL_DOWN);
    (void)fl;
    pastilleFil(r, x, 128, 131, 44, REGLE_FILS[selTemoin[M_FILS]][selDepart][f], true);
  }
  lv_obj_t* n = boite(r, 430, 4, 160, 26, OR, 13);
  lv_obj_center(texte(n, P16, SOMBRE, "puis bouton NOIR"));
}

// Cadran d'horloge avec les heures à atteindre, numérotées dans l'ordre.
void cadran(lv_obj_t* parent, int x, int y, const uint8_t heures[LONGUEUR_COFFRE]) {
  static const int8_t SIN[12] = {0, 50, 87, 100, 87, 50, 0, -50, -87, -100, -87, -50};
  const int rayon = 96, centre = 120;
  lv_obj_t* fond = boite(parent, x, y, 240, 240, 0x05070A, 120);
  bordure(fond, TRAIT, 2);
  for (uint8_t h = 1; h <= 12; h++) {
    int cx = centre + rayon * SIN[h % 12] / 100, cy = centre - rayon * SIN[(h + 3) % 12] / 100;
    int8_t rang = -1;
    for (uint8_t i = 0; i < LONGUEUR_COFFRE; i++)
      if (heures[i] == h) rang = i;
    if (rang < 0) {
      boite(fond, cx - 7, cy - 7, 14, 14, h % 3 == 0 ? DISCRET : TRAIT, 7);
    } else {
      lv_obj_t* p = boite(fond, cx - 20, cy - 20, 40, 40, OR, 20);
      char num[4];
      snprintf(num, sizeof(num), "%d", rang + 1);
      lv_obj_center(texte(p, P20G, SOMBRE, num));
    }
  }
  const char* const repere[4] = {"12", "3", "6", "9"};
  for (uint8_t i = 0; i < 4; i++) lv_obj_align(texte(fond, P16, DISCRET, repere[i]), LV_ALIGN_CENTER, 62 * SIN[i * 3] / 100, -62 * SIN[(i * 3 + 3) % 12] / 100);
}

void pageCoffre(lv_obj_t* z, bool guide) {
  char tampon[96];
  if (!guide) {
    texteA(z, 16, 10, P20G, ENCRE, "VOYANT 3  " LV_SYMBOL_RIGHT "  3 heures, appui sur la molette à chacune");
    for (uint8_t c = 0; c < NB_COULEURS; c++) {
      int y = 44 + c * 49;
      pastille(z, 16, y, 108, 42, c, P16);
      for (uint8_t i = 0; i < LONGUEUR_COFFRE; i++) {
        snprintf(tampon, sizeof(tampon), "%u h", REGLE_COFFRE[c][i]);
        lv_obj_t* h = boite(z, 160 + i * 150, y, 110, 42, PANNEAU2, 10);
        lv_obj_center(texte(h, P26G, ENCRE, tampon));
        if (i + 1 < LONGUEUR_COFFRE) texteA(z, 160 + i * 150 + 122, y + 10, P20, DISCRET, LV_SYMBOL_RIGHT);
      }
    }
    lv_obj_t* n = boite(z, 16, 342, 598, 44, 0x2A2206, 10);
    snprintf(tampon, sizeof(tampon), "+1 heure par erreur déjà commise (ici : +%u h). Après 12 h : 1 h", bombe.erreurs);
    lv_obj_center(texte(n, P16, OR, tampon));
    return;
  }
  choixCouleur(z, 8, "Couleur du VOYANT 3 ?", 0, selTemoin[M_COFFRE]);
  lv_obj_t* r = boite(z, 16, 100, 598, 284, PANNEAU);
  if (selTemoin[M_COFFRE] == 255) {
    lv_obj_center(texte(r, P20, DISCRET, "Demande cette couleur au démineur."));
    return;
  }
  uint8_t heures[LONGUEUR_COFFRE];
  for (uint8_t i = 0; i < LONGUEUR_COFFRE; i++) heures[i] = heureCoffre(selTemoin[M_COFFRE], i, bombe.erreurs);
  cadran(r, 20, 22, heures);
  paragraphe(r, 284, 22, 296, P16, DISCRET, "Avec la molette, le démineur amène le point blanc de l'anneau sur :");
  snprintf(tampon, sizeof(tampon), "%u h " LV_SYMBOL_RIGHT " %u h " LV_SYMBOL_RIGHT " %u h", heures[0], heures[1], heures[2]);
  texteA(r, 284, 84, P36G, ENCRE, tampon);
  paragraphe(r, 284, 144, 296, P20G, ENCRE, "et il appuie sur la molette à chaque heure.");
  if (bombe.erreurs) {
    snprintf(tampon, sizeof(tampon), "Déjà décalé de +%u h à cause des erreurs.", bombe.erreurs);
    paragraphe(r, 284, 212, 296, P16, OR, tampon);
  }
}

void pageAlertes(lv_obj_t* z) {
  texteA(z, 16, 10, P20G, ENCRE, "L'anneau clignote, la bombe sonne : 9 s pour agir");
  for (uint8_t a = 0; a < NB_ALERTES; a++) {
    int y = 48 + a * 68;
    pastille(z, 16, y, 170, 58, COULEUR_ALERTE[a], P20G);
    texteA(z, 200, y + 18, P20, DISCRET, LV_SYMBOL_RIGHT);
    texteA(z, 232, y + 12, P26G, ENCRE, TEXTE_ACTION[ACTION_ALERTE[a]]);
  }
  lv_obj_t* n = boite(z, 16, 328, 598, 56, 0x2A2206, 10);
  lv_obj_center(texte(n, P16, OR, "Tout autre appui pendant l'alerte est une erreur.\nTourner la molette ou toucher aux fils ne compte pas."));
}

void construirePage() {
  if (!ui.zone) return;
  lv_obj_clean(ui.zone);
  bool guide = modes[modeChoisi].guide;
  switch (pageJeu) {
    case PG_BOUTONS: pageBoutons(ui.zone, guide); break;
    case PG_FILS: pageFils(ui.zone, guide); break;
    case PG_COFFRE: pageCoffre(ui.zone, guide); break;
    case PG_ALERTES: pageAlertes(ui.zone); break;
    default: pageBombe(ui.zone); break;
  }
  if (confirmerAbandon) {
    lv_obj_t* f = boite(ui.zone, 0, 0, L_ZONE, H_ZONE, 0x000000, 0);
    lv_obj_set_style_bg_opa(f, LV_OPA_80, 0);
    lv_obj_add_flag(f, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t* c = boite(f, 95, 98, 440, 200, PANNEAU2);
    bordure(c, CHAUD, 2);
    lv_obj_align(texte(c, P26G, ENCRE, "Abandonner la partie ?"), LV_ALIGN_TOP_MID, 0, 28);
    bouton(c, 30, 104, 180, 68, "OUI", P26G, CHAUD, 0xFFFFFF, surAbandon, 1);
    bouton(c, 230, 104, 180, 68, "NON", P26G, PANNEAU, ENCRE, surAbandon, 2);
  }
  for (uint8_t i = 0; i < NB_PAGES_JEU; i++) {
    bool actif = i == pageJeu;
    lv_obj_set_style_bg_color(ui.nav[i], lv_color_hex(actif ? PANNEAU2 : PANNEAU), 0);
    lv_obj_set_style_border_color(ui.nav[i], lv_color_hex(actif ? modes[modeChoisi].teinte : PANNEAU), 0);
  }
}

// ---------------------------------------------------------------------------
// Partie : cadre (minuteur, erreurs, batterie, onglets)
// ---------------------------------------------------------------------------
void majJeu(uint32_t t) {
  static uint32_t vu = 0xFFFFFFFF;
  static uint8_t erreursVues = 255;
  if (!ui.temps) return;
  const Mode& m = modes[modeChoisi];
  uint8_t etatVoile = !m.batterie || allume ? 0 : batterie < SEUIL_PLAT ? 2 : 1;
  bool clign = (t / 350) % 2;
  uint32_t sig = bombe.resteS ^ ((uint32_t)bombe.erreurs << 16) ^ ((uint32_t)bombe.resolus << 19) ^ ((uint32_t)(bombe.alerte && clign) << 23) ^
                 ((uint32_t)bombe.alerte << 24) ^ ((uint32_t)(int)(batterie + 0.5f) << 25) ^ ((uint32_t)etatVoile << 12) ^ ((uint32_t)bombe.perime << 14);
  if (sig == vu) return;
  vu = sig;

  lv_label_set_text_fmt(ui.temps, "%u:%02u", bombe.resteS / 60, bombe.resteS % 60);
  uint32_t teinteTemps = bombe.resteS <= 30 || bombe.erreurs >= 2 ? CHAUD : bombe.erreurs == 1 ? OR : ENCRE;
  lv_obj_set_style_text_color(ui.temps, lv_color_hex(teinteTemps), 0);
  for (uint8_t e = 0; e < MAX_ERREURS; e++) {
    lv_obj_set_style_bg_color(ui.erreur[e], lv_color_hex(e < bombe.erreurs ? CHAUD : FOND), 0);
    lv_obj_set_style_text_color(lv_obj_get_child(ui.erreur[e], 0), lv_color_hex(e < bombe.erreurs ? 0xFFFFFF : TRAIT), 0);
  }
  if (bombe.alerte) {
    lv_obj_remove_flag(ui.alerte, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(ui.alerte, lv_color_hex(clign ? OR : 0x7A5A00), 0);
    lv_obj_move_foreground(ui.alerte);
  } else {
    lv_obj_add_flag(ui.alerte, LV_OBJ_FLAG_HIDDEN);
  }
  for (uint8_t mo = 0; mo < NB_MODULES; mo++) {
    bool present = bombe.modules & (1 << mo), fait = bombe.resolus & (1 << mo);
    lv_label_set_text(ui.navEtat[PG_BOUTONS + mo], !present ? "absent" : fait ? LV_SYMBOL_OK " désamorcé" : "à désamorcer");
    lv_obj_set_style_text_color(ui.navEtat[PG_BOUTONS + mo], lv_color_hex(!present ? TRAIT : fait ? VERT_OK : DISCRET), 0);
  }
  if (ui.jauge) {
    int pct = (int)(batterie + 0.5f);
    lv_bar_set_value(ui.jauge, pct, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ui.jauge, lv_color_hex(pct > 50 ? VERT_OK : pct > 20 ? OR : CHAUD), LV_PART_INDICATOR);
    lv_label_set_text_fmt(ui.jaugeTexte, "%d %%", pct);
  }
  if (ui.voile) {
    if (etatVoile == 0) {
      lv_obj_add_flag(ui.voile, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_remove_flag(ui.voile, LV_OBJ_FLAG_HIDDEN);
      lv_label_set_text(ui.voileTitre, etatVoile == 2 ? "BATTERIE À PLAT" : "ÉCRAN EN VEILLE");
      lv_obj_set_style_text_color(ui.voileTitre, lv_color_hex(etatVoile == 2 ? CHAUD : DISCRET), 0);
      lv_label_set_text(ui.voileTexte, etatVoile == 2 ? "Tapote l'écran pour la recharger" : "Touche l'écran pour lire le manuel");
      if (etatVoile == 2) {
        lv_obj_remove_flag(ui.voileBarre, LV_OBJ_FLAG_HIDDEN);
        lv_bar_set_value(ui.voileBarre, (int)(batterie * 100 / SEUIL_PLAT), LV_ANIM_OFF);
      } else {
        lv_obj_add_flag(ui.voileBarre, LV_OBJ_FLAG_HIDDEN);
      }
    }
  }
  if (bombe.erreurs != erreursVues) {  // les heures du coffre dépendent du nombre d'erreurs
    if (erreursVues != 255 && pageJeu == PG_COFFRE) pageARefaire = true;
    erreursVues = bombe.erreurs;
  }
}

// --- Le scénario : un poseur de bombe débile (tiré au sort) squatte la tablette de l'expert ---
// Dans toutes les missions : il appelle en visio (début, 2e erreur, dernier module) et envoie des SMS.
// Dans les missions à sabotages il s'en prend aussi au matériel :
//   MISE À JOUR : écran bloqué par une fausse mise à jour       BUG : l'image saute, barrée de parasites
//   FLOU : manuel pâle et tremblant                             RETOURNÉ : tout l'écran tête en bas
//   PIRATAGE : 5 verrous à toucher dans l'ordre, sinon il vole du temps
//   SPAM : une avalanche de SMS recouvre le manuel, il faut tous les balayer
//   BLACK-OUT : les voyants de la bombe s'éteignent             DÉFI : un mini-jeu à réussir sur la bombe
// Les méchants. Un seul par partie, tiré au sort : chacun a sa tête en 3D (bombe3d.h), sa cause
// débile et ses répliques. intro reçoit : minutes, nom du démineur, nom de l'expert.
// POUR PERSONNALISER (blagues de la classe) : tout le texte est ici.
struct Mechant {
  const char *nom, *titre, *intro, *deuxErreurs, *dernierModule, *gagne, *perdu, *spam[6];
};
const Mechant mechants[NB_MECHANTS] = {
  {"GILLES", "porte-parole du rond-point n° 4",
   "Bonjour. Gilles, rond-point de la zone commerciale. Le gasoil est à 2,40 balles ALORS JE POSE UNE BOMBE 😈 Ça pète dans %u min. %s, touche pas à mes fils. %s, ta tablette roule au sans-plomb, ça se voit 🖕",
   "DEUX erreurs 🤣 Vous démineriez même pas un barbecue. Encore une et ça fait plus de dégâts qu'un samedi sur les Champs. Allez, je retourne brûler mes palettes 🔥",
   "Oh oh oh, on se calme 🤬 Si vous désamorcez, je bloque le périph' avec mon Kangoo. J'ai fait le plein. Enfin, un demi-plein. C'est cher, merde.",
   "Bon. Je retourne au rond-point. La merguez est offerte 🤬", "BOUM 🤣 Et ça coûte moins cher qu'un plein 🖕",
   {"le gasoil a encore pris 3 centimes 🤬", "klaxonne si t'es d'accord", "t'as pas 2 balles pour le péage ?", "🖕 de la part du rond-point", "ON LÂCHE RIEN", "merguez ou chipo ? 🔥"}},
  {"TONTON ALU", "lanceur d'alerte (auto-proclamé)",
   "Ici Tonton Alu 👀 L'IA m'a piqué mon boulot, ma femme ET mon code Netflix. Donc bombe. Logique. %u minutes. %s, la bombe t'écoute. %s, ta tablette c'est la 5G qui te regarde aux toilettes 🖕",
   "DEUX erreurs 🤣 Même une IA ferait mieux, et elle sait pas compter les doigts. Encore une et vous finissez en chemtrails 💀",
   "Vous êtes trop forts. C'est louche. VOUS ÊTES DES ROBOTS 🤬 Prouvez que vous êtes humains : ratez le dernier module. Cochez la case.",
   "Désamorcée ? C'est ce qu'ILS veulent vous faire croire 👀", "BOUM 🤣 Je l'avais prédit sur mon blog. Faites vos recherches 🖕",
   {"la Terre est plate 👀", "faites vos recherches", "ton micro-ondes t'espionne", "les pigeons sont des drones", "🖕 (non modifié par l'IA)", "j'ai mis de l'alu sur ma box 😎"}},
  {"KÉVIN, 14 ANS", "délégué de la 4e B",
   "Wesh c'est Kévin, 4e B 😎 J'ai contrôle de maths demain, donc j'ai posé une bombe, c'est mieux qu'un mot d'absence. %u minutes frérot. %s, tu forces. %s, t'as la tablette de ma grand-mère 🖕",
   "DEUX erreurs 💀💀 Vous êtes éclatés au sol. Ma petite sœur fait mieux et elle mange de la colle. Ratio 🤣",
   "Eh arrêtez, vous êtes relous 🤬 S'il y a école demain ma mère me tue. Je revendique : semaine de zéro jour, tacos à la cantine et mort de la dictée.",
   "Pff, trop nul. MAMAN !! Ils ont cassé ma bombe 🤬", "BOUM 💀 GG EZ. Pas d'école demain 🖕",
   {"wesh", "t ki", "abonne-toi 👍", "ratio 💀", "t'as pas un chargeur ?", "ma mère arrive… nan c'est faux 🤣"}},
  {"MAMIE JOSIANE", "82 ans, toutes ses dents (ou presque)",
   "Allô ? C'est Josiane. Ça marche, ce machin ? Mon petit-fils m'appelle jamais, alors j'ai posé une bombe 😘 %u minutes, mes chéris. %s, tiens-toi droit. %s, tu as mangé au moins ? 🖕 (c'est quoi ce bouton)",
   "Deux erreurs 🤣 De mon temps on désamorçait à mains nues et on disait merci. Encore une et je vous prive de dessert. Et de bras 💀",
   "Oh les petits cons 🤬 Pardon. Si vous gagnez, je vous déshérite. Je revendique : le retour du franc, de Derrick, et un coup de fil le dimanche.",
   "Bravo mes chéris. Je ferai plus gros la prochaine fois 😘", "BOUM 🤣 Voilà. Fallait appeler mamie 😘",
   {"C EST MAMIE", "COMMENT ON ENLÈVE LES MAJUSCULES", "tu as mis ton écharpe ?", "😘😘😘", "j'ai fait un gratin", "🖕 (ça veut dire bravo ?)"}},
  {"JEAN-PIGEON", "Front de Libération des Pigeons",
   "Rou. Rou. Ici Jean-Pigeon, Front de Libération des Pigeons 😈 Vous avez mis des pics sur les rebords. Alors bombe. %u minutes. %s, t'as des miettes ? %s, j'ai chié sur ta tablette 💩",
   "DEUX erreurs 🤣 Rou rou rou. Même une mouette ferait mieux, et la mouette est un animal profondément con. Encore une et c'est plumes pour tout le monde 💀",
   "ROU 🤬 Arrêtez ça. Nos revendications : une baguette par jour, les statues en libre-service, et la tête du mec qui a inventé les pics.",
   "Rou… Je me vengerai sur ta voiture 💩", "BOUM 🤣 Rou rou. Miettes pour tout le monde 💩",
   {"rou", "rou rou", "t'as du pain ?", "💩💩💩", "je vois ta voiture d'ici 👀", "ROU 🖕 (avec l'aile)"}},
};
uint8_t mechant = 0;  // celui de la partie en cours
#define MECHANT mechants[mechant].nom
enum : uint8_t { PAS_DE_PANNE, PANNE_MAJ, PANNE_BUG, PANNE_FLOU, PANNE_PIRATAGE, PANNE_RETOURNE, PANNE_BLACKOUT, PANNE_SPAM, PANNE_DEFI, NB_PANNES };
const char* const NOM_PANNE[NB_PANNES] = {"-", "MISE_A_JOUR", "BUG", "FLOU", "PIRATAGE", "RETOURNE", "BLACKOUT", "SPAM", "DEFI"};
const uint32_t DUREE_PANNE[NB_PANNES] = {0, 8000, 4500, 7000, 12000, 10000, 8000, 30000, 16000};
const uint8_t NB_VERROUS = 5, TEMPS_VOLE_S = 20;
struct {
  uint8_t type = PAS_DE_PANNE, derniere = PAS_DE_PANNE, verrou = 0, envoyes = 0, perdusAvant = 0;
  bool vu = false;
  uint32_t debut = 0, duree = 0, prochaine = 0, image = 0, malus = 0;
} panne;
struct {
  bool parle = false, intro = false;
  uint32_t debut = 0, image = 0;
  uint16_t montres = 0;
  uint8_t erreursVues = 0, resolusVus = 0, esquives = 0, humeur = 0;
  char texte[360] = "";
} scenario;

// --- SMS : cartes qui tombent du haut de l'écran et se balaient sur le côté ---
static void glisserY(void* o, int32_t v) { lv_obj_set_y((lv_obj_t*)o, v); }
void cacherNotif(uint8_t i) {
  if (!notif[i].obj) return;
  notif[i].visible = false;
  lv_anim_delete(notif[i].obj, glisserY);
  lv_obj_add_flag(notif[i].obj, LV_OBJ_FLAG_HIDDEN);
}
void montrerNotif(uint8_t i, const char* s, int x, int y, uint32_t ms) {
  Notif& n = notif[i];
  if (!n.obj) return;
  lv_label_set_text(n.texte, s);
  n.x0 = x;
  n.visible = true;
  n.fin = ms ? millis() + ms : 0;
  lv_anim_delete(n.obj, glisserY);
  lv_obj_set_pos(n.obj, x, -90);
  lv_obj_remove_flag(n.obj, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(n.obj);
  lv_anim_t an;
  lv_anim_init(&an);
  lv_anim_set_var(&an, n.obj);
  lv_anim_set_exec_cb(&an, glisserY);
  lv_anim_set_values(&an, -90, y);
  lv_anim_set_duration(&an, 260);
  lv_anim_set_path_cb(&an, lv_anim_path_ease_out);
  lv_anim_start(&an);
}
// Un SMS de KELVIN en haut de l'écran. duree 0 = il reste jusqu'à ce qu'on le balaie.
void sms(const char* s, uint32_t duree = 5000) {
  Serial.printf("SMS : %s\n", s);
  montrerNotif(0, s, 150, 8, duree);
}
// Le SMS suit le doigt. Il part dès qu'on l'a déplacé d'au moins 40 pixels, dans n'importe quel sens
// (sur le côté ou vers le haut, comme sur un téléphone).
static void surNotif(lv_event_t* e) {
  static lv_point_t depart;
  uint8_t i = (uint8_t)(intptr_t)lv_event_get_user_data(e);
  Notif& n = notif[i];
  lv_event_code_t code = lv_event_get_code(e);
  lv_indev_t* doigt = lv_indev_active();
  lv_point_t p = depart;
  if (doigt) lv_indev_get_point(doigt, &p);
  dernierToucher = millis();
  if (code == LV_EVENT_PRESSED) {
    depart = p;
    n.y0 = lv_obj_get_y(n.obj);
    lv_anim_delete(n.obj, glisserY);
    lv_obj_move_foreground(n.obj);
    return;
  }
  int dx = p.x - depart.x, dy = p.y - depart.y;
  if (code == LV_EVENT_PRESSING) {
    lv_obj_set_pos(n.obj, n.x0 + dx, n.y0 + (dy < 0 ? dy : 0));
    if (abs(dx) > 160 || dy < -70) cacherNotif(i);  // assez loin : il part sans attendre qu'on lève le doigt
    return;
  }
  // doigt levé (ou perdu)
  if (!n.visible) return;
  Serial.printf("SMS %u : glisse de %d, %d\n", i, dx, dy);
  if (abs(dx) > 40 || dy < -30) cacherNotif(i);
  else lv_obj_set_pos(n.obj, n.x0, n.y0);
}
void creerNotifs(lv_obj_t* scr) {
  for (uint8_t i = 0; i < NB_NOTIFS; i++) {
    lv_obj_t* c = boite(scr, 150, -90, 600, 62, 0xEEF1F5, 18);
    lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(c, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_shadow_width(c, 24, 0);
    lv_obj_set_style_shadow_color(c, lv_color_hex(0x000000), 0);
    lv_obj_set_style_shadow_opa(c, LV_OPA_70, 0);
    lv_obj_add_event_cb(c, surNotif, LV_EVENT_PRESSED, (void*)(intptr_t)i);
    lv_obj_add_event_cb(c, surNotif, LV_EVENT_PRESSING, (void*)(intptr_t)i);
    lv_obj_add_event_cb(c, surNotif, LV_EVENT_RELEASED, (void*)(intptr_t)i);
    lv_obj_add_event_cb(c, surNotif, LV_EVENT_PRESS_LOST, (void*)(intptr_t)i);
    lv_obj_remove_flag(c, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_ext_click_area(c, 6);
    lv_obj_t* photo = boite(c, 10, 9, 44, 44, 0x2B0A3D, 22);
    lv_obj_center(texte(photo, P26G, 0xE879F9, "😈"));
    lv_label_set_text_fmt(texteA(c, 64, 34, P16, 0x7A8696, ""), "%s · SMS · maintenant", MECHANT);
    notif[i].texte = texteA(c, 64, 8, P16, 0x0A0E14, "");  // le message en haut : il reste lisible quand les SMS s'empilent
    lv_obj_set_width(notif[i].texte, 520);
    lv_label_set_long_mode(notif[i].texte, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_height(notif[i].texte, 22);
    notif[i].obj = c;
    notif[i].visible = false;
  }
}

// --- Appel visio : KELVIN prend le contrôle de la tablette ---
void dire(uint8_t humeur, const char* format, ...) {
  if (!ui.trans) return;
  va_list args;
  va_start(args, format);
  vsnprintf(scenario.texte, sizeof(scenario.texte), format, args);
  va_end(args);
  Serial.printf("VISIO %s\n", scenario.texte);
  scenario.parle = true;
  scenario.debut = millis();
  scenario.montres = 0;
  scenario.esquives = 0;
  lv_label_set_text(ui.transTexte, "");
  scenario.humeur = humeur;
  scenario.image = 0;
  lv_obj_set_pos(ui.raccrocher, 494, 318);
  lv_label_set_text(ui.raccrocherTexte, "📞  RACCROCHER");
  lv_obj_remove_flag(ui.trans, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(ui.trans);
}
void seTaire() {
  scenario.parle = false;
  if (ui.trans) lv_obj_add_flag(ui.trans, LV_OBJ_FLAG_HIDDEN);
}
// Le bouton pour raccrocher se sauve les deux premières fois. Évidemment.
static void surRaccrocher(lv_event_t*) {
  dernierToucher = millis();
  if (scenario.esquives >= 2) {
    seTaire();
    return;
  }
  lv_label_set_text(ui.raccrocherTexte, scenario.esquives == 0 ? "RATÉ 😂" : "TROP LENT 🖕");
  lv_obj_set_pos(ui.raccrocher, 30 + esp_random() % 540, 30 + esp_random() % 290);
  lv_obj_move_foreground(ui.raccrocher);
  scenario.esquives++;
}

void finPanne() {
  if (ui.panne) lv_obj_add_flag(ui.panne, LV_OBJ_FLAG_HIDDEN);
  if (ui.pirate) lv_obj_add_flag(ui.pirate, LV_OBJ_FLAG_HIDDEN);
  for (uint8_t i = 0; i < 6; i++)
    if (ui.bande[i]) lv_obj_add_flag(ui.bande[i], LV_OBJ_FLAG_HIDDEN);
  for (uint8_t i = 1; i < NB_NOTIFS; i++) cacherNotif(i);
  if (ui.zone) {
    lv_obj_set_style_translate_x(ui.zone, 0, 0);
    lv_obj_set_style_translate_y(ui.zone, 0, 0);
    lv_obj_set_style_opa(ui.zone, LV_OPA_COVER, 0);
  }
  if (ecranRetourne) {
    ecranRetourne = false;
    lv_obj_invalidate(lv_screen_active());
  }
  panne.type = PAS_DE_PANNE;
}
void lancerPanne(uint8_t type, uint32_t t) {
  panne.type = panne.derniere = type;
  panne.debut = t;
  panne.duree = DUREE_PANNE[type];
  panne.image = 0;
  Serial.printf("Sabotage %s\n", NOM_PANNE[type]);
  switch (type) {
    case PANNE_MAJ: sms("Petite mise à jour. C'est cadeau 😘"); break;
    case PANNE_BUG: sms("Oups 👀 j'ai touché un câble"); break;
    case PANNE_FLOU: sms("T'as pensé à prendre tes lunettes ? 🤡"); break;
    case PANNE_RETOURNE:
      ecranRetourne = true;
      lv_obj_invalidate(lv_screen_active());
      sms("Fais le poirier, tu liras mieux 🤡");
      break;
    case PANNE_BLACKOUT:
      envoyerCommande(CMD_BLACKOUT, DUREE_PANNE[PANNE_BLACKOUT] / 1000);
      sms("J'ai éteint la lumière chez ton pote 😴 Bonne nuit");
      break;
    case PANNE_SPAM:
      panne.envoyes = 0;
      break;
    case PANNE_DEFI: {
      uint8_t defi = 1 + esp_random() % (NB_DEFIS - 1);
      panne.vu = false;
      panne.perdusAvant = bombe.defisPerdus;
      envoyerCommande(CMD_DEFI, defi);
      sms(defi == DEFI_SURCHAUFFE ? "🔥 Ça chauffe ! Dis-lui de TOURNER LA MOLETTE à fond !"
          : defi == DEFI_SIMON ? "🎨 Dis-lui de REFAIRE LA SUITE DE COULEURS sur les boutons !"
                               : "🎯 Dis-lui d'appuyer sur NOIR quand la lumière passe EN HAUT !", 0);
      break;
    }
    case PANNE_PIRATAGE: {
      panne.verrou = 0;
      panne.malus = 0;
      uint8_t place[12];  // 12 emplacements possibles, on en tire 5 au hasard
      for (uint8_t i = 0; i < 12; i++) place[i] = i;
      for (uint8_t i = 0; i < NB_VERROUS; i++) {
        uint8_t k = i + esp_random() % (12 - i), tmp = place[i];
        place[i] = place[k];
        place[k] = tmp;
        lv_obj_set_pos(ui.verrou[i], 52 + (place[i] % 6) * 122, 150 + (place[i] / 6) * 112);
        lv_obj_set_style_bg_color(ui.verrou[i], lv_color_hex(PANNEAU2), 0);
        lv_obj_set_style_border_color(ui.verrou[i], lv_color_hex(CHAUD), 0);
      }
      lv_obj_remove_flag(ui.pirate, LV_OBJ_FLAG_HIDDEN);
      break;
    }
    default: break;
  }
}
static void surVerrou(lv_event_t* e) {
  uint8_t i = (uint8_t)(intptr_t)lv_event_get_user_data(e);
  if (panne.type != PANNE_PIRATAGE) return;
  if (i != panne.verrou) {  // mauvais verrou : le piratage avance plus vite
    if (i > panne.verrou) panne.malus += 1200;
    return;
  }
  lv_obj_set_style_bg_color(ui.verrou[i], lv_color_hex(VERT_OK), 0);
  lv_obj_set_style_border_color(ui.verrou[i], lv_color_hex(VERT_OK), 0);
  if (++panne.verrou == NB_VERROUS) {
    finPanne();
    panne.prochaine = millis() + 20000 + esp_random() % 18000;
    sms("Ok. T'es moins nul que prévu 🤬");
    Serial.println("Piratage bloque");
  }
}

void majPanne(uint32_t t) {
  static const char* const SPAM[] = {
    "wesh", "t'es là ?", "🖕", "RÉPONDS", "tu lis encore ton manuel ? 😂", "🖕🖕🖕", "j'ai une promo sur les bombes, ça t'intéresse ?",
    "allô ?", "ta tablette elle date de quand sérieux 💀", "bisous 😘", "c'est long hein", "🤡🤡🤡", "t'as vu ma bombe ? elle est belle hein",
    "tic tac tic tac 💣", "je m'ennuie 🥱", "balaie-moi si t'es cap 😎", "💩"};
  const Mode& m = modes[modeChoisi];
  for (uint8_t i = 0; i < NB_NOTIFS; i++)
    if (notif[i].visible && notif[i].fin && (int32_t)(t - notif[i].fin) >= 0) cacherNotif(i);

  // 1. KELVIN est en visio : le texte s'écrit lettre par lettre, sa tête tremble
  if (scenario.parle) {
    dernierToucher = t;
    uint16_t total = strlen(scenario.texte);
    uint16_t voulu = min<uint32_t>(total, (t - scenario.debut) / 24);
    while (voulu < total && ((uint8_t)scenario.texte[voulu] & 0xC0) == 0x80) voulu++;  // ne pas couper un caractère accentué ou un émoji
    if (voulu != scenario.montres) {
      scenario.montres = voulu;
      char partiel[sizeof(scenario.texte)];
      memcpy(partiel, scenario.texte, voulu);
      partiel[voulu] = 0;
      lv_label_set_text(ui.transTexte, partiel);
    }
    if (t - scenario.image > 60) {
      scenario.image = t;
      if (ui.avatar) {
        dessinerMechant3d(mechant, scenario.humeur, voulu < total, t);
        lv_obj_invalidate(ui.avatar);
      }
      lv_obj_set_style_text_color(ui.direct, lv_color_hex((t / 500) % 2 ? CHAUD : 0x5A1712), 0);
    }
    if (t - scenario.debut > total * 24UL + 4500) seTaire();
    if ((int32_t)(panne.prochaine - t) < 5000) panne.prochaine = t + 5000;
    return;
  }
  // 2. Ses réactions à la partie
  if (panne.type == PAS_DE_PANNE && !confirmerAbandon && bombe.etat == EN_JEU) {
    uint8_t faits = 0, restants = 0;
    for (uint8_t mo = 0; mo < NB_MODULES; mo++) {
      if ((bombe.resolus & (1 << mo)) && !(scenario.resolusVus & (1 << mo))) faits++;
      if (!(bombe.resolus & (1 << mo))) restants++;
    }
    if (scenario.intro) {
      scenario.intro = false;
      dire(HUMEUR_MAUVAISE, mechants[mechant].intro, bombe.dureeS / 60, nomDemineur[0] ? nomDemineur : "Le démineur", nomExpert[0] ? nomExpert : "L'expert");
      return;
    }
    if (bombe.erreurs > scenario.erreursVues && bombe.erreurs < MAX_ERREURS) {
      scenario.erreursVues = bombe.erreurs;
      if (bombe.erreurs == 1) sms("1 erreur 😂 mon minuteur accélère. Merci hein");
      else dire(HUMEUR_HILARE, "%s", mechants[mechant].deuxErreurs);
      return;
    }
    if (faits) {
      scenario.resolusVus = bombe.resolus;
      if (restants == 1) dire(HUMEUR_FURIEUSE, "%s", mechants[mechant].dernierModule);
      else if (restants > 1) sms("Un module ? Coup de bol 🥱");
      if (restants) return;
    }
  }
  // 3. Sabotages
  if (!ui.panne) return;
  if (panne.type == PAS_DE_PANNE) {
    bool lisible = !m.batterie || allume;  // pas de sabotage pendant la veille : il passerait inaperçu
    if (lisible && !confirmerAbandon && bombe.resteS > 20 && (int32_t)(t - panne.prochaine) >= 0) {
      uint8_t type;
      do type = 1 + esp_random() % (NB_PANNES - 1);
      while (type == panne.derniere || (type == PANNE_DEFI && bombe.alerte));
      lancerPanne(type, t);
    }
    return;
  }
  uint32_t ecoule = t - panne.debut;
  bool fini = ecoule >= panne.duree || (m.batterie && !allume);
  if (panne.type == PANNE_PIRATAGE && ecoule + panne.malus >= panne.duree) {  // piratage réussi : KELVIN vole du temps
    envoyerCommande(CMD_PENALITE, TEMPS_VOLE_S);
    sms("Piraté 😎 merci pour les 20 secondes 🖕");
    Serial.println("Piratage reussi");
    fini = true;
  }
  if (panne.type == PANNE_SPAM && !fini) {
    if (panne.envoyes < NB_NOTIFS - 1 && ecoule >= panne.envoyes * 300UL) {
      montrerNotif(1 + panne.envoyes, esp_random() % 3 ? mechants[mechant].spam[esp_random() % 6] : SPAM[esp_random() % (sizeof(SPAM) / sizeof(SPAM[0]))], 176 + esp_random() % 24, 96 + panne.envoyes * 39, 0);
      panne.envoyes++;
    } else if (panne.envoyes == NB_NOTIFS - 1) {
      fini = true;
      for (uint8_t i = 1; i < NB_NOTIFS; i++)
        if (notif[i].visible) fini = false;
      if (fini) sms("Rooh ça va, on peut plus rigoler 🤡");
    }
  }
  if (panne.type == PANNE_DEFI && !fini) {
    if (bombe.defi) panne.vu = true;
    else if (panne.vu || ecoule > 3000) {  // le défi est terminé sur la bombe (ou n'a pas pu démarrer)
      if (panne.vu) sms(bombe.defisPerdus != panne.perdusAvant ? "Raté 🤣 15 secondes pour bibi" : "Pff. Ton pote a des réflexes 🤬");
      else cacherNotif(0);
      fini = true;
    }
  }
  if (fini) {
    finPanne();
    panne.prochaine = t + 20000 + esp_random() % 18000;
    return;
  }
  dernierToucher = t;  // pas de mise en veille pendant un sabotage
  if (t - panne.image < 70) return;
  panne.image = t;
  if (panne.type == PANNE_MAJ) {
    bool redemarre = ecoule > panne.duree - 1800;
    lv_obj_remove_flag(ui.panne, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(ui.panne, lv_color_hex(redemarre ? 0x000000 : 0x00122B), 0);
    lv_label_set_text(ui.panneTitre, redemarre ? "REDÉMARRAGE…" : "MISE À JOUR DU SYSTÈME");
    lv_label_set_text(ui.panneTexte, redemarre ? "Merci de patienter. Ou pas." : "Installation de KelvinOS 6.6.6. N'éteignez pas la tablette.");
    if (redemarre) lv_obj_add_flag(ui.panneBarre, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(ui.panneBarre, LV_OBJ_FLAG_HIDDEN);
    lv_bar_set_value(ui.panneBarre, ecoule * 100 / (panne.duree - 1800), LV_ANIM_OFF);
  } else if (panne.type == PANNE_BUG) {
    static const uint32_t parasite[4] = {0xFF2D55, 0x00E5FF, 0xFFFFFF, 0x39FF14};
    lv_obj_set_style_translate_x(ui.zone, (int)(esp_random() % 121) - 60, 0);
    lv_obj_set_style_translate_y(ui.zone, (int)(esp_random() % 61) - 30, 0);
    for (uint8_t i = 0; i < 6; i++) {
      lv_obj_remove_flag(ui.bande[i], LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_pos(ui.bande[i], (int)(esp_random() % 500) - 100, 90 + esp_random() % 380);
      lv_obj_set_size(ui.bande[i], 200 + esp_random() % 600, 3 + esp_random() % 26);
      lv_obj_set_style_bg_color(ui.bande[i], lv_color_hex(parasite[esp_random() % 4]), 0);
      lv_obj_set_style_bg_opa(ui.bande[i], 60 + esp_random() % 150, 0);
    }
  } else if (panne.type == PANNE_FLOU) {  // manuel pâle qui tremble
    lv_obj_set_style_opa(ui.zone, 40 + esp_random() % 30, 0);
    lv_obj_set_style_translate_x(ui.zone, (int)(esp_random() % 9) - 4, 0);
    lv_obj_set_style_translate_y(ui.zone, (int)(esp_random() % 7) - 3, 0);
  } else if (panne.type == PANNE_PIRATAGE) {
    lv_bar_set_value(ui.pirateBarre, (ecoule + panne.malus) * 100 / panne.duree, LV_ANIM_OFF);
  }
}

// --- Alerte de la bombe : affichée en grand sur la tablette, pour que les deux joueurs la voient ---
// Manuel guidé : un panneau à la couleur de l'alerte dit quoi faire. Sinon : on ouvre la page ALERTES.
void majAlerte(uint32_t t) {
  static const uint32_t TEINTE[NB_ALERTES] = {0xDC2626, 0x2563EB, 0xFACC15, 0x9333EA};
  static const char* const TITRE[NB_ALERTES] = {"ALERTE ROUGE", "ALERTE BLEUE", "ALERTE JAUNE", "ALERTE VIOLETTE"};
  static const char* const QUOI[NB_ALERTES] = {
    "Le démineur doit appuyer sur le bouton NOIR. Vite !",
    "Le démineur doit APPUYER SUR LA MOLETTE. Vite !",
    "FAITES DU BRUIT ! Criez ou tapez dans vos mains tout près de la bombe.",
    "NE TOUCHEZ À RIEN ! Ni bouton, ni molette, ni fil, jusqu'à la fin de l'alerte."};
  static uint8_t vue = 0;
  static uint32_t debut = 0;
  if (!ui.alertePanneau) return;
  uint8_t a = bombe.etat == EN_JEU && bombe.alerte <= NB_ALERTES ? bombe.alerte : 0;
  if (a != vue) {
    vue = a;
    if (a) {
      debut = t;
      seTaire();  // l'alerte passe avant le baratin du méchant
      allume = true;
      Serial.printf("%s\n", TITRE[a - 1]);
      if (!modes[modeChoisi].guide && pageJeu != PG_ALERTES) {
        pageJeu = PG_ALERTES;
        pageARefaire = true;
      }
    }
  }
  bool montrer = a && modes[modeChoisi].guide;
  if (!montrer) {
    if (!lv_obj_has_flag(ui.alertePanneau, LV_OBJ_FLAG_HIDDEN)) lv_obj_add_flag(ui.alertePanneau, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  dernierToucher = t;
  if (lv_obj_has_flag(ui.alertePanneau, LV_OBJ_FLAG_HIDDEN)) {
    uint32_t encre = a == 3 ? 0x0A0E14 : 0xFFFFFF;  // texte sombre sur le jaune
    lv_obj_set_style_bg_color(ui.alertePanneau, lv_color_hex(TEINTE[a - 1]), 0);
    lv_label_set_text(ui.alerteTitre, TITRE[a - 1]);
    lv_label_set_text(ui.alerteTexte, QUOI[a - 1]);
    lv_obj_set_style_text_color(ui.alerteTitre, lv_color_hex(encre), 0);
    lv_obj_set_style_text_color(ui.alerteTexte, lv_color_hex(encre), 0);
    lv_obj_remove_flag(ui.alertePanneau, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(ui.alertePanneau);
  }
  uint32_t duree = DUREE_ALERTE_NIVEAU_MS[niveauMission()], ecoule = t - debut;
  lv_bar_set_value(ui.alerteBarre, ecoule >= duree ? 0 : 100 - ecoule * 100 / duree, LV_ANIM_OFF);
}

void construireJeu() {
  const Mode& m = modes[modeChoisi];
  lv_obj_t* scr = nouvelEcran(FOND, FOND);
  lv_obj_t* haut = boite(scr, 0, 0, 800, 84, PANNEAU, 0);
  boite(scr, 0, 84, 800, 3, m.teinte, 0);
  ui.temps = texteA(haut, 18, 3, P64G, ENCRE, "0:00");
  for (uint8_t e = 0; e < MAX_ERREURS; e++) {
    ui.erreur[e] = boite(haut, 222 + e * 52, 20, 44, 44, FOND, 10);
    bordure(ui.erreur[e], TRAIT, 2);
    lv_obj_center(texte(ui.erreur[e], P20, 0xFFFFFF, LV_SYMBOL_CLOSE));
  }
  ui.alerte = boite(haut, 392, 16, 174, 52, OR, 12);
  lv_obj_center(texte(ui.alerte, P26G, SOMBRE, LV_SYMBOL_WARNING " ALERTE"));
  lv_obj_add_flag(ui.alerte, LV_OBJ_FLAG_HIDDEN);
  if (m.batterie) {
    lv_obj_t* zoneBat = bouton(haut, 578, 12, 150, 60, nullptr, P16, PANNEAU, ENCRE, surVeille);
    ui.jauge = lv_bar_create(zoneBat);
    lv_obj_remove_flag(ui.jauge, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(ui.jauge, 134, 30);
    lv_obj_set_pos(ui.jauge, 4, 4);
    lv_obj_set_style_radius(ui.jauge, 6, 0);
    lv_obj_set_style_radius(ui.jauge, 6, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(ui.jauge, lv_color_hex(FOND), 0);
    lv_obj_set_style_bg_opa(ui.jauge, LV_OPA_COVER, 0);
    lv_bar_set_range(ui.jauge, 0, 100);
    ui.jaugeTexte = texte(ui.jauge, P16, 0xFFFFFF, "100 %");
    lv_obj_center(ui.jaugeTexte);
    lv_obj_align(texte(zoneBat, P16, DISCRET, "toucher = veille"), LV_ALIGN_BOTTOM_MID, 0, 0);
  } else {
    lv_obj_align(texte(haut, P16, m.teinte, "MISSION"), LV_ALIGN_TOP_LEFT, 600, 18);
    lv_obj_align(texte(haut, P20G, m.teinte, m.nom), LV_ALIGN_TOP_LEFT, 600, 40);
  }
  ui.abandon = bouton(haut, 738, 18, 48, 48, LV_SYMBOL_POWER, P20, PANNEAU2, DISCRET, surAbandon, 0);

  const char* const nomNav[NB_PAGES_JEU] = {"BOMBE", "BOUTONS", "FILS", "COFFRE", "ALERTES"};
  const char* const sousNav[NB_PAGES_JEU] = {"aide-mémoire", "", "", "", "que faire ?"};
  for (uint8_t i = 0; i < NB_PAGES_JEU; i++) {
    ui.nav[i] = bouton(scr, 0, 87 + i * 79, 170, 78, nullptr, P16, PANNEAU, ENCRE, surPage, i);
    lv_obj_set_style_radius(ui.nav[i], 0, 0);
    lv_obj_set_style_border_side(ui.nav[i], LV_BORDER_SIDE_LEFT, 0);
    lv_obj_set_style_border_width(ui.nav[i], 6, 0);
    lv_obj_set_style_border_opa(ui.nav[i], LV_OPA_COVER, 0);
    texteA(ui.nav[i], 14, 14, P20G, ENCRE, nomNav[i]);
    ui.navEtat[i] = texteA(ui.nav[i], 14, 44, P16, DISCRET, sousNav[i]);
  }
  ui.zone = boite(scr, 170, 84 + 3, L_ZONE, H_ZONE - 3, FOND, 0);
  lv_obj_set_style_bg_opa(ui.zone, LV_OPA_TRANSP, 0);

  if (m.batterie) {
    ui.voile = boite(scr, 0, 87, 800, 393, 0x000000, 0);
    lv_obj_add_flag(ui.voile, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ui.voile, surVoile, LV_EVENT_PRESSED, nullptr);
    ui.voileTitre = texte(ui.voile, P64G, DISCRET, "");
    lv_obj_align(ui.voileTitre, LV_ALIGN_CENTER, 0, -70);
    ui.voileTexte = texte(ui.voile, P26G, ENCRE, "");
    lv_obj_align(ui.voileTexte, LV_ALIGN_CENTER, 0, 10);
    ui.voileBarre = lv_bar_create(ui.voile);
    lv_obj_remove_flag(ui.voileBarre, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(ui.voileBarre, 420, 26);
    lv_obj_align(ui.voileBarre, LV_ALIGN_CENTER, 0, 80);
    lv_bar_set_range(ui.voileBarre, 0, 100);
    lv_obj_set_style_bg_color(ui.voileBarre, lv_color_hex(CHAUD), LV_PART_INDICATOR);
    lv_obj_align(texte(ui.voile, P16, DISCRET, "Lire le manuel vide la batterie. L'écran se met en veille tout seul."), LV_ALIGN_BOTTOM_MID, 0, -24);
  }
  if (m.pannes) {
    ui.panne = boite(scr, 0, 87, 800, 393, 0x00122B, 0);
    lv_obj_add_flag(ui.panne, LV_OBJ_FLAG_CLICKABLE);  // absorbe les touchers pendant la fausse mise à jour
    lv_obj_add_flag(ui.panne, LV_OBJ_FLAG_HIDDEN);
    ui.panneTitre = texte(ui.panne, P36G, ENCRE, "");
    lv_obj_align(ui.panneTitre, LV_ALIGN_CENTER, 0, -70);
    ui.panneTexte = texte(ui.panne, P20, DISCRET, "");
    lv_obj_align(ui.panneTexte, LV_ALIGN_CENTER, 0, -14);
    ui.panneBarre = lv_bar_create(ui.panne);
    lv_obj_remove_flag(ui.panneBarre, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(ui.panneBarre, 460, 22);
    lv_obj_align(ui.panneBarre, LV_ALIGN_CENTER, 0, 50);
    lv_bar_set_range(ui.panneBarre, 0, 100);
    lv_obj_set_style_bg_color(ui.panneBarre, lv_color_hex(FROID), LV_PART_INDICATOR);

    // Piratage : 5 verrous numérotés à toucher dans l'ordre avant que la barre soit pleine.
    ui.pirate = boite(scr, 0, 87, 800, 393, 0x1A0505, 0);
    lv_obj_add_flag(ui.pirate, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(ui.pirate, LV_OBJ_FLAG_HIDDEN);
    lv_obj_align(texte(ui.pirate, P36G, CHAUD, LV_SYMBOL_WARNING "  PIRATAGE EN COURS"), LV_ALIGN_TOP_MID, 0, 14);
    lv_obj_align(texte(ui.pirate, P20, ENCRE, "Touche les verrous dans l'ordre, de 1 à 5, pour bloquer le piratage."), LV_ALIGN_TOP_MID, 0, 66);
    ui.pirateBarre = lv_bar_create(ui.pirate);
    lv_obj_remove_flag(ui.pirateBarre, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(ui.pirateBarre, 700, 20);
    lv_obj_align(ui.pirateBarre, LV_ALIGN_TOP_MID, 0, 108);
    lv_bar_set_range(ui.pirateBarre, 0, 100);
    lv_obj_set_style_bg_color(ui.pirateBarre, lv_color_hex(CHAUD), LV_PART_INDICATOR);
    for (uint8_t i = 0; i < NB_VERROUS; i++) {
      char num[4];
      snprintf(num, sizeof(num), "%u", i + 1);
      ui.verrou[i] = bouton(ui.pirate, 0, 0, 96, 96, num, P36G, PANNEAU2, ENCRE, nullptr);
      lv_obj_set_style_radius(ui.verrou[i], 48, 0);
      bordure(ui.verrou[i], CHAUD, 4);
      lv_obj_add_event_cb(ui.verrou[i], surVerrou, LV_EVENT_PRESSED, (void*)(intptr_t)i);
    }
    for (uint8_t i = 0; i < 6; i++) {
      ui.bande[i] = boite(scr, 0, 100, 800, 20, 0xFFFFFF, 0);
      lv_obj_add_flag(ui.bande[i], LV_OBJ_FLAG_HIDDEN);
    }
  }
  // Appel visio de KELVIN : sa « caméra » à gauche, ce qu'il dit à droite, et un bouton pour raccrocher.
  ui.trans = boite(scr, 0, 87, 800, 393, 0x0B0614, 0);
  lv_obj_add_flag(ui.trans, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(ui.trans, LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text_fmt(texteA(ui.trans, 16, 8, P16, CHAUD, ""), "📞  APPEL VISIO · %s, %s, a pris le contrôle", MECHANT, mechants[mechant].titre);
  lv_obj_t* camera = boite(ui.trans, 14, 36, 406, 286, 0x1A0B2E, 14);
  bordure(camera, 0x7C3AED, 3);
  lv_obj_set_style_clip_corner(camera, true, 0);
  ui.avatar = creerMechant3d(camera, 0, 0);
  ui.direct = texteA(camera, 14, 10, P16, CHAUD, LV_SYMBOL_VIDEO "  EN DIRECT");
  lv_obj_t* nom = boite(camera, 10, 240, 200, 32, 0x000000, 8);
  lv_obj_set_style_bg_opa(nom, LV_OPA_70, 0);
  lv_obj_center(texte(nom, P16, ENCRE, MECHANT));
  lv_obj_t* bulle = boite(ui.trans, 432, 36, 354, 270, PANNEAU, 18);
  ui.transTexte = paragraphe(bulle, 16, 12, 324, P20, ENCRE, "");
  ui.raccrocher = bouton(ui.trans, 494, 318, 230, 60, nullptr, P20G, 0xDC2626, 0xFFFFFF, nullptr);
  lv_obj_set_style_radius(ui.raccrocher, 30, 0);
  lv_obj_add_event_cb(ui.raccrocher, surRaccrocher, LV_EVENT_PRESSED, nullptr);
  ui.raccrocherTexte = texte(ui.raccrocher, P20G, 0xFFFFFF, "📞  RACCROCHER");
  lv_obj_center(ui.raccrocherTexte);
  creerNotifs(scr);
  ui.alertePanneau = boite(scr, 170, 87, 630, 393, 0xDC2626, 0);
  lv_obj_add_flag(ui.alertePanneau, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(ui.alertePanneau, LV_OBJ_FLAG_HIDDEN);
  lv_obj_align(texte(ui.alertePanneau, P26G, 0xFFFFFF, LV_SYMBOL_WARNING "  LA BOMBE SONNE  " LV_SYMBOL_WARNING), LV_ALIGN_TOP_MID, 0, 22);
  ui.alerteTitre = texte(ui.alertePanneau, &police_64g, 0xFFFFFF, "ALERTE");
  lv_obj_align(ui.alerteTitre, LV_ALIGN_TOP_MID, 0, 70);
  ui.alerteTexte = paragraphe(ui.alertePanneau, 35, 170, 560, P26G, 0xFFFFFF, "");
  lv_obj_set_style_text_align(ui.alerteTexte, LV_TEXT_ALIGN_CENTER, 0);
  ui.alerteBarre = lv_bar_create(ui.alertePanneau);
  lv_obj_set_size(ui.alerteBarre, 560, 22);
  lv_obj_set_pos(ui.alerteBarre, 35, 340);
  lv_obj_set_style_bg_color(ui.alerteBarre, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(ui.alerteBarre, LV_OPA_40, 0);
  lv_obj_set_style_bg_color(ui.alerteBarre, lv_color_hex(0xFFFFFF), LV_PART_INDICATOR);
  lv_bar_set_value(ui.alerteBarre, 100, LV_ANIM_OFF);
  construirePage();
  majJeu(millis());
  lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

// ---------------------------------------------------------------------------
// Fin de partie
// ---------------------------------------------------------------------------
static void fondreVoile(void* o, int32_t v) { lv_obj_set_style_bg_opa((lv_obj_t*)o, (lv_opa_t)v, 0); }

void carteChiffre(lv_obj_t* scr, int x, const char* titre, const char* valeur, uint32_t teinte) {
  lv_obj_t* c = boite(scr, x, 196, 230, 124, 0x000000);
  lv_obj_set_style_bg_opa(c, LV_OPA_40, 0);
  lv_obj_align(texte(c, P16, DISCRET, titre), LV_ALIGN_TOP_MID, 0, 16);
  lv_obj_align(texte(c, P36G, teinte, valeur), LV_ALIGN_TOP_MID, 0, 54);
}
void construireFin() {
  bool g = resultat.gagne;
  lv_obj_t* scr = nouvelEcran(g ? 0x06281A : 0x3A0A08, g ? 0x0A0E14 : 0x0A0E14);
  lv_obj_align(texte(scr, P64G, g ? VERT_OK : CHAUD, g ? "BOMBE DÉSAMORCÉE" : "BOUM !"), LV_ALIGN_TOP_MID, 0, 36);
  const char* sous = g ? (resultat.rang == 0 ? "NOUVEAU RECORD !" : "Mission accomplie.") : (resultat.erreurs >= MAX_ERREURS ? "Trois erreurs : la bombe a explosé." : "Le temps est écoulé.");
  lv_obj_align(texte(scr, P26G, g && resultat.rang == 0 ? OR : ENCRE, sous), LV_ALIGN_TOP_MID, 0, 128);
  char tampon[24];
  snprintf(tampon, sizeof(tampon), "%u:%02u", resultat.resteS / 60, resultat.resteS % 60);
  carteChiffre(scr, 35, "TEMPS RESTANT", tampon, ENCRE);
  snprintf(tampon, sizeof(tampon), "%u / %u", resultat.erreurs, MAX_ERREURS);
  carteChiffre(scr, 285, "ERREURS", tampon, resultat.erreurs ? CHAUD : VERT_OK);
  snprintf(tampon, sizeof(tampon), "%u", resultat.points);
  carteChiffre(scr, 535, "SCORE", g ? tampon : "0", OR);
  char mission[64];
  snprintf(mission, sizeof(mission), "%s & %s · mission %s", nomDemineur, nomExpert, modes[modeChoisi].nom);
  lv_obj_align(texte(scr, P16, DISCRET, mission), LV_ALIGN_TOP_MID, 0, 166);
  static char replique[120];
  snprintf(replique, sizeof(replique), "%s : « %s »", MECHANT, g ? mechants[mechant].gagne : mechants[mechant].perdu);
  lv_obj_align(texte(scr, P16, FROID, replique), LV_ALIGN_TOP_MID, 0, 334);
  bouton(scr, 110, 372, 280, 84, LV_SYMBOL_REFRESH "  REJOUER", P26G, g ? VERT_OK : CHAUD, g ? SOMBRE : 0xFFFFFF, surAller, E_BRIEFING);
  bouton(scr, 410, 372, 280, 84, LV_SYMBOL_HOME "  MENU", P26G, PANNEAU2, ENCRE, surAller, E_ACCUEIL);

  // Éclair qui s'estompe : blanc pour l'explosion, vert pour la victoire.
  lv_obj_t* eclair = boite(scr, 0, 0, 800, 480, g ? VERT_OK : 0xFFFFFF, 0);
  lv_anim_t an;
  lv_anim_init(&an);
  lv_anim_set_var(&an, eclair);
  lv_anim_set_exec_cb(&an, fondreVoile);
  lv_anim_set_values(&an, 255, 0);
  lv_anim_set_duration(&an, 900);
  lv_anim_start(&an);
  lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

// ---------------------------------------------------------------------------
// Comment jouer
// ---------------------------------------------------------------------------
void carteTuto(lv_obj_t* scr, int x, int l, uint32_t teinte, const char* titre, const char* corps) {
  lv_obj_t* c = boite(scr, x, 96, l, 268, PANNEAU);
  boite(c, 0, 0, l, 8, teinte, 0);
  texteA(c, 18, 24, P26G, teinte, titre);
  paragraphe(c, 18, 66, l - 36, P16, ENCRE, corps);
}
void construireTuto() {
  lv_obj_t* scr = nouvelEcran();
  const char* const titre[NB_PAGES_TUTO] = {"DEUX JOUEURS, DEUX RÔLES", "LA BOMBE", "LIRE LES VOYANTS", "TROIS MODULES", "LES ALERTES", "ERREURS ET BATTERIE"};
  enTete(scr, titre[pageTuto]);
  if (pageTuto == 1) {  // maquette 3D : où se trouve chaque élément de la bombe
    creerBombe3d(scr, 16, 80);
    lv_obj_align(texte(scr, P16, DISCRET, LV_SYMBOL_REFRESH "  Fais glisser ton doigt pour la tourner"), LV_ALIGN_TOP_LEFT, 70, 362);
    const char* const nom[5] = {"ANNEAU", "VOYANTS", "BOUTONS", "MOLETTE", "FILS"};
    const char* const role[5] = {"minuteur et aiguille du coffre", "1, 2, 3, spécial, erreurs", "4 de couleur + le NOIR", "à droite de l'anneau", "sous la trappe rouge"};
    const uint32_t teinte[5] = {TEINTE[VERT], TEINTE[VIOLET], TEINTE[BLEU], 0xC8D2DE, TEINTE[JAUNE]};
    for (uint8_t i = 0; i < 5; i++) {
      lv_obj_t* l = boite(scr, 432, 84 + i * 57, 352, 50, PANNEAU, 10);
      boite(l, 0, 0, 8, 50, teinte[i], 0);
      lv_obj_set_style_clip_corner(l, true, 0);
      texteA(l, 22, 3, P20G, ENCRE, nom[i]);
      texteA(l, 22, 27, P16, DISCRET, role[i]);
    }
  } else switch (pageTuto > 1 ? pageTuto - 1 : 0) {
    case 0:
      carteTuto(scr, 16, 376, CHAUD, "LE DÉMINEUR", "Il tient la bombe et ne voit pas cet écran.\n\nIl décrit ce qu'il voit : la couleur des voyants, la position de ses fils.\n\nIl fait exactement les gestes que l'expert lui dicte.");
      carteTuto(scr, 408, 376, FROID, "L'EXPERT", "Il a cet écran et ne voit pas la bombe.\n\nIl pose des questions, cherche la réponse dans le manuel et dicte les gestes.\n\nImpossible de gagner sans se parler : gardez votre sang-froid.");
      break;
    case 1:
      schemaBarrette(scr, 107, 92);
      paragraphe(scr, 60, 244, 680, P16, ENCRE,
                 "Les VOYANTS 1, 2 et 3 : un par module. Leur couleur change à chaque partie et dit quelle ligne du manuel lire. "
                 "Un voyant s'éteint quand son module est désamorcé. Le 4e est le VOYANT SPÉCIAL : sa couleur peut inverser une consigne.\n"
                 "L'anneau lumineux est le minuteur : ses voyants s'éteignent un à un. Son point blanc sert au coffre.");
      break;
    case 2:
      carteTuto(scr, 16, 250, TEINTE[BLEU], "BOUTONS", "Appuyer sur les 4 boutons de couleur dans le bon ordre.\n\nL'ordre dépend du voyant 1 et du voyant spécial.");
      carteTuto(scr, 275, 250, OR, "FILS", "Rebrancher les 4 fils comme le manuel l'indique, puis valider avec le bouton NOIR.\n\nLa réponse dépend du voyant 2 et de la position des fils au départ.");
      carteTuto(scr, 534, 250, TEINTE[VIOLET], "COFFRE", "Avec la molette, amener le point blanc sur 3 heures de suite, en appuyant sur la molette à chaque fois.\n\nLes heures dépendent du voyant 3.");
      break;
    case 3:
      paragraphe(scr, 40, 92, 720, P16, ENCRE, "De temps en temps, l'anneau clignote et la bombe sonne. Le démineur dit la couleur, l'expert répond aussitôt :");
      for (uint8_t a = 0; a < NB_ALERTES; a++) {
        int x = 40 + (a % 2) * 368, y = 152 + (a / 2) * 84;
        pastille(scr, x, y, 130, 64, COULEUR_ALERTE[a], P20G);
        paragraphe(scr, x + 144, y + 8, 210, P20G, ENCRE, TEXTE_ACTION[ACTION_ALERTE[a]]);
      }
      paragraphe(scr, 40, 328, 720, P16, OR, "Vous avez 9 secondes. Tout autre appui pendant une alerte compte comme une erreur.");
      break;
    default:
      carteTuto(scr, 16, 250, CHAUD, "3 ERREURS", "À la troisième erreur, la bombe explose.\n\nChaque erreur accélère aussi le minuteur d'un quart.");
      carteTuto(scr, 275, 250, OR, "LE SCORE", "Plus il reste de temps et moins il y a d'erreurs, plus le score est élevé.\n\nAgent : score × 2.\nExpert : score × 3.");
      carteTuto(scr, 534, 250, FROID, "LA TABLETTE", "En mission Expert, cet écran a une batterie : lire le manuel la vide.\n\n" "Le poseur de bombe le sabote aussi : spam de SMS, piratage, écran retourné…");
      break;
  }
  if (pageTuto > 0) bouton(scr, 16, 388, 200, 72, LV_SYMBOL_LEFT "  Précédent", P20G, PANNEAU2, ENCRE, surTuto, -1);
  for (uint8_t i = 0; i < NB_PAGES_TUTO; i++) boite(scr, 340 + i * 26, 418, i == pageTuto ? 22 : 12, 12, i == pageTuto ? OR : TRAIT, 6);
  if (pageTuto + 1 < NB_PAGES_TUTO) bouton(scr, 584, 388, 200, 72, "Suivant  " LV_SYMBOL_RIGHT, P20G, CHAUD, 0xFFFFFF, surTuto, 1);
  else bouton(scr, 584, 388, 200, 72, LV_SYMBOL_PLAY "  JOUER", P20G, CHAUD, 0xFFFFFF, surAller, E_MODES);
  lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

// ---------------------------------------------------------------------------
// Réglages
// ---------------------------------------------------------------------------
enum : uint8_t { R_BOUTONS, R_FILS, R_COFFRE, R_ALERTES, R_BATTERIE, R_GUIDE, R_SON, R_PANNES };
static void surInterrupteur(lv_event_t* e) {
  uint8_t r = (uint8_t)(intptr_t)lv_event_get_user_data(e);
  lv_obj_t* sw = lv_event_get_target_obj(e);
  bool on = lv_obj_has_state(sw, LV_STATE_CHECKED);
  Mode& p = modes[MODE_PERSO];
  if (r <= R_COFFRE) {
    uint8_t masque = on ? p.modules | (1 << r) : p.modules & ~(1 << r);
    if ((masque & 7) == 0) {  // il faut garder au moins un module
      lv_obj_add_state(sw, LV_STATE_CHECKED);
      return;
    }
    p.modules = masque & 7;
  } else if (r == R_ALERTES) p.alertes = on;
  else if (r == R_BATTERIE) p.batterie = on;
  else if (r == R_GUIDE) p.guide = on;
  else if (r == R_PANNES) p.pannes = on;
  else sonBombe = on;
  sauverReglages();
}
static void surDuree(lv_event_t* e) {
  int minutes = lv_slider_get_value(lv_event_get_target_obj(e));
  modes[MODE_PERSO].dureeS = minutes * 60;
  if (ui.valeurDuree) lv_label_set_text_fmt(ui.valeurDuree, "%d min", minutes);
  if (lv_event_get_code(e) == LV_EVENT_RELEASED) sauverReglages();
}
static void surEffacer(lv_event_t*) {
  effacerScores();
  ecranDemande = E_REGLAGES;
}
void ligneReglage(lv_obj_t* parent, int y, const char* nom, uint8_t reglage, bool valeur) {
  texteA(parent, 18, y + 6, P20, ENCRE, nom);
  lv_obj_t* sw = lv_switch_create(parent);
  lv_obj_set_size(sw, 64, 34);
  lv_obj_set_pos(sw, 286, y);
  lv_obj_set_style_bg_color(sw, lv_color_hex(VERT_OK), (uint32_t)LV_PART_INDICATOR | (uint32_t)LV_STATE_CHECKED);
  if (valeur) lv_obj_add_state(sw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(sw, surInterrupteur, LV_EVENT_VALUE_CHANGED, (void*)(intptr_t)reglage);
}
void construireReglages() {
  lv_obj_t* scr = nouvelEcran();
  enTete(scr, "RÉGLAGES");
  const Mode& p = modes[MODE_PERSO];
  lv_obj_t* g = boite(scr, 16, 84, 376, 380, PANNEAU);
  texteA(g, 18, 14, P16, OR, "MISSION PERSO");
  texteA(g, 18, 46, P20, ENCRE, "Durée");
  ui.valeurDuree = texteA(g, 270, 46, P20G, OR, "");
  lv_label_set_text_fmt(ui.valeurDuree, "%u min", p.dureeS / 60);
  lv_obj_t* s = lv_slider_create(g);
  lv_obj_set_size(s, 316, 14);
  lv_obj_set_pos(s, 28, 88);
  lv_slider_set_range(s, 1, 10);
  lv_slider_set_value(s, p.dureeS / 60, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(s, lv_color_hex(OR), LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(s, lv_color_hex(OR), LV_PART_KNOB);
  lv_obj_set_style_pad_all(s, 8, LV_PART_KNOB);
  lv_obj_add_event_cb(s, surDuree, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(s, surDuree, LV_EVENT_RELEASED, nullptr);
  ligneReglage(g, 124, "Module Boutons", R_BOUTONS, p.modules & 1);
  ligneReglage(g, 166, "Module Fils", R_FILS, p.modules & 2);
  ligneReglage(g, 208, "Module Coffre", R_COFFRE, p.modules & 4);
  ligneReglage(g, 250, "Alertes", R_ALERTES, p.alertes);
  ligneReglage(g, 292, "Batterie de l'écran", R_BATTERIE, p.batterie);
  ligneReglage(g, 334, "Manuel guidé", R_GUIDE, p.guide);

  lv_obj_t* d = boite(scr, 408, 84, 376, 380, PANNEAU);
  texteA(d, 18, 14, P16, FROID, "GÉNÉRAL");
  ligneReglage(d, 46, "Son de la bombe", R_SON, sonBombe);
  ligneReglage(d, 92, "Sabotages du méchant", R_PANNES, p.pannes);
  paragraphe(d, 18, 140, 340, P16, DISCRET, "Sabotages : spam de SMS, piratage, écran retourné, black-out, défis sur la bombe… Réglage de la mission PERSO.");
  ui.statut = boite(d, 18, 232, 340, 40, FOND, 20);
  ui.statutTexte = texte(ui.statut, P16, DISCRET, "");
  lv_obj_center(ui.statutTexte);
  bouton(d, 18, 306, 340, 56, LV_SYMBOL_TRASH "  Effacer les scores", P20G, PANNEAU2, CHAUD, surEffacer);
  lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

// ---------------------------------------------------------------------------
// Scores
// ---------------------------------------------------------------------------
void construireScores() {
  lv_obj_t* scr = nouvelEcran();
  enTete(scr, "MEILLEURS SCORES");
  if (scores[0].points == 0) {
    lv_obj_align(texte(scr, P20, DISCRET, "Aucune bombe désamorcée pour l'instant."), LV_ALIGN_CENTER, 0, 0);
  }
  for (uint8_t i = 0; i < NB_SCORES && scores[i].points; i++) {
    const Score& s = scores[i];
    const Mode& m = modes[s.mode % NB_MODES];
    lv_obj_t* l = boite(scr, 60, 92 + i * 74, 680, 64, PANNEAU);
    if (i == 0) bordure(l, OR, 2);
    char tampon[16];
    snprintf(tampon, sizeof(tampon), "%u", i + 1);
    lv_obj_t* rang = boite(l, 12, 10, 44, 44, i == 0 ? OR : PANNEAU2, 22);
    lv_obj_center(texte(rang, P20G, i == 0 ? SOMBRE : ENCRE, tampon));
    snprintf(tampon, sizeof(tampon), "%u", s.points);
    lv_obj_align(texte(l, P36G, i == 0 ? OR : ENCRE, tampon), LV_ALIGN_RIGHT_MID, -62, 0);
    lv_obj_align(texte(l, P16, DISCRET, "pts"), LV_ALIGN_RIGHT_MID, -24, 6);
    char equipe[40];
    snprintf(equipe, sizeof(equipe), "%s & %s", s.demineur, s.expert);
    texteA(l, 72, 7, P20G, ENCRE, equipe);
    char detail[64];
    snprintf(detail, sizeof(detail), "%s · reste %u:%02u · %u erreur%s", m.nom, s.resteS / 60, s.resteS % 60, s.erreurs, s.erreurs > 1 ? "s" : "");
    texteA(l, 72, 35, P16, m.teinte, detail);
  }
  lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

// ---------------------------------------------------------------------------
// Enchaînement des écrans
// ---------------------------------------------------------------------------
void majStatut() {
  static uint8_t vu = 255;
  static lv_obj_t* pour = nullptr;
  if (!ui.statutTexte) return;
  uint8_t s = !bombe.liaison ? 0 : bombe.perime ? 2 : 1;
  if (s == vu && pour == ui.statutTexte) return;
  vu = s;
  pour = ui.statutTexte;
  lv_label_set_text(ui.statutTexte, s == 0 ? LV_SYMBOL_WARNING "  Bombe introuvable : allume-la" : s == 2 ? LV_SYMBOL_WARNING "  Bombe : règles différentes" : LV_SYMBOL_OK "  Bombe connectée");
  lv_obj_set_style_text_color(ui.statutTexte, lv_color_hex(s == 1 ? VERT_OK : s == 2 ? OR : CHAUD), 0);
}

void nouvellePartie() {
  panne.type = panne.derniere = PAS_DE_PANNE;
  scenario.parle = false;
  scenario.intro = true;
  uint8_t ancien = mechant;
  do mechant = esp_random() % NB_MECHANTS;
  while (mechant == ancien);
  scenario.erreursVues = bombe.erreurs;
  scenario.resolusVus = bombe.resolus;
  panne.prochaine = millis() + 18000 + esp_random() % 12000;
  batterie = 100;
  allume = true;
  dernierToucher = millis();
  pageJeu = PG_BOMBE;
  confirmerAbandon = false;
  selSerie = selDepart = 255;
  for (uint8_t m = 0; m < NB_MODULES; m++) selTemoin[m] = 255;
}

// À appeler à chaque tour de boucle, après lv_timer_handler().
void rafraichirInterface(uint32_t t) {
  static uint32_t avant = 0;
  static uint8_t partieVue = 255;
  uint32_t dt = t - avant;
  avant = t;

  // 1. Ce que l'état de la bombe impose
  if (bombe.liaison && bombe.etat == EN_JEU && (ecran != E_JEU || bombe.partie != partieVue) && ecranDemande != E_JEU) {
    partieVue = bombe.partie;
    nouvellePartie();
    ecranDemande = E_JEU;
  }
  if (ecran == E_JEU && ecranDemande == E_AUCUN) {
    if (bombe.liaison && (bombe.etat == DESAMORCEE || bombe.etat == EXPLOSEE)) {
      resultat.gagne = bombe.etat == DESAMORCEE;
      resultat.resteS = bombe.resteS;
      resultat.erreurs = bombe.erreurs;
      resultat.points = resultat.gagne ? calculerPoints(bombe.resteS, bombe.erreurs, modeChoisi) : 0;
      resultat.rang = 255;
      if (resultat.gagne) {
        Score s = {resultat.points, resultat.resteS, resultat.erreurs, modeChoisi, "", ""};
        strlcpy(s.demineur, nomDemineur[0] ? nomDemineur : "DEMINEUR", sizeof(s.demineur));
        strlcpy(s.expert, nomExpert[0] ? nomExpert : "EXPERT", sizeof(s.expert));
        resultat.rang = classer(s);
      }
      ecranDemande = E_FIN;
    } else if (!bombe.liaison || bombe.etat == ATTENTE) {
      ecranDemande = E_ACCUEIL;
    }
  }
  if (ecran == E_BRIEFING && etatBriefing == 1 && !commandeEnCours() && bombe.etat != EN_JEU) {
    etatBriefing = 2;
    majBriefing();
  }

  // 2. Batterie de l'écran : elle ne se vide que manuel allumé, en cours de partie
  // (elle ne baisse pas non plus pendant que KELVIN parle ou sabote : ce serait injuste)
  if (ecran == E_JEU && modes[modeChoisi].batterie && allume && panne.type == PAS_DE_PANNE && !scenario.parle) {
    batterie -= 100.0f * dt / AUTONOMIE_MS;
    if (batterie <= 0) {
      batterie = 0;
      allume = false;
    } else if (t - dernierToucher > VEILLE_AUTO_MS) {
      allume = false;
    }
  }
  if (batterie > 100) batterie = 100;

  // 3. Changement d'écran
  if (ecranDemande != E_AUCUN) {
    Ecran e = ecranDemande;
    ecranDemande = E_AUCUN;
    ecran = e;
    if (e == E_BRIEFING) etatBriefing = 0;
    switch (e) {
      case E_ACCUEIL: construireAccueil(); break;
      case E_MODES: construireModes(); break;
      case E_BRIEFING: construireBriefing(); break;
      case E_JEU: construireJeu(); break;
      case E_FIN: construireFin(); break;
      case E_TUTO: construireTuto(); break;
      case E_REGLAGES: construireReglages(); break;
      case E_SCORES: construireScores(); break;
      case E_NOMS: construireNoms(); break;
      default: break;
    }
    pageARefaire = false;
    Serial.printf("Ecran %s\n", NOM_ECRAN[e]);
  }

  // 4. Mises à jour légères
  if (ecran == E_JEU) {
    if (pageARefaire) {
      pageARefaire = false;
      construirePage();
    }
    majJeu(t);
    majAlerte(t);
    majPanne(t);
  }
  if (ecran == E_BRIEFING) {
    static bool liaisonVue = false;
    if (liaisonVue != bombe.liaison) {
      liaisonVue = bombe.liaison;
      majBriefing();
    }
  }
  animerBombe3d(t);
  majStatut();
}
