# Venmar / Broan-NuTone BLE — ESPHome et Home Assistant

[English](README.md) · [Français](README.fr.md) · [Installation](docs/INSTALL.fr.md) · [Protocole](docs/PROTOCOL.fr.md)

**Commande auxiliaire locale et sans fil OFF/20/40/60 minutes avec un ESP32. Conservez le contrôleur mural et les télécommandes existantes.**

**Alpha expérimentale — une installation testée.** Projet de recherche communautaire, sans prétention de compatibilité universelle ni de soutien du fabricant.

## Les avantages

- Aucun raccordement au câblage de ventilation, au bus série ou à l'électronique interne.
- Une carte ESP32 compatible BLE supplémentaire, une alimentation USB et le Wi-Fi; aucun adaptateur RS-485 ni SwitchBot requis.
- Conservation du contrôleur principal et des télécommandes officielles. Coexistence observée avec trois télécommandes jumelées.
- Aucun poussoir supplémentaire à piles ni télécommande dédiée à sacrifier. Les télécommandes conservées gardent leurs propres piles.
- Commande locale par l'intégration ESPHome native de Home Assistant et BLE; aucun nuage du fabricant dans le chemin de commande.
- Sélection auxiliaire reçue, connexion, synchronisation, résultat de commande et temps restant estimé disponibles dans HA.
- Découverte guidée du contrôleur dans HA, confirmation explicite et adresse enregistrée sans recompilation (expérimental 0.2.0).

```mermaid
flowchart LR
  HA[Home Assistant] <-->|API native ESPHome| ESP[ESP32 alimenté en USB]
  ESP <-->|Émulation auxiliaire BLE| MAIN[Contrôleur mural principal existant]
  REMOTE[Télécommandes officielles existantes] <-->|BLE| MAIN
  MAIN <-->|Câblage existant| VENT[VRC / VRE]
```

Le **contrôleur mural principal compatible reste nécessaire**. L'ESP32 est un serveur GATT BLE auquel le contrôleur se connecte comme client. Un simple proxy Bluetooth ne remplit pas ce rôle. Le câblage UART utilisé pendant la recherche n'est pas requis pour l'installation normale.

## Références des commandes

| Rôle | Référence | Nom du produit |
| --- | --- | --- |
| Contrôleur mural principal | [Venmar 41403](https://broan-nutone.com/en-ca/accessory/41403) | **Venmar Virtuo Air Exchanger Advanced Touchscreen Controller**, également nommé **Venmar Advanced Touchscreen Control** : commande principale à écran tactile |
| Télécommande auxiliaire officielle sans fil | [Venmar 41401](https://broan-nutone.com/en-ca/accessory/41401) | **Venmar 20-40-60 Minute Deluxe Override Control**, également nommée **20-40-60 Deluxe Wireless Override Control** parmi les commandes VRC/VRE Broan-NuTone / Venmar / vanEE |

L'ESP32 émule le rôle auxiliaire sans fil représenté par la 41401; le contrôleur principal à écran tactile reste installé. Ces références permettent de repérer la famille de matériel. Voir la [compatibilité et les problèmes connus](docs/COMPATIBILITY.md) pour les limites de validation du projet.

### Produits de la même famille de commandes Bluetooth

| Marque | Contrôleur principal à écran tactile | Télécommande auxiliaire officielle sans fil | État des essais avec le pont |
| --- | --- | --- | --- |
| Venmar | **41403** | **41401** — 20-40-60 Deluxe | Installation de référence testée; les limites expérimentales restent applicables |
| vänEE | [**41303** — Advanced Touchscreen](https://broan-nutone.com/en-ca/accessory/41303) | [**41301** — 20-40-60 Deluxe](https://broan-nutone.com/en-ca/accessory/41301) | **Non testé avec ce pont** |
| Broan-NuTone | [**VTTOUCHW** — Advanced Touchscreen](https://broan-nutone.com/en-ca/accessory/vttouchw) | [**VBATHBTW** — 20-40-60 Bluetooth Boost Override](https://broan-nutone.com/en-ca/accessory/vbathbtw) | **Non testé avec ce pont** |

La documentation du fabricant situe ces produits dans la même famille de commandes tactiles et auxiliaires Bluetooth : elle recommande VTTOUCHW en remplacement de 41303 et VBATHBTW en remplacement de 41301. Ce sont donc des candidats à tester, sans compatibilité confirmée avec le pont. Une marque commune ou des fonctions similaires ne prouvent pas que le protocole BLE est identique. Tous les modèles autres que ceux de l'installation de référence restent non testés avec ce projet; aucune compatibilité n'est affirmée pour l'ensemble des gammes Venmar / Broan-NuTone / vänEE ni pour les commandes 20-40-60 filaires.

## Fonctions et limites

| Fonction | État |
| --- | --- |
| Demande 20 / 40 / 60 minutes | Retour conforme reçu pour chaque durée |
| OFF : annulation du boost auxiliaire | Retour OFF reçu; aucune coupure secteur |
| Changements des télécommandes officielles | Observés dans HA lorsque la liaison reste suivie |
| Temps restant estimé | Recalé sur une commande HA confirmée ou un changement identifiable |
| Démarrage / reconnexion | Aucune commande automatique de durée ni rejeu différé |
| Automatisation sur présence | Demande réelle confirmée environ 12 secondes après l'envoi |
| Compteur exact de l'écran, humidité, commande de vitesse | Non décodés ou non implémentés |

OFF annule la demande auxiliaire. Le contrôleur applique ensuite son mode normal, par exemple SMART. Cela n'arrête pas nécessairement toute ventilation.

Un état identique répété ne redémarre pas le compteur estimé. Le premier état non nul après une perte de liaison a un départ inconnu. Un redémarrage officiel de même durée peut donc être impossible à distinguer d'un rappel d'état. Voir les [règles d'état](docs/PROTOCOL.fr.md#état-et-temps-estimé).

## Carte de pilotage Home Assistant

![Carte Home Assistant Venmar réelle, recadrée pour exclure les informations personnelles du tableau de bord](docs/images/home-assistant-card.fr.jpg)

Capture réelle de la carte HA, limitée aux commandes Venmar. Elle ne montre aucun identifiant d'entité, adresse réseau ou élément du tableau de bord domestique environnant.

| Champ / commande | Fonction |
| --- | --- |
| État auxiliaire | Sélection OFF / 20 / 40 / 60 reçue du contrôleur, sans état optimiste du bouton |
| Temps restant estimé | Minutes restantes approximatives, pas le compteur exact du contrôleur mural |
| Repère de l'estimation | Explique si le départ vient d'une commande HA confirmée, d'un changement observé ou reste inconnu |
| Connexion BLE | Indique si le contrôleur principal est connecté à l'ESP32 |
| État synchronisé | Indique qu'un état valide a été reçu sur la connexion courante |
| Dernière commande | Distingue demande en attente, retour conforme et échec |
| Boutons OFF / 20 / 40 / 60 | Annulent le boost auxiliaire ou demandent une durée; OFF conserve l'alimentation et le fonctionnement normal du contrôleur |

Copier la [carte française](examples/dashboard.fr.yaml) ou [anglaise](examples/dashboard.yaml), puis remplacer les identifiants d'exemple par ses propres entités.

## Démarrage

1. Lire la [compatibilité et les problèmes connus](docs/COMPATIBILITY.md), notamment la limite de conservation des liens BLE en amont.
2. Suivre le [guide d'installation et de jumelage](docs/INSTALL.fr.md).
3. Copier [l'exemple ESPHome](examples/venmar-esp32.yaml), renseigner les secrets locaux et [découvrir et confirmer le contrôleur dans HA](docs/FIND_CONTROLLER.fr.md). Aucune adresse de contrôleur n'est à compiler dans une nouvelle installation.
4. Ajouter l'appareil par l'intégration ESPHome native de HA. Adapter la [carte française](examples/dashboard.fr.yaml) ou le [blueprint de présence](blueprints/presence.yaml).

Il s'agit d'un **composant externe ESPHome**, pas d'une intégration HACS. La référence de départ est un ESP32 original (`esp32dev`), ESP-IDF et ESPHome **2026.11.1**. Les autres cartes et versions restent à tester; voir [les validations](CONTRIBUTING.md).

## Documentation

- [Installation / jumelage](docs/INSTALL.fr.md) · [Installation / pairing](docs/INSTALL.md)
- [Protocole et états](docs/PROTOCOL.fr.md) · [Protocol and state semantics](docs/PROTOCOL.md)
- [Compatibilité / problèmes connus / essais observés](docs/COMPATIBILITY.md)
- [Exemples Home Assistant](examples/README.md)
- [Contribuer avec des rapports anonymisés](CONTRIBUTING.md)
- [Historique des versions](CHANGELOG.md) · [Licence MIT](LICENSE)

Le guide de première installation est une procédure de recherche, sans reproduction par un installateur indépendant à ce jour. La fiabilité prolongée sans intervention et une deuxième installation restent à vérifier. Aucun micrologiciel précompilé n'est fourni.

## Projet « vibe codé » avec une IA agentique

Ce projet est **« vibe codé »**, développé avec l'aide d'une IA agentique et des essais réels sur le matériel. Cette méthode ne change ni son caractère expérimental ni les limites des validations présentées.

Une IA agentique peut aussi aider à l'installer et le configurer : lire les guides, adapter le YAML ESPHome, identifier le contrôleur dans les journaux locaux, valider/compiler et associer les entités HA. Le jumelage physique sur l'écran mural exige toujours une personne sur place. Vérifier la configuration proposée et conserver les vrais secrets et journaux domestiques non anonymisés en privé.

Exemple de demande : *« Aide-moi à installer ce pont expérimental. Lis les guides d'installation EN/FR et les problèmes connus, vérifie mon matériel et ma version ESPHome, prépare une configuration avec des secrets locaux, guide-moi pour identifier l'adresse BLE du contrôleur principal et conserve mon contrôleur et mes télécommandes existants. »*

**Les forks, pull requests et étoiles GitHub sont fortement appréciés !** Les rapports de compatibilité, correctifs reproductibles et améliorations de la documentation anglais/français sont particulièrement utiles. Voir [CONTRIBUTING.md](CONTRIBUTING.md).

## Projets connexes et marques

[nspitko/broan_erv_uart](https://github.com/nspitko/broan_erv_uart) propose une approche câblée RS-485 avec un périmètre différent. Notre projet cible le boost auxiliaire sans fil en conservant le contrôleur principal.

Venmar Ventilation a adopté le nom **Broan-NuTone – Venmar** en 2023; Venmar demeure une marque de produits ([annonce du fabricant](https://broan-nutone.com/en-us/home/press/press-releases/venmar-ventilation-is-now-broan-nutone-venmar)). La [documentation VBATHBTW](https://broan-nutone.com/en-ca/accessory/vbathbtw) décrit son jumelage Bluetooth avec le contrôleur Advanced Touchscreen VTTOUCHW : cela situe la famille concernée, sans prouver la compatibilité de tous ses modèles.

Projet communautaire indépendant, ni affilié ni approuvé par Venmar ou Broan-NuTone. Les marques servent à identifier le matériel étudié.
