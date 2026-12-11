# Récepteur ESPHome pour S&P Rodin / Unelvent IDEO 325

Premier essai : écouter la télécommande et la centrale avec un ESP32 et un CC1101, sans rien brancher sur la VMC. Le firmware n’envoie **aucun paquet sur la liaison 868 MHz** : ni requête au démarrage, ni acquittement, ni boost. Compatibilité Rodin **à confirmer sur le matériel**.

## Matériel de banc

Exemple de configuration pour un **ESP32 DevKit classique** (`esp32dev`) et un module CC1101 **adapté à la bande 868 MHz** avec antenne correspondante et broche GDO0 accessible. Les GPIO ci-dessous sont un exemple de compilation, pas un brochage confirmé pour ta carte. Vérifier les marquages réels avant raccordement, hors tension, logique et alimentation 3,3 V ; ne pas alimenter le module en 5 V.

| CC1101 | ESP32 de l’exemple |
|---|---|
| VCC, GND | 3V3, GND |
| SCLK, SO/MISO, SI/MOSI | GPIO18, GPIO19, GPIO23 |
| CSn, GDO0 | GPIO27, GPIO26 |

Le numéro **CHAn** affiché dans le menu installateur est l’octet bas du mot de synchronisation, pas le `channel` RF. Remplacer `rodin_chan` par la valeur de l’afficheur (décimal ou hexadécimal), sans changer le canal de la VMC. Le canal 0 de l’exemple n’est pas une détection automatique. Le mode de synchronisation 15/16 tolère un bit différent : une trame valide ne suffit donc pas à identifier ta centrale. Recouper avec les valeurs et changements affichés sur ta télécommande.

## Compiler et tester sans flasher

Dans un clone du dépôt, avec ESPHome **2026.11.3** et un compilateur C++17 :

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/frame_test.cpp -o "${TMPDIR:-.}/rodin-frame-test"
"${TMPDIR:-.}/rodin-frame-test"
esphome compile rodin-rx.yaml
```

`rodin-rx.yaml` est le banc USB : ni Wi-Fi, ni API, ni OTA. Pour Home Assistant, copier `rodin-ha.example.yaml` vers `rodin-ha.local.yaml` à côté du package et créer un `secrets.yaml` local (`wifi_ssid`, `wifi_password`, `api_encryption_key`, clé ESPHome de 32 octets en base64). Compiler ce fichier local à la place du banc. Les secrets, captures et builds ne vont pas dans Git.

## Premier relevé terrain

1. Une fois la carte et son brochage vérifiés et le firmware USB installé, ouvrir les logs série (`esphome logs rodin-rx.yaml --device <port_USB>`). Vérifier que le CC1101 est reconnu. Un identifiant SPI valide ne prouve pas la réception radio.
2. Noter `CHAn`. Avec la télécommande **d’origine**, afficher `tEnP` et noter l’heure et les trois températures de gauche à droite : extraction, prise d’air extérieur, rejet.
3. Noter le petit débit initial, l’heure d’un appui sur le boost d’origine et celle du changement d’état affiché. Conserver les lignes `rodin` avant et après. Une trame silencieuse au repos n’est pas une preuve d’incompatibilité.
4. Comparer les lignes `code=31`, `32`, `33` (codes en hexadécimal) aux valeurs et transitions observées. Les requêtes et réponses peuvent toutes deux être valides : **ne pas interpréter une demande comme une mesure**. Si aucun paquet n’est reçu, vérifier d’abord SPI/GDO0, antenne 868 MHz et `CHAn`.

Les logs contiennent le champ appareil (`dev`, en hexadécimal), le code, les deux mots de données, la trame brute, le RSSI et le LQI. Le décodeur vérifie la longueur (16 octets), les délimiteurs, la somme et le format des mots avant publication. Le profil HA expose les compteurs de trames valides/rejetées et le RSSI de la dernière trame valide. Les compteurs repartent à chaque démarrage ; ils ne sont publiés qu’au premier événement de leur type. Aucune entité de température ou de vitesse avant recoupement terrain. Les tests hôte utilisent des vecteurs synthétiques, pas des captures Rodin.

## Références

- [lattic/rf2mqtt : protocole IDEO et profil CC1101](https://github.com/lattic/rf2mqtt/blob/main/firmware/IdeoManager.cpp)
- [lo92fr/Ideo : passerelle de référence sur IDEO 325](https://github.com/lo92fr/Ideo)
- [ESPHome : CC1101 en mode paquet](https://esphome.io/components/cc1101/)
- [Notice Rodin, menu installateur p. 20](https://media.adeo.com/media/1368305/media.pdf)

Le projet utilise le pilote CC1101 natif d’ESPHome et une implémentation indépendante du décodeur. Aucune compatibilité constructeur revendiquée.
