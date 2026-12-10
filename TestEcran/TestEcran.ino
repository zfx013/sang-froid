// TestEcran : vérifie que l'écran Waveshare ESP32-S3-Touch-LCD-7 (800x480) fonctionne.
// Affiche des barres de couleur, un texte et un compteur de secondes.
//
// Réglages de l'IDE (menu Outils) :
//   Carte : « ESP32S3 Dev Module »        PSRAM : « OPI PSRAM »   (indispensable, sinon écran noir)
//   Port  : celui du connecteur USB-C marqué UART
// Bibliothèque : « GFX Library for Arduino » (déjà installée).

#include <Wire.h>
#include <Arduino_GFX_Library.h>

// --- Expandeur CH422G (I2C) : il commande le rétroéclairage et les resets ---
const uint8_t PIN_SDA = 8, PIN_SCL = 9;
const uint8_t EXIO_TP_RST = 1 << 1;   // reset du tactile
const uint8_t EXIO_RETRO = 1 << 2;    // rétroéclairage
const uint8_t EXIO_LCD_RST = 1 << 3;  // reset de l'écran
const uint8_t EXIO_SD_CS = 1 << 4;    // carte SD (inutilisée : laissée désélectionnée)
// Le bit 5 (USB_SEL) reste à 0 pour garder le port USB natif en mode USB.

bool ecrireExpandeur(uint8_t sorties) {
  Wire.beginTransmission(0x24);  // registre de mode : sorties activées
  Wire.write(0x01);
  if (Wire.endTransmission() != 0) return false;
  Wire.beginTransmission(0x38);  // registre des sorties EXIO0 à EXIO7
  Wire.write(sorties);
  return Wire.endTransmission() == 0;
}

// --- Dalle RGB 800x480 ---
Arduino_ESP32RGBPanel *panneau = new Arduino_ESP32RGBPanel(
  5 /* DE */, 3 /* VSYNC */, 46 /* HSYNC */, 7 /* PCLK */,
  1, 2, 42, 41, 40,       /* R3 à R7 */
  39, 0, 45, 48, 47, 21,  /* G2 à G7 */
  14, 38, 18, 17, 10,     /* B3 à B7 */
  0 /* hsync_polarity */, 8 /* hsync_front_porch */, 4 /* hsync_pulse_width */, 8 /* hsync_back_porch */,
  0 /* vsync_polarity */, 8 /* vsync_front_porch */, 4 /* vsync_pulse_width */, 8 /* vsync_back_porch */,
  1 /* pclk_active_neg */, 16000000 /* fréquence pixel */);
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(800, 480, panneau, 0 /* rotation */, true /* auto_flush */);

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nTestEcran");
  Serial.printf("PSRAM : %u octets%s\n", (unsigned)ESP.getPsramSize(),
                psramFound() ? "" : "  <-- ABSENTE : regler Outils > PSRAM > OPI PSRAM");

  Wire.begin(PIN_SDA, PIN_SCL);
  bool expandeur = ecrireExpandeur(EXIO_TP_RST | EXIO_SD_CS);  // reset écran, rétroéclairage éteint
  delay(20);
  ecrireExpandeur(EXIO_TP_RST | EXIO_SD_CS | EXIO_LCD_RST);
  delay(120);
  Serial.printf("Expandeur CH422G : %s\n", expandeur ? "OK" : "PAS DE REPONSE");

  bool ok = gfx->begin();
  Serial.printf("Ecran : %s\n", ok ? "OK" : "ECHEC de l'initialisation");

  // Huit barres de couleur sur la moitié haute.
  const uint16_t couleurs[8] = {RGB565_WHITE, RGB565_YELLOW, RGB565_CYAN, RGB565_GREEN,
                                RGB565_MAGENTA, RGB565_RED, RGB565_BLUE, RGB565_BLACK};
  gfx->fillScreen(RGB565_BLACK);
  for (int i = 0; i < 8; i++) gfx->fillRect(i * 100, 0, 100, 240, couleurs[i]);
  gfx->drawRect(0, 0, 800, 480, RGB565_WHITE);  // cadre : les 4 bords doivent être visibles

  gfx->setTextColor(RGB565_WHITE);
  gfx->setTextSize(6);
  gfx->setCursor(40, 270);
  gfx->print("SANG-FROID");
  gfx->setTextSize(3);
  gfx->setCursor(40, 340);
  gfx->print("L'ecran fonctionne - 800 x 480");

  ecrireExpandeur(EXIO_TP_RST | EXIO_SD_CS | EXIO_LCD_RST | EXIO_RETRO);  // rétroéclairage allumé
}

void loop() {
  static uint32_t dernier = 0;
  uint32_t s = millis() / 1000;
  if (s != dernier) {
    dernier = s;
    gfx->setTextSize(4);
    gfx->setTextColor(RGB565_YELLOW, RGB565_BLACK);  // fond noir : efface l'ancien chiffre
    gfx->setCursor(40, 410);
    gfx->printf("Allume depuis %lu s   ", (unsigned long)s);
    Serial.printf("%lu s\n", (unsigned long)s);
  }
}
