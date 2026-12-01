# Ajouter le pont ESP32 au Venmar, puis le confirmer dans Home Assistant

[English](FIND_CONTROLLER.md) · [Installation](INSTALL.fr.md) · [Accueil](../README.fr.md)

**Le parcours est : autoriser l'ajout dans HA → toucher le + sur le Venmar → confirmer le contrôleur dans HA.** Le pont récupère lui-même son adresse BLE; vous n'avez normalement aucune adresse à rechercher, copier ou recompiler.

Le **pont** est l'ESP32 avec ce composant. Le **contrôleur principal** est l'écran mural du Venmar. L'ESP32 se présente comme un nouvel auxiliaire 20/40/60; le contrôleur principal le détecte et se connecte à lui.

## Pourquoi vois-je Candidate 1, 2, 3 et 4 ?

**Ce sont quatre emplacements fixes du menu, pas quatre appareils détectés.** Ils sont affichés même lorsqu'ils sont vides. Leur affichage ne crée aucune connexion BLE.

Deux entités ont des noms proches :

| Entité | Ce qu'elle montre |
| --- | --- |
| **Venmar discovery candidate**, dans Configuration | Le menu fixe None / Candidate 1 / Candidate 2 / Candidate 3 / Candidate 4 |
| **Venmar discovery candidates**, dans Diagnostic | Les appareils réellement observés pendant la découverte, avec leur numéro et leur état |

Dans le cas habituel, un seul candidat est attendu : **le contrôleur mural principal qui se connecte au pont**. Les télécommandes officielles sont associées au Venmar; elles ne deviennent pas chacune un candidat de ce menu.

Si le diagnostic montre seulement `1: ... (STATE 20 min)`, choisir **Candidate 1**. Ne pas choisir Candidate 4 parce que le Venmar appelle le pont Override 4 : ces deux numéros désignent des choses différentes.

**None signifie seulement qu'aucun choix n'est en attente de confirmation.** Le menu revient à None après une confirmation réussie; le contrôleur enregistré reste visible dans **Venmar controller address** et continue à être utilisé.

## Pourquoi deux boutons avant l'ajout ?

Quand **Venmar link enabled** est actif, l'ESP32 annonce automatiquement sa présence lorsqu'il écoute pour une connexion. Les deux boutons suivants ont des rôles différents :

| Bouton dans HA | Ce qu'il permet |
| --- | --- |
| **Venmar allow pairing 3 minutes** | Autoriser le Venmar à jumeler ce nouvel auxiliaire pendant trois minutes |
| **Venmar start discovery 3 minutes** | Observer qui se connecte, pour pouvoir ensuite enregistrer le bon contrôleur |

**La découverte ne lance pas le jumelage.** Pour une première installation, ouvrez les deux fenêtres. L'ajout avec le + se fait ensuite sur l'écran du Venmar.

## Première installation : les étapes à suivre

Préparer et installer [l'exemple ESPHome](../examples/venmar-esp32.yaml), puis ajouter son appareil dans HA, selon [le guide d'installation](INSTALL.fr.md). Ouvrir sa fiche dans **Paramètres → Appareils et services → ESPHome → votre pont**.

### 1. Dans Home Assistant : autoriser l'ajout

Vérifier que **Venmar link enabled** est actif. Appuyer sur **Venmar start discovery 3 minutes**, puis sur **Venmar allow pairing 3 minutes**.

Si le second bouton est absent, activer son entité dans la fiche de l'appareil : elle est désactivée par défaut.

Aucun appui physique sur l'ESP32 ni appui long sur une télécommande officielle n'est nécessaire.

### 2. Sur l'écran Venmar : ajouter le nouvel auxiliaire

Ouvrir **⚙️ → Réglages → Installation → Connexion sans fil**, selon les intitulés du contrôleur.

Attendre la fin de la recherche : environ **30 secondes ou davantage** ont été observées. Une **nouvelle ligne Override** doit apparaître avec un **+**. Son numéro dépend des auxiliaires déjà présents : ce n'est pas toujours Override 4.

Toucher **une seule fois le + de cette nouvelle ligne**, puis laisser le contrôleur travailler. Conserver les lignes des télécommandes existantes et leurs associations. Revenir ensuite à l'accueil et laisser **une à deux minutes, parfois davantage**, pour la connexion.

Le ✔ concerne le jumelage côté Venmar. Il reste à confirmer le contrôleur côté pont dans HA.

### 3. Dans Home Assistant : vérifier le candidat reçu

Lire **Venmar discovery candidates**. Par exemple :

```text
1: 0x020000000002 (STATE 20 min)
```

L'adresse ci-dessus est fictive. **Le 1 signifie Candidate 1 dans HA; il n'a aucun rapport avec le numéro Override sur l'écran Venmar.** Aucune adresse n'est à recopier.

Le candidat doit correspondre à la connexion que vous venez de provoquer sur votre contrôleur. Attendre une indication **STATE OFF**, **STATE 20 min**, **STATE 40 min** ou **STATE 60 min** : le pont a reçu un état Venmar valide.

Si la mention reste **waiting STATE**, suivre [le cas expliqué ci-dessous](#si-le-candidat-reste-sur-waiting-state). Si la fenêtre a expiré, relancer seulement **Venmar start discovery 3 minutes** depuis HA : cela permet d'observer la connexion existante, sans refaire l'ajout avec le +.

### 4. Dans Home Assistant : enregistrer le contrôleur

Choisir le numéro correspondant, par exemple **Candidate 1**, dans **Venmar discovery candidate**, puis appuyer sur **Venmar confirm controller**.

Le résultat attendu dans **Venmar discovery status** est :

```text
Controller saved; no duration sent
```

**C'est terminé : le contrôleur est enregistré.** Le choix revient automatiquement à **None** et la découverte se ferme. Ce retour à None est normal : il ne supprime pas le contrôleur enregistré.

Son adresse reste visible dans **Venmar controller address** et est conservée après redémarrage ou mise à jour OTA, sans effacer la mémoire. Aucune recompilation n'est nécessaire pour ce choix.

Pour vérifier ensuite le pilotage, attendre **Venmar connection** actif, essayer une durée une seule fois et attendre son retour conforme : **Venmar synchronized** doit alors être actif. Voir [les validations d'installation](INSTALL.fr.md#3-valider-avant-les-automatismes). Une nouvelle sélection de contrôleur attend un autre état frais pour devenir synchronisée; confirmer le contrôleur déjà utilisé conserve sa synchronisation.

## Si le candidat reste sur waiting STATE

Cela signifie **« appareil connecté, mais aucun état Venmar valide reçu pendant cette découverte »**. Le pont n'enregistre pas encore ce candidat.

Si vous avez une **télécommande officielle déjà jumelée**, un seul appui bref dessus peut provoquer un changement d'état à observer dans HA. Cet appui change réellement la durée de ventilation. Attendre ensuite la mention STATE avant de confirmer; ne pas faire d'appui long de jumelage.

Sur une installation dont le contrôleur est **déjà configuré et utilisable par le pont**, une demande de durée depuis HA peut également fournir ce retour. En revanche, **les boutons de durée HA ne permettent pas de débloquer un pont neuf sans contrôleur configuré** : ses commandes sont encore refusées.

Si aucun état n'arrive, ou si vous n'avez pas de moyen de provoquer un changement depuis un auxiliaire officiel, le parcours entièrement guidé peut rester bloqué à cette étape. La première installation sur carte vierge n'est pas encore reproduite indépendamment. Le réglage manuel avec une adresse localement vérifiée reste disponible ci-dessous; ne pas choisir arbitrairement un appareil voisin.

## Si le pont est déjà associé et fonctionne

**Ne refaites ni le + ni le jumelage.** L'adresse enregistrée est réutilisée au démarrage.

Pour seulement observer ou confirmer à nouveau le contrôleur actuel, utiliser **Venmar start discovery 3 minutes**, attendre un nouvel état valide, choisir le candidat puis confirmer. Le contrôleur actuel reste utilisé pendant cette observation.

## Comprendre les indications

| Indication | Signification / action |
| --- | --- |
| **Venmar discovery active = On** | Fenêtre d'observation ouverte pendant trois minutes |
| **None** dans la liste des candidats | Aucun candidat visible dans la fenêtre actuelle |
| **waiting STATE** | Connecté; attendre un état valide reçu pendant cette fenêtre |
| **STATE OFF / 20 / 40 / 60 min** | État reçu; le candidat peut être confirmé s'il reste connecté et récent |
| **stale STATE** | Dernier état trop ancien; attendre un nouveau retour |
| **disconnected** | Candidat déconnecté; attendre sa reconnexion et un nouvel état |
| **Controller saved; no duration sent** | Contrôleur enregistré; aucune durée envoyée par la confirmation |
| **Storage error** | Enregistrement refusé; le contrôleur courant est conservé |

**Venmar stop discovery** ferme l'observation sans supprimer le contrôleur enregistré. L'expiration fait de même. Une fenêtre de jumelage ouverte séparément se referme selon son propre délai de trois minutes.

## Détails et dépannage

<details>
<summary>Conditions exactes de confirmation</summary>

La version 0.2.1 exige une fenêtre active, un emplacement explicitement choisi et connecté, et une trame STATE OFF/20/40/60 valide reçue pendant cette fenêtre depuis au plus 120 secondes. Une commande en attente ou `restore_peer: false` empêche aussi la confirmation.

Les quatre emplacements gardent leur numéro pendant une fenêtre. Le pont ne choisit pas le premier appareil automatiquement. La vérification du protocole constitue un indice de compatibilité, pas une authentification du fabricant. Aucune durée n'est envoyée par la découverte ou la confirmation.

</details>

<details>
<summary>Adresse manuelle facultative et priorité du choix enregistré</summary>

L'adresse confirmée est enregistrée dans la mémoire NVS du même ESP32 et prend priorité sur `venmar_peer_address`. Les configurations YAML existantes restent compatibles; leur adresse n'est pas automatiquement enregistrée comme confirmation.

Si l'adresse du contrôleur principal est déjà vérifiée localement, le réglage manuel reste disponible :

```yaml
substitutions:
  venmar_peer_address: "0x020000000002" # exemple fictif : remplacer localement
```

Utiliser douze chiffres hexadécimaux après `0x`, sans deux-points. La valeur par défaut `0x0` signifie non configuré. Cette méthode manuelle nécessite validation, recompilation et mise à jour du pont.

Les candidats et les journaux locaux montrent l'adresse d'un client qui se connecte : la vérifier en la corrélant à l'ajout volontaire depuis l'écran principal. Il faut l'adresse du contrôleur mural, pas celle du Wi-Fi/BLE de l'ESP32 ni d'une télécommande officielle.

Pour imposer le YAML en ignorant un choix enregistré, ajouter :

```yaml
venmar:
  restore_peer: false
```

Cela refuse la confirmation guidée, sans effacer le choix enregistré ni les clés BLE. Rétablir `true` pour réutiliser ce choix.

</details>

<details>
<summary>Pas de candidat, problème de reconnexion ou erreur de stockage</summary>

Vérifier alimentation, **Venmar link enabled** et temps de reconnexion. Pour un nouveau pont, vérifier que la fenêtre de jumelage était ouverte lors de l'ajout. Conserver le service FFE0 et l'ordre FFE9/FFE4. Voir la [limite connue de reconnexion en amont](COMPATIBILITY.md#known-issues).

Les journaux INFO sont accessibles dans **ESPHome Device Builder → votre pont → Logs**, ou par `esphome logs votre-pont.yaml`. Un client inconnu apparaît avec `unconfigured_peer=0x...; commands blocked`. Garder privées les adresses réelles et les captures non anonymisées.

En cas de **Storage error**, consulter l'erreur native. `ESP_ERR_NVS_NOT_ENOUGH_SPACE` indique un manque de place pour la sauvegarde. Le format compact réduit l'espace nécessaire sans garantir une écriture dans une partition épuisée. Le pont conserve le contrôleur courant et ne nettoie aucune autre donnée pour faire de la place. Voir la [documentation NVS Espressif](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32/api-reference/storage/nvs_flash.html).

</details>

La découverte, l'enregistrement et la restauration après OTA sans adresse dans le YAML ont été observés sur l'installation initiale déjà jumelée. Carte vierge, seconde installation et fiabilité prolongée restent à reproduire : voir la [compatibilité](COMPATIBILITY.md).
