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

L'**adresse BLE du contrôleur mural principal** peut désormais être découverte et explicitement enregistrée depuis HA, sans recompilation. L'exemple démarre sans contrôleur configuré et refuse les durées tant qu'un contrôleur n'est pas confirmé. Le réglage YAML reste facultativement disponible pour les installations existantes; voir [découverte et persistance](FIND_CONTROLLER.fr.md).

Valider, compiler puis installer par USB sur **la nouvelle carte de pont**. Ne pas flasher un autre appareil domestique fonctionnel. Les régressions sont incluses dans les en-têtes de production; voir [les contrôles](../CONTRIBUTING.md).

## 2. Découvrir et jumeler le nouvel auxiliaire

Ce parcours initial n'a pas encore été reproduit indépendamment depuis une carte totalement vierge. Prévoir plusieurs minutes et consulter les journaux pour distinguer détection, jumelage et synchronisation.

1. Placer le pont près du contrôleur et ajouter son appareil ESPHome à HA. Appuyer sur **Venmar start discovery 3 minutes** pour observer les clients entrants, sans autoriser de nouveau jumelage ni envoyer de durée.
2. Dans la fiche HA de l'appareil, activer l'entité désactivée par défaut **Venmar allow pairing 3 minutes**, puis appuyer une fois sur ce bouton. Le jumelage est permis trois minutes puis se referme automatiquement. Aucune commande de boost n'est envoyée.
3. Sur le contrôleur mural : Réglages → Installation → Connexion sans fil, selon ses menus. Attendre la liste complète; environ 30 secondes ou davantage ont été observées.
4. Identifier la **nouvelle** ligne Override. Ne pas choisir une télécommande existante. Toucher son **+ une seule fois** puis attendre, sans répéter les appuis. Ne toucher à aucun × de suppression.
5. Revenir à l'accueil et laisser au moins une à deux minutes à la reconnexion. La roue ou le retour provisoire d'un + ne suffisent pas à conclure. Rouvrir ensuite la liste pour vérifier le nouvel élément et la conservation des associations existantes.
6. Suivre la [découverte guidée dans HA](FIND_CONTROLLER.fr.md) : attendre un candidat avec STATE valide, choisir son numéro puis appuyer sur **Venmar confirm controller**. L'adresse est enregistrée dans l'ESP32 sans recompilation. Relancer seulement la découverte si la fenêtre expire avant la fin.

Aucun appui long sur une télécommande officielle n'est nécessaire : le bouton ESP32 ouvre la fenêtre de l'émulateur. Laisser les télécommandes officielles au repos pendant l'identification.

### Confirmer le contrôleur dans Home Assistant

La [découverte guidée](FIND_CONTROLLER.fr.md) détaille les entités, l'état requis, la priorité du choix enregistré et le réglage YAML facultatif. Choisir un candidat seul ne change pas le contrôleur actif. L'arrêt et l'expiration conservent l'adresse précédente et les clés BLE. Une installation déjà jumelée peut observer son contrôleur connecté sans nouvel appui sur +.

Cet ajout 0.2.0 reste expérimental. Les tests automatisés du cycle et des configurations ne remplacent pas les essais sur carte vierge et lors de vrais redémarrages/OTA.

## 3. Valider avant les automatismes

Après confirmation du contrôleur, vérifier **Venmar connection** actif. Appuyer une fois sur une durée, attendre un **command result** conforme et **Venmar synchronized** actif, puis observer l'écran physique. La synchronisation peut rester en attente jusqu'à ce premier retour; ne pas la confondre avec la connexion BLE. Les réponses du prototype ont généralement pris 10 à 20 secondes; une caméra peut ajouter du délai.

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
