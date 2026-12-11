# Contrat de développement

- Protocole passif : aucune transmission CC1101, y compris au démarrage ou pour demander un état. Le Wi-Fi de l’exemple HA est indépendant.
- Garder séparés réception de paquets, décodage structurel et interprétation métier. Ne publier aucun état physique non recoupé avec l’afficheur de la machine.
- Ne pas importer le code des projets amont sans autorisation ou licence applicable. Écrire et tester le décodeur indépendamment.
- Tester sur hôte, puis compiler le firmware de banc avant publication. Aucun flash, OTA ou changement en production sans accord explicite.