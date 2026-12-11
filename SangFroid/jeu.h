// jeu.h : logique de la partie, sans aucune dépendance au matériel.
// Le croquis lui transmet les actions du joueur et lit l'état pour piloter les LED.
#pragma once
#include "regles.h"

enum TypeEvt : uint8_t { EVT_DEBUT, EVT_ERREUR, EVT_MODULE_OK, EVT_VICTOIRE, EVT_EXPLOSION, EVT_ALERTE, EVT_ALERTE_OK, EVT_AVANCE };
struct Evt {
  TypeEvt type;
  uint8_t module;
};

class Jeu {
 public:
  Etat etat = ATTENTE;
  uint8_t erreurs = 0;
  bool resolu[NB_MODULES] = {};
  uint8_t indice[NB_MODULES] = {};  // couleur du témoin de chaque module
  uint8_t serie = ROUGE;            // couleur du voyant de série
  uint8_t depart = EN_ORDRE;        // famille du câblage au moment de l'armement
  uint8_t curseur = 0;              // position du curseur du coffre : 0 = 12 h, 1 = 1 h ... 11 = 11 h
  uint8_t progBoutons = 0;          // boutons déjà bien appuyés
  uint8_t progCoffre = 0;           // heures du coffre déjà validées
  bool alerte = false;
  uint8_t typeAlerte = 0;           // rang dans COULEUR_ALERTE / ACTION_ALERTE
  uint8_t partie = 0;               // augmente à chaque armement
  uint8_t modules = 0;              // bit m = module m présent dans cette partie
  uint32_t dureeMs = 0;

  // arriveeDepart : arrivée de chaque départ à l'instant de l'armement.
  void demarrer(uint32_t graine, uint32_t maintenant, uint32_t duree, const uint8_t arriveeDepart[NB_FILS], bool avecMicro,
                uint8_t masqueModules = 0xFF, bool avecAlertes = true) {
    alea = graine ? graine : 1;
    etat = EN_JEU;
    partie++;
    erreurs = 0;
    horloge = maintenant;
    dureeMs = duree;
    reste4 = duree * 4;
    modules = masqueModules & ((1 << NB_MODULES) - 1);
    if (modules == 0) modules = (1 << NB_MODULES) - 1;
    alertes = avecAlertes;
    for (uint8_t m = 0; m < NB_MODULES; m++) {
      resolu[m] = !(modules & (1 << m));  // un module absent compte comme déjà désamorcé
      indice[m] = hasard(NB_COULEURS);
    }
    serie = hasard(NB_COULEURS);
    depart = familleDepart(arriveeDepart);
    curseur = hasard(NB_HEURES);
    progBoutons = 0;
    progCoffre = 0;
    nbEvt = 0;
    micro = avecMicro;
    alerte = false;
    prochaineAlerte = horloge + (PREMIERE_ALERTE_MIN_S + hasard(PREMIERE_ALERTE_MAX_S - PREMIERE_ALERTE_MIN_S + 1)) * 1000UL;
    pousser(EVT_DEBUT, 0);
  }

  void reinitialiser() {
    etat = ATTENTE;
    alerte = false;
    nbEvt = 0;
  }

  // Difficulté, à régler avant demarrer(). 0 = facile : alertes de 20 s, plus espacées, un mauvais
  // geste pendant l'alerte est ignoré, les erreurs n'accélèrent pas le minuteur. 1 = moyen : alertes
  // de 14 s. 2 = difficile : alertes de 9 s.
  void regler(uint8_t niveau) {
    if (niveau > 2) niveau = 2;
    dureeAlerteMs = DUREE_ALERTE_NIVEAU_MS[niveau];
    indulgent = niveau == 0;
  }

  // À appeler à chaque tour de boucle, avant de transmettre les actions.
  void tick(uint32_t maintenant) {
    uint32_t dt = maintenant - horloge;
    horloge = maintenant;
    if (etat != EN_JEU) return;
    uint32_t usure = dt * (4 + (indulgent ? 0 : erreurs));  // chaque erreur accélère le minuteur d'un quart
    reste4 = usure >= reste4 ? 0 : reste4 - usure;
    if (reste4 == 0) {
      exploser();
      return;
    }
    if (!alerte) {
      if (alertes && (int32_t)(horloge - prochaineAlerte) >= 0 && resteMs() > ALERTE_FIN_S * 1000UL) {
        alerte = true;
        debutAlerte = horloge;
        do typeAlerte = hasard(NB_ALERTES);
        while (!micro && ACTION_ALERTE[typeAlerte] == A_BRUIT);
        pousser(EVT_ALERTE, typeAlerte);
      }
    } else if (horloge - debutAlerte >= dureeAlerteMs) {
      finAlerte(ACTION_ALERTE[typeAlerte] == A_RIEN);
    }
  }

  // Sabotage : retire du temps au minuteur, sans jamais descendre sous 5 secondes.
  void penalite(uint32_t ms) {
    if (etat != EN_JEU) return;
    const uint32_t plancher = 5000UL * 4;
    if (reste4 <= plancher) return;
    reste4 = reste4 > ms * 4 + plancher ? reste4 - ms * 4 : plancher;
  }

  uint32_t resteMs() const { return etat == ATTENTE ? dureeMs : reste4 / 4; }

  // Appui sur un bouton. arrivee = arrivée de chaque départ à cet instant (utile pour le NOIR).
  void bouton(uint8_t b, const uint8_t arrivee[NB_FILS]) {
    if (etat != EN_JEU) return;
    if (actionPendantAlerte(b == B_NOIR ? A_BOUTON_NOIR : NB_ACTIONS)) return;
    if (b == B_NOIR) {
      if (resolu[M_FILS]) return;
      bool ok = true;
      for (uint8_t f = 0; f < NB_FILS; f++)
        if (arrivee[f] != REGLE_FILS[indice[M_FILS]][depart][f]) ok = false;
      if (ok) reussir(M_FILS);
      else erreur(M_FILS);
      return;
    }
    if (resolu[M_BOUTONS]) return;
    if (b == boutonAttendu(indice[M_BOUTONS], serie, progBoutons)) {
      if (++progBoutons == LONGUEUR_BOUTONS) reussir(M_BOUTONS);
      else pousser(EVT_AVANCE, M_BOUTONS);
    } else {
      progBoutons = 0;
      erreur(M_BOUTONS);
    }
  }

  // Un cran de molette : +1 dans le sens des aiguilles d'une montre, -1 dans l'autre.
  void molette(int8_t sens) {
    if (etat != EN_JEU || resolu[M_COFFRE] || alerte) return;
    curseur = (uint8_t)((curseur + NB_HEURES + (sens > 0 ? 1 : -1)) % NB_HEURES);
  }

  void moletteValide() {
    if (etat != EN_JEU) return;
    if (actionPendantAlerte(A_MOLETTE)) return;
    if (resolu[M_COFFRE]) return;
    uint8_t heure = curseur == 0 ? NB_HEURES : curseur;
    if (heure == heureCoffre(indice[M_COFFRE], progCoffre, erreurs)) {
      if (++progCoffre == LONGUEUR_COFFRE) reussir(M_COFFRE);
      else pousser(EVT_AVANCE, M_COFFRE);
    } else {
      progCoffre = 0;
      erreur(M_COFFRE);
    }
  }

  // Le micro a capté un bruit fort. Ne compte que si l'alerte en cours le demande.
  void bruit() {
    if (etat != EN_JEU || !alerte || horloge - debutAlerte < GRACE_ALERTE_MS) return;
    if (ACTION_ALERTE[typeAlerte] == A_BRUIT) finAlerte(true);
  }

  // Dépile le prochain événement (son, flash, message série...). false s'il n'y en a pas.
  bool evenement(Evt& e) {
    if (nbEvt == 0) return false;
    e = file[0];
    for (uint8_t i = 1; i < nbEvt; i++) file[i - 1] = file[i];
    nbEvt--;
    return true;
  }

 private:
  static const uint8_t MAX_EVT = 16;

  uint32_t alea = 1, horloge = 0, reste4 = 0;  // reste4 : temps restant en quarts de milliseconde
  uint32_t prochaineAlerte = 0, debutAlerte = 0;
  bool micro = false, alertes = true, indulgent = false;
  uint32_t dureeAlerteMs = DUREE_ALERTE_MS;
  Evt file[MAX_EVT] = {};
  uint8_t nbEvt = 0;

  uint8_t hasard(uint8_t borne) {
    alea = alea * 1664525UL + 1013904223UL;
    return (uint8_t)((alea >> 16) % borne);
  }

  // Pendant une alerte, les appuis ne vont plus aux modules. Renvoie true si l'appui est absorbé.
  bool actionPendantAlerte(uint8_t action) {
    if (!alerte) return false;
    if (horloge - debutAlerte < GRACE_ALERTE_MS) return true;  // trop tôt : ignoré, sans pénalité
    if (action == ACTION_ALERTE[typeAlerte]) finAlerte(true);
    else if (!indulgent) finAlerte(false);
    return true;
  }

  void finAlerte(bool reussie) {
    alerte = false;
    prochaineAlerte = horloge + (ALERTE_MIN_S + (indulgent ? 20 : 0) + hasard(ALERTE_MAX_S - ALERTE_MIN_S + 1)) * 1000UL;
    if (reussie) pousser(EVT_ALERTE_OK, 0);
    else erreur(SOURCE_ALERTE);
  }

  void pousser(TypeEvt type, uint8_t module) {
    if (nbEvt < MAX_EVT) file[nbEvt++] = {type, module};
  }

  void exploser() {
    etat = EXPLOSEE;
    alerte = false;
    pousser(EVT_EXPLOSION, 0);
  }

  void erreur(uint8_t module) {
    erreurs++;
    pousser(EVT_ERREUR, module);
    if (erreurs >= MAX_ERREURS) exploser();
  }

  void reussir(uint8_t module) {
    resolu[module] = true;
    pousser(EVT_MODULE_OK, module);
    for (uint8_t m = 0; m < NB_MODULES; m++)
      if (!resolu[m]) return;
    etat = DESAMORCEE;
    alerte = false;
    pousser(EVT_VICTOIRE, 0);
  }
};
