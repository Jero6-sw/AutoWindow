# AutoWindow — vérin de fenêtre piloté par ESP32

Firmware ESP32 de gestion d'un vérin (actionneur) de fenêtre, dérivé du firmware du banc de test tensiomètre (voir l'historique Git). Mode manuel (test) et mode automatique piloté par deux capteurs de présence AM312, interface web dynamique (fenêtre animée, historique 24 h, compte à rebours), variables de temps persistées en NVS et watchdog matériel.

## Brochage

| Signal | GPIO | Sens | Rôle |
| --- | --- | --- | --- |
| ON/OFF | 23 | sortie | alimentation du vérin : 0 = OFF, 1 = ON |
| Direction | 22 | sortie | ouverture/fermeture : 0 = ouverture (UP), 1 = fermeture (DN) |
| présence_TOP | 39 | entrée | AM312 haut de fenêtre (sécurité anti-écrasement) |
| présence_SIDE | 36 | entrée | AM312 côté (déclencheur de l'ouverture) |
| alim (option) | 34 | entrée | pont diviseur 100k/100k pour mesurer la tension d'alim |

Brochage pensé pour l'**ESP32-WROOM-32** : les GPIO 36/39 sont en entrée seule sur cette carte, parfaits pour les AM312 ; les sorties du vérin sont sur GPIO 22/23. Aucune broche de strapping n'est utilisée.

**Au repos (vérin coupé), les DEUX GPIO de sortie sont à 0.** En mode automatique, la direction est stabilisée avant la mise sous tension et retombe à 0 dès la coupure.

La mesure de tension est optionnelle : câbler un pont diviseur (ex. 100k/100k) entre le 5 V et le GPIO34, puis mettre PIN_VCC_SENSE 34 dans src/config.h (VCC_DIVIDER 2.0 pour un pont moitié/moitié). Sans câblage, la page affiche « — ».

## Mode automatique

1. **Déclenchement** : présence_SIDE actif → attendre preOpen secondes (5 s). Une détection AM312 est une impulsion d'environ 2 s : le délai court dès la première détection.
2. **Ouverture** : direction = 0 (ouverture), ON/OFF = 1 pendant open secondes (15 s) → ON/OFF = 0.
3. **Fenêtre ouverte** : attendre waitClose secondes (60 s). Une nouvelle présence SIDE pendant cette attente réarme le chrono.
4. **Fermeture** : si présence_TOP est inactif → direction = 1 (fermeture), ON/OFF = 1 pendant close secondes (15 s) → ON/OFF = 0, direction = 0 (repos).
5. **Sécurité TOP** : si présence_TOP est actif (avant ou pendant la fermeture) → coupure immédiate (ON/OFF = 0, direction au repos), puis, une fois TOP redevenu inactif, attendre resume secondes (60 s) et **finir la fermeture** (reprise sur le temps de course restant).

Le capteur TOP n'interrompt que la fermeture ; l'ouverture n'est jamais bloquée par TOP.

**Options « détection pendant la fermeture »** (cases à cocher de l'onglet Réglages, persistées en NVS, défaut : décochées) :

- **Ignorer TOP (GPIO39)** : TOP est ignoré **seulement pendant la course de fermeture** : plus de coupure de sécurité ni de reprise, la fenêtre se referme même si TOP détecte une présence en cours de course. **La sécurité anti-écrasement est désactivée pendant la course** : à utiliser avec prudence. Pendant la phase « fenêtre ouverte », TOP n'est pas ignoré : chaque détection réarme la tempo waitClose (la fermeture ne démarre que lorsque TOP est resté inactif pendant toute la tempo).
- **Ignorer SIDE (GPIO36)** : une présence SIDE détectée pendant la course de fermeture ne redéclenche pas l'ouverture une fois la fenêtre refermée. Il faut que SIDE repasse inactif, puis une nouvelle détection relance le cycle. Utile si le mouvement du vantail déclenche le capteur ou si la présence qui a déclenché l'ouverture est encore là à la fin de la course.

Les compteurs de l'historique continuent d'enregistrer toutes les détections ; seules les actions de la machine à états sont ignorées.

## Plage sans ouverture (nuit)

Plage d'heures locales pendant laquelle le mode automatique **ne déclenche plus d'ouverture** : les détections SIDE restent sans effet sur le déclenchement. Une fenêtre déjà ouverte termine normalement son cycle (attente puis fermeture), et le mode manuel (test) n'est pas concerné.

- réglable dans l'onglet Réglages : case « Interdire les ouvertures pendant la plage » + heures de début/fin (défaut 22 → 6), persisté en NVS ;
- plage à cheval sur minuit supportée (début > fin, ex. 22 → 6) ; début = fin = plage inactive ;
- l'heure vient d'internet (**NTP via le WiFi**, fuseau Europe/Paris par défaut, `AW_TZ` dans src/config.h) : tant que l'heure n'est pas synchronisée (premières secondes après démarrage, ou sans réseau), la plage est ignorée et la fenêtre fonctionne normalement.

## Ouverture forcée périodique

Pendant la **période d'ouverture autorisée** (hors plage sans ouverture), le mode automatique ouvre la fenêtre **une fois toutes les X minutes**, même sans détection SIDE ; le cycle normal suit (ouverture, attente waitClose, fermeture avec sécurité TOP). Utile pour ventiler régulièrement, même sans présence.

- réglable dans l'onglet Réglages : case « Forcer une ouverture à intervalle régulier » + intervalle en minutes (défaut 30, plage 1-1440), persisté en NVS ;
- le compte à rebours **n'avance que pendant la période autorisée** (hors plage) et en mode auto ; il repart à zéro après chaque ouverture, forcée ou déclenchée par SIDE ;
- à l'échéance, l'ouverture forcée attend que la fenêtre soit revenue au repos et que rien ne s'y oppose (plage en cours, option SIDE ignoré encore bloquante) ;
- les ouvertures forcées sont comptées dans l'historique (série « ouvertures ») ;
- un intervalle plus court s'applique immédiatement ; un intervalle plus long s'applique au cycle suivant ;
- la page Réglages affiche en direct les minutes restantes avant la prochaine ouverture forcée.

## Mode manuel (test)

Deux boutons sur la page web qui écrivent **directement les GPIO, sans autre mécanisme** : **ON/OFF** (GPIO23) et **UP/DN** (GPIO22, 0 = ouverture, 1 = fermeture). Les boutons sont désactivés en mode auto. Le basculement AUTO ↔ MANUEL remet les deux GPIO au repos (0/0).

## Historique 24 h

Compteurs par tranche d'une heure sur 24 tranches glissantes, affichés en graphique sur la page web :

- **ouvertures** : courses démarrées en direction ouverture (auto et manuel) ;
- **minutes fenêtre ouverte** : temps cumulé (minutes) par tranche pendant lequel la fenêtre était ouverte (position estimée > 0 ou vérin en course) ;
- **détections SIDE** : fronts montants du capteur GPIO36 ;
- **détections TOP** : fronts montants du capteur GPIO39 ;
- **resets watchdog** : redémarrages consécutifs à un blocage logiciel.

**Anti-usure flash** : les compteurs vivent en RAM et l'historique n'est écrit en NVS qu'**une fois toutes les 6 heures**, avec deux exceptions qui écrivent immédiatement : un **reset watchdog** (le compteur watchdog doit être fiable) et la sauvegarde explicite. Un redémarrage normal peut donc perdre au plus 6 h de compteurs horaires.

## Watchdog matériel

Un task watchdog surveille la tâche loop() : si le firmware se bloque plus de **12 s** (WDT_TIMEOUT_S dans src/config.h), l'ESP32 est **réinitialisé matériellement**. Au boot suivant :

- l'événement est compté dans l'historique horaire (série « Resets watchdog » du graphique) ;
- le **compteur total non volatile** (NVS, clé « wdtcnt ») est incrémenté et écrit immédiatement ;
- l'historique est sauvegardé immédiatement en NVS ;
- le moniteur série affiche « Demarrage apres WATCHDOG » (ou « PANIC » pour une exception).

Le compteur total est affiché dans l'onglet ⏱ Réglages et peut être **mis à zéro** depuis cette page (POST /api/wdtreset).

## Variables de temps (NVS)

Toutes les durées sont stockées en NVS (Preferences, espace « awindow ») et modifiables depuis la page web (⏱ Réglages) :

| Variable | Défaut | Plage | Rôle |
| --- | --- | --- | --- |
| preOpen | 5 s | 1-3600 | présence SIDE → début d'ouverture |
| open | 15 s | 1-600 | durée de la course d'ouverture |
| waitClose | 60 s | 1-7200 | fenêtre ouverte → contrôle TOP |
| close | 15 s | 1-600 | durée de la course de fermeture |
| resume | 60 s | 1-7200 | TOP inactif → reprise de la fermeture |

Le mode (auto/manuel), la position estimée de la fenêtre, les deux options de détection pendant la fermeture, la plage sans ouverture et l'ouverture forcée périodique sont également persistés.

## Interface web

- fenêtre animée (vue de côté : vantail + vérin), état des capteurs TOP / SIDE ;
- phase en cours et **compte à rebours** avec barre de progression ;
- bandeau système : temps de fonctionnement, tension d'alim (si câblée), température du chip, puissance WiFi (RSSI) ;
- **historique 24 h** : ouvertures, minutes de fenêtre ouverte, détections TOP/SIDE et resets watchdog par tranche horaire (graphique) + totaux ;
- commandes de test ON/OFF + UP/DN (écriture directe des GPIO), bascule AUTO / MANUEL ;
- réglage des variables de temps, des options de détection, de la plage sans ouverture et de l'ouverture forcée périodique (NVS), compteur watchdog avec remise à zéro ;
- configuration WiFi (NVS) : au 1er démarrage, AP **AutoWindow** (192.168.4.1) ; dès qu'un réseau est configuré, l'AP est coupé (réactivé en secours après 60 s d'échec STA).

## API REST

| Endpoint | Méthode | Rôle |
| --- | --- | --- |
| /api/status | GET | statut temps réel (capteurs, sorties, phase, reste, temps, options, heure locale, ouverture forcée, système) |
| /api/history | GET | historique 24 h : 5 séries de 24 compteurs + totaux + compteur watchdog |
| /api/mode | POST | bascule auto/manuel, corps : {"auto": true/false} |
| /api/actuator | POST | test : {"key": "on" ou "up", "value": 0/1} — refusé (409) en mode auto |
| /api/settings | GET/POST | variables de temps + options de détection pendant la fermeture (ignTop / ignSide) + plage sans ouverture (nightOn / nightFrom / nightTo) + ouverture forcée (forceOn / forcePeriod) |
| /api/wdtreset | POST | remise à zéro du compteur watchdog non volatile |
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
| AutoWindow.ino | Point d'entrée : setup/loop, WiFi, watchdog matériel, comptage post-watchdog |
| src/config.h | Brochage, polarités, temps par défaut, watchdog, AP |
| src/peripherals.* | GPIO vérin (commande auto sécurisée + mode test direct), capteurs AM312, estimation de position, tension/température |
| src/settings.* | NVS : temps, mode, position, options de détection, plage sans ouverture, ouverture forcée périodique |
| src/aw_time.* | Heure NTP (SNTP, fuseau AW_TZ) pour la plage sans ouverture |
| src/history.* | Historique horaire 24 h (ouvertures, minutes fenêtre ouverte, détections, watchdog) + compteur watchdog non volatile, NVS 1×/6 h |
| src/automation.* | Machine à états du mode auto (non bloquante) |
| src/provision.* | NVS : WiFi + IP fixe, mode AP |
| src/web_server.* | Serveur web + API REST |
| data/www/index.html | Interface web dynamique |

## Versions

- **1.3** — ouverture forcée périodique : une fois toutes les X minutes (case + intervalle en minutes, NVS) pendant la période d'ouverture autorisée, compte à rebours visible dans l'onglet Réglages, cadence remise à zéro après chaque ouverture.
- **1.2** — TOP ignoré seulement pendant la course de fermeture (en phase « fenêtre ouverte », chaque détection TOP réarme la tempo waitClose) ; nouvelle série « fenêtre ouverte » dans l'historique (minutes par tranche horaire) ; plage sans ouverture (défaut 22 h → 6 h, heure NTP via le WiFi) : le mode auto ne déclenche plus d'ouverture pendant la plage.
- **1.1** — options « détection pendant la fermeture » : une case à cocher par capteur dans l'onglet Réglages, persistée en NVS. TOP ignoré pendant la fermeture (sécurité anti-écrasement désactivée, à utiliser avec prudence) ; SIDE ignoré pendant la fermeture (une présence vue pendant la course ne redéclenche pas l'ouverture : SIDE doit repasser inactif, puis une nouvelle détection relance le cycle).
- **1.0** — resets watchdog comptés dans l'historique (4e série du graphique) ; compteur watchdog total non volatile, écrit immédiatement à chaque reset, remisable à zéro dans l'onglet Réglages ; sauvegarde NVS de l'historique limitée à 1 fois / 6 h (anti-usure flash), avec écriture immédiate après un reset watchdog.
- **0.3** — capteurs inversés : TOP sur GPIO39, SIDE sur GPIO36 ; historique 24 h (ouvertures + détections TOP/SIDE) en graphique, persisté en NVS ; bandeau système (fonctionnement, tension alim optionnelle GPIO34, température chip, RSSI WiFi) ; watchdog matériel 12 s avec diagnostic de la cause de reset au boot.
- **0.2** — brochage réel : GPIO23 = ON/OFF (0 = OFF, 1 = ON), GPIO22 = direction (0 = ouverture, 1 = fermeture) ; mode manuel = mode test à écriture directe des GPIO ; repos = les deux GPIO à 0.
- **0.1** — logique de direction permutée (repos = UP), relais de direction au repos quand le vérin est coupé.
