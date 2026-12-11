# Récepteur ESPHome pour S&P Rodin / Unelvent IDEO 325

Premier essai : écouter la télécommande et la centrale avec un ESP32 et un CC1101, sans rien brancher sur la VMC. Le profil par défaut n’envoie **aucun paquet sur la liaison 868 MHz** : ni requête au démarrage, ni acquittement, ni boost. Sur la Rodin de banc, la réception et le passage en grande vitesse ont été observés. Cela ne valide pas toute la table IDEO.

## Commandes optionnelles

Le [profil Home Assistant actif](rodin-controls-ha.git.example.yaml) ajoute trois demandes manuelles (températures et état) et le bouton **Demander le Boost cuisine**. Renseigner `rodin_active_chan` avec le CHAn lu sur la télécommande : le profil actif exige une synchronisation exacte 16/16, sans reprendre le canal par défaut du récepteur passif. Un Boost exige un rapport récent de petite vitesse ; un ordre Boost entendu l’invalide. L’ESP ne confirme jamais automatiquement l’effet de son envoi et ne réessaie pas. Vérifier le régime sur la VMC ; les entités RX indiquent seulement le dernier rapport reçu. La commande Boost n’a pas encore été qualifiée sur cette Rodin.

Les réglages persistants sont un profil distinct verrouillé en l’absence de preuve locale de `bloq OFF`. Pour les commandes implémentées, leurs prérequis, et les fonctions dont le codage reste ambigu, voir [l’inventaire et les essais](docs/commandes.md).

## Composant ESPHome `rodin_rf`

Le pilote natif `cc1101:` configure la radio ; `rodin_rf:` s’abonne aux paquets reçus. Il ne contient ni commande ni référence à un émetteur. Dans le package `rodin-rx.yaml`, le bloc suivant suffit pour le décodage (aucune lambda) :

```yaml
rodin_rf:
  cc1101_id: rodin_radio
  valid_frames:
    name: "Trames valides depuis démarrage"
  rejected_frames:
    name: "Trames rejetées depuis démarrage"
  rssi:
    name: "Signal de la dernière trame valide"
```

Toutes les entités sont optionnelles ; cet extrait ne montre que les trois diagnostics historiques. Sans eux, les journaux restent disponibles si `logger:` est activé. Pour utiliser le composant seul, charger `rodin_rf` via `external_components` depuis une révision figée de ce dépôt, puis reprendre le profil radio de `rodin-rx.yaml` (mode paquet, longueur fixe de 16 octets).

## Import Git et migration d’`esp-vmc`

`rodin-rx.yaml` est le profil commun. Il exige `rodin_component_source` : aucun chemin local par défaut. Pour un nœud hors du clone, suivre [`rodin-ha.git.example.yaml`](rodin-ha.git.example.yaml). La même URL (`rodin_repo`) et le même SHA (`rodin_ref`) servent à importer le YAML et à charger `rodin_rf` avec `type: git`. Le dossier `components/` voisin du YAML du nœud n’intervient pas.

Pour migrer `esp-vmc`, ne pas changer son pin actuel `59df059` tant que le correctif n’est pas publié : cette ancienne révision ne fournit pas `rodin_rf`. Après publication :

1. Dans le YAML du nœud, ajouter les trois substitutions `rodin_repo`, `rodin_ref` et `rodin_component_source` de l’exemple Git. Remplacer `<SHA_COMPLET_PUBLIE>` par le SHA complet du commit publié contenant le nouveau profil **et** le composant ; ne pas utiliser de branche.
2. Dans l’entrée `packages` existante, remplacer l’URL et le `ref` littéraux par `${rodin_repo}` et `${rodin_ref}`. Conserver `files: [rodin-rx.yaml]`. Ne pas importer `rodin-usb.yaml` à distance et ne pas ajouter de deuxième `external_components` pour `rodin_rf`.
3. Conserver le nom du nœud, ses substitutions de broches et de `rodin_chan`, le Wi-Fi et la clé API existants. Valider avec `esphome config esp-vmc.yaml` puis `esphome compile esp-vmc.yaml` ; ces commandes ne flashent pas le nœud.

## Matériel de banc

Exemple de configuration pour un **ESP32 DevKit classique** (`esp32dev`) et un module CC1101 **adapté à la bande 868 MHz** avec antenne correspondante et broche GDO0 accessible. Les GPIO ci-dessous sont un exemple de compilation, pas un brochage confirmé pour ta carte. Vérifier les marquages réels avant raccordement, hors tension, logique et alimentation 3,3 V ; ne pas alimenter le module en 5 V.

| CC1101 | ESP32 de l’exemple |
|---|---|
| VCC, GND | 3V3, GND |
| SCLK, SO/MISO, SI/MOSI | GPIO18, GPIO19, GPIO23 |
| CSn, GDO0 | GPIO27, GPIO26 |

Le numéro **CHAn** affiché dans le menu installateur est l’octet bas du mot de synchronisation, pas le `channel` RF. Remplacer `rodin_chan` par la valeur de l’afficheur (décimal ou hexadécimal), sans changer le canal de la VMC. Le canal 0 de l’exemple n’est pas une détection automatique. Le mode de synchronisation 15/16 tolère un bit différent : une trame valide ne suffit donc pas à identifier ta centrale. Recouper avec les valeurs et changements affichés sur ta télécommande.

## Compiler et tester sans flasher

Dans un clone du dépôt, avec ESPHome **2026.11.2** et un compilateur C++17 :

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/frame_test.cpp -o "${TMPDIR:-.}/rodin-frame-test"
"${TMPDIR:-.}/rodin-frame-test"
esphome compile rodin-usb.yaml
sh tests/git-import.sh  # Vérifie les sources générées face à un components/ concurrent.
```

`rodin-usb.yaml` est l’entrée locale du banc USB : elle utilise le composant du clone, sans Wi-Fi, API ni OTA. Pour Home Assistant dans ce même clone, copier `rodin-ha.example.yaml` vers `rodin-ha.local.yaml` à la racine et créer un `secrets.yaml` local (`wifi_ssid`, `wifi_password`, `api_encryption_key`, clé ESPHome de 32 octets en base64). Si une ancienne copie locale inclut `rodin-rx.yaml`, remplacer cet `!include` par `!include rodin-usb.yaml`. Compiler avec `esphome compile rodin-ha.local.yaml`. Les secrets, captures et builds ne vont pas dans Git.

## Premier relevé terrain

1. Une fois la carte et son brochage vérifiés et le firmware USB installé, ouvrir les logs série (`esphome logs rodin-usb.yaml --device <port_USB>`). Vérifier que le CC1101 est reconnu. Un identifiant SPI valide ne prouve pas la réception radio.
2. Noter `CHAn`. Avec la télécommande **d’origine**, afficher `tEnP` et noter l’heure et les trois températures de gauche à droite : extraction, prise d’air extérieur, rejet.
3. Noter le petit débit initial, l’heure d’un appui sur le boost d’origine et celle du changement d’état affiché. Conserver les lignes `rodin` avant et après. Une trame silencieuse au repos n’est pas une preuve d’incompatibilité.
4. Comparer les lignes `code=31`, `32`, `33` (codes en hexadécimal) aux valeurs et transitions observées. Les requêtes et réponses peuvent toutes deux être valides : **ne pas interpréter une demande comme une mesure**. Si aucun paquet n’est reçu, vérifier d’abord SPI/GDO0, antenne 868 MHz et `CHAn`.

Les logs contiennent le champ appareil (`dev`, en hexadécimal), le code, les deux mots de données, la trame brute, le RSSI et le LQI. Le décodeur vérifie la longueur (16 octets), les délimiteurs, la somme et le format des mots avant publication. Les compteurs repartent à chaque démarrage.

## Champs en réception

`rodin-rx.yaml` déclare toutes les entités ci-dessous ; aucune action HA, émission ou interrogation de la VMC. Seule **Dernière vitesse reconnue** est un état utilisateur : petite ou grande, selon le dernier `dev=30 code=33` (hex) portant `0001 00FF` ou `0000 00FF`. Ce n’est ni une mesure de débit, ni une garantie de fraîcheur. Une trame `94` ne suffit jamais à le modifier. Les autres entités sont des **diagnostics de trames**, pas des positions de volets ou des réglages confirmés de la machine.

| Code hex | Champs exposés | Garde / interprétation |
|---|---|---|
| Tous, après validation | Octets bruts dans une seule entité, appareil, code, P1, P2, RSSI, LQI, écart de fréquence | Les quatre champs numériques sont en décimal dans HA. Le texte hex conserve la trame complète, même pour un code inconnu. |
| `31`, `32` | `31/P1` : extraction ; `31/P2` : air neuf ; `32/P1` : extérieur | Correspondance confirmée par Tristan sur sa Rodin. `dev=30`, dixièmes de °C. Cette validation porte sur l’emplacement, pas sur l’étalonnage ni le codage des températures négatives. Le firmware actuel conserve les libellés historiques « présumé(e) » ; hors 0–100 °C, seuls les mots bruts sont disponibles. |
| `33` | Code vitesse, code bypass, octet marche | `dev=30` ; bypass = quartet haut de P2, marche = octet bas (`FF` selon IDEO). Pas d’affirmation de mouvement réel. |
| `3A` | Index jour, heure, minute | Pas de date civile reconstruite ; bornes 0–7, 0–23, 0–59. |
| `3B`, `3C`, `3D`, `41` | Programme, consignes petite/grande vitesse, vacances | P1 lorsque P2 vaut zéro ; valeurs de messages, pas des confirmations. |
| `40`, `42` | Forçage bypass et durée ; réglage bypass et réglage ventilation associé | Garde IDEO : P2 ≤ 24 h ou ≤ 325, respectivement. |
| `59` | Seuil de l’alarme filtre (tr/min selon IDEO) | P2 nul ; ce n’est **pas** une alarme filtre actif/inactif. |
| Autres (dont `3E`, `3F`, `58`, `5A`–`5D`, `80`, `94`) | Trame et mots bruts uniquement | Pas de sens physique démontré. |

Une paire `0000 0000` est conservée en brut mais ne met aucune entité interprétée à jour : requête et valeur nulle peuvent être indiscernables. Les diagnostics de réglage acceptent les identifiants `30` et `31` sans attribuer un rôle à l’émetteur ; les trois températures et l’état `33` exigent `30`. Chaque entité garde sa dernière valeur reçue jusqu’à la suivante ou au redémarrage. Pour tester la logique indépendamment de la radio :

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/fields_test.cpp -o "${TMPDIR:-.}/rodin-fields-test"
"${TMPDIR:-.}/rodin-fields-test"
```

## Licence

Le code C/C++ (y compris les en-têtes et les tests) est sous **GPL-3.0-only** ; le Python, les YAML, les scripts shell et la documentation du projet sont sous **MIT**. Voir [LICENSE](LICENSE) pour le périmètre et les textes complets. Cette répartition suit [celle d’ESPHome](https://github.com/esphome/esphome/blob/dev/LICENSE). Les projets radio cités ci-dessous restent des références, pas du code couvert par notre licence.

## Références

- [lattic/rf2mqtt : protocole IDEO et profil CC1101](https://github.com/lattic/rf2mqtt/blob/main/firmware/IdeoManager.cpp)
- [lo92fr/Ideo : passerelle de référence sur IDEO 325](https://github.com/lo92fr/Ideo)
- [ESPHome : CC1101 en mode paquet](https://esphome.io/components/cc1101/)
- [Notice Rodin, menu installateur p. 20](https://media.adeo.com/media/1368305/media.pdf)

Le projet utilise le pilote CC1101 natif d’ESPHome et une implémentation indépendante du décodeur. Aucune compatibilité constructeur revendiquée.
