# Home Assistant examples / Exemples Home Assistant

These examples use native Home Assistant cards and ESPHome entities. No HACS card
or integration is required. / Cartes et intégration natives, sans HACS.

## ESPHome

- Copy `venmar-esp32.yaml` to your own ESPHome directory and follow [installation](../docs/INSTALL.md).
- Copy `secrets.yaml.example` to a local `secrets.yaml` and replace all values.
- Discover and explicitly confirm your controller in HA; its address is saved on the ESP32 without recompilation. See [guided discovery](../docs/FIND_CONTROLLER.md).
- Copiez les fichiers, remplacez les secrets et suivez le [guide français](../docs/INSTALL.fr.md). Le contrôleur se découvre et se confirme dans HA sans recompiler son adresse.

## Dashboard / Carte

Copy [dashboard.yaml](dashboard.yaml) or [dashboard.fr.yaml](dashboard.fr.yaml) into
a manual dashboard card. **Replace every example entity ID** with the IDs shown
under your ESPHome device in HA; they may include your device name or numeric
suffixes. The YAML does not discover or rename your entities.

Copier la carte dans une carte manuelle. **Remplacer tous les identifiants** par
ceux de son appareil ESPHome; les préfixes/suffixes peuvent différer.

OFF cancels auxiliary mode, not mains power. The estimate source explains why
remaining time is estimated or unknown. / OFF annule l'auxiliaire sans couper le
secteur; le repère explique l'estimation ou son absence.

## Presence blueprint / Blueprint de présence

Import [blueprints/presence.yaml](../blueprints/presence.yaml) using its raw GitHub
URL or copy it into HA's `blueprints/automation/` directory and reload blueprints.
Create an automation from it and select the actual duration buttons and diagnostic
entities. Select one or more presence sensors.

Importer le blueprint par son URL brute GitHub, ou le copier dans
`blueprints/automation/` puis recharger. Créer un automatisme et sélectionner les
boutons, capteurs diagnostiques et capteurs de présence réels.

Each detection requests 60 minutes; `restart` restarts the sequence and delay.
After the start is confirmed, wait one hour, then cancel only if **all** selected
presence sensors are off and any extra conditions pass. Unknown/unavailable
presence does not pass the cancellation check. Extra CO2/radon/humidity thresholds
are optional and evaluated at cancellation time; the blueprint does not invent
thresholds or extend the ventilator's own 60-minute countdown.

Chaque détection demande 60 minutes et relance la séquence. Après confirmation,
attendre une heure puis OFF seulement si **tous** les capteurs sont absents et
les critères facultatifs satisfaits. Un état inconnu ne vaut pas absence. Les
seuils CO2/radon/humidité sont laissés au choix de l'utilisateur; ils ne prolongent
pas automatiquement la minuterie interne du Venmar.

A failed readiness/confirmation check creates a persistent notification and stops
that run without retry. There is no power cut, SwitchBot fallback or Nest action.
The ventilator's own timer can still expire if a received start was not confirmed.
This generic blueprint is derived from the tested presence approach; it has not
yet been executed on a second installation or for a complete hour in this form.

Un échec produit une notification et arrête cette exécution, sans réessai, coupure,
SwitchBot ou action Nest. La minuterie interne peut expirer même sans confirmation.
Cette forme générique doit encore être essayée sur une seconde installation et
sur un cycle complet.

Do not enable an old SwitchBot automation and this blueprint for the same purpose
unless the combined behavior is intentional. No existing automation is edited
by importing these files. / L'importation ne modifie aucun automatisme existant;
éviter un ancien automatisme SwitchBot concurrent involontaire.
