# Installation et jumelage — expérimental

[English](INSTALL.md) · [Accueil](../README.fr.md)

## Matériel nécessaire

- Contrôleur principal existant compatible avec la famille auxiliaire sans fil 20/40/60. Les références exactes sont encore à compléter; voir la [compatibilité](COMPATIBILITY.md).
- ESP32 original compatible BLE (`esp32dev` comme référence), alimentation et câble USB, Wi-Fi, Home Assistant et ESPHome.
- ESPHome 2026.11.1 / ESP-IDF pour la première reproduction. Une carte dédiée simplifie le premier essai; le partage avec un proxy n'est pas le point de départ.

Aucune ouverture, soudure, liaison UART, interface RS-485, commande murale de remplacement ou SwitchBot n'est nécessaire. Conservez les associations des télécommandes officielles.

## 1. Préparer la configuration locale

Copier [examples/venmar-esp32.yaml](../examples/venmar-esp32.yaml) dans le dossier de configuration ESPHome. Copier [l'exemple de secrets](../examples/secrets.yaml.example) en `secrets.yaml` au même endroit. Remplacer **toutes** les valeurs par les siennes et générer une nouvelle clé API base64 de 32 octets localement ou par la configuration ESPHome.

L'exemple charge le package et le composant depuis `main`. Pour un déploiement reproductible, remplacer leurs deux `ref` par le même SHA de commit examiné. Éviter les mises à jour aveugles d'une installation fonctionnelle.

L'adresse **BLE du contrôleur principal** est nécessaire. Ce n'est ni l'adresse Wi-Fi de l'ESP32, ni son adresse BLE, ni celle d'une télécommande officielle. `0x020000000001` est une valeur fictive : les échanges du vrai contrôleur seront ignorés et les commandes refusées avec cette valeur.

Si l'adresse est connue, saisir ses douze chiffres hexadécimaux après `0x`, sans deux-points, dans `venmar_peer_address`. Sinon suivre la découverte provisoire ci-dessous. Aucun pair n'est sélectionné ni approuvé automatiquement.

Valider, compiler puis installer par USB sur **la nouvelle carte de pont**. Ne pas flasher un autre appareil domestique fonctionnel. Les régressions sont incluses dans les en-têtes de production; voir [les contrôles](../CONTRIBUTING.md).

## 2. Découvrir et jumeler le nouvel auxiliaire

Ce parcours initial n'a pas encore été reproduit indépendamment depuis une carte totalement vierge. Prévoir plusieurs minutes et consulter les journaux pour distinguer détection, jumelage et synchronisation.

1. Placer le pont près du contrôleur pour le premier essai, ajouter son appareil ESPHome à HA et ouvrir ses journaux localement.
2. Dans la fiche HA de l'appareil, activer l'entité désactivée par défaut **Venmar allow pairing 3 minutes**, puis appuyer une fois sur ce bouton. Le jumelage est permis trois minutes puis se referme automatiquement. Aucune commande de boost n'est envoyée.
3. Sur le contrôleur mural : Réglages → Installation → Connexion sans fil, selon ses menus. Attendre la liste complète; environ 30 secondes ou davantage ont été observées.
4. Identifier la **nouvelle** ligne Override. Ne pas choisir une télécommande existante. Toucher son **+ une seule fois** puis attendre, sans répéter les appuis. Ne toucher à aucun × de suppression.
5. Revenir à l'accueil et laisser au moins une à deux minutes à la reconnexion. La roue ou le retour provisoire d'un + ne suffisent pas à conclure. Rouvrir ensuite la liste pour vérifier le nouvel élément et la conservation des associations existantes.

Aucun appui long sur une télécommande officielle n'est nécessaire : le bouton ESP32 ouvre la fenêtre de l'émulateur. Laisser les télécommandes officielles au repos pendant l'identification.

### Si l'adresse du contrôleur n'est pas encore renseignée

Suivre [Trouver l'adresse BLE du contrôleur principal](FIND_CONTROLLER.fr.md) : emplacement des journaux, message exact avec exemple, vérification du candidat et report dans la configuration.

Le composant journalise `unconfigured_peer=0x...; ignored` lorsqu'un client BLE non configuré se connecte. Un autre appareil proche peut être candidat : **ne pas accepter automatiquement la première adresse**. Corréler la connexion avec l'appui explicite sur le + du contrôleur principal; renouveler l'observation en cas de doute et conserver les adresses privées.

Renseigner l'adresse vérifiée localement dans `venmar_peer_address`, recompiler et mettre à jour le même pont sans effacer sa mémoire. Conserver son identité BLE et l'ordre des services pour réutiliser l'association enregistrée. Une nouvelle trame valide doit être reçue avant la synchronisation HA.

Cette journalisation diagnostique est le seul ajout d'implémentation réalisé pendant la préparation du prototype testé à la publication. Elle ne permet pas de commander un pair non configuré. Le parcours complet découverte → première commande reste à reproduire sur le terrain.

## 3. Valider avant les automatismes

Vérifier **Venmar connection** et **Venmar synchronized** actifs. Appuyer une fois sur une durée, attendre un **command result** conforme puis observer l'écran physique. Les réponses du prototype ont généralement pris 10 à 20 secondes; une caméra peut ajouter du délai.

Essayer séparément 20, 40, 60 et l'annulation. Attendre le résultat précédent et espacer les commandes acceptées d'au moins cinq secondes. Un succès de l'API de transport n'est pas la preuve d'un changement de ventilation. Le délai de confirmation est de 60 secondes, sans réessai automatique.

Utiliser ensuite une télécommande officielle et vérifier le changement identifiable dans HA. Tester un redémarrage et une reconnexion du pont sans supprimer les associations existantes. Consulter le [problème de conservation des liens BLE en amont](COMPATIBILITY.md#known-issues) avant d'interpréter un échec.

## 4. Carte et présence dans Home Assistant

Voir [examples/README.md](../examples/README.md). Remplacer les identifiants fictifs par ses propres entités. Maintenir l'alimentation du pont et de l'échangeur : OFF annule le boost, sans couper le secteur. Éviter qu'un ancien automatisme SwitchBot pilote involontairement la même demande.

## Dépannage et retour arrière

- Override absent : vérifier la fenêtre de jumelage, l'annonce du service FFE0, l'activation BLE et laisser terminer la recherche du menu.
- Connecté sans synchronisation : vérifier l'adresse configurée et attendre une trame valide; l'historique ne constitue pas un état courant.
- Élément jumelé redevenant + : consulter les journaux et la limite en amont; ne pas effacer les trois télécommandes originales.
- Demande refusée : liaison indisponible, demande précédente en attente ou garde de cinq secondes. Une demande hors liaison ne sera pas rejouée.
- Pour arrêter les essais, désactiver **Venmar link enabled**. Restaurer si nécessaire le micrologiciel précédent du pont en préservant sa mémoire et ses associations. La suppression de sa seule ligne dans le contrôleur est facultative; conserver les autres commandes.

Avant de publier journaux ou captures, retirer adresses, secrets réseau, identifiants et détails du domicile. Le ✔ indique une association; le retour frais d'une commande constitue la vérification fonctionnelle.
