// SANG-FROID : la bombe. Jeu coopératif de désamorçage, un démineur et un expert.
// Le démineur manipule la bombe et décrit ses voyants ; l'expert lit le manuel sur l'écran.
//
//   regles.h : les règles (et donc le manuel)      config.h : le câblage
//   jeu.h    : la logique de la partie             liaison.h : message radio vers l'écran
//   test_cablage.h : mode test de câblage          ce fichier : entrées, LED, son, port série, radio
//
// Moniteur série à 115200 bauds. Taper "?" pour la liste des commandes.

#include <Adafruit_NeoPixel.h>
#include <Preferences.h>
#include "config.h"
#include "regles.h"
#include "jeu.h"
#include "liaison.h"
#if RADIO_ACTIVE
#include <WiFi.h>
#include <esp_now.h>
#endif

// ---------------------------------------------------------------------------
// LED
// ---------------------------------------------------------------------------
#if TEMOINS_CHAINES
Adafruit_NeoPixel anneau(NB_LEDS_ANNEAU + NB_LEDS_BARRETTE, PIN_ANNEAU, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel& temoins = anneau;
const uint8_t DECALAGE_TEMOINS = NB_LEDS_ANNEAU;
#else
Adafruit_NeoPixel anneau(NB_LEDS_ANNEAU, PIN_ANNEAU, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel temoins(NB_LEDS_BARRETTE, PIN_TEMOINS, NEO_GRB + NEO_KHZ800);
const uint8_t DECALAGE_TEMOINS = 0;
#endif

const uint8_t RVB[NB_COULEURS][3] = {
  {255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 170, 0}, {160, 0, 255}, {255, 255, 255},
};

const uint8_t NB_PRISES = NB_FILS;

Jeu jeu;
Preferences reglages;
uint8_t ledMidi = ANNEAU_LED_MIDI;        // LED de l'anneau située à 12 h (réglable au clavier, mémorisée)
bool sensHoraire = ANNEAU_SENS_HORAIRE;   // les LED sont-elles numérotées dans le sens des aiguilles ?
uint32_t flashErreurJusqua = 0, flashOkJusqua = 0;
bool filsSimules = false;                 // true : le câblage vient du clavier (touches 1 à 4)
uint8_t arriveeSimulee[NB_FILS] = {F_ROUGE, F_BLANC, F_NOIR, F_JAUNE};
bool afficherNiveauMicro = false;
bool radioPrete = false;
// Réglages de la partie : valeurs par défaut, remplacées par celles que l'écran envoie.
uint16_t cfgDureeS = DUREE_PARTIE_S;
uint8_t cfgModules = 0xFF;
bool cfgAlertes = true, sonActif = true;
uint8_t cfgNiveau = 2;  // 0 facile, 1 moyen, 2 difficile
uint8_t dernierBas[NB_PRISES] = {};
bool debugFils = false;  // mode test des fils (commande série f), bombe en attente  // dernière lecture brute des fils (diagnostic)
uint32_t dernierJeton = 0;
uint32_t blackoutJusqua = 0;  // sabotage : tous les voyants éteints jusqu'à cet instant
volatile bool commandeEnAttente = false;
PaquetCommande commandeRecue;
int niveauMicro = 0;  // dernier écart crête à crête mesuré

// ---------------------------------------------------------------------------
// Entrées physiques
// ---------------------------------------------------------------------------
struct Entree {
  uint8_t broche;
  bool actif = false;  // état filtré : true = broche à GND
  bool brut = false;
  uint32_t depuis = 0;

  void init() { pinMode(broche, INPUT_PULLUP); }

  // Renvoie true au moment où l'entrée devient active (appui).
  bool lire(uint32_t t, uint16_t rebond = ANTI_REBOND_MS) {
    bool b = digitalRead(broche) == LOW;
    if (b != brut) {
      brut = b;
      depuis = t;
    }
    if (b != actif && t - depuis >= rebond) {
      actif = b;
      return b;
    }
    return false;
  }
};

Entree boutons[NB_BOUTONS] = {{PIN_BOUTON_ROUGE}, {PIN_BOUTON_VERT}, {PIN_BOUTON_BLEU}, {PIN_BOUTON_JAUNE}, {PIN_BOUTON_NOIR}};
Entree prises[NB_PRISES] = {{PIN_PRISE_A}, {PIN_PRISE_B}, {PIN_PRISE_C}, {PIN_PRISE_D}};
Entree moletteClk = {PIN_MOLETTE_CLK};
Entree moletteSw = {PIN_MOLETTE_SW};

// Fils en combinaison : chaque arrivée a sa broche ; chaque départ partage la broche d'un bouton de
// couleur. On tire les départs à GND un par un, très brièvement : l'arrivée qui passe à 0 à ce
// moment-là est celle que le fil relie à ce départ.
// Un départ n'est jamais mis à 3,3 V (sortie à drain ouvert) : aucun court-circuit possible.
const uint8_t BROCHE_DEPART[NB_PRISES] = {PIN_BOUTON_ROUGE, PIN_BOUTON_VERT, PIN_BOUTON_BLEU, PIN_BOUTON_JAUNE};
int8_t lienPrise[NB_PRISES] = {-1, -1, -1, -1};  // départ (0 à 3) relié à chaque arrivée, -1 = rien

// Renvoie true si une liaison vient de changer.
bool lirePrises(uint32_t t) {
  static uint32_t dernier = 0;
  static int8_t brut[NB_PRISES] = {-1, -1, -1, -1};
  static uint8_t stable[NB_PRISES] = {};
  if (t - dernier < 5) return false;
  dernier = t;

  uint8_t* bas = dernierBas;
  memset(dernierBas, 0, sizeof(dernierBas));  // bit k = arrivée à 0 pendant que le départ k est tiré à GND
  for (uint8_t k = 0; k < NB_PRISES; k++) {
    digitalWrite(BROCHE_DEPART[k], LOW);
    pinMode(BROCHE_DEPART[k], OUTPUT_OPEN_DRAIN);
    digitalWrite(BROCHE_DEPART[k], LOW);
    delayMicroseconds(80);
    for (uint8_t d = 0; d < NB_PRISES; d++)
      if (digitalRead(prises[d].broche) == LOW) bas[d] |= (1 << k);
    pinMode(BROCHE_DEPART[k], INPUT_PULLUP);
    delayMicroseconds(80);
  }
  bool change = false;
  for (uint8_t d = 0; d < NB_PRISES; d++) {
    int8_t lu = -1;
    if (bas[d] == 0x0F) {
      // À 0 en permanence : le bouton du départ relié est appuyé. On garde la liaison connue.
      lu = lienPrise[d];
      for (uint8_t k = 0; k < NB_PRISES; k++)
        if (lu < 0 && boutons[k].actif) lu = k;
    } else {
      for (uint8_t k = 0; k < NB_PRISES; k++)
        if (bas[d] == (1 << k)) lu = k;
    }
    if (lu != brut[d]) {
      brut[d] = lu;
      stable[d] = 0;
    } else {
      // Tolérance aux faux contacts : un fil est reconnu en 25 ms, mais il n'est déclaré débranché
      // qu'après 1,2 s d'absence continue. Un contact qui saute brièvement ne change donc rien.
      const uint8_t seuil = lu >= 0 ? 5 : 240;
      if (stable[d] < seuil && ++stable[d] == seuil && lu != lienPrise[d]) {
        lienPrise[d] = lu;
        prises[d].actif = lu >= 0;
        change = true;
        // Le fil vient d'arriver ici : il n'est plus dans la prise qu'il quittait.
        for (uint8_t autre = 0; autre < NB_PRISES; autre++)
          if (lu >= 0 && autre != d && lienPrise[autre] == lu) {
            lienPrise[autre] = -1;
            prises[autre].actif = false;
          }
      }
    }
  }
  return change;
}

// Câblage à cet instant : pour chaque départ, son arrivée (ou AUCUN).
void cablageActuel(uint8_t arrivee[NB_FILS]) {
  for (uint8_t f = 0; f < NB_FILS; f++) arrivee[f] = filsSimules ? arriveeSimulee[f] : (uint8_t)AUCUN;
  if (filsSimules) return;
  for (uint8_t d = 0; d < NB_PRISES; d++)
    if (lienPrise[d] >= 0) arrivee[lienPrise[d]] = d;
}

// Diagnostic des fils (commande série c) : ce que chaque prise d'arrivée voit réellement.
void diagnosticFils() {
  uint8_t vu[NB_PRISES] = {};
  bool souci = false;
  Serial.println(F("--- Diagnostic des fils ---"));
  for (uint8_t d = 0; d < NB_PRISES; d++) {
    uint8_t m = dernierBas[d], nb = __builtin_popcount(m);
    Serial.printf("Prise d'arrivee %s (broche %u) : ", NOM_FIL[d], prises[d].broche);
    if (m == 0) Serial.println(F("rien de branche"));
    else if (m == 0x0F) { Serial.println(F("A LA MASSE en permanence (court-circuit avec GND, ou bouton enfonce)")); souci = true; }
    else if (nb > 1) {
      Serial.print(F("PLUSIEURS departs a la fois :"));
      for (uint8_t k = 0; k < NB_PRISES; k++) if (m & (1 << k)) Serial.printf(" %s", NOM_FIL[k]);
      Serial.println(F("  -> deux fils se touchent"));
      souci = true;
    } else {
      uint8_t k = __builtin_ctz(m);
      Serial.printf("fil %s\n", NOM_FIL[k]);
      if (vu[k]++) { Serial.printf("   !! le depart %s arrive sur deux prises : court-circuit entre arrivees\n", NOM_FIL[k]); souci = true; }
    }
  }
  Serial.println(souci ? F("=> PROBLEME DE CABLAGE") : F("=> lecture coherente"));
}

void imprimerCablage(const uint8_t arrivee[NB_FILS]) {
  for (uint8_t f = 0; f < NB_FILS; f++) Serial.printf(" %s>%s", NOM_FIL[f], arrivee[f] == AUCUN ? "rien" : NOM_FIL[arrivee[f]]);
}

// --- Buzzer ------------------------------------------------------------------
// Passif : la fréquence choisit la note. Actif : il bipe à sa note fixe pendant la durée demandée.
uint32_t buzzerJusqua = 0;
void bip(uint16_t frequence, uint16_t dureeMs) {
#if BUZZER_ACTIF
  if (!sonActif) return;
#if BUZZER_PASSIF
  tone(PIN_BUZZER, frequence, dureeMs);
#else
  (void)frequence;
  digitalWrite(PIN_BUZZER, HIGH);
  buzzerJusqua = millis() + dureeMs;
#endif
#endif
}
void entretenirBuzzer(uint32_t t) {
#if BUZZER_ACTIF && !BUZZER_PASSIF
  if (buzzerJusqua && (int32_t)(t - buzzerJusqua) >= 0) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzerJusqua = 0;
  }
#endif
}

// --- Défis (sabotages visant le démineur) -------------------------------------
// Lancés par l'écran de l'expert. Tant qu'un défi est en cours, boutons et molette lui sont réservés.
// Réussi : rien ne se passe. Raté : PENALITE_DEFI_S secondes en moins. Jamais d'erreur comptée.
const uint8_t CRANS_SURCHAUFFE = 30, LONGUEUR_SIMON = 4;
const uint16_t PAS_SIMON_MS = 700, PAS_REFLEXE_MS = 110;
struct {
  uint8_t type = PAS_DE_DEFI, rang = 0, gagnes = 0, perdus = 0;
  uint8_t sequence[LONGUEUR_SIMON] = {};
  uint16_t crans = 0;
  uint32_t debut = 0, duree = 0;
} defi;

void lancerDefi(uint8_t type, uint32_t t) {
  if (type == PAS_DE_DEFI || type >= NB_DEFIS || jeu.etat != EN_JEU || jeu.alerte || defi.type) return;
  defi.type = type;
  defi.debut = t;
  defi.rang = 0;
  defi.crans = 0;
  defi.duree = type == DEFI_SIMON ? LONGUEUR_SIMON * PAS_SIMON_MS + 9000UL : 10000UL;
  for (uint8_t i = 0; i < LONGUEUR_SIMON; i++) defi.sequence[i] = esp_random() % 4;
  static const char* const NOM[NB_DEFIS] = {"-", "SURCHAUFFE", "SIMON", "REFLEXE"};
  Serial.printf("Defi %s", NOM[type]);
  if (type == DEFI_SIMON)
    for (uint8_t i = 0; i < LONGUEUR_SIMON; i++) Serial.printf(" %s", NOM_BOUTON[defi.sequence[i]]);
  Serial.println();
  bip(1200, 120);
}
void finDefi(bool gagne) {
  defi.type = PAS_DE_DEFI;
  if (gagne) {
    defi.gagnes++;
    flashOkJusqua = millis() + 350;
    bip(2000, 200);
    Serial.println(F("Defi reussi"));
  } else {
    defi.perdus++;
    flashErreurJusqua = millis() + 500;
    jeu.penalite(PENALITE_DEFI_S * 1000UL);
    bip(200, 600);
    Serial.printf("Defi rate : %u s en moins\n", PENALITE_DEFI_S);
  }
  envoyerEtat();
  envoyerRadio();
}
void defiBouton(uint8_t b, uint32_t t) {
  if (defi.type == DEFI_SIMON) {
    if (t - defi.debut < LONGUEUR_SIMON * PAS_SIMON_MS || b == B_NOIR) return;  // pendant la démonstration : ignoré
    if (b != defi.sequence[defi.rang]) finDefi(false);
    else if (++defi.rang == LONGUEUR_SIMON) finDefi(true);
    else bip(1500, 40);
  } else if (defi.type == DEFI_REFLEXE && b == B_NOIR) {
    uint8_t position = ((t - defi.debut) / PAS_REFLEXE_MS) % NB_LEDS_ANNEAU;
    if (position <= 1) finDefi(true);  // sur 12 h, ou juste après (temps de réaction)
    else bip(300, 80);
  }
}
void majDefi(uint32_t t) {
  static uint32_t dernierSon = 0;
  if (!defi.type) return;
  if (jeu.etat != EN_JEU || jeu.alerte) {  // une alerte passe avant : le défi est annulé sans pénalité
    defi.type = PAS_DE_DEFI;
    return;
  }
  if (t - defi.debut >= defi.duree) {
    finDefi(false);
    return;
  }
  if (defi.type == DEFI_SURCHAUFFE && t - dernierSon >= 260) {
    dernierSon = t;
    bip(700 + defi.crans * 40, 50);
  }
}
// Réglage de l'anneau sans ordinateur, bombe en attente : un appui sur la molette ouvre le réglage
// (blanc = 12 h, vert = 3 h, le reste éteint). Tourner la molette déplace le blanc ; un bouton de
// couleur inverse le sens ; un nouvel appui sur la molette enregistre et referme.
bool reglageAnneau = false;
void tournerMolette(int8_t sens) {
  if (jeu.etat == ATTENTE) {
    if (reglageAnneau) ledMidi = (ledMidi + NB_LEDS_ANNEAU + (sens > 0 ? 1 : -1)) % NB_LEDS_ANNEAU;
    return;
  }
  if (defi.type) {
    if (defi.type == DEFI_SURCHAUFFE && ++defi.crans >= CRANS_SURCHAUFFE) finDefi(true);
    return;
  }
  jeu.molette(sens);
}
void validerMolette() {
  if (jeu.etat == ATTENTE) {
    reglageAnneau = !reglageAnneau;
    bip(reglageAnneau ? 1500 : 2000, 80);
    if (!reglageAnneau) enregistrerAnneau();
    return;
  }
  if (defi.type) return;
  jeu.moletteValide();
}

// Le bouton noir arme la bombe, valide les fils en cours de jeu, et ramène en attente après la fin.
void armer() {
  uint8_t arrivee[NB_FILS];
  cablageActuel(arrivee);
  blackoutJusqua = 0;
  defi.type = PAS_DE_DEFI;
  defi.gagnes = defi.perdus = 0;
  reglageAnneau = false;
  jeu.regler(cfgNiveau);
  jeu.demarrer(esp_random(), millis(), cfgDureeS * 1000UL, arrivee, MICRO_ACTIF, cfgModules, cfgAlertes);
}

void appuiBouton(uint8_t b) {
  if (jeu.etat == ATTENTE && reglageAnneau) {
    if (b != B_NOIR) {
      sensHoraire = !sensHoraire;
      bip(1200, 40);
      return;
    }
    reglageAnneau = false;
    enregistrerAnneau();
  }
  if (defi.type && jeu.etat == EN_JEU) {
    defiBouton(b, millis());
    return;
  }
  uint8_t arrivee[NB_FILS];
  cablageActuel(arrivee);
  if (b == B_NOIR && jeu.etat != EN_JEU) {
    if (jeu.etat == ATTENTE) armer();
    else {
      jeu.reinitialiser();
      Serial.println(F("Retour en attente. Bouton NOIR pour armer."));
    }
    return;
  }
  if (b == B_NOIR && jeu.etat == EN_JEU && !jeu.alerte && !jeu.resolu[M_FILS]) {
    Serial.print(F("Fils vus a la validation :"));
    imprimerCablage(arrivee);
    Serial.print(F("  | attendu :"));
    imprimerCablage(REGLE_FILS[jeu.indice[M_FILS]][jeu.depart]);
    Serial.println();
  }
  jeu.bouton(b, arrivee);
}

// Micro : on mesure l'écart entre le plus fort et le plus faible échantillon sur 50 ms.
void lireMicro(uint32_t t) {
  static uint32_t debutFenetre = 0, dernierAffichage = 0;
  static int mini = 4095, maxi = 0;
  int v = analogRead(PIN_MICRO);
  if (v < mini) mini = v;
  if (v > maxi) maxi = v;
  if (t - debutFenetre < 50) return;
  int niveau = niveauMicro = maxi - mini;
  debutFenetre = t;
  mini = 4095;
  maxi = 0;
  if (niveau > SEUIL_BRUIT) jeu.bruit();
  if (afficherNiveauMicro && t - dernierAffichage >= 200) {
    dernierAffichage = t;
    Serial.printf("micro %4d / seuil %d%s\n", niveau, SEUIL_BRUIT, niveau > SEUIL_BRUIT ? "  <-- BRUIT" : "");
  }
}

void lireMateriel(uint32_t t) {
#if MICRO_ACTIF
  lireMicro(t);
#endif
  if (lirePrises(t) && debugFils) {  // mode test des fils : chaque changement est signalé
    bip(1800, 60);
    diagnosticFils();
  }
  for (uint8_t i = 0; i < NB_BOUTONS; i++)
    if (boutons[i].lire(t)) appuiBouton(i);

  // Molette : à chaque front descendant de CLK, DT donne le sens.
  if (moletteClk.lire(t, ANTI_REBOND_MOLETTE_MS)) {
    int8_t sens = digitalRead(PIN_MOLETTE_DT) == HIGH ? +1 : -1;
    tournerMolette(MOLETTE_INVERSEE ? -sens : sens);
  }
  if (moletteSw.lire(t)) validerMolette();
}

// ---------------------------------------------------------------------------
// Port série : manuel, solution, commandes de simulation
// ---------------------------------------------------------------------------
void imprimerManuel() {
  Serial.println(F("\n================ MANUEL DE L'EXPERT ================"));
  Serial.println(F("3 erreurs = explosion. Chaque erreur accelere le minuteur d'un quart."));
  Serial.println(F("VOYANT DE SERIE (4e de la barrette) : CHAUD = rouge, jaune, violet ; FROID = vert, bleu, blanc."));

  Serial.println(F("\n[1] BOUTONS - couleur du temoin 1 -> ordre des 4 boutons. Serie FROIDE : lire de droite a gauche."));
  for (uint8_t c = 0; c < NB_COULEURS; c++) {
    Serial.printf("  %-7s:", NOM_COULEUR[c]);
    for (uint8_t i = 0; i < LONGUEUR_BOUTONS; i++) Serial.printf(" %s", NOM_BOUTON[REGLE_BOUTONS[c][i]]);
    Serial.println();
  }

  Serial.println(F("\n[2] FILS - couleur du temoin 2 + cablage AU DEPART -> cablage a obtenir, puis bouton NOIR."));
  Serial.println(F("    EN ORDRE = 4 fils sur leur couleur ; MELANGE = 1 a 3 ; EN VRAC = aucun."));
  for (uint8_t c = 0; c < NB_COULEURS; c++)
    for (uint8_t d = 0; d < NB_DEPARTS; d++) {
      Serial.printf("  %-7s %-9s:", NOM_COULEUR[c], NOM_DEPART[d]);
      imprimerCablage(REGLE_FILS[c][d]);
      Serial.println();
    }

  Serial.println(F("\n[3] COFFRE - couleur du temoin 3 -> 3 heures : curseur dessus, appui sur la molette a chaque fois."));
  Serial.println(F("    Ajouter 1 heure par erreur deja commise (apres 12 h on repart a 1 h)."));
  for (uint8_t c = 0; c < NB_COULEURS; c++) {
    Serial.printf("  %-7s:", NOM_COULEUR[c]);
    for (uint8_t i = 0; i < LONGUEUR_COFFRE; i++) Serial.printf(" %u h", REGLE_COFFRE[c][i]);
    Serial.println();
  }

  Serial.println(F("\n[!] ALERTES - l'anneau clignote et la bombe sonne : agir avant la fin."));
  static const char* const ACTION[NB_ACTIONS] = {"appuyer sur le bouton NOIR", "appuyer sur la molette",
                                                 "faire un grand bruit", "ne toucher a rien jusqu'a la fin"};
  for (uint8_t a = 0; a < NB_ALERTES; a++) Serial.printf("  %-7s: %s\n", NOM_COULEUR[COULEUR_ALERTE[a]], ACTION[ACTION_ALERTE[a]]);
  Serial.println(F("====================================================\n"));
}

void imprimerAide() {
  Serial.println(F("Commandes : R V B J = boutons de couleur, N = bouton noir (armer / valider les fils)"));
  Serial.println(F("            + - = molette   = : appui sur la molette   x = bruit"));
  Serial.println(F("            1 2 3 4 = deplacer le fil rouge / blanc / noir / jaune (cablage simule)   0 = revenir aux vrais fils"));
  Serial.println(F("            < > = deplacer le repere 12 h de l'anneau   i = inverser le sens de l'anneau"));
  Serial.println(F("            7 8 9 = lancer le defi surchauffe / sequence / reflexe\n            l = niveau du micro   m = manuel   s = solution   ? = aide"));
}

void imprimerPartie() {
  Serial.printf("Voyants : temoin 1=%s  temoin 2=%s  temoin 3=%s  serie=%s (%s)  fils au depart=%s  curseur=%u h\n",
                NOM_COULEUR[jeu.indice[M_BOUTONS]], NOM_COULEUR[jeu.indice[M_FILS]], NOM_COULEUR[jeu.indice[M_COFFRE]],
                NOM_COULEUR[jeu.serie], serieFroide(jeu.serie) ? "froid" : "chaud", NOM_DEPART[jeu.depart],
                jeu.curseur == 0 ? 12 : jeu.curseur);
#if AFFICHER_SOLUTION
  Serial.print(F("Solution : boutons"));
  for (uint8_t i = 0; i < LONGUEUR_BOUTONS; i++) Serial.printf(" %s", NOM_BOUTON[boutonAttendu(jeu.indice[M_BOUTONS], jeu.serie, i)]);
  Serial.print(F(" | fils"));
  imprimerCablage(REGLE_FILS[jeu.indice[M_FILS]][jeu.depart]);
  Serial.print(F(" | coffre"));
  for (uint8_t i = 0; i < LONGUEUR_COFFRE; i++) Serial.printf(" %u h", heureCoffre(jeu.indice[M_COFFRE], i, jeu.erreurs));
  Serial.printf(" (avec %u erreur(s))\n", jeu.erreurs);
#endif
}

// Ligne d'état lisible par une machine :
// ETAT;<état>;<secondes restantes>;<erreurs>;<modules résolus>;<alerte en cours>
void envoyerEtat() {
  Serial.printf("ETAT;%s;%lu;%u;", NOM_ETAT[jeu.etat], (unsigned long)((jeu.resteMs() + 999) / 1000), jeu.erreurs);
  for (uint8_t m = 0; m < NB_MODULES; m++) Serial.print(jeu.resolu[m] ? '1' : '0');
  Serial.printf(";%s\n", jeu.alerte ? NOM_COULEUR[COULEUR_ALERTE[jeu.typeAlerte]] : "-");
}

// Diffuse l'état à l'écran de l'expert. Sans destinataire précis : aucun appairage à faire.
const uint8_t DIFFUSION[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

#if RADIO_ACTIVE
void surReception(const esp_now_recv_info_t*, const uint8_t* donnees, int n) {
  if (n != sizeof(PaquetCommande)) return;
  PaquetCommande c;
  memcpy(&c, donnees, sizeof(c));
  if (c.magie != MAGIE_COMMANDE || c.idBombe != ID_BOMBE) return;
  commandeRecue = c;
  commandeEnAttente = true;
}
#endif

// Commandes de l'écran : armer avec les réglages choisis, ou arrêter la partie.
void traiterCommande() {
  if (!commandeEnAttente) return;
  noInterrupts();
  PaquetCommande c = commandeRecue;
  commandeEnAttente = false;
  interrupts();
  if (c.jeton == dernierJeton) return;  // répétition d'une commande déjà exécutée
  dernierJeton = c.jeton;
  if (c.commande == CMD_ARMER) {
    cfgDureeS = constrain(c.dureeS, 30, 1800);
    cfgModules = c.modules;
    cfgAlertes = c.options & OPT_ALERTES;
    cfgNiveau = (c.options & OPT_FACILE) ? 0 : (c.options & OPT_MOYEN) ? 1 : 2;
    sonActif = c.options & OPT_SON;
    Serial.printf("Ecran : armer (%u s, modules %u, alertes %d, son %d)\n", cfgDureeS, cfgModules, cfgAlertes, sonActif);
    jeu.reinitialiser();
    armer();
  } else if (c.commande == CMD_PENALITE) {
    Serial.printf("Ecran : penalite de %u s\n", c.dureeS);
    jeu.penalite(c.dureeS * 1000UL);
    bip(300, 400);
    envoyerEtat();
  } else if (c.commande == CMD_BLACKOUT) {
    Serial.printf("Ecran : black-out de %u s\n", c.dureeS);
    blackoutJusqua = millis() + constrain(c.dureeS, 1, 30) * 1000UL;
    bip(500, 150);
  } else if (c.commande == CMD_DEFI) {
    lancerDefi((uint8_t)c.dureeS, millis());
    envoyerRadio();
  } else if (c.commande == CMD_ARRETER) {
    Serial.println(F("Ecran : arreter"));
    jeu.reinitialiser();
    envoyerEtat();
  }
}

void initRadio() {
#if RADIO_ACTIVE
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println(F("Radio : echec de l'initialisation ESP-NOW"));
    return;
  }
  esp_now_peer_info_t pair = {};
  memcpy(pair.peer_addr, DIFFUSION, 6);
  pair.channel = 0;
  pair.encrypt = false;
  radioPrete = esp_now_add_peer(&pair) == ESP_OK;
  esp_now_register_recv_cb(surReception);
  Serial.println(radioPrete ? F("Radio : prete (ESP-NOW)") : F("Radio : echec de l'ajout du destinataire"));
#endif
}

void envoyerRadio() {
#if RADIO_ACTIVE
  if (!radioPrete) return;
  PaquetEtat p = {};
  p.magie = MAGIE_ETAT;
  p.idBombe = ID_BOMBE;
  p.etat = jeu.etat;
  p.erreurs = jeu.erreurs;
  for (uint8_t m = 0; m < NB_MODULES; m++)
    if (jeu.resolu[m]) p.resolus |= (1 << m);
  p.modules = jeu.etat == ATTENTE ? cfgModules & ((1 << NB_MODULES) - 1) : jeu.modules;
  p.alerte = jeu.alerte ? 1 + jeu.typeAlerte : 0;
  p.dureeS = cfgDureeS;
  p.jeton = dernierJeton;
  p.defi = defi.type;
  p.defisGagnes = defi.gagnes;
  p.defisPerdus = defi.perdus;
  p.partie = jeu.partie;
  p.resteS = (uint16_t)((jeu.resteMs() + 999) / 1000);
  p.sommeRegles = sommeRegles();
  esp_now_send(DIFFUSION, (const uint8_t*)&p, sizeof(p));
#endif
}

void enregistrerAnneau() {
  reglages.putUChar("midi", ledMidi);
  reglages.putBool("horaire", sensHoraire);
  Serial.printf("Anneau : LED %u a 12 h, sens %s (memorise)\n", ledMidi, sensHoraire ? "horaire" : "inverse");
}

void lireSerie() {
  while (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 'R': appuiBouton(B_ROUGE); break;
      case 'V': appuiBouton(B_VERT); break;
      case 'B': appuiBouton(B_BLEU); break;
      case 'J': appuiBouton(B_JAUNE); break;
      case 'N': appuiBouton(B_NOIR); break;
      case '1': case '2': case '3': case '4': {
        // Fait passer ce fil à l'arrivée suivante encore libre (puis "débranché").
        filsSimules = true;
        uint8_t f = c - '1', a = arriveeSimulee[f];
        for (uint8_t essai = 0; essai <= NB_FILS; essai++) {
          a = (a + 1) % (NB_FILS + 1);
          bool libre = true;
          for (uint8_t g = 0; g < NB_FILS; g++)
            if (g != f && a != AUCUN && arriveeSimulee[g] == a) libre = false;
          if (libre) break;
        }
        arriveeSimulee[f] = a;
        Serial.print(F("Cablage simule :"));
        imprimerCablage(arriveeSimulee);
        Serial.println();
        break;
      }
      case '0':
        filsSimules = false;
        Serial.println(F("Cablage : retour aux vrais fils"));
        break;
      case '+': tournerMolette(+1); break;
      case '-': tournerMolette(-1); break;
      case '=': validerMolette(); break;
      case 'x': jeu.bruit(); break;
      case '7': case '8': case '9': lancerDefi(c - '6', millis()); break;
      case '<': ledMidi = (ledMidi + NB_LEDS_ANNEAU - 1) % NB_LEDS_ANNEAU; enregistrerAnneau(); break;
      case '>': ledMidi = (ledMidi + 1) % NB_LEDS_ANNEAU; enregistrerAnneau(); break;
      case 'i': sensHoraire = !sensHoraire; enregistrerAnneau(); break;
      case 'l': afficherNiveauMicro = !afficherNiveauMicro; break;
      case 'm': imprimerManuel(); break;
      case 'c': diagnosticFils(); break;
      case 'f':
        debugFils = !debugFils;
        Serial.printf("Test des fils : %s\n", debugFils ? "ACTIF" : "arrete");
        break;
      case 's': imprimerPartie(); break;
      case '?': imprimerAide(); break;
      default: break;  // retours à la ligne, espaces...
    }
  }
}

void traiterEvenements(uint32_t t) {
  Evt e;
  bool change = false;
  while (jeu.evenement(e)) {
    change = true;
    switch (e.type) {
      case EVT_DEBUT:
        Serial.println(F("\n*** BOMBE ARMEE ***"));
        imprimerPartie();
        bip(700, 300);
        break;
      case EVT_ERREUR:
        flashErreurJusqua = t + 500;
        bip(180, 500);
        Serial.printf("ERREUR sur %s (%u/%u)\n", e.module == SOURCE_ALERTE ? "ALERTE" : NOM_MODULE[e.module], jeu.erreurs, MAX_ERREURS);
        break;
      case EVT_AVANCE:
        bip(1500, 40);
        break;
      case EVT_MODULE_OK:
        flashOkJusqua = t + 350;
        Serial.printf("Module %s desamorce\n", NOM_MODULE[e.module]);
        bip(1900, 180);
        break;
      case EVT_VICTOIRE:
        bip(2400, 800);
        Serial.printf("*** BOMBE DESAMORCEE, il restait %lu s ***  (NOIR pour rejouer)\n", (unsigned long)(jeu.resteMs() / 1000));
        break;
      case EVT_EXPLOSION:
        bip(110, 2000);
        Serial.println(F("*** BOUM ***  (NOIR pour rejouer)"));
        break;
      case EVT_ALERTE:
        Serial.printf("ALERTE %s\n", NOM_COULEUR[COULEUR_ALERTE[e.module]]);
        break;
      case EVT_ALERTE_OK:
        flashOkJusqua = t + 350;
        bip(1900, 120);
        Serial.println(F("Alerte passee"));
        break;
    }
  }
  if (change) {
    envoyerEtat();
    envoyerRadio();
  }
}

// ---------------------------------------------------------------------------
// Affichage
// ---------------------------------------------------------------------------
uint32_t couleur(uint8_t c, uint8_t pourcent = 100) {
  return anneau.Color(RVB[c][0] * pourcent / 100, RVB[c][1] * pourcent / 100, RVB[c][2] * pourcent / 100);
}

void remplirAnneau(uint32_t c, uint8_t nb = NB_LEDS_ANNEAU) {
  for (uint8_t i = 0; i < NB_LEDS_ANNEAU; i++) anneau.setPixelColor(i, i < nb ? c : 0);
}

// LED de l'anneau située à la position "heure" du cadran (0 = 12 h, 1 = 1 h ...).
uint8_t ledHeure(uint8_t position) {
  return (ledMidi + (sensHoraire ? position : NB_LEDS_ANNEAU - position)) % NB_LEDS_ANNEAU;
}

void remplirBarrette(uint32_t c) {
  for (uint8_t i = 0; i < NB_LEDS_BARRETTE; i++) temoins.setPixelColor(DECALAGE_TEMOINS + i, c);
}

void afficher(uint32_t t) {
  remplirBarrette(0);
  switch (jeu.etat) {
    case ATTENTE: {  // respiration bleue, et la LED de 12 h en blanc pour vérifier l'orientation
      uint32_t phase = t % 3000;
      uint8_t niveau = 6 + (phase < 1500 ? phase : 3000 - phase) * 40 / 1500;
      remplirAnneau(couleur(BLEU, niveau));
      anneau.setPixelColor(ledHeure(0), couleur(BLANC));
      if (debugFils) {
        // Test des fils. Barrette : LED 1 à 4 = prises d'arrivée rouge, blanche, noire, jaune ; chacune prend
        // la couleur du fil qu'elle voit (le fil noir s'affiche en BLEU), éteinte = rien.
        // Anneau : un quart par fil (rouge en haut, puis blanc, noir en bleu, jaune) ; allumé = ce fil est vu quelque part.
        static const uint8_t TEINTE_FIL[NB_FILS] = {ROUGE, BLANC, BLEU, JAUNE};
        bool vu[NB_FILS] = {};
        remplirAnneau(0);
        for (uint8_t d = 0; d < NB_PRISES; d++) {
          uint8_t m = dernierBas[d];
          bool defaut = m && __builtin_popcount(m) != 1;  // plusieurs départs ou masse : violet clignotant
          int8_t k = lienPrise[d];
          if (k >= 0) vu[k] = true;
          temoins.setPixelColor(DECALAGE_TEMOINS + d, defaut ? ((t / 200) % 2 ? couleur(VIOLET) : 0) : k >= 0 ? couleur(TEINTE_FIL[k]) : 0);
        }
        for (uint8_t f = 0; f < NB_FILS; f++)
          for (uint8_t i = 0; i < 3; i++) anneau.setPixelColor(ledHeure(f * 3 + i), vu[f] ? couleur(TEINTE_FIL[f]) : couleur(BLANC, 2));
        break;
      }
      if (reglageAnneau) {  // réglage : blanc en haut (12 h), vert à droite (3 h)
        remplirAnneau(0);
        anneau.setPixelColor(ledHeure(0), couleur(BLANC));
        anneau.setPixelColor(ledHeure(3), couleur(VERT));
      }
      break;
    }
    case EN_JEU: {
      // Barrette : témoins des 3 modules, voyant de série, erreurs.
      for (uint8_t m = 0; m < NB_MODULES; m++)
        if (!jeu.resolu[m]) temoins.setPixelColor(DECALAGE_TEMOINS + m, couleur(jeu.indice[m]));
      temoins.setPixelColor(DECALAGE_TEMOINS + LED_SERIE, couleur(jeu.serie));
      for (uint8_t e = 0; e < jeu.erreurs && e < 2; e++) temoins.setPixelColor(DECALAGE_TEMOINS + LED_ERREUR_1 + e, couleur(ROUGE));

      if (t < flashErreurJusqua) {
        remplirAnneau(couleur(ROUGE));
        break;
      }
      if (t < flashOkJusqua) {
        remplirAnneau(couleur(VERT));
        break;
      }
      if (defi.type == DEFI_SURCHAUFFE) {  // anneau rouge qui se vide à mesure qu'on tourne la molette
        uint8_t chaud = NB_LEDS_ANNEAU - (uint32_t)defi.crans * NB_LEDS_ANNEAU / CRANS_SURCHAUFFE;
        for (uint8_t p = 0; p < NB_LEDS_ANNEAU; p++) anneau.setPixelColor(ledHeure(p), p < chaud ? couleur(ROUGE, (t / 90) % 2 ? 100 : 35) : 0);
        break;
      }
      if (defi.type == DEFI_SIMON) {  // démonstration : une couleur par pas ; ensuite, un tiers d'anneau vert par bon appui
        uint32_t pas = (t - defi.debut) / PAS_SIMON_MS;
        if (pas < LONGUEUR_SIMON) remplirAnneau((t - defi.debut) % PAS_SIMON_MS < 480 ? couleur(defi.sequence[pas]) : 0);
        else for (uint8_t p = 0; p < NB_LEDS_ANNEAU; p++) anneau.setPixelColor(ledHeure(p), p < defi.rang * 3 ? couleur(VERT) : couleur(BLANC, 6));
        break;
      }
      if (defi.type == DEFI_REFLEXE) {  // une lumière tourne ; il faut l'arrêter sur le repère blanc de 12 h
        uint8_t position = ((t - defi.debut) / PAS_REFLEXE_MS) % NB_LEDS_ANNEAU;
        remplirAnneau(0);
        anneau.setPixelColor(ledHeure(0), couleur(BLANC, 40));
        anneau.setPixelColor(ledHeure(position), position == 0 ? couleur(VERT) : couleur(JAUNE));
        break;
      }
      if (jeu.alerte) {  // tout l'anneau clignote à la couleur de l'alerte
        remplirAnneau((t / 250) % 2 ? couleur(COULEUR_ALERTE[jeu.typeAlerte]) : 0);
        break;
      }
      // Compte à rebours : les LED s'éteignent une à une en tournant. La couleur vire avec les erreurs.
      uint8_t nb = (uint8_t)(((uint64_t)jeu.resteMs() * NB_LEDS_ANNEAU + jeu.dureeMs - 1) / jeu.dureeMs);
      uint8_t teinte = jeu.erreurs == 0 ? VERT : jeu.erreurs == 1 ? JAUNE : ROUGE;
      for (uint8_t p = 0; p < NB_LEDS_ANNEAU; p++) anneau.setPixelColor(ledHeure(p), p < nb ? couleur(teinte, 35) : 0);
      // Curseur du coffre, tant qu'il n'est pas ouvert.
      if (!jeu.resolu[M_COFFRE]) anneau.setPixelColor(ledHeure(jeu.curseur), couleur(BLANC));
      break;
    }
    case DESAMORCEE:
      remplirAnneau(couleur(VERT));
      remplirBarrette(couleur(VERT, 40));
      break;
    case EXPLOSEE:
      remplirAnneau((t / 150) % 2 ? couleur(ROUGE) : 0);
      remplirBarrette((t / 150) % 2 ? couleur(ROUGE) : 0);
      break;
  }
  // Black-out : tout est éteint, sauf pendant une alerte (elle doit rester visible).
  if (jeu.etat == EN_JEU && !jeu.alerte && !defi.type && blackoutJusqua && (int32_t)(blackoutJusqua - t) > 0) {
    remplirAnneau(0);
    remplirBarrette(0);
  }
  anneau.show();
#if !TEMOINS_CHAINES
  temoins.show();
#endif
}

// Sons continus : tic-tac du minuteur et sirène des alertes.
void sonoriser(uint32_t t) {
  static uint32_t dernierTic = 0, derniereSirene = 0;
  if (jeu.etat != EN_JEU) return;
  if (jeu.alerte) {
    if (t - derniereSirene >= 350) {
      derniereSirene = t;
      bip((t / 350) % 2 ? 1300 : 900, 170);
    }
    return;
  }
  // Un tic par seconde affichée (donc plus rapide après une erreur), deux dans les 30 dernières.
  uint32_t reste = jeu.resteMs();
  uint32_t tic = reste / (reste <= 30000 ? 500 : 1000);
  if (tic != dernierTic) {
    dernierTic = tic;
    bip(reste <= 30000 ? 1400 : 1000, 20);
  }
}

#include "test_cablage.h"

// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  reglages.begin("sangfroid", false);
  ledMidi = reglages.getUChar("midi", ANNEAU_LED_MIDI) % NB_LEDS_ANNEAU;
  sensHoraire = reglages.getBool("horaire", ANNEAU_SENS_HORAIRE);

#if !MODE_SIMULATION || MODE_TEST_CABLAGE
  for (uint8_t i = 0; i < NB_BOUTONS; i++) boutons[i].init();
  for (uint8_t i = 0; i < NB_PRISES; i++) prises[i].init();
  moletteClk.init();
  moletteSw.init();
  pinMode(PIN_MOLETTE_DT, INPUT_PULLUP);
#endif

#if BUZZER_ACTIF
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
#endif
  anneau.begin();
  anneau.setBrightness(LUMINOSITE);
#if !TEMOINS_CHAINES
  temoins.begin();
  temoins.setBrightness(LUMINOSITE);
#endif

  delay(300);
#if MODE_TEST_CABLAGE
  Serial.println(F("\nSANG-FROID : TEST DE CABLAGE (MODE_TEST_CABLAGE dans config.h)"));
  testLeds();
  bip(1000, 150);
  Serial.println(F("Actionnez chaque element : il doit s'afficher ici."));
  return;
#endif
  Serial.println(F("\nSANG-FROID"));
  initRadio();
  Serial.println(MODE_SIMULATION ? F("MODE SIMULATION : entrees physiques ignorees (voir config.h)") : F("Entrees physiques actives"));
  imprimerAide();
  Serial.println(F("Bouton NOIR (ou N) pour armer la bombe."));
}

void loop() {
  static uint32_t dernierAffichage = 0, dernierEtat = 0, derniereRadio = 0;
  uint32_t t = millis();

  entretenirBuzzer(t);
#if MODE_TEST_CABLAGE
  testCablage(t);
  return;
#endif

  jeu.tick(t);
  traiterCommande();
  majDefi(t);
  lireSerie();
#if !MODE_SIMULATION
  lireMateriel(t);
#endif
  traiterEvenements(t);
  sonoriser(t);

  if (t - dernierAffichage >= 33) {
    dernierAffichage = t;
    afficher(t);
  }
  if (t - derniereRadio >= 250) {
    derniereRadio = t;
    envoyerRadio();
  }
  if (jeu.etat == EN_JEU && t - dernierEtat >= 1000) {
    dernierEtat = t;
    envoyerEtat();
  }
}
