// regles.h : toutes les règles du jeu. C'est la source unique du manuel de l'expert :
// la bombe l'imprime sur le port série (commande "m") et l'écran l'affiche.
// Modifier une table ici suffit pour changer le jeu.
// Ce fichier doit être identique dans SangFroid/ et SangFroidEcran/.
#pragma once
#include <stdint.h>

// Couleurs que peut prendre un voyant de la bombe.
enum Couleur : uint8_t { ROUGE, VERT, BLEU, JAUNE, VIOLET, BLANC, NB_COULEURS };
static const char* const NOM_COULEUR[NB_COULEURS] = {"ROUGE", "VERT", "BLEU", "JAUNE", "VIOLET", "BLANC"};

enum Bouton : uint8_t { B_ROUGE, B_VERT, B_BLEU, B_JAUNE, B_NOIR, NB_BOUTONS };
static const char* const NOM_BOUTON[NB_BOUTONS] = {"ROUGE", "VERT", "BLEU", "JAUNE", "NOIR"};

// Les 4 fils. Chacun a un départ et une arrivée de sa couleur.
enum Fil : uint8_t { F_ROUGE, F_BLANC, F_NOIR, F_JAUNE, NB_FILS, AUCUN = NB_FILS };
static const char* const NOM_FIL[NB_FILS + 1] = {"ROUGE", "BLANC", "NOIR", "JAUNE", "DEBRANCHE"};

// Un module = un témoin lumineux + un type de manipulation.
enum Module : uint8_t { M_BOUTONS, M_FILS, M_COFFRE, NB_MODULES };
static const char* const NOM_MODULE[NB_MODULES] = {"BOUTONS", "FILS", "COFFRE"};
static const uint8_t SOURCE_ALERTE = NB_MODULES;  // "module" fautif quand une alerte est ratée

enum Etat : uint8_t { ATTENTE, EN_JEU, DESAMORCEE, EXPLOSEE };
static const char* const NOM_ETAT[] = {"ATTENTE", "EN_JEU", "DESAMORCEE", "EXPLOSEE"};

// --- Règles générales -----------------------------------------------------------
// 3 erreurs : explosion. Chaque erreur accélère le minuteur d'un quart.
static const uint8_t MAX_ERREURS = 3;

// Le VOYANT DE SÉRIE (4e voyant de la barrette) est d'une couleur chaude ou froide.
static inline bool serieFroide(uint8_t serie) { return serie == VERT || serie == BLEU || serie == BLANC; }

// --- Module 1 : BOUTONS ---------------------------------------------------------
// Selon la couleur du témoin 1, appuyer sur les 4 boutons de couleur dans cet ordre.
// Si le voyant de série est FROID, la séquence se lit à l'envers (de droite à gauche).
static const uint8_t LONGUEUR_BOUTONS = 4;
static const uint8_t REGLE_BOUTONS[NB_COULEURS][LONGUEUR_BOUTONS] = {
  /* ROUGE  */ {B_BLEU,  B_JAUNE, B_ROUGE, B_VERT},
  /* VERT   */ {B_JAUNE, B_ROUGE, B_BLEU,  B_VERT},
  /* BLEU   */ {B_VERT,  B_BLEU,  B_JAUNE, B_ROUGE},
  /* JAUNE  */ {B_ROUGE, B_VERT,  B_JAUNE, B_BLEU},
  /* VIOLET */ {B_JAUNE, B_VERT,  B_ROUGE, B_BLEU},
  /* BLANC  */ {B_VERT,  B_ROUGE, B_BLEU,  B_JAUNE},
};
static inline uint8_t boutonAttendu(uint8_t temoin, uint8_t serie, uint8_t rang) {
  return REGLE_BOUTONS[temoin][serieFroide(serie) ? LONGUEUR_BOUTONS - 1 - rang : rang];
}

// --- Module 2 : FILS ------------------------------------------------------------
// Le câblage à obtenir dépend de la couleur du témoin 2 ET de la façon dont les fils
// étaient branchés AU MOMENT où la bombe a été armée :
//   EN_ORDRE : les 4 fils vont sur leur couleur    MELANGE : 1 à 3 fils sur leur couleur
//   EN_VRAC  : aucun fil sur sa couleur (y compris tout débranché)
// Chaque ligne donne l'arrivée du départ ROUGE, BLANC, NOIR, JAUNE. On valide avec le bouton NOIR.
enum Depart : uint8_t { EN_ORDRE, MELANGE, EN_VRAC, NB_DEPARTS };
static const char* const NOM_DEPART[NB_DEPARTS] = {"EN ORDRE", "MELANGE", "EN VRAC"};
static const uint8_t REGLE_FILS[NB_COULEURS][NB_DEPARTS][NB_FILS] = {
  /* ROUGE  */ {{F_BLANC, F_ROUGE, F_JAUNE, F_NOIR},  {F_ROUGE, F_NOIR,  F_BLANC, AUCUN},   {F_ROUGE, F_BLANC, F_NOIR,  F_JAUNE}},
  /* VERT   */ {{F_ROUGE, F_BLANC, F_JAUNE, F_NOIR},  {F_JAUNE, F_BLANC, AUCUN,   F_ROUGE}, {F_BLANC, F_NOIR,  F_JAUNE, F_ROUGE}},
  /* BLEU   */ {{F_NOIR,  F_JAUNE, F_ROUGE, F_BLANC}, {AUCUN,   F_ROUGE, F_NOIR,  F_BLANC}, {F_ROUGE, F_JAUNE, F_NOIR,  AUCUN}},
  /* JAUNE  */ {{AUCUN,   F_BLANC, F_NOIR,  F_ROUGE}, {F_BLANC, F_ROUGE, F_NOIR,  F_JAUNE}, {F_NOIR,  AUCUN,   F_ROUGE, F_JAUNE}},
  /* VIOLET */ {{F_JAUNE, F_NOIR,  F_BLANC, F_ROUGE}, {F_ROUGE, F_BLANC, F_NOIR,  F_JAUNE}, {AUCUN,   AUCUN,   F_BLANC, F_NOIR}},
  /* BLANC  */ {{F_BLANC, F_NOIR,  F_ROUGE, AUCUN},   {F_NOIR,  F_ROUGE, F_JAUNE, F_BLANC}, {F_JAUNE, F_ROUGE, AUCUN,   F_BLANC}},
};
// Classe un câblage (arrivée de chaque départ) dans une des trois familles de départ.
static inline uint8_t familleDepart(const uint8_t arrivee[NB_FILS]) {
  uint8_t droits = 0;
  for (uint8_t f = 0; f < NB_FILS; f++)
    if (arrivee[f] == f) droits++;
  return droits == NB_FILS ? EN_ORDRE : droits == 0 ? EN_VRAC : MELANGE;
}

// --- Module 3 : COFFRE ----------------------------------------------------------
// Un curseur blanc se déplace sur l'anneau avec la molette, comme l'aiguille d'une horloge.
// Selon la couleur du témoin 3, l'amener sur trois heures successives en appuyant sur la
// molette à chaque fois. Chaque erreur déjà commise sur la bombe AJOUTE une heure à toutes
// les heures (après 12 on repart à 1). Une faute fait recommencer à la première heure.
static const uint8_t LONGUEUR_COFFRE = 3;
static const uint8_t NB_HEURES = 12;
static const uint8_t REGLE_COFFRE[NB_COULEURS][LONGUEUR_COFFRE] = {
  /* ROUGE  */ {3, 10, 6},
  /* VERT   */ {8, 1, 5},
  /* BLEU   */ {11, 4, 9},
  /* JAUNE  */ {2, 7, 12},
  /* VIOLET */ {6, 9, 1},
  /* BLANC  */ {10, 5, 2},
};
// Heure à atteindre (1 à 12) compte tenu des erreurs déjà commises.
static inline uint8_t heureCoffre(uint8_t temoin, uint8_t rang, uint8_t erreurs) {
  return (uint8_t)((REGLE_COFFRE[temoin][rang] - 1 + erreurs) % NB_HEURES) + 1;
}

// --- ALERTES --------------------------------------------------------------------
// De temps en temps la bombe sonne et tout l'anneau clignote d'une couleur.
// Il faut faire la bonne action avant la fin de l'alerte, sinon c'est une erreur.
// Tout autre appui (bouton ou molette) pendant l'alerte est une erreur.
enum ActionAlerte : uint8_t { A_BOUTON_NOIR, A_MOLETTE, A_BRUIT, A_RIEN, NB_ACTIONS };
static const uint8_t NB_ALERTES = 4;
static const uint8_t COULEUR_ALERTE[NB_ALERTES] = {ROUGE, BLEU, JAUNE, VIOLET};
static const uint8_t ACTION_ALERTE[NB_ALERTES] = {A_BOUTON_NOIR, A_MOLETTE, A_BRUIT, A_RIEN};
static const uint16_t DUREE_ALERTE_MS = 9000;
// Durée d'une alerte selon le niveau (0 facile, 1 moyen, 2 difficile).
static const uint16_t DUREE_ALERTE_NIVEAU_MS[3] = {20000, 14000, 9000};
static const uint16_t GRACE_ALERTE_MS = 1200;   // au début de l'alerte, les appuis sont ignorés
static const uint8_t PREMIERE_ALERTE_MIN_S = 25, PREMIERE_ALERTE_MAX_S = 40;
static const uint8_t ALERTE_MIN_S = 30, ALERTE_MAX_S = 50;  // délai entre deux alertes
static const uint8_t ALERTE_FIN_S = 15;         // plus d'alerte dans les dernières secondes

// Empreinte des tables : la bombe l'envoie à l'écran, qui signale si son manuel
// n'a pas été compilé avec les mêmes règles.
static inline uint32_t sommeRegles() {
  uint32_t h = 2166136261UL;
  auto ajoute = [&h](const void* p, uint32_t n) {
    const uint8_t* o = (const uint8_t*)p;
    while (n--) h = (h ^ *o++) * 16777619UL;
  };
  ajoute(REGLE_BOUTONS, sizeof(REGLE_BOUTONS));
  ajoute(REGLE_FILS, sizeof(REGLE_FILS));
  ajoute(REGLE_COFFRE, sizeof(REGLE_COFFRE));
  ajoute(COULEUR_ALERTE, sizeof(COULEUR_ALERTE));
  ajoute(ACTION_ALERTE, sizeof(ACTION_ALERTE));
  return h;
}
