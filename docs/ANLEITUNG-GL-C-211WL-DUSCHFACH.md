# Anleitung: Gledopto GL-C-211WL am Duschfach

Datei: **`gl-c-211wl-duschfach.bin`** aus den Releases (`knx-latest`, Teststand: `knx-test`)
auf <https://github.com/Someone2025/WLED-KNX/releases>.
Nur für diesen einen Controller, alles ist voreingestellt. **Noch nicht an echter Hardware getestet.**

## Anschließen (nur spannungsfrei)

| Ader am LED-Streifen | Ader der Leitung | Klemme am Controller |
|---|---|---|
| schwarz (Plus) | schwarz | V+ |
| weiß (Warmweiß) | grau | GPIO16 |
| gelb (Kaltweiß) | braun | GPIO4 |

## Flashen

1. Controller einschalten und die WLED-Oberfläche öffnen (WLAN `WLED-AP`, Passwort `wled1234`, Adresse `4.3.2.1`).
2. **Config → Security & Updates → Manual OTA Update** → Datei wählen → **Update**. Meldet WLED
   „release name mismatch“, einmal **„Ignore firmware validation“** anhaken.
   Die Datei ist so verkleinert, dass sie auch in einen 1,25-MB-Updatespeicher passt (Werks-Firmware WLED 0.14.4).
   Restrisiko: Der Bootloader bleibt beim OTA-Update der alte. Startet der Controller danach nicht mehr,
   hilft nur Flashen per Kabel (Seriell-Adapter).
3. Ist noch kein WLAN gespeichert: mit dem WLAN `GLEDOPTO-AP` (Passwort `wled1234`) verbinden und unter
   **WiFi Setup** das WLAN des KNX-Netzes eintragen.

Beim ersten Start ersetzt die Firmware die Werkseinstellungen einmalig. Gespeicherte WLANs und der Pin der
Funktionstaste bleiben. Spätere Änderungen in WLED bleiben auch bei Updates erhalten.

## Voreinstellung

| Einstellung | Wert |
|---|---|
| LED | PWM CCT, GPIO16 = Warmweiß, GPIO4 = Kaltweiß |
| Nach dem Einschalten | an, Warmweiß, 50 % |
| KNX-Adresse | 0.0.110 |
| Schalten / Dimmen / Helligkeit / Farbtemperatur | 0/2/50, 0/2/52, 0/2/53, 0/2/55 (wie Dusche) |
| Zentral | 6/2/20 (Licht OG), 6/3/20 (Licht Haus) |
| Status | leer, die Rückmeldung sendet nur der Dusche-Controller |
| Farbtemperatur | 3000–6000 K, wie Dusche; Werte dieses Streifens [ungeprüft] |

Leuchtet „warm“ kalt: unter **LED Preferences** die beiden GPIOs tauschen.
