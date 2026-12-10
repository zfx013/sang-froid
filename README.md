# Sang-Froid

Jeu coopératif asymétrique de déminage (workshop IoT). Un joueur tient la **bombe** et décrit ce qu'il voit, l'autre tient la **tablette** avec le manuel et lui dit quoi faire. Un méchant tiré au sort squatte la tablette et sabote la partie.

## Contenu

| Dossier | Rôle |
|---|---|
| `SangFroid/` | Code de la bombe (DFRobot FireBeetle 2 ESP32-E) |
| `SangFroidEcran/` | Code de la tablette (Waveshare ESP32-S3-Touch-LCD-7, 800×480) |
| `boitier/` | Modèles 3D du boîtier (STEP, STL) |
| `cablage/` | Page de câblage (pas à jour : le brochage de référence est `SangFroid/config.h`) |
| `archives/`, `TestEcran/` | Anciennes versions et essais |

## Compiler

Bibliothèques Arduino : **Adafruit NeoPixel** (bombe), **GFX Library for Arduino** et **lvgl 9.6.0** (tablette).

- Copier `SangFroidEcran/lv_conf.h.a_copier_dans_libraries` dans `Documents/Arduino/libraries/` sous le nom `lv_conf.h`.
- Bombe : carte « FireBeetle 2 ESP32-E ».
- Tablette : carte « ESP32S3 Dev Module », PSRAM « OPI PSRAM », partition « Huge APP ».

`liaison.h` et `regles.h` existent en double (un exemplaire par croquis) et doivent rester identiques.

## Personnaliser les méchants

Tous les textes (noms, revendications, répliques, SMS) sont dans le tableau `mechants[]` de `SangFroidEcran/interface.h`. Les têtes 3D sont dans `construireMechant()` de `SangFroidEcran/bombe3d.h`.
