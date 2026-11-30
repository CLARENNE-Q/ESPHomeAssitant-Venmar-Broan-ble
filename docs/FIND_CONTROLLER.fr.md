# Trouver l'adresse BLE du contrôleur principal

[English](FIND_CONTROLLER.md) · [Installation](INSTALL.fr.md) · [Accueil](../README.fr.md)

Il faut l'adresse du **contrôleur mural principal**, pas celle du Wi-Fi de l'ESP32, de son interface BLE ou d'une télécommande auxiliaire officielle. Ici, le contrôleur est le client BLE qui se connecte au serveur ESP32. Un scan depuis un téléphone ne l'identifie pas nécessairement : la présence d'un appareil Bluetooth proche ne suffit pas.

## Utiliser le journal local des connexions du pont

1. Préparer et flasher l'exemple ESPHome public sur une nouvelle carte de pont. Si l'adresse du contrôleur est inconnue, conserver provisoirement `venmar_peer_address: "0x020000000001"`. Les échanges du vrai contrôleur sont ignorés avec cette valeur fictive.
2. Ouvrir **ESPHome Device Builder → votre pont → Logs**, ou lancer `esphome logs votre-pont.yaml` avec votre propre fichier. Le niveau INFO de l'exemple suffit. Une IA agentique autorisée à lire ces journaux locaux peut aider à les interpréter; ne pas publier l'adresse réelle.
3. Ouvrir la fenêtre de jumelage de trois minutes du pont, puis le menu de connexion sans fil du contrôleur principal, selon le [guide d'installation](INSTALL.fr.md#2-découvrir-et-jumeler-le-nouvel-auxiliaire). Attendre la nouvelle ligne Override et toucher **son + une seule fois**. Laisser les télécommandes officielles au repos et conserver leurs associations.
4. Observer la connexion reçue au même moment. Exemple fictif :

   ```text
   [I][venmar]: unconfigured_peer=0x020000000002; ignored; verify locally before configuring
   ```

   La valeur ci-dessus est inventée. Les douze chiffres après `0x` dans **votre journal corrélé** constituent l'adresse candidate. `ignored` est normal tant que le vrai pair n'est pas configuré.
5. Vérifier que cette connexion correspond bien à l'action volontaire sur le **contrôleur principal**. D'autres clients proches peuvent se connecter. Si plusieurs adresses apparaissent ou si la chronologie est ambiguë, refaire une observation contrôlée; ne pas retenir arbitrairement la première adresse ou celle d'un scan téléphonique.
6. Reporter la valeur vérifiée localement dans la configuration en conservant ses douze chiffres hexadécimaux :

   ```yaml
   substitutions:
     venmar_peer_address: "0x020000000002" # exemple fictif : remplacer localement
   ```

   Aucun deux-points ni espace. Ne pas copier l'adresse de la documentation.
7. Valider, recompiler et mettre à jour **le même pont**, sans effacer sa mémoire, changer son identité BLE ou réordonner ses caractéristiques GATT. Laisser le contrôleur se reconnecter; une à deux minutes ou davantage peuvent être nécessaires.
8. Vérifier **Venmar connection** et **Venmar synchronized** actifs, ainsi que de nouveaux états valides du contrôleur. Tester ensuite une durée et son retour conforme. Le seul ✔ dans le menu mural ne valide ni le choix d'adresse ni l'envoi d'une commande.

Si aucun candidat n'apparaît, vérifier la fenêtre de jumelage et l'annonce FFE0, laisser terminer la recherche et consulter la [limite connue de reconnexion](COMPATIBILITY.md#known-issues). Ne pas inventer une adresse ni supprimer les télécommandes officielles.

Cette méthode exploite le diagnostic des pairs ignorés du composant public. Le parcours complet depuis une carte vierge doit encore être reproduit indépendamment; un candidat observé n'est ni une authentification automatique ni une preuve de compatibilité.
