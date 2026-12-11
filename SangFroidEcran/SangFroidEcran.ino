// SANG-FROID : l'écran de l'expert (Waveshare ESP32-S3-Touch-LCD-7, 800x480 tactile).
// Menu, choix de la mission, tutoriel, réglages, scores, et pendant la partie : le manuel,
// le minuteur et les erreurs reçus de la bombe par radio. L'écran peut aussi armer la bombe.
//
//   etat.h      : missions, réglages, scores, état de la bombe
//   interface.h : tous les écrans (bibliothèque LVGL)
//   ce fichier  : dalle, tactile, radio, boucle principale
//
// Réglages de l'IDE (menu Outils) :
//   Carte : « ESP32S3 Dev Module »   PSRAM : « OPI PSRAM »   Partition Scheme : « Huge APP »
//   Port  : celui du connecteur USB-C marqué UART
// Bibliothèques : « GFX Library for Arduino » et « lvgl » (9.x), avec le fichier lv_conf.h
// placé dans le dossier libraries, à côté du dossier lvgl.
// regles.h et liaison.h doivent être identiques à ceux du dossier SangFroid/.

#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Arduino_GFX_Library.h>
#include <lvgl.h>
#include "etat.h"
#include "interface.h"

// --- Expandeur CH422G (I2C) : rétroéclairage et resets ---
const uint8_t PIN_SDA = 8, PIN_SCL = 9, PIN_TACTILE_INT = 4;
const uint8_t EXIO_TP_RST = 1 << 1, EXIO_RETRO = 1 << 2, EXIO_LCD_RST = 1 << 3, EXIO_SD_CS = 1 << 4;

bool ecrireExpandeur(uint8_t sorties) {
  Wire.beginTransmission(0x24);
  Wire.write(0x01);
  if (Wire.endTransmission() != 0) return false;
  Wire.beginTransmission(0x38);
  Wire.write(sorties);
  return Wire.endTransmission() == 0;
}

// --- Dalle RGB 800x480 ---
Arduino_ESP32RGBPanel *panneau = new Arduino_ESP32RGBPanel(
  5 /* DE */, 3 /* VSYNC */, 46 /* HSYNC */, 7 /* PCLK */,
  1, 2, 42, 41, 40,       /* R3 à R7 */
  39, 0, 45, 48, 47, 21,  /* G2 à G7 */
  14, 38, 18, 17, 10,     /* B3 à B7 */
  0, 8, 4, 8,             /* hsync : polarité, front porch, largeur, back porch */
  0, 8, 4, 8,             /* vsync */
  1 /* pclk_active_neg */, 16000000 /* fréquence pixel */, false, 0, 0,
  800 * 10 /* tampon de rebond : sans lui, l'image se décale par moments quand la radio ou la mémoire travaillent */);
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(800, 480, panneau, 0, true);

// LVGL dessine par bandes dans un tampon, qu'on recopie dans l'image de la dalle.
void viderVersDalle(lv_display_t* d, const lv_area_t* zone, uint8_t* pixels) {
  int l = zone->x2 - zone->x1 + 1, h = zone->y2 - zone->y1 + 1;
  if (ecranRetourne) {  // demi-tour : on inverse l'ordre des pixels et on dessine à l'endroit opposé
    uint16_t* p = (uint16_t*)pixels;
    for (int32_t i = 0, j = (int32_t)l * h - 1; i < j; i++, j--) {
      uint16_t tmp = p[i];
      p[i] = p[j];
      p[j] = tmp;
    }
    gfx->draw16bitRGBBitmap(799 - zone->x2, 479 - zone->y2, p, l, h);
  } else {
    gfx->draw16bitRGBBitmap(zone->x1, zone->y1, (uint16_t*)pixels, l, h);
  }
  lv_display_flush_ready(d);
}
uint32_t horlogeLvgl() { return millis(); }

// --- Tactile GT911 ---
uint8_t adrTactile = 0;
bool gtLire(uint16_t reg, uint8_t* tampon, uint8_t n) {
  Wire.beginTransmission(adrTactile);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(adrTactile, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) tampon[i] = Wire.read();
  return true;
}
void gtEcrire(uint16_t reg, uint8_t v) {
  Wire.beginTransmission(adrTactile);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  Wire.write(v);
  Wire.endTransmission();
}
bool sonde(uint8_t adr) {
  Wire.beginTransmission(adr);
  return Wire.endTransmission() == 0;
}
struct {
  bool pose = false;
  int16_t x = 0, y = 0;
  uint32_t vu = 0;
} doigt;
uint32_t tapeSimuleeJusqua = 0;  // commande série "T x y" : simule un doigt, pour les essais
struct {
  int16_t x1, y1, x2, y2;
  uint32_t debut = 0;
} glisse;  // commande série "G x1 y1 x2 y2" : simule un doigt qui glisse

void lireTactile(lv_indev_t*, lv_indev_data_t* d) {
  uint32_t t = millis();
  if (glisse.debut && t - glisse.debut < 400) {
    doigt.x = glisse.x1 + (int32_t)(glisse.x2 - glisse.x1) * (int32_t)(t - glisse.debut) / 400;
    doigt.y = glisse.y1 + (int32_t)(glisse.y2 - glisse.y1) * (int32_t)(t - glisse.debut) / 400;
    doigt.pose = true;
  } else if (glisse.debut) {
    glisse.debut = 0;
    doigt.pose = false;
  } else if (tapeSimuleeJusqua && (int32_t)(tapeSimuleeJusqua - t) > 0) {
    doigt.pose = true;
  } else {
    if (tapeSimuleeJusqua) {
      tapeSimuleeJusqua = 0;
      doigt.pose = false;
    }
    uint8_t etat = 0;
    if (adrTactile && gtLire(0x814E, &etat, 1) && (etat & 0x80)) {
      uint8_t p[4];
      if ((etat & 0x0F) > 0 && gtLire(0x8150, p, 4)) {
        doigt.x = p[0] | (p[1] << 8);
        doigt.y = p[2] | (p[3] << 8);
        doigt.pose = true;
        doigt.vu = t;
      } else {
        doigt.pose = false;
      }
      gtEcrire(0x814E, 0);
    } else if (doigt.pose && t - doigt.vu > 150) {
      doigt.pose = false;
    }
  }
  d->point.x = ecranRetourne ? 799 - doigt.x : doigt.x;
  d->point.y = ecranRetourne ? 479 - doigt.y : doigt.y;
  d->state = doigt.pose ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

// --- Radio ---
const uint8_t DIFFUSION[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
volatile bool paquetNouveau = false;
PaquetEtat paquetRecu;
uint32_t dernierPaquet = 0;
bool radioPrete = false;

void surReception(const esp_now_recv_info_t*, const uint8_t* donnees, int n) {
  if (n != sizeof(PaquetEtat)) return;
  PaquetEtat p;
  memcpy(&p, donnees, sizeof(p));
  if (p.magie != MAGIE_ETAT || p.idBombe != ID_BOMBE) return;
  paquetRecu = p;
  paquetNouveau = true;
}

// Une commande est répétée jusqu'à ce que la bombe renvoie son jeton (2,5 s au plus).
PaquetCommande commande;
bool commandeActive = false;
uint32_t debutCommande = 0, dernierEnvoi = 0;

bool commandeEnCours() { return commandeActive; }
void envoyerCommande(uint8_t quoi, uint16_t valeur) {
  const Mode& m = modes[modeChoisi];
  commande = {};
  commande.magie = MAGIE_COMMANDE;
  commande.idBombe = ID_BOMBE;
  commande.commande = quoi;
  commande.modules = m.modules;
  commande.options = (m.alertes ? OPT_ALERTES : 0) | (sonBombe ? OPT_SON : 0) | (niveauMission() == 0 ? OPT_FACILE : niveauMission() == 1 ? OPT_MOYEN : 0);
  commande.dureeS = quoi == CMD_ARMER ? m.dureeS : valeur;
  commande.jeton = esp_random() | 1;
  commandeActive = true;
  debutCommande = millis();
  dernierEnvoi = debutCommande - 1000;
  static const char* const NOM_CMD[] = {"?", "ARMER", "ARRETER", "PENALITE", "BLACKOUT", "DEFI"};
  Serial.printf("Commande %s (mission %s, valeur %u)\n", NOM_CMD[quoi <= 5 ? quoi : 0], m.nom, valeur);
}

void gererRadio(uint32_t t) {
  if (paquetNouveau) {
    noInterrupts();
    PaquetEtat p = paquetRecu;
    paquetNouveau = false;
    interrupts();
    bombe.liaison = true;
    bombe.etat = p.etat;
    bombe.erreurs = p.etat == ATTENTE ? 0 : p.erreurs;
    bombe.resolus = p.resolus;
    bombe.modules = p.modules;
    bombe.alerte = p.alerte;
    bombe.partie = p.partie;
    bombe.resteS = p.resteS;
    bombe.dureeS = p.dureeS;
    bombe.perime = p.sommeRegles != sommeRegles();
    bombe.jeton = p.jeton;
    bombe.defi = p.defi;
    bombe.defisGagnes = p.defisGagnes;
    bombe.defisPerdus = p.defisPerdus;
    dernierPaquet = t;
  }
  if (bombe.liaison && t - dernierPaquet > 3000) {
    bombe.liaison = false;
    Serial.println("Liaison avec la bombe perdue");
  }
  if (commandeActive) {
    if (bombe.liaison && bombe.jeton == commande.jeton) commandeActive = false;
    else if (t - debutCommande > 2500) commandeActive = false;
    else if (radioPrete && t - dernierEnvoi >= 120) {
      dernierEnvoi = t;
      esp_now_send(DIFFUSION, (const uint8_t*)&commande, sizeof(commande));
    }
  }
}

// --- Port série : essais sans toucher l'écran ---
// "T x y" = toucher ce point, "P" = copie d'écran (compressée), "d" = état, "X n" = déclencher la panne n (1 à 3).
void copieEcran() {
  const uint16_t* image = gfx->getFramebuffer();
  const uint32_t total = 800UL * 480UL;
  Serial.print("\nIMAGE 800 480\n");
  uint32_t i = 0;
  while (i < total) {
    uint16_t px = image[i];
    uint32_t n = 1;
    while (i + n < total && n < 255 && image[i + n] == px) n++;
    uint8_t bloc[3] = {(uint8_t)n, (uint8_t)(px >> 8), (uint8_t)px};
    Serial.write(bloc, 3);
    i += n;
  }
  Serial.write((uint8_t)0);
  Serial.print("\nFIN\n");
}
void gererSerie(uint32_t t) {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'T') {
      doigt.x = Serial.parseInt();
      doigt.y = Serial.parseInt();
      tapeSimuleeJusqua = t + 120;
      Serial.printf("Tape %d,%d\n", doigt.x, doigt.y);
    } else if (c == 'M') {  // essai : choisir le méchant et rejouer son appel
      mechant = Serial.parseInt() % NB_MECHANTS;
      pageARefaire = true;
      scenario.intro = true;
    } else if (c == 'G') {
      glisse.x1 = Serial.parseInt();
      glisse.y1 = Serial.parseInt();
      glisse.x2 = Serial.parseInt();
      glisse.y2 = Serial.parseInt();
      glisse.debut = t;
    } else if (c == 'X') {
      int n = Serial.parseInt();
      if (ecran == E_JEU && ui.panne) lancerPanne(constrain(n, 1, NB_PANNES - 1), t);
    } else if (c == 'P') {
      copieEcran();
    } else if (c == 'd') {
      Serial.printf("ETAT ecran=%s page=%u mission=%s batterie=%d%% allume=%d liaison=%d bombe=%s reste=%us erreurs=%u resolus=%u alerte=%u perime=%d tactile=0x%02X memoire=%u\n",
                    ecran == E_AUCUN ? "-" : NOM_ECRAN[ecran], pageJeu, modes[modeChoisi].nom, (int)(batterie + 0.5f), allume, bombe.liaison,
                    NOM_ETAT[bombe.etat], bombe.resteS, bombe.erreurs, bombe.resolus, bombe.alerte, bombe.perime, adrTactile, (unsigned)ESP.getFreeHeap());
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nSANG-FROID : écran de l'expert");
  Serial.printf("PSRAM : %u octets%s\n", (unsigned)ESP.getPsramSize(), psramFound() ? "" : "  <-- ABSENTE : Outils > PSRAM > OPI PSRAM");
  chargerReglages();

  Wire.begin(PIN_SDA, PIN_SCL);
  // Reset de l'écran et du tactile. INT tenu à 0 pendant le reset : le GT911 prend l'adresse 0x5D.
  pinMode(PIN_TACTILE_INT, OUTPUT);
  digitalWrite(PIN_TACTILE_INT, LOW);
  bool expandeur = ecrireExpandeur(EXIO_SD_CS);
  delay(20);
  ecrireExpandeur(EXIO_SD_CS | EXIO_LCD_RST | EXIO_TP_RST);
  delay(120);
  pinMode(PIN_TACTILE_INT, INPUT);
  Serial.printf("Expandeur CH422G : %s\n", expandeur ? "OK" : "PAS DE REPONSE");
  adrTactile = sonde(0x5D) ? 0x5D : sonde(0x14) ? 0x14 : 0;
  Serial.printf("Tactile GT911 : %s\n", adrTactile ? "OK" : "PAS DE REPONSE");
  Serial.printf("Ecran : %s\n", gfx->begin() ? "OK" : "ECHEC de l'initialisation");
  gfx->fillScreen(0);

  lv_init();
  lv_tick_set_cb(horlogeLvgl);
  lv_display_t* affichage = lv_display_create(800, 480);
  const uint32_t tailleTampon = 800UL * 96 * 2;
  uint8_t* tampon = (uint8_t*)ps_malloc(tailleTampon);
  lv_display_set_buffers(affichage, tampon, NULL, tailleTampon, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(affichage, viderVersDalle);
  lv_indev_t* entree = lv_indev_create();
  lv_indev_set_type(entree, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(entree, lireTactile);

  WiFi.mode(WIFI_STA);
  if (esp_now_init() == ESP_OK && esp_now_register_recv_cb(surReception) == ESP_OK) {
    esp_now_peer_info_t pair = {};
    memcpy(pair.peer_addr, DIFFUSION, 6);
    radioPrete = esp_now_add_peer(&pair) == ESP_OK;
  }
  Serial.printf("Radio ESP-NOW : %s\n", radioPrete ? "OK" : "ECHEC");

  rafraichirInterface(millis());
  lv_timer_handler();
  ecrireExpandeur(EXIO_SD_CS | EXIO_LCD_RST | EXIO_TP_RST | EXIO_RETRO);
}

void loop() {
  uint32_t t = millis();
  gererRadio(t);
  gererSerie(t);
  rafraichirInterface(t);
  lv_timer_handler();
  delay(3);
}
