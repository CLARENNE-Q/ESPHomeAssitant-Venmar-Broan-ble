# Recherche du protocole et règles d'état

[English](PROTOCOL.md) · [Accueil](../README.fr.md)

## Rôles et profil GATT

L'ESP32 émule un auxiliaire **périphérique BLE / serveur GATT**. Le contrôleur mural principal s'y connecte comme central / client GATT. Une adresse locale configurée filtre les connexions et écritures acceptées; ce filtrage ne constitue pas à lui seul une authentification cryptographique. ESPHome conserve la gestion native du jumelage, des clés, de la sécurité et des réponses ATT.

| UUID | Propriété ESP32 | Direction observée |
| --- | --- | --- |
| FFE0 | Service annoncé | Détection |
| FFE9 | Écriture avec ou sans réponse | Contrôleur principal → auxiliaire |
| FFE4 | Notification et indication | Auxiliaire → contrôleur; le prototype utilise les notifications |
| 2902 | CCCD natif sur FFE4 | Observation de l'abonnement |

Conserver l'ordre des caractéristiques après jumelage. Le prototype utilise directement `esp_ble_gatts_send_indicate(..., false)` sur FFE4 et obtient des retours conformes même sans écriture CCCD observée. C'est un contournement empirique lié à l'implémentation testée, pas une preuve d'interopérabilité GATT standard. Aucun faux abonnement ni remplacement des gestionnaires ATT/sécurité n'est introduit.

## Trames

Les octets sont hexadécimaux; 20, 40 et 60 en décimal correspondent à 14, 28 et 3C.

```text
01 10 01 01 LL [charge utile de LL octets] CC 04
```

La longueur est `LL + 7`. Le décodeur contrôle l'en-tête, la longueur exacte, la fin et la somme : les octets de l'indice 1 au checksum inclus doivent totaliser zéro modulo 256. Les champs ne sont interprétés qu'après ces vérifications.

La charge de durée reconnue est `40 01 00 01 MM`, avec MM = 00 / 14 / 28 / 3C pour OFF / 20 / 40 / 60. Cette forme sert aux demandes sortantes et aux états auxiliaires reconnus en réception. La [table complète anglaise](PROTOCOL.md#frames) et le générateur de production `protocol.h` décrivent les octets; les tests vérifient leur concordance.

La charge `41 01 00` est une réponse protocolaire, pas la confirmation d'une durée. Les autres charges valides restent inconnues. Les sous-types 02/03/04 observés ne prouvent ni humidité, ni vitesse, ni décompte malgré leurs valeurs plausibles.

## Demande et confirmation

Seules les valeurs 0/20/40/60 sont acceptées. Une demande hors liaison, une deuxième demande en attente ou un espacement inférieur à cinq secondes sont refusés. Aucun rejeu différé, réessai automatique, envoi au démarrage ou restauration de demande.

Un nouvel état conforme dans les 60 secondes confirme la demande en attente. Ni le succès de l'API ni la réponse 41 ne suffisent. Un état tardif peut actualiser l'observation sans confirmer une demande expirée. Une télécommande officielle peut produire simultanément la même valeur : le retour conforme n'en prouve pas l'attribution exclusive.

Les messages actuels du composant comprennent notamment `Demande 60 min: attente du retour`, `Retour conforme: 60 min` et `Retour conforme: OFF`. Les exemples HA comparent ces chaînes réelles, indépendamment de la traduction des libellés d'entités.

## État et temps estimé

- La durée sélectionnée est une valeur discrète reçue, pas le temps restant exact.
- Une déconnexion ou pause invalide l'état courant et l'estimation; le dernier état reçu reste historique.
- Une nouvelle connexion exige une nouvelle trame valide avant synchronisation.
- Le silence seul ne signifie pas OFF. Après 120 secondes la fraîcheur devient fausse, sans effacer la sélection connue.
- Une demande HA confirmée ancre l'estimation à l'instant de l'envoi accepté.
- Un changement de sélection sur liaison suivie ancre l'estimation à sa première réception, y compris depuis les télécommandes officielles. Le délai radio peut surestimer le temps restant.
- Les répétitions identiques ne recalent pas le départ. Un redémarrage officiel de même durée peut être indiscernable d'un rappel.
- Le premier état non nul après démarrage/reconnexion a un départ inconnu; aucune pleine durée n'est inventée.
- OFF reçu donne zéro estimé. Une échéance locale sans OFF reçu donne un temps inconnu, sans fabriquer un arrêt confirmé.

## Vérifications et recherche ouverte

Les régressions `static_assert` de production couvrent les trames valides, corrompues et inconnues, la réponse 41, les gardes, délais, états tardifs, pertes/reprises de liaison, fraîcheur, répétitions, remises à zéro et débordement de `millis()`.

La suite doit comparer les captures à des observations physiques horodatées indépendamment et ne faire varier qu'un réglage officiel à la fois. Les champs inconnus le restent jusqu'à preuve reproductible. Les captures domestiques brutes et identifiants radio sont exclus du dépôt.
