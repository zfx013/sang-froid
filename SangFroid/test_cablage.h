// test_cablage.h : mode test de câblage (MODE_TEST_CABLAGE dans config.h).
// Aucune règle : chaque entrée actionnée s'affiche sur le port série et sur les LED.
// Inclus par SangFroid.ino, après ses fonctions d'entrées et d'affichage.
// ---------------------------------------------------------------------------
#if MODE_TEST_CABLAGE
const char* directionJoystick(int x, int y) {
  if (JOYSTICK_X_INVERSE) x = 4095 - x;
  if (JOYSTICK_Y_INVERSE) y = 4095 - y;
  if (x < JOYSTICK_SEUIL_BAS) return "GAUCHE";
  if (x > JOYSTICK_SEUIL_HAUT) return "DROITE";
  if (y < JOYSTICK_SEUIL_BAS) return "HAUT";
  if (y > JOYSTICK_SEUIL_HAUT) return "BAS";
  return "centre";
}

// Au démarrage : toutes les LED en rouge, puis vert, puis bleu.
// Si les couleurs sortent dans un autre ordre, c'est le type de LED (NEO_GRB / NEO_RGB) à changer.
void testLeds() {
  const uint8_t ordre[3] = {ROUGE, VERT, BLEU};
  for (uint8_t i = 0; i < 3; i++) {
    Serial.printf("LED : tout doit etre %s\n", NOM_COULEUR[ordre[i]]);
    remplirAnneau(couleur(ordre[i]));
    for (uint8_t m = 0; m < NB_MODULES; m++) temoins.setPixelColor(DECALAGE_TEMOINS + m, couleur(ordre[i]));
    anneau.show();
#if !TEMOINS_CHAINES
    temoins.show();
#endif
    delay(700);
  }
}

void testCablage(uint32_t t) {
  static int cran = 0;
  static const char* derniereDirection = "centre";
  static uint32_t dernierAnalogique = 0, dernierAffichage = 0, bruitJusqua = 0;
  static int picMicro = 0;  // plus fort niveau mesuré depuis le dernier rappel

  static int8_t lienAvant[NB_PRISES] = {-1, -1, -1, -1};
  lirePrises(t);
  // N'importe quel caractère reçu sur le port série : afficher l'état complet.
  if (Serial.available()) {
    while (Serial.available()) Serial.read();
    Serial.print(F("ETAT fils :"));
    for (uint8_t i = 0; i < NB_PRISES; i++) {
      if (lienPrise[i] >= 0) Serial.printf(" %c<-%d(%s)", 'A' + i, lienPrise[i] + 1, NOM_BOUTON[lienPrise[i]]);
      else Serial.printf(" %c vide", 'A' + i);
    }
    Serial.print(F(" | boutons appuyes :"));
    for (uint8_t i = 0; i < NB_BOUTONS; i++) if (boutons[i].actif) Serial.printf(" %s", NOM_BOUTON[i]);
    Serial.printf(" | molette %s, position %d\n", moletteSw.actif ? "appuyee" : "relachee", cran);
    // Recherche de continuité : chaque broche est tirée à GND tour à tour, on note celles qui suivent.
    static const uint8_t SONDE[] = {13, 14, 16, 17, 18, 19, 21, 22, 23, 25, 26, 4};
    const uint8_t n = sizeof(SONDE);
    for (uint8_t i = 0; i < n; i++) pinMode(SONDE[i], INPUT_PULLUP);
    delay(2);
    Serial.print(F("Broches a GND au repos :"));
    for (uint8_t i = 0; i < n; i++) if (digitalRead(SONDE[i]) == LOW) Serial.printf(" %u", SONDE[i]);
    Serial.print(F("\nBroches reliees entre elles :"));
    for (uint8_t i = 0; i < n; i++) {
      if (digitalRead(SONDE[i]) == LOW) continue;
      pinMode(SONDE[i], OUTPUT_OPEN_DRAIN);
      digitalWrite(SONDE[i], LOW);
      delayMicroseconds(200);
      for (uint8_t j = i + 1; j < n; j++) if (digitalRead(SONDE[j]) == LOW) Serial.printf(" %u-%u", SONDE[i], SONDE[j]);
      pinMode(SONDE[i], INPUT_PULLUP);
      delayMicroseconds(200);
    }
    Serial.println();
  }
  for (uint8_t i = 0; i < NB_PRISES; i++) {
    if (lienPrise[i] == lienAvant[i]) continue;
    lienAvant[i] = lienPrise[i];
    if (lienPrise[i] >= 0) Serial.printf("Arrivee %c : reliee au depart %d (%s)\n", 'A' + i, lienPrise[i] + 1, NOM_BOUTON[lienPrise[i]]);
    else Serial.printf("Arrivee %c : vide\n", 'A' + i);
    bip(900, 40);
  }
  for (uint8_t i = 0; i < NB_BOUTONS; i++) {
    bool avant = boutons[i].actif;
    boutons[i].lire(t);
    if (boutons[i].actif != avant) {
      Serial.printf("Bouton %s : %s\n", NOM_BOUTON[i], boutons[i].actif ? "APPUYE" : "relache");
      if (boutons[i].actif) bip(600 + 300 * i, 80);  // une note par bouton
    }
  }
  if (moletteClk.lire(t, ANTI_REBOND_MOLETTE_MS)) {
    int8_t sens = digitalRead(PIN_MOLETTE_DT) == HIGH ? +1 : -1;
    if (MOLETTE_INVERSEE) sens = -sens;
    cran += sens;
    bip(3000, 10);
    Serial.printf("Molette : un cran a %s (position %d)\n", sens > 0 ? "DROITE" : "GAUCHE", cran);
  }
  bool swAvant = moletteSw.actif;
  moletteSw.lire(t);
  if (moletteSw.actif != swAvant) Serial.printf("Molette : %s\n", moletteSw.actif ? "APPUYEE" : "relachee");

  int x = 0, y = 0;
#if JOYSTICK_ACTIF
  x = analogRead(PIN_JOYSTICK_X); y = analogRead(PIN_JOYSTICK_Y);
  const char* direction = directionJoystick(x, y);
  if (direction != derniereDirection) {
    derniereDirection = direction;
    Serial.printf("Joystick : %s (X=%d Y=%d)\n", direction, x, y);
  }
#endif
#if MICRO_ACTIF
  lireMicro(t);
  if (niveauMicro > SEUIL_BRUIT) bruitJusqua = t + 300;
  if (niveauMicro > picMicro) picMicro = niveauMicro;
#endif
  if (t - dernierAnalogique >= 2000) {  // rappel régulier des valeurs analogiques
    dernierAnalogique = t;
    if (JOYSTICK_ACTIF) Serial.printf("  [joystick X=%d Y=%d]\n", x, y);
    Serial.printf("  [micro : pic %d sur 2 s, seuil %d]\n", picMicro, SEUIL_BRUIT);
    picMicro = 0;
  }

  if (t - dernierAffichage < 33) return;
  dernierAffichage = t;
  // Anneau : un point bleu suit la molette ; tout blanc si bouton noir ou molette appuyés ; fond violet sur un bruit.
  int8_t boutonCouleur = -1;
  for (uint8_t i = 0; i < B_NOIR; i++) if (boutons[i].actif) boutonCouleur = i;
  if (boutonCouleur >= 0) remplirAnneau(couleur(boutonCouleur));  // bouton de couleur : tout l'anneau à sa couleur
  else if (boutons[B_NOIR].actif || moletteSw.actif) remplirAnneau(couleur(BLANC));
  else {
    // Un bruit teinte seulement le fond en violet : le point de la molette reste visible.
    remplirAnneau(t < bruitJusqua ? couleur(VIOLET, 30) : couleur(BLANC, 4));
    // Arrivée i reliée : une LED au quart i de l'anneau, à la couleur du départ (1 rouge, 2 vert, 3 bleu, 4 jaune).
    for (uint8_t i = 0; i < NB_PRISES; i++)
      if (lienPrise[i] >= 0) anneau.setPixelColor(i * NB_LEDS_ANNEAU / NB_PRISES, couleur(lienPrise[i]));
    anneau.setPixelColor(((cran % NB_LEDS_ANNEAU) + NB_LEDS_ANNEAU) % NB_LEDS_ANNEAU, couleur(BLEU));
  }
  // Témoin i : couleur du bouton i s'il est appuyé, sinon blanc faible si la prise i est branchée.
  for (uint8_t i = 0; i < NB_MODULES; i++) {
    uint32_t c = boutons[i].actif ? couleur(i) : prises[i].actif ? couleur(BLANC, 25) : 0;
    temoins.setPixelColor(DECALAGE_TEMOINS + i, c);
  }
  anneau.show();
#if !TEMOINS_CHAINES
  temoins.show();
#endif
}
#endif
