# Tests et verification SIM800L_Arduino v0.1.0

1. Sur une carte Arduino Uno, tester d'abord 01_TestAT (mode provisoire D8/D9).
2. 02_VerifierCarteSIM : READY, PIN_REQUIRED, PUK_REQUIRED, etc.
3. 03_ReseauEtSignal : CREG=1 ou 5 pour un reseau enregistre, CSQ de 0 a 31.
4. 04_UARTMateriel : mode definitive D0/D1 avec logs sur un convertisseur USB-TTL externe (D9). L'UART0 sert uniquement au modem.
5. Deconnecter le modem pour simuler un TIMEOUT : le programme principal continue a tourner sans boucle d'attente.
6. Verifier la consommation et l'alimentation du module pendant une emission GSM. VBAT ne doit pas chuter en dessous des valeurs autorisees par le module.

Un test AT reussi ne prouve ni la connectivite GPRS, ni la compatibilite TLS/HTTPS. Aucun SMS ni HTTP n'est implemente dans la version 0.1.0.
