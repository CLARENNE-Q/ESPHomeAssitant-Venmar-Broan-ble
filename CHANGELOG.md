# Changelog / Historique

## 0.2.1 — Compact controller storage — 2026-11-30

- Store the versioned peer record as a native NVS uint64 rather than a blob, reducing its entry overhead. Read existing 0.2.0 records for compatibility.
- Verify readback before activation; refuse a switch on storage failure and report the native error. Never erase a namespace, partition, unrelated preferences or BLE bonds.
- Add storage regressions for no space, commit/readback failures, unreadable old data, idempotence and rollback of this component's own record.
- On the existing installation, 0.2.0 discovered the already bonded main controller without another + action and accepted a valid OFF return. Its blob save was refused with NVS_NOT_ENOUGH_SPACE, retaining the existing live controller. The compact save then succeeded; after removing the YAML address, a further OTA/reboot restored the saved controller. Blank-board setup and another installation remain unverified.

Enregistrement NVS compact avec relecture, reprise des anciennes préférences et tests des échecs. Une erreur conserve le contrôleur courant sans nettoyage des associations. Découverte et états reçus observés sur l'installation existante; enregistrement puis restauration après OTA/redémarrage vérifiés sans adresse dans le YAML. Carte vierge et seconde installation encore à valider.

## 0.2.0 — Experimental guided discovery — 2026-11-30

- Observe incoming GATT clients during a three-minute window, with up to four fixed candidate slots in HA. No scan or additional outbound connection.
- Require explicit selection and confirmation plus a recent, valid FFE9 OFF/20/40/60 STATE from the connected candidate. Invalid data and response 41 cannot qualify it.
- Save the confirmed controller in ESPHome preferences; use it after reboot/OTA without recompiling. Retain the YAML fallback and an explicit `restore_peer: false` override.
- Keep the current controller until confirmation, preserve bonds, and send no duration during discovery/confirmation/reboot. No automatic retry or offline command replay added.
- Add portable discovery lifecycle/record regressions and validate both unconfigured and legacy configurations in CI.
- Update English/French installation and discovery guides. Blank-board setup, physical persistence and repeated reconnects still require field validation; the upstream bonding issue is unchanged.

Découverte guidée expérimentale dans HA, sélection puis confirmation explicites, vérification d'un état reçu et sauvegarde locale sans recompilation. Aucun scan, envoi de durée ou effacement d'association. Compatibilité YAML conservée; validation terrain du nouveau parcours encore nécessaire.

## Experimental public alpha — 2026-11-30

- Package prototype 0.1.1 as a reusable ESPHome external component.
- Generic ESP32 configuration, local-secret template, dashboards and presence blueprint.
- English/French installation, protocol, compatibility and diagnostic documentation.
- Add logging for ignored, unconfigured connecting peers to assist local address discovery. No automatic trust, duration request, security override or change to the tested protocol/state/estimation logic.
- Include production compile-time protocol/estimation regressions and firmware validation CI.
- Document the ESP-IDF 5.5.6 repeated-bonded-reconnect limitation and the unverified first-time reproduction path.

Première alpha publique expérimentale basée sur le prototype 0.1.1 : configuration générique, carte et présence, documentation EN/FR, diagnostic local des pairs non configurés et tests de production. Les essais prolongés et une seconde installation restent à réaliser.
