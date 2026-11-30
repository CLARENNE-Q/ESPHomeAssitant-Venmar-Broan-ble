# Trouver et enregistrer le contrôleur depuis Home Assistant

[English](FIND_CONTROLLER.md) · [Installation](INSTALL.fr.md) · [Accueil](../README.fr.md)

Fonction expérimentale introduite en **0.2.0**, avec stockage compact en **0.2.1**. Une nouvelle installation n'a plus besoin de compiler une adresse dans le micrologiciel. L'ESP32 observe les **clients GATT entrants**, présente les candidats dans HA et enregistre uniquement celui que vous confirmez. Il ne scanne pas les annonces voisines, n'ouvre aucune connexion sortante et n'envoie aucune durée.

Il faut l'adresse du **contrôleur mural principal**, pas celle du Wi-Fi/BLE de l'ESP32 ou d'une télécommande officielle. Le contrôleur se connecte comme client BLE : un scan téléphonique ne l'identifie pas nécessairement.

## Découverte guidée

Ouvrir **Paramètres → Appareils et services → ESPHome → votre pont** dans HA.

| Entité | Rôle |
| --- | --- |
| Venmar start discovery 3 minutes | Ouvrir l'observation, sans autoriser de nouveau jumelage |
| Venmar discovery active | Indiquer si la fenêtre est ouverte |
| Venmar discovery candidates | Afficher numéros, adresses locales et états reçus |
| Venmar discovery candidate | Choisir None ou Candidate 1–4; ce choix seul ne change rien |
| Venmar confirm controller | Enregistrer le candidat connecté après réception d'un état valide |
| Venmar controller address | Afficher le contrôleur actuellement autorisé |
| Venmar discovery status | Observation, refus, expiration ou résultat de l'enregistrement |
| Venmar stop discovery | Arrêter l'observation et vider la sélection; garder le contrôleur actuel |

1. Appuyer sur **Venmar start discovery 3 minutes**. Une installation existante conserve son contrôleur et sa liaison. Un client déjà connecté apparaît sans déconnexion, mais un nouvel état doit arriver pendant cette fenêtre.
2. Pour un **nouveau pont non jumelé uniquement**, activer l'entité désactivée par défaut **Venmar allow pairing 3 minutes**, puis appuyer une fois sur son bouton. Sur le contrôleur principal, ouvrir Connexion sans fil, attendre la liste puis toucher le **+ de la nouvelle ligne Override une fois**. Conserver les associations officielles. Découverte et autorisation de jumelage sont deux fenêtres distinctes; relancer la découverte si le menu prend trop de temps.
3. Revenir à l'accueil du contrôleur puis attendre une à deux minutes ou davantage. Dans HA, attendre **STATE OFF**, **STATE 20 min**, **STATE 40 min** ou **STATE 60 min**. Les mentions `waiting STATE`, `stale STATE` et `disconnected` ne permettent pas de confirmer. Le seul ✔ du menu mural ne suffit pas.
4. Corréler ce candidat avec l'action volontaire sur le contrôleur principal. Choisir son numéro dans **Venmar discovery candidate**, puis appuyer une fois sur **Venmar confirm controller**. La proximité ne suffit pas. La vérification du protocole constitue un indice, pas une authentification du fabricant.
5. Vérifier **Controller saved; no duration sent** et **Venmar controller address**. La fenêtre se ferme et le choix revient à None. Aucune recompilation ni aucun redémarrage n'est nécessaire. Un nouveau pair attend un autre état frais pour devenir synchronisé; confirmer le pair actuel conserve son état courant.
6. Valider la connexion, la synchronisation et le retour conforme d'une durée selon [l'installation](INSTALL.fr.md#3-valider-avant-les-automatismes).

La confirmation exige une fenêtre active, un emplacement connecté explicitement choisi et une trame STATE OFF/20/40/60 avec somme de contrôle valide reçue sur FFE9 pendant cette fenêtre, depuis au plus 120 secondes. Les trames invalides, la réponse 41 et les connexions étrangères ne qualifient pas un candidat. La confirmation est aussi refusée si une commande attend son retour ou si la sélection persistante est désactivée.

Les quatre emplacements gardent leur numéro pendant la fenêtre. Relancer la découverte si la table est pleine. L'arrêt et l'expiration conservent le contrôleur et l'adresse précédents. Un remplacement est enregistré avant activation; une erreur de stockage conserve le contrôleur courant et signale l'échec. La découverte n'efface aucune clé BLE, ne restaure aucune sélection de candidat au redémarrage et ne mémorise aucune durée à rejouer.

## Persistance et réglage manuel

L'adresse confirmée est enregistrée en NVS dans le **même ESP32**, survit au redémarrage et à l'OTA sans effacement et prend priorité sur `venmar_peer_address`. La version 0.2.1 utilise un uint64 compact et relit aussi l'ancienne préférence ESPHome 0.2.0. Les installations utilisant uniquement le YAML restent compatibles; leur adresse n'est pas automatiquement enregistrée comme confirmation.

Si l'adresse est déjà connue, le réglage manuel facultatif reste disponible :

```yaml
substitutions:
  venmar_peer_address: "0x020000000002" # exemple fictif : remplacer localement
```

Saisir douze chiffres hexadécimaux après `0x`, sans deux-points. La valeur par défaut `0x0` signifie non configuré. Pour imposer le YAML en ignorant le choix enregistré, ajouter :

```yaml
venmar:
  restore_peer: false
```

Cela refuse la confirmation guidée et conserve les préférences et associations. Rétablir `true` pour réutiliser le choix enregistré. Ne pas effacer toutes les préférences ou les associations officielles.

## Dépannage et limites des validations

Vérifier l'alimentation, **Venmar link enabled** et laisser au contrôleur le temps de se reconnecter. Une association existante ne nécessite normalement aucun nouvel appui sur +. Un nouveau pont nécessite la fenêtre de jumelage distincte. Conserver FFE0 et l'ordre FFE9/FFE4. Voir la [limite connue de reconnexion en amont](COMPATIBILITY.md#known-issues), que cette découverte ne corrige pas.

Les journaux INFO restent disponibles dans **ESPHome Device Builder → votre pont → Logs** ou `esphome logs votre-pont.yaml`. Un client inconnu est signalé par `unconfigured_peer=0x...; commands blocked`. Garder privées les adresses réelles et les entités de découverte non anonymisées.

Si la confirmation affiche **Storage error**, consulter l'erreur native dans les journaux locaux. `ESP_ERR_NVS_NOT_ENOUGH_SPACE` signifie que l'enregistrement ne tient pas, pas que le contrôleur a été changé. Le pont ne supprime aucune autre donnée pour libérer de l'espace. Conserver l'adresse YAML fonctionnelle et les associations pendant l'analyse. Le format compact réduit l'espace nécessaire sans garantir une écriture si la partition est épuisée. Voir la [documentation NVS Espressif](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32/api-reference/storage/nvs_flash.html).

Sur l'installation initiale déjà jumelée, la découverte, l'enregistrement explicite avec relecture et la restauration après OTA/redémarrage ont été observés. L'adresse a été retirée du YAML avant cette OTA : elle a donc été restaurée depuis l'enregistrement. Le parcours sur carte vierge, une seconde installation et la fiabilité prolongée des reconnexions restent à reproduire; voir la [compatibilité](COMPATIBILITY.md).
