# src/ — firmware AutoWindow

Firmware ESP32 (Arduino IDE / PlatformIO) de gestion d'un vérin de fenêtre. Le point d'entrée est **AutoWindow.ino** à la racine ; les fichiers de ce dossier sont compilés automatiquement par l'IDE (dossier src/ du croquis).

| Fichier | Fonction |
| --- | --- |
| config.h | Brochage (vérin ON/OFF GPIO23 + direction GPIO22, capteurs AM312 TOP GPIO39 / SIDE GPIO36), polarités, temps par défaut, watchdog, AP WiFi |
| peripherals.h/.cpp | Sorties du vérin (commande auto sécurisée + mode test à écriture directe des GPIO), lecture des capteurs AM312, estimation de la position, tension d'alim et température chip |
| settings.h/.cpp | NVS (Preferences, espace « awindow ») : variables de temps, mode auto/manuel, position estimée, options de détection pendant la fermeture (ignTop / ignSide), plage sans ouverture (nightOn / nightFrom / nightTo), ouverture forcée périodique (forceOn / forcePeriod) |
| aw_time.h/.cpp | Heure NTP (SNTP, fuseau POSIX AW_TZ) : timeInit / timeOk / timeHour |
| history.h/.cpp | Historique horaire 24 h : ouvertures, minutes de fenêtre ouverte, détections TOP/SIDE et resets watchdog par tranche d'une heure, persistés en NVS (clé « hist ») |
| automation.h/.cpp | Machine à états non bloquante du mode automatique (déclenchement SIDE, ouverture, attente, fermeture, sécurité TOP, options d'ignorage TOP/SIDE pendant la fermeture, plage sans ouverture, ouverture forcée périodique) |
| provision.h/.cpp | NVS (espace « awnet ») : WiFi + IP fixe saisis au 1er démarrage via l'AP ; AP coupé dès qu'un réseau est configuré |
| web_server.h/.cpp | Serveur web + API REST (/api/status, /api/history, /api/mode, /api/actuator, /api/settings, /api/wdtreset, /api/wifi, /api/config, /api/reset) |
| ../data/www/index.html | Interface web dynamique : fenêtre animée, historique 24 h, capteurs, compte à rebours, réglages NVS |

## Dépendance

- ArduinoJson (Benoît Blanchon, ≥ 6). Le reste est inclus dans le paquet ESP32.

## Notes

- Aucun appel bloquant (delay/while) dans loop() : la machine à états est pilotée par millis() et le watchdog (12 s) est nourri à chaque tour.
- La NVS est écrite uniquement aux événements rares (réglages, fin de course, changement de mode, roulement horaire de l'historique) : pas d'usure prématurée de la flash.
- La mesure de tension d'alim est optionnelle : PIN_VCC_SENSE = -1 par défaut ; câbler un pont 100k/100k sur GPIO34 et mettre 34 pour l'activer.
