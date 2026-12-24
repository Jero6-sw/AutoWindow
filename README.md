# AutoWindow — vérin de fenêtre piloté par ESP32

Firmware ESP32 de gestion d'un vérin (actionneur) de fenêtre, dérivé du firmware du banc de test tensiomètre (voir l'historique Git). Mode manuel (2 boutons web) et mode automatique piloté par deux capteurs de présence AM312, interface web dynamique (fenêtre animée + compte à rebours) et variables de temps persistées en NVS.

## Brochage

| Signal | GPIO | Sens | Rôle |
| --- | --- | --- | --- |
| ON/OFF | 22 | sortie | alimentation du vérin (relais / driver) |
| UP/DN | 23 | sortie | direction : UP = ouvrir, DN = fermer |
| présence_TOP | 36 | entrée | AM312 haut de fenêtre (sécurité anti-écrasement) |
| présence_SIDE | 39 | entrée | AM312 côté (déclencheur de l'ouverture) |

Brochage pensé pour l'**ESP32-WROOM-32** : les GPIO 36/39 sont en entrée seule sur cette carte, parfaits pour les AM312 ; les sorties du vérin sont sur GPIO 22/23, des sorties standard. Aucune broche de strapping n'est utilisée.

**Logique de direction** : le relais UP/DN est **au repos (GPIO23 = 0) pour UP (ouverture)** et **alimenté (GPIO23 = 1) pour DN (fermeture)**. Le firmware met systématiquement ce relais au repos dès que le vérin est coupé. La page web affiche la direction demandée (appliquée à la prochaine mise en marche). La polarité de l'alimentation (relais actif bas) se règle via ON_LEVEL/OFF_LEVEL dans src/config.h.

## Mode automatique

1. **Déclenchement** : présence_SIDE actif → attendre preOpen secondes (5 s). Une détection AM312 est une impulsion d'environ 2 s : le délai court dès la première détection.
2. **Ouverture** : UP/DN = up (relais direction au repos), ON/OFF = on pendant open secondes (15 s) → ON/OFF = off.
3. **Fenêtre ouverte** : attendre waitClose secondes (60 s). Une nouvelle présence SIDE pendant cette attente réarme le chrono.
4. **Fermeture** : si présence_TOP est inactif → UP/DN = dn (relais direction alimenté), ON/OFF = on pendant close secondes (15 s) → ON/OFF = off, le relais de direction retombe au repos.
5. **Sécurité TOP** : si présence_TOP est actif (avant ou pendant la fermeture) → coupure immédiate (ON/OFF = off, direction au repos), puis, une fois TOP redevenu inactif, attendre resume secondes (60 s) et **finir la fermeture** (reprise sur le temps de course restant).

Le capteur TOP n'interrompt que la fermeture ; l'ouverture n'est jamais bloquée par TOP.

## Mode manuel

Deux boutons sur la page web : **ON/OFF** (alimente le vérin) et **UP/DN** (direction, sélectionnable vérin éteint). Les boutons sont désactivés en mode auto. Le basculement AUTO ↔ MANUEL coupe le vérin (état de sécurité, direction au repos).

## Variables de temps (NVS)

Toutes les durées sont stockées en NVS (Preferences, espace « awindow ») et modifiables depuis la page web (⏱ Réglages) :

| Variable | Défaut | Plage | Rôle |
| --- | --- | --- | --- |
| preOpen | 5 s | 1-3600 | présence SIDE → début d'ouverture |
| open | 15 s | 1-600 | durée de la course d'ouverture |
| waitClose | 60 s | 1-7200 | fenêtre ouverte → contrôle TOP |
| close | 15 s | 1-600 | durée de la course de fermeture |
| resume | 60 s | 1-7200 | TOP inactif → reprise de la fermeture |

Le mode (auto/manuel) et la position estimée de la fenêtre sont également persistés. La NVS n'est écrite qu'aux événements rares (sauvegarde des réglages, fin de course, changement de mode) : pas d'usure prématurée de la flash.

## Interface web

- fenêtre animée (vue de côté : vantail + vérin), état des capteurs TOP / SIDE ;
- phase en cours et **compte à rebours** avec barre de progression ;
- commandes manuelles ON/OFF + UP/DN, bascule AUTO / MANUEL ;
- réglage des variables de temps (NVS) ;
- configuration WiFi (NVS) : au 1er démarrage, AP **AutoWindow** (192.168.4.1) ; dès qu'un réseau est configuré, l'AP est coupé (réactivé en secours après 60 s d'échec STA).

## API REST

| Endpoint | Méthode | Rôle |
| --- | --- | --- |
| /api/status | GET | statut temps réel (capteurs, sorties, phase, reste, temps) |
| /api/mode | POST | bascule auto/manuel, corps : {"auto": true/false} |
| /api/actuator | POST | manuel : {"key": "on" ou "up", "value": 0/1} — refusé (409) en mode auto |
| /api/settings | GET/POST | variables de temps (NVS) |
| /api/wifi | POST | config réseau → NVS + redémarrage |
| /api/config | GET | config NVS en cours (sans mot de passe) |
| /api/reset | POST | efface la NVS réseau → mode AP |

## Compilation

1. Arduino IDE ou PlatformIO, carte ESP32 (WROOM-32 DevKit v1). Dépendance : **ArduinoJson** (Benoît Blanchon, ≥ 6) ; le reste est inclus dans le paquet ESP32.
2. Ouvrir AutoWindow.ino, compiler et flasher.
3. Flasher data/www/ dans la partition **LittleFS** (outil « ESP32 Sketch Data Upload » ou pio run -t uploadfs), sinon la racine répond « Interface web absente ».

## Structure

| Fichier | Fonction |
| --- | --- |
| AutoWindow.ino | Point d'entrée : setup/loop, WiFi (STA + AP de secours) |
| src/config.h | Brochage, polarités, temps par défaut, AP |
| src/peripherals.* | Sorties vérin, capteurs AM312, estimation de position |
| src/settings.* | NVS : variables de temps, mode, position |
| src/automation.* | Machine à états du mode auto (non bloquante) |
| src/provision.* | NVS : WiFi + IP fixe, mode AP |
| src/web_server.* | Serveur web + API REST |
| data/www/index.html | Interface web dynamique |

## Versions

- **0.1** — logique de direction permutée : relais UP/DN au repos (GPIO23 = 0) = UP/ouverture, alimenté = DN/fermeture ; relais de direction systématiquement au repos quand le vérin est coupé.
