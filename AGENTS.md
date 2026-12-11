# Contrat de développement

- Protocole passif : aucune transmission CC1101, y compris au démarrage ou pour demander un état. Le Wi-Fi de l’exemple HA est indépendant.
- Garder séparés réception de paquets, décodage structurel et interprétation métier. Ne publier aucun état physique non recoupé avec l’afficheur de la machine.
- Ne pas importer le code des projets amont sans autorisation ou licence applicable. Écrire et tester le décodeur indépendamment.
- Tester le décodeur sur hôte, puis compiler le profil Home Assistant Wi-Fi avant publication. Pour `esp-vmc`, utiliser exclusivement le Wi-Fi : journaux par API native, mises à jour par OTA. Ne pas construire de firmware USB séparé. Tristan autorise les mises à jour OTA autonomes du seul nœud `esp-vmc` pour les essais : vérifier la cible et préserver un retour arrière avant envoi, puis vérifier par Wi-Fi l’identité, la version compilée et la réception après redémarrage. Cette autorisation ne s’étend pas aux autres appareils.