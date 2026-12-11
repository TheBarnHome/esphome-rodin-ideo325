# Contrat de développement

- Le profil par défaut (`rodin-rx.yaml`) est strictement passif. Les profils de commande sont opt-in : une action utilisateur explicite, une seule opération typée, arbitrage partagé, aucun TX au démarrage, au restore, sur timer ou sur écho. Le Wi-Fi est indépendant.
- Garder séparés réception de paquets, décodage structurel et interprétation métier. Ne publier aucun état physique non recoupé avec l’afficheur de la machine.
- Ne pas importer le code des projets amont sans autorisation ou licence applicable. Écrire et tester le décodeur indépendamment.
- Tester le décodeur sur hôte, puis compiler le profil Home Assistant Wi-Fi avant publication. Pour `esp-vmc`, utiliser exclusivement le Wi-Fi : journaux par API native, mises à jour par OTA. Ne pas construire de firmware USB séparé. Tristan autorise les mises à jour OTA autonomes du seul nœud `esp-vmc` pour les essais : vérifier la cible et préserver un retour arrière avant envoi, puis vérifier par Wi-Fi l’identité, la version compilée et la réception après redémarrage. Cette autorisation ne s’étend pas aux autres appareils.
