# src/ — firmware AutoWindow

Firmware ESP32 (Arduino IDE / PlatformIO) de gestion d'un vérin de fenêtre. Le point d'entrée est **AutoWindow.ino** à la racine ; les fichiers de ce dossier sont compilés automatiquement par l'IDE (dossier src/ du croquis).

| Fichier | Fonction |
| --- | --- |
| config.h | Brochage (vérin ON/OFF + UP/DN, capteurs AM312 TOP/SIDE), polarités, temps par défaut, AP WiFi |
| peripherals.h/.cpp | Sorties du vérin (ordre de commande prudent : direction stabilisée avant alimentation), lecture des capteurs AM312, estimation de la position de la fenêtre |
| settings.h/.cpp | NVS (Preferences, espace « awindow ») : variables de temps, mode auto/manuel, position estimée |
| automation.h/.cpp | Machine à états non bloquante du mode automatique (déclenchement SIDE, ouverture, attente, fermeture, sécurité TOP) |
| provision.h/.cpp | NVS (espace « awnet ») : WiFi + IP fixe saisis au 1er démarrage via l'AP ; AP coupé dès qu'un réseau est configuré |
| web_server.h/.cpp | Serveur web + API REST (/api/status, /api/mode, /api/actuator, /api/settings, /api/wifi, /api/config, /api/reset) |
| ../data/www/index.html | Interface web dynamique : fenêtre animée, capteurs, compte à rebours, réglages NVS |

## Dépendance

- ArduinoJson (Benoît Blanchon, ≥ 6). Le reste est inclus dans le paquet ESP32.

## Notes

- La NVS est écrite uniquement aux événements rares (sauvegarde des réglages, fin de course, changement de mode) : pas d'usure prématurée de la flash.
- Aucun appel bloquant (delay/while) dans loop() : la machine à états est pilotée par millis(), le serveur web reste réactif pendant les courses.
- La séquence du mode auto est décrite dans le README racine ; les libellés des phases (AW_PHASES) alimentent directement l'affichage web.
