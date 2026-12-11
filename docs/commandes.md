# Commandes manuelles IDEO sur Rodin

**Le récepteur reste passif tant qu’on n’ajoute pas un profil de commande.** `rodin-controls.yaml` ajoute trois boutons HA : températures `31`, températures `32`, état `33`. Un appui demande un seul groupe ; il ne provoque ni lecture en cascade ni acquittement. Les mesures éventuelles arrivent par `rodin_rf`, indépendamment. Ni le nom commercial commun ni le canal radio ne prouvent à eux seuls la compatibilité avec une variante.

## Ce qui peut être envoyé

Dans la table, `dev` désigne l’octet d’interface (`30` = caractère ASCII `0`, `31` = caractère ASCII `1`), pas une adresse unique de centrale. Les codes et les mots P1/P2 sont hexadécimaux ; les limites physiques sont décimales. Une méthode Python qui appelle `_send` constitue une implémentation, même sans abonnement MQTT ; un libellé de débogage C++ n’en constitue pas une. Le README de lo92fr indique « seulement bypass » mais son `main.cpp` contient d’autres chemins réellement exécutables. Celui de lattic cite l’Unelvent IDEO 325, pas une certification pour la Rodin.[1][3][7]

| Fonction | Preuve et friction | Choix du profil |
|---|---|---|
| Températures `31`, `32` ; état `33` | lo92fr (clavier/MQTT), lattic (`requestInsideTemp`, `requestOutsideTemp`, `requestStatus`) : `dev=30`, P1=P2=0. Python élimine les données toutes nulles. `33` décrit un mode, pas les débits programmés.[1][2] | Trois boutons indépendants. Aucun ordre supplémentaire après l’appui. La disposition des trois températures recoupée sur cette Rodin figure dans le README du dépôt. |
| Petite/grande vitesse `3C` / `3D` | Setter MQTT lo92fr et méthodes `setMinAirflow`/`setMaxAirflow` : `dev=30`, débit dans P1, P2=0. Certains exemples clavier ne respectent pas le pas Rodin. Ni `requestStatus` ni les deux autres demandes ne lisent une consigne. Aucune méthode de lecture des débits dans `Ideo.py`.[1][2] | Deux actions typées ; 90–325 m³/h, multiples de 5, selon la prescription du logement (notice p. 14–15). Entrer séparément l’autre consigne **lue sur place**, soumise aux mêmes bornes ; le profil exige petite < grande. Les deux valeurs sont vérifiées avant conversion. Si l’afficheur ne fournit pas une valeur fiable, ne pas écrire.[5] |
| Horloge `3A` | Python `setDateTime` : minute dans P1, heure dans l’octet haut de P2, jour dans l’octet bas. Exemple clavier C++ `0013 1402` cohérent ; mois/année ajoutés à l’affichage par le C++ ne sont pas transmis.[1][2] | Action manuelle jour de programme 1–7 (exemple « DAY 1 (lundi) » p. 17), heure 0–23, minute 0–59. Pas de date civile, pas de synchro HA automatique.[5] |
| Vacances/absence `41` | MQTT C++ et `setAwayMode` Python concordent : `dev=30`, P1=1 actif / 0 inactif, P2=0. **Les commentaires des touches `v` / `V` disent l’inverse.** Notice : l’absence réduit le débit à la moitié du débit mini (p. 18).[1][2][5] | Deux boutons distincts, pas de bascule ni de switch optimiste. Zéro peut aussi ressembler à une requête. |
| Programme `3B` | Valeurs Auto1/Auto2/Manuel = 2/3/4. Le Python `setSchedule` envoie P1=0 et P2=`0002/0003/0004` ; le MQTT et le clavier C++ envoient P1=0 et P2=`2000/3000/4000`. L’affichage C++ ne lit P1 que si P2=0 : ce n’est la confirmation d’aucun des deux encodages.[1][2][4] | **Non exposé.** La notice décrit les fonctions (p. 16–17), pas leur codage. Pas de sélection de dialecte à l’exécution ni de tentative de l’un puis de l’autre.[5] |
| Créneaux manuels `3E` / `3F` | Entrées d’une table commentée, numéros décimaux et hexadécimaux incohérents dans celle-ci. Ni setter Python ni encodeur horaire de créneaux dans le C++ consulté. La notice limite à trois périodes d’une heure par jour.[1][2][5] | **Non exposé.** Le format jour/période/heure et la désactivation d’un créneau ne sont pas établis. |
| Bypass forcé `40` | `dev=31` chez lo92fr, annulation `0000 0000`, forçage `0001 0022`. `0022` vaut 34 comme entier hex, hors de la durée 1–24 h (usine 8 h, p. 17). Le décodeur de lattic n’affiche P2 comme heures que si P2 < 25. Pas de setter Python ; `BypassState` est une énumération **RX**.[1][2][4] | **Non exposé**, y compris le bouton d’annulation : on n’a pas identifié le dialecte de forçage du banc. Ne pas deviner un BCD, une durée, une unité ou un appareil différent. Le fonctionnement automatique de la machine reste inchangé.[5] |
| Bypass configuré `42`, seuils `tI`/`tE` | Le firmware imprime P1 et un débit P2 si P2 ≤ 325, mais ne fournit pas de setter typé. La notice p. 20 donne des températures d’installateur (21–30 °C intérieur, 11–20 °C extérieur), pas une correspondance avec ces mots.[2][4][5] | **Non exposé** : sens de P1 et codage des seuils inconnus. Le code RX de bypass n’atteste pas la position du volet. |
| Alarme filtre `59` | `setDirtyFilterRpmThreshold` et l’abonnement MQTT lattic écrivent les tr/min dans P1, P2=0 ; lo92fr commente le code, sans setter. Notice p. 20 : usine 2750 tr/min, maxi 2850 ; ni minimum ni pas indiqués.[1][2][5] | Seule demande : **valeur usine 2750**, bouton installateur désactivé par défaut dans HA. Pas de saisie numérique ni de remise à zéro d’une alarme. Ne pas remplacer un réglage d’installation spécifique sans prescription. |
| Marche/arrêt `5C` | MQTT/clavier lo92fr : `dev=30`, P1=1 pour **arrêt**, P1=0 pour marche, P2=0. Dans la table finale du même fichier, `5C` est « ? ». Pas de méthode dans l’API Python. Le bit de marche reçu sur `33` n’identifie pas la voie d’écriture.[1][2] | **Non exposé.** Pas de qualification Rodin ; la notice p. 3 demande de ne jamais arrêter la ventilation en fonctionnement normal.[5] |
| Boost `94` | Bouton cuisine de 30 min p. 17. Clavier/MQTT C++ `dev=31`, Python `boost()` utilise son `dev=30` par défaut. La table commentée de lo92fr confond décimal et hexadécimal. Les deux ne sont pas des variantes à essayer.[1][2][5] | Profil `rodin-boost.yaml`, bouton ponctuel, variante `dev=31` compatible avec le code vu sur le banc. L’effet de la commande émise reste à confirmer sur cette Rodin. |
| Autres | `58` = libellé polarité contact, `5A`, `5B`, `5D`, `21` et `80` indéterminés (`80` est même envoyé par une touche « Test »). Ni les plages du menu installateur ni un paquet observé ne justifient un ordre.[1][4][5] | **Non exposés**, aucun canal brut, rejeu, scan, test RF, adressage libre ni modification des protections. |

## Conditions des écritures

`rodin-controls-settings.yaml` est un complément facultatif ; le profil de requêtes n’en dépend pas. Sans information de verrouillage fiable et locale, ne pas importer le complément. Même importé, **toute écriture est refusée par le firmware** en l’absence de preuve que le verrou de la Rodin est ouvert (`bloq OFF`, notice p. 20).[5]

Pour un site disposant d’une lecture locale indépendante du verrou, le point d’intégration est `id(ideo_controls).observe_local_unlock(bool)`. `true` signifie une observation **actuelle de `bloq OFF`**, pas « donner la permission » ; `false` signifie bloqué, inconnu ou source perdue. Cette méthode n’est ni une entité HA ni une action API ; ne pas la relier à un switch distant, une minuterie, une constante ou un état restauré. Elle n’émet rien. Une preuve expire en 30 s et est consommée par **une** tentative de réglage, même refusée ; la centrale ne fournit pas actuellement cette lecture dans le décodeur du projet. Les boutons de lecture n’en ont pas besoin. Aucune proposition de modifier `bloq`.

**Retour et traçabilité.** Le pilote natif CC1101 est appelé une fois. Le diagnostic textuel numérote les demandes depuis le démarrage et indique refus, erreur pilote ou **envoyé non confirmé**. Le log de tentative indique l’opération sur le fil et le résultat local du pilote ; une erreur de délai peut laisser un effet inconnu. Pas de nouvel essai. Les diagnostics RX de `3C`/`3D` ne distinguent pas avec certitude une commande, son écho et un état appliqué. Le README amont signale aussi des désaccords possibles avec la télécommande LCD sur débits et date.[3] Un état `33` postérieur n’indique pas de consigne numérique. Il n’existe ici ni confirmation de réglage à partir de la trame envoyée, ni attente qui déclenche un TX à l’expiration. Les lectures automatiques et rafales des passerelles amont ne sont pas portées.[1][6]

## Intégration de Boost et compilation

Les packages doivent référencer **le même** `rodin_radio` et le même `rodin_component_source` que le récepteur, épinglé au même SHA dans un consommateur Git. Ne pas importer deux fois `rodin-rx.yaml` si le package Boost l’inclut. Les boutons n’ont pas d’état restaurable ; le composant n’a ni `setup()` actif ni `loop()` d’émission.

Le [consommateur Git Wi-Fi](../rodin-controls-ha.git.example.yaml) importe `rodin-rx.yaml`, `rodin-controls.yaml` et `rodin-boost.yaml` au même SHA. Le dernier ajoute le bouton et le diagnostic **Résultat du Boost cuisine**. Le profil de réception seul reste sans commande.

Le consommateur actif exige le secret `rodin_active_chan` (CHAn lu sur l’afficheur, 0 à 63, y compris zéro si explicitement lu). Le profil impose `sync_mode: 16/16` et vérifie que `sync0` correspond à cette valeur. Le package passif garde son réglage 15/16. L’OTA ESPHome du consommateur actif exige le chiffrement et authentifie l’envoi avec la clé API existante.

Une demande de Boost exige un rapport de petite vitesse vieux d’au plus trois minutes. Un ordre `94` entendu l’invalide ; il faut ensuite un nouveau rapport de petite vitesse. Le [pilote CC1101 ESPHome 2026.11.2](https://github.com/esphome/esphome/blob/2026.11.2/esphome/components/cc1101/cc1101.cpp#L397-L444) purge la FIFO **TX**, pas la FIFO **RX**, lors de `transmit_packet()`. Sa boucle lit la FIFO RX plus tard et appelle `on_packet()` sans horodatage de réception radio. Même un rapport récent de grande vitesse ne désigne pas l’auteur de la commande. **Aucune confirmation automatique**, ni au premier retour `33`, ni aux suivants. Vérifier l’effet sur la VMC.

Un envoi réussi réserve la radio pendant trois minutes après le retour du pilote, même en silence ou si une autre télécommande intervient. À expiration, le diagnostic indique « non confirmée ». Après une erreur, la radio est libérée immédiatement. Dans les deux cas, l’arbitre impose cinq secondes après libération et aucun autre Boost n’est permis avant trente minutes depuis la fin de la tentative, tant que le nœud ne redémarre pas. Aucun timer ne transmet.

Essais reproductibles sans radio, depuis la racine :

```sh
export PATH="$TMPDIR/rodin-dashboard-env/bin:$PATH"
for src in tests/boost_test.cpp tests/controls*_test.cpp tests/frame_test.cpp tests/fields_test.cpp; do
  bin="$TMPDIR/$(basename "$src" .cpp)"
  c++ -std=c++17 -Wall -Wextra -Werror "$src" -o "$bin" && "$bin" || exit 1
done
python tests/controls_profile_test.py
sh tests/git-import.sh --active
export RODIN_TEST_API_KEY="$(openssl rand -base64 32)"
esphome config tests/controls-wifi.yaml >/dev/null
esphome compile tests/controls-wifi.yaml
```

Ces essais valident les mots de commandes attendus, les refus, l’arbitrage, le schéma et l’image ESP32 avec Wi-Fi/API chiffrée. Ils ne valident pas une réponse RF ou un effet sur la ventilation. La fixture utilise un réseau fictif et ne doit pas être téléversée.

## Sources

[1] https://github.com/lo92fr/Ideo/blob/6b1774641df27f36052b8b77f1526c7047ee45e0/main.cpp

[2] https://github.com/lattic/rf2mqtt/blob/c967b1ac581037c69165d4a29ac19eb9917d3d13/service/Ideo/Ideo.py

[3] https://github.com/lo92fr/Ideo/blob/6b1774641df27f36052b8b77f1526c7047ee45e0/readme.md

[4] https://github.com/lattic/rf2mqtt/blob/c967b1ac581037c69165d4a29ac19eb9917d3d13/firmware/IdeoManager.cpp

[5] https://media.adeo.com/media/1368305/media.pdf

[6] https://github.com/lattic/rf2mqtt/blob/c967b1ac581037c69165d4a29ac19eb9917d3d13/service/Mqtt/Ideo.py

[7] https://github.com/lattic/rf2mqtt/blob/c967b1ac581037c69165d4a29ac19eb9917d3d13/README.md
