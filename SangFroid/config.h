// config.h : câblage et réglages. Tout ce qui dépend du montage est ici.
// Broches pour la carte DFRobot FireBeetle 2 ESP32-E (module ESP32-WROOM-32E).
// Carte à choisir dans l'IDE : « FireBeetle 2 ESP32-E ».
// Cette carte ne sort pas les broches 5, 27, 32 et 33. Laisser libres 0 et 12 (démarrage), 1 et 3 (port série).
// La broche 2 porte aussi la LED de la carte, la 15 est une broche de démarrage : sans danger en sortie vers des LED.
#pragma once

// 1 = test de câblage : pas de jeu, chaque entrée est affichée sur le moniteur série et
//     sur les LED dès qu'elle change. À utiliser pendant le montage, puis remettre à 0.
#define MODE_TEST_CABLAGE 0

// (sans effet pendant le test de câblage)
// 1 = aucune entrée physique n'est lue, la bombe se pilote au clavier par le moniteur série
//     (pratique tant que rien n'est câblé : une entrée analogique en l'air donne des valeurs folles).
// 0 = les boutons, fils, molette et joystick réels sont lus (le clavier reste utilisable).
#define MODE_SIMULATION 0

// 1 = la solution de la partie est affichée sur le port série au démarrage (à couper pour jouer).
#define AFFICHER_SOLUTION 1

#define DUREE_PARTIE_S 300

// --- Boutons poussoirs : entre la broche et GND (résistance de tirage interne) ---
#define PIN_BOUTON_ROUGE 14
#define PIN_BOUTON_VERT 13
#define PIN_BOUTON_BLEU 16
#define PIN_BOUTON_JAUNE 17
#define PIN_BOUTON_NOIR 18

// --- Prises des fils, en combinaison : 8 douilles, la bombe sait quel départ est relié à quelle arrivée ---
// Arrivées A à D : une douille par broche ci-dessous.
// Départs 1 à 4 : une douille sur la broche de chaque bouton de couleur (1 rouge, 2 vert, 3 bleu, 4 jaune),
// en plus du bouton. Aucune douille ne va à GND.
#define PIN_PRISE_A 21
#define PIN_PRISE_B 19
#define PIN_PRISE_C 22
#define PIN_PRISE_D 23

// --- Molette (encodeur rotatif à crans, type KY-040) ---
#define PIN_MOLETTE_CLK 25
#define PIN_MOLETTE_DT 26
#define PIN_MOLETTE_SW 4
#define MOLETTE_INVERSEE 0  // passer à 1 si droite et gauche sont inversées

// --- Joystick analogique (alimenté en 3,3 V) ---
// 0 = pas de joystick monté : ses broches ne sont pas lues et la partie se joue sur 3 modules.
#define JOYSTICK_ACTIF 0
// Broches 32 à 39 uniquement (ADC1) : les autres entrées analogiques ne marchent pas quand la radio est allumée.
#define PIN_JOYSTICK_X 34
#define PIN_JOYSTICK_Y 35
#define JOYSTICK_X_INVERSE 0
#define JOYSTICK_Y_INVERSE 0
#define JOYSTICK_SEUIL_BAS 900     // en dessous : poussé d'un côté (lecture 0 à 4095)
#define JOYSTICK_SEUIL_HAUT 3200   // au-dessus : poussé de l'autre
#define JOYSTICK_CENTRE_MIN 1500   // entre ces deux valeurs : revenu au centre
#define JOYSTICK_CENTRE_MAX 2600

// --- Anneau NeoPixel 12 LED : compte à rebours ---
#define PIN_ANNEAU 15
#define NB_LEDS_ANNEAU 12
// Orientation du cadran. En attente, la LED de 12 h est blanche : si elle n'est pas en haut,
// la déplacer avec les touches < et > du moniteur série (mémorisé), i pour inverser le sens.
#define ANNEAU_LED_MIDI 0
#define ANNEAU_SENS_HORAIRE 1

// --- Barrette de 8 LED adressables : témoins des modules, voyant de série, erreurs ---
// TEMOINS_CHAINES 1 = soudée à la suite de l'anneau (sortie DOUT), sur la même broche ; 0 = sur PIN_TEMOINS.
#define TEMOINS_CHAINES 0
#define NB_LEDS_BARRETTE 8
#define LED_SERIE 3        // les LED 0, 1, 2 sont les témoins des modules boutons, fils, coffre
#define LED_ERREUR_1 6     // première erreur ; la deuxième s'allume sur la LED suivante
#define PIN_TEMOINS 2

// --- Buzzer : fil + sur PIN_BUZZER, fil - sur GND ---
// BUZZER_PASSIF 1 = buzzer passif (on choisit la note) ; 0 = buzzer actif (une seule note, il bipe dès qu'il est alimenté).
#define BUZZER_ACTIF 1
#define BUZZER_PASSIF 1
#define PIN_BUZZER 12

// --- Micro (Grove Sound Sensor, sortie analogique SIG, alimenté en 3,3 V) ---
// Taper "l" dans le moniteur série pour afficher le niveau mesuré et régler le seuil.
#define MICRO_ACTIF 1
#define PIN_MICRO 36       // broche marquée 36/A0
#define SEUIL_BRUIT 2000   // écart crête à crête ; ce capteur sature vers 2200 en 3,3 V

// --- Liaison sans fil vers l'écran de l'expert (ESP-NOW) ---
#define RADIO_ACTIVE 1

#define LUMINOSITE 40  // 0 à 255 ; rester bas sur batterie

#define ANTI_REBOND_MS 25
#define ANTI_REBOND_MOLETTE_MS 2
