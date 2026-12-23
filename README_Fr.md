<div align="right"><a href="README.md">🇬🇧 Read in English</a></div>

<div align="center">
  <h1>ESP32 PingBox</h1>
  <p><strong>Un panneau de contrôle pour dire « à table ». On tourne la molette, on appuie, les téléphones sonnent.</strong></p>
  <p>
    <img src="https://img.shields.io/badge/Plateforme-ESP32-red?style=for-the-badge&logo=espressif" alt="Plateforme">
    <img src="https://img.shields.io/badge/Langage-C%2B%2B%20%2F%20Arduino-00979D?style=for-the-badge&logo=arduino" alt="Langage">
    <img src="https://img.shields.io/github/license/Rebine0xFF/Esp32-PingBox?style=for-the-badge&label=licence" alt="Licence GitHub">
  </p>

  <p>
    <img src="https://img.shields.io/badge/Statut-En_cours-orange?style=for-the-badge" alt="Statut">
  </p>

  <p align="center">
    <img src="https://img.shields.io/github/last-commit/Rebine0xFF/Esp32-PingBox?style=flat-square&label=dernier%20commit" alt="Dernier commit GitHub">
    <img src="https://img.shields.io/github/languages/code-size/Rebine0xFF/Esp32-PingBox?label=taille%20du%20code" alt="Taille du code en octets">
    <img src="https://img.shields.io/github/languages/top/Rebine0xFF/Esp32-PingBox?style=flat-square" alt="Langage principal">
    <img src="https://img.shields.io/github/commit-activity/m/Rebine0xFF/Esp32-PingBox?style=flat-square&label=activit%C3%A9" alt="Activité des commits">
    <img src="https://img.shields.io/badge/R%C3%A9gulateurs_grill%C3%A9s-2-orange?style=flat-square&logo=firefoxbrowser" alt="Fumée">
    <img src="https://img.shields.io/badge/Servos_tu%C3%A9s-1-orange?style=flat-square" alt="Servos tués">
  </p>

  <img src="media/hero.jpg" alt="Façade de la PingBox" width="700">
</div>

> [!IMPORTANT]
> **Le plus intéressant, c'est ce qui a raté.** Des régulateurs grillés, un servo mort et un bug réseau de deux mois réglé en une ligne : voir [**Défis d'ingénierie**](#défis-dingénierie).

**Sommaire :** [Pourquoi](#pourquoi) · [Fonctionnalités](#fonctionnalités) · [Défis d'ingénierie](#défis-dingénierie) · [Matériel](#matériel) · [Façade](#façade) · [Construction](#construction) · [Logiciel](#logiciel) · [Installation](#installation) · [Limites](#limites-connues)

---

## Pourquoi

Un SMS ferait l'affaire. Mais il n'a pas de gros bouton rouge.

La PingBox est posée dans la cuisine. La personne qui cuisine choisit un délai et appuie sur un bouton. La famille reçoit une notification, touche **Compris**, et un petit drapeau en papier se lève sur la boîte.

## Fonctionnalités

| | |
|---|---|
| **Appel minuté** | De 0 à 90 minutes. 0 veut dire « tout de suite ». |
| **Rappel du repas** | Une seconde notification arrive à la fin du décompte. |
| **Pause et mise à jour** | Un appui sur la molette, on ajuste, on renvoie. |
| **Accusé de réception** | Une réponse lève le drapeau. |
| **Bouton d'urgence** | À maintien, contact normalement fermé. Envoie une alerte urgente et insiste jusqu'à ce qu'elle passe. |
| **Deux écrans OLED** | Une molette graduée, puis heure, état et dernière action. |
| **Menu intégré** | Réglages, statistiques, test servo, système, réseau, remise à zéro. |
| **Économie d'énergie** | Veille profonde à la demande, ou après 5 à 45 minutes d'inactivité (ou jamais). |
| **Lumières du PC** | Passerelle [OpenRGB](https://openrgb.org) facultative : un effet par événement. |

L'appareil et ses messages sont en français.

### Démo

À venir

---

## Défis d'ingénierie

| # | Problème | Cause | Solution |
|---|---|---|---|
| 1 | De la fumée | Régulateur linéaire en surchauffe sous 12 V | Convertisseur Buck |
| 2 | Servo mort | 12 V là où on attendait 5 V | Nouveau servo, plus d'attention |
| 3 | Deux écrans identiques | Même adresse I²C | Second bus, en logiciel |
| 4 | Servo saccadé | Bibliothèque inadaptée au framework | PWM direct |
| 5 | Redémarrages | Servo alimenté par un chemin fragile | Le câbler à la source |
| 6 | **Notifications en échec** | **Une boucle qui ne dormait jamais** | **`delay(1);`** |

### 1. La carte d'extension qui fumait
L'annonce promettait jusqu'à 16 V. La carte n'était pas d'accord. Son régulateur linéaire devait dissiper en chaleur l'écart entre 12 V et 5 V, et a rendu l'âme. L'ESP32 ne démarrait ensuite plus que sur un PC : le multimètre affichait environ 4,8 V sur sa broche **3,3 V**. Son régulateur était mort aussi.

**Solution :** un convertisseur Buck LM2596 abaisse le 12 V à 5 V avant la carte.
**Leçon :** mesurer avant de théoriser.

### 2. Cinq secondes en 12 V
L'alimentation a un jour été branchée en amont du convertisseur. L'ESP32 a survécu. Le servo SG90 non, ses engrenages non plus.

### 3. Deux écrans, une adresse
Les deux OLED SH1106 répondent à la même adresse I²C. Plutôt que de modifier de minuscules résistances, le second passe par un bus I²C logiciel.

Le prix : ce bus est lent et gourmand en processeur. L'écran rapide reçoit l'animation ; le lent n'est redessiné que si son contenu change. Son tiers supérieur perd aussi une ligne de pixels sur deux, les menus sont donc placés en dessous.

### 4. Ça compile, donc ça marche (non)
Le servo avançait par à-coups et se bloquait parfois. La bibliothèque visait une version du cœur ESP32 plus récente que celle du projet. Aucune erreur, aucun avertissement.

**Solution :** retirer la bibliothèque et piloter le servo avec le périphérique PWM de l'ESP32 (LEDC).

### 5. Une source stable ne fait pas une arrivée stable
LED qui scintille, écrans qui s'éteignent, redémarrages en boucle. La sortie du Buck mesurait un 5 V constant. Mais le servo tirait son courant à travers la carte d'extension, à côté de l'ESP32.

**Solution :** brancher l'alimentation du servo directement sur la sortie du Buck.

### 6. Le `delay(1)` sacré
Pendant deux mois, des notifications ont échoué au hasard : des négociations TLS sans réponse. Suspects : Discord, ntfy, Cloudflare, la box, la mémoire, le contenu. Tous innocents, ou presque.

L'indice : les appels avec décompte réussissaient, les appels sans décompte échouaient. Pendant un décompte, l'animation du sablier forçait la boucle principale à faire des pauses. Le reste du temps, elle tournait à fond.

| Boucle principale | Itérations par seconde | Échecs |
|---|---|---|
| Sans `delay(1)` | ~6000 | Nombreux |
| Avec `delay(1)` | ~900 | Aucun observé |

Le mécanisme exact n'a jamais été prouvé ; la concurrence entre les deux cœurs est la meilleure explication.

**Épilogue :** un commit ultérieur a supprimé la ligne par accident. Les échecs sont revenus. Elle porte désormais un grand commentaire demandant de ne pas y toucher.

### Aussi à savoir
- **La mise à l'heure prenait de 2 à 27 s.** Le client SNTP intégré n'était pas réglable (précompilé), un petit client NTP non bloquant le remplace.
- **Discord a laissé place à [ntfy](https://ntfy.sh).** La livraison différée confie le rappel au serveur, et l'interrogation répétée disparaît. L'ancienne version est sous le tag `legacy-discord-notifier`.
- **L'économie d'énergie Wi-Fi est désactivée.** Activée, elle faisait perdre les paquets de mise à l'heure sur cette box.

---

## Matériel

Environ 28 € au total, remplacements non compris. Liste complète : [parts_list.xlsx](hardware/parts_list.xlsx).

### Alimentation

```
Bloc 12 V ──> Buck LM2596 (5 V) ──┬──> carte d'extension ESP32 (USB-C)
                                  └──> servo (en direct)
```

### Câblage

| Signal | GPIO |
|---|---|
| Écran principal SDA / SCL | 21 / 22 |
| Écran info SDA / SCL | 25 / 26 |
| Encodeur CLK / DT / SW | 32 / 33 / 14 |
| Signal du servo | 18 |
| Bouton d'envoi / sa LED | 5 / 4 |
| Interrupteur : menu / marche | 27 / 13 |
| Urgence (normalement fermé) | 15 |

Les entrées se raccordent à la masse et utilisent les résistances internes. L'encodeur reste en 3,3 V. Schéma : [Wokwi](https://wokwi.com/projects/460384017138461697).

## Façade

<div align="center"><img src="design/panel_design_docs.png" alt="Visuel de la façade" width="600"></div>

Une impression sous des couvertures de reliure transparentes, maintenue par les collerettes des boutons. Bien plus simple à découper que du plexiglas.

Fichiers : [PDF avec les cotes](design/panel_design.pdf) · [source modifiable](design/panel_design.pptx) · écrans dessinés avec [Lopaka](https://lopaka.app/editor/37020/76664).

Course du drapeau : [calcul Desmos](https://www.desmos.com/calculator/7kduptaq1a).

## Construction

| | |
|---|---|
| <img src="media/IMG20260412114036.jpg" alt="Toutes les pièces"><br>Les pièces | <img src="media/IMG20260421155806.jpg" alt="Couvercle découpé et façade imprimée"><br>Couvercle découpé, visuel prêt |
| <img src="media/IMG20260423122725.jpg" alt="Façade assemblée"><br>Façade montée | <img src="media/IMG20260509150549.jpg" alt="Intérieur de la boîte"><br>L'intérieur, avant que le câblage se complique |
| <img src="media/abc.jpg" alt="Câblage terminé à l'intérieur de la boîte"><br>Câblage terminé | <img src="media/def.jpg" alt="La PingBox sous tension"><br>Sous tension |

---

## Logiciel

C++ avec PlatformIO et FreeRTOS.

```mermaid
flowchart LR
    subgraph C1["Cœur 1 : boucle principale"]
        UI["Entrées, écrans, servo, menu"]
    end
    subgraph C0["Cœur 0 : tâche réseau"]
        NET["Envoi HTTPS, rappel, écoute des réponses"]
    end
    UI -- "demandes (mutex)" --> NET
    NET -- "réponse et état" --> UI
    NET <--> NTFY(("ntfy.sh"))
    NTFY <--> PHONE["Téléphones et PC"]
```

```
code/       firmware (include/, src/, test/ essais sur table)
design/     visuel de la façade
hardware/   liste du matériel
media/      photos de construction
tools/      passerelle OpenRGB
```

## Installation

### 1. Téléverser
Il faut [PlatformIO](https://platformio.org).

```bash
cd code
cp include/secrets.h.example include/secrets.h   # puis le remplir
pio run -t upload
pio device monitor
```

`secrets.h` contient les identifiants Wi-Fi et les noms de deux sujets ntfy.

> [!WARNING]
> Les sujets ntfy.sh sont publics : qui connaît le nom peut lire et publier. Prenez des noms longs et aléatoires.

Broches, angles du servo et fuseau horaire sont dans [`config.h`](code/include/config.h).

### 2. S'abonner
Dans l'application ntfy (ou le site), abonnez-vous au sujet d'**appel**. Le sujet de réponse est géré par le bouton de la notification.

### 3. Utiliser

| Action | Commande |
|---|---|
| Choisir le délai | Tourner la molette |
| Envoyer | Appuyer sur le bouton lumineux |
| Mettre en pause | Appuyer sur la molette pendant un décompte |
| Menu | Interrupteur vers le haut. Tourner, cliquer pour entrer, maintenir pour revenir |
| Veille / réveil | Interrupteur vers le bas |
| Urgence | Frapper le bouton rouge. Le tourner pour le libérer |

### 4. Lumières du PC (facultatif)
Démarrer le serveur SDK d'OpenRGB, puis :

```bash
cd tools/openrgb
pip install -r requirements.txt
cp config.example.toml config.toml   # indiquer le sujet d'appel
python pingbox_rgb.py
```

Les effets se règlent dans `config.toml`. Pour en essayer un : `--test urgent`.

## Limites connues

- Si le réseau reste coupé jusqu'à l'heure du rappel, un rappel annulé sonne quand même.
- Une alerte d'urgence renvoyée peut arriver deux fois.
- Un décompte qui passe minuit ne se termine pas à l'écran.
- La boîte écoute les réponses par fenêtres de 10 minutes.

## Licence

[MIT](LICENSE)
