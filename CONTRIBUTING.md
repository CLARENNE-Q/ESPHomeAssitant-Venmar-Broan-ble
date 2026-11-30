# Contributing / Contribuer

Please start with the [known issues](docs/COMPATIBILITY.md). Reports from a second installation are especially useful. / Consulter les problèmes connus; les essais sur une deuxième installation sont particulièrement utiles.

## Reproduce the checks

```sh
python -m pip install -r tests/requirements.txt
python tests/check_public.py
python tests/blueprint_test.py
g++ -std=c++17 -Wall -Wextra -Werror -I. tests/protocol_test.cpp -o /tmp/venmar-protocol
/tmp/venmar-protocol
g++ -std=c++17 -Wall -Wextra -Werror -I. tests/discovery_test.cpp -o /tmp/venmar-discovery
/tmp/venmar-discovery
esphome config tests/compile.yaml
esphome config tests/legacy.yaml
esphome compile tests/compile.yaml
```

These checks never flash a device. The main fixture starts with no controller; a second fixture validates the legacy YAML fallback using a reserved illustrative address. Both use nonfunctional test credentials. The firmware CI builds the public package, not a personal node configuration.

Ces contrôles ne flashent aucun appareil. Le fichier principal démarre sans contrôleur; un second valide le réglage YAML historique avec une adresse illustrative. Les identifiants sont fictifs. La CI compile le package public, pas une configuration personnelle.

## Field report / Rapport de terrain

Include controller/ventilator model, firmware if known, ESP32 board, ESPHome version, pairing outcome, separate OFF/20/40/60 results, official-remote coexistence and repeated reconnect results. Distinguish a physical display observation from BLE feedback or a delayed camera stream. State whether the installation began with a blank bridge or reused a bond.

Indiquer modèles et versions, résultat du jumelage, essais OFF/20/40/60 séparés, coexistence des commandes et reconnexions répétées. Distinguer écran physique, retour BLE et caméra retardée. Préciser carte vierge ou association conservée.

Do not post credentials, API keys, MAC/IP addresses, serial numbers, private home names, household presence history, or unreviewed camera/photos. Use short redacted log excerpts. Never erase original remote associations just to produce a report.

Ne publier aucun secret, adresse réseau/radio, numéro de série, nom domestique, historique de présence ou photo non vérifiée. Utiliser de courts extraits anonymisés. Ne pas supprimer les associations officielles pour produire un rapport.

Documentation improvements in English and French are welcome. Keep observed facts separate from hypotheses, and retain uncertainty for unknown fields and estimated time. No video is required.
