// liaison.h : messages radio entre la bombe et l'écran de l'expert (ESP-NOW, en diffusion).
// La bombe diffuse son état 4 fois par seconde ; l'écran envoie des commandes (armer, arrêter).
// Ce fichier et regles.h doivent être identiques dans SangFroid/ et SangFroidEcran/.
#pragma once
#include <stdint.h>

// À changer (même valeur des deux côtés) si deux bombes jouent dans la même salle.
#define ID_BOMBE 1

static const uint32_t MAGIE_ETAT = 0x53463034UL;      // "SF04"
static const uint32_t MAGIE_COMMANDE = 0x53464334UL;  // "SFC4"

struct __attribute__((packed)) PaquetEtat {
  uint32_t magie;
  uint8_t idBombe;
  uint8_t etat;         // enum Etat
  uint8_t erreurs;
  uint8_t resolus;      // bit m = module m désamorcé
  uint8_t modules;      // bit m = module m présent dans cette partie
  uint8_t alerte;       // 1 = une alerte est en cours (la couleur n'est pas transmise : au démineur de la dire)
  uint8_t partie;       // numéro de la partie : change à chaque armement
  uint16_t resteS;      // secondes restantes
  uint16_t dureeS;      // durée de la partie
  uint32_t sommeRegles; // empreinte de regles.h côté bombe
  uint32_t jeton;       // jeton de la dernière commande exécutée (accusé de réception)
  // alerte : 0 = aucune, sinon 1 + rang de l'alerte dans COULEUR_ALERTE
  uint8_t defi;         // défi en cours sur la bombe (enum Defi), 0 = aucun
  uint8_t defisGagnes, defisPerdus;  // compteurs depuis l'armement
};

// CMD_PENALITE : retire dureeS secondes au minuteur.  CMD_BLACKOUT : éteint tous les voyants pendant dureeS secondes.
// CMD_DEFI : lance sur la bombe le défi numéro dureeS (enum Defi), que le démineur doit réussir.
enum Commande : uint8_t { CMD_ARMER = 1, CMD_ARRETER = 2, CMD_PENALITE = 3, CMD_BLACKOUT = 4, CMD_DEFI = 5 };
// Défis du démineur :  SURCHAUFFE : tourner la molette de 30 crans en 10 s
//   SIMON : refaire sur les boutons la suite de 4 couleurs montrée par l'anneau
//   REFLEXE : appuyer sur NOIR quand la lumière qui tourne passe à 12 h
enum Defi : uint8_t { PAS_DE_DEFI, DEFI_SURCHAUFFE, DEFI_SIMON, DEFI_REFLEXE, NB_DEFIS };
static const uint8_t PENALITE_DEFI_S = 15;  // temps perdu si le défi est raté
// OPT_FACILE / OPT_MOYEN : niveau de difficulté (aucun des deux = difficile), voir Jeu::regler().
enum OptionPartie : uint8_t { OPT_ALERTES = 1, OPT_SON = 2, OPT_FACILE = 4, OPT_MOYEN = 8 };

struct __attribute__((packed)) PaquetCommande {
  uint32_t magie;
  uint8_t idBombe;
  uint8_t commande;     // enum Commande
  uint8_t modules;      // bit m = module m présent
  uint8_t options;      // OPT_ALERTES | OPT_SON
  uint16_t dureeS;
  uint32_t jeton;       // nouveau à chaque commande ; l'écran répète l'envoi jusqu'à l'accusé de réception
};
