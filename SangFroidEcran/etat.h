// etat.h : ce que l'écran sait (état de la bombe, missions, réglages, scores, batterie).
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "regles.h"
#include "liaison.h"

// --- Missions (modes de jeu) ---
struct Mode {
  const char* nom;
  uint32_t teinte;
  uint16_t dureeS;
  uint8_t modules;       // bit m = module m présent
  bool alertes;          // la bombe déclenche des alertes
  bool batterie;         // l'écran de l'expert a une batterie qui se vide
  bool guide;            // manuel guidé (l'écran calcule la réponse) ou tables complètes
  bool pannes;           // sabotages de KELVIN : fausse mise à jour, bug, flou, piratage, écran retourné, black-out
  uint8_t multiplicateur;  // du score
};
enum : uint8_t { MODE_RECRUE, MODE_AGENT, MODE_EXPERT, MODE_PERSO, NB_MODES };
Mode modes[NB_MODES] = {
  {"RECRUE", 0x34D399, 480, 7, true, false, true, false, 1},
  {"AGENT", 0x38BDF8, 360, 7, true, false, false, false, 2},
  {"EXPERT", 0xFF4D3D, 300, 7, true, true, false, true, 3},
  {"PERSO", 0xFFC53D, 300, 7, true, false, true, false, 1},  // remplacé par les réglages enregistrés
};
uint8_t modeChoisi = MODE_RECRUE;
// Difficulté envoyée à la bombe : 0 facile (Recrue), 1 moyen (Agent, Perso), 2 difficile (Expert).
inline uint8_t niveauMission() { return modeChoisi == MODE_RECRUE ? 0 : modeChoisi == MODE_EXPERT ? 2 : 1; }
bool sonBombe = true;

// --- État de la bombe, reçu par radio ---
struct {
  bool liaison = false;
  uint8_t etat = ATTENTE, erreurs = 0, resolus = 0, modules = 7, alerte = 0, partie = 0;
  uint16_t resteS = 0, dureeS = 300;
  bool perime = false;
  uint32_t jeton = 0;
  uint8_t defi = 0, defisGagnes = 0, defisPerdus = 0;
} bombe;

// --- Batterie simulée de l'écran ---
const uint32_t AUTONOMIE_MS = 110000;   // lecture totale possible avec une batterie pleine
const float COUT_REVEIL = 2.0f;         // % perdus à chaque allumage
const uint32_t VEILLE_AUTO_MS = 12000;  // extinction sans toucher l'écran
const float SEUIL_PLAT = 5.0f;          // en dessous : il faut recharger
const float GAIN_TAPE = 1.5f;           // % regagnés par tape quand elle est à plat
bool ecranRetourne = false;  // sabotage : toute l'image (et le tactile) tête en bas
float batterie = 100;
bool allume = true;
uint32_t dernierToucher = 0;

// --- Scores ---
const uint8_t LONGUEUR_NOM = 10;
struct Score {
  uint16_t points, resteS;
  uint8_t erreurs, mode;
  char demineur[LONGUEUR_NOM + 1], expert[LONGUEUR_NOM + 1];
};
// Noms de l'équipe en cours, demandés avant la partie.
char nomDemineur[LONGUEUR_NOM + 1] = "", nomExpert[LONGUEUR_NOM + 1] = "";
const uint8_t NB_SCORES = 5;
Score scores[NB_SCORES] = {};
struct {
  bool gagne = false;
  uint16_t resteS = 0, points = 0;
  uint8_t erreurs = 0, rang = 255;
} resultat;

Preferences prefs;

void chargerReglages() {
  prefs.begin("sfecran", false);
  Mode& p = modes[MODE_PERSO];
  p.dureeS = prefs.getUShort("duree", p.dureeS);
  p.modules = prefs.getUChar("modules", p.modules);
  p.alertes = prefs.getBool("alertes", p.alertes);
  p.batterie = prefs.getBool("batterie", p.batterie);
  p.guide = prefs.getBool("guide", p.guide);
  p.pannes = prefs.getBool("pannes", p.pannes);
  sonBombe = prefs.getBool("son", true);
  modeChoisi = prefs.getUChar("mode", MODE_RECRUE) % NB_MODES;
  if (prefs.getBytesLength("classement") == sizeof(scores)) prefs.getBytes("classement", scores, sizeof(scores));
  prefs.getString("demineur", nomDemineur, sizeof(nomDemineur));
  prefs.getString("expert", nomExpert, sizeof(nomExpert));
}
void sauverReglages() {
  const Mode& p = modes[MODE_PERSO];
  prefs.putUShort("duree", p.dureeS);
  prefs.putUChar("modules", p.modules);
  prefs.putBool("alertes", p.alertes);
  prefs.putBool("batterie", p.batterie);
  prefs.putBool("guide", p.guide);
  prefs.putBool("pannes", p.pannes);
  prefs.putBool("son", sonBombe);
  prefs.putUChar("mode", modeChoisi);
  prefs.putString("demineur", nomDemineur);
  prefs.putString("expert", nomExpert);
}
void effacerScores() {
  memset(scores, 0, sizeof(scores));
  prefs.putBytes("classement", scores, sizeof(scores));
}
// Range un score dans le classement. Renvoie son rang (0 = record) ou 255 s'il n'y entre pas.
uint8_t classer(const Score& s) {
  for (uint8_t i = 0; i < NB_SCORES; i++) {
    if (s.points > scores[i].points) {
      for (uint8_t j = NB_SCORES - 1; j > i; j--) scores[j] = scores[j - 1];
      scores[i] = s;
      prefs.putBytes("classement", scores, sizeof(scores));
      return i;
    }
  }
  return 255;
}
uint16_t calculerPoints(uint16_t resteS, uint8_t erreurs, uint8_t mode) {
  return (uint16_t)min<uint32_t>(65000, (resteS * 10UL + (MAX_ERREURS - erreurs) * 200UL) * modes[mode].multiplicateur);
}

// Définies dans SangFroidEcran.ino.
void envoyerCommande(uint8_t commande, uint16_t valeur = 0);
bool commandeEnCours();
