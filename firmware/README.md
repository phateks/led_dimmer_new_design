# LED Dimmer – firmware

Firmware propriu pentru placa **4Channel LED Controller** din acest repo (ESP32-C3-WROOM-02, 4 MOSFET-uri IRLR7843, MCP23017 pentru butoane). Are aceeași arhitectură și aceeași interfață web ca firmware-ul **House Master**, limitate la ce face placa: **dimming PWM pe 4 canale**, comandat din butoane locale și din Home Assistant.

- Butoanele comandă luminile **local, pe placă**. Merg și fără rețea, MQTT sau Home Assistant.
- Configurarea se face din **interfața web servită de placă**: rețea, MQTT, ce buton comandă ce canal. Nu e nevoie de recompilare.
- Fiecare canal apare automat în **Home Assistant** ca lumină cu luminozitate (MQTT discovery).

![Interfața – tabul Stare](docs/img/01-stare.png)

## Ce face

| Funcție | Pe scurt |
|---|---|
| Canale | 4 ieșiri PWM pe MOSFET (CH1…CH4 = J1…J4), 100 – 20000 Hz, până la 13 biți. Curbă gamma, ieșire minimă și maximă, tranziție lină (soft start/stop) pe canal. |
| Butoane | 8 intrări pe J11 (IN1…IN8). Dimmer cu 2 butoane (sus/jos) sau cu 1 buton. Un canal poate fi și comutator simplu on/off. Butonul **Învață** recunoaște singur butonul apăsat. |
| Implicit | IN1 ▲ / IN2 ▼ → CH1, IN3 / IN4 → CH2, IN5 / IN6 → CH3, IN7 / IN8 → CH4. |
| Rețea | WiFi, DHCP sau IP fix. AP de configurare la prima pornire și când rețeaua lipsește 60 s. |
| Home Assistant | MQTT discovery: `light` cu luminozitate pe fiecare canal, plus IP, uptime, semnal WiFi și un buton Restart. |
| Întreținere | Backup/restaurare, actualizare firmware direct din release-urile GitHub (cu verificare SHA-256) sau din browser (OTA), parolă pe interfață, stare live a butoanelor și canalelor, revenire la ultima stare după pana de curent. |
| Release | Automat pe GitHub la fiecare tag `fw-v*`, cu `.bin` de actualizare și imagine completă pentru plăci noi. |

## Pornire rapidă

1. **Pune firmware-ul** pe placă prin USB-C: din release cu `-factory.bin` (fără compilare), sau `pio run -e led_dimmer -t upload` din acest folder ([detalii](docs/01-instalare.md)).
2. **Conectează-te la AP-ul plăcii** `LedDimmer-XXXX` (parola `leddimmer`). Interfața se deschide singură, sau mergi la `http://192.168.4.1`.
3. În tabul **Rețea** alege WiFi-ul și salvează. Placa repornește în rețeaua ta, la `http://leddimmer.local` ([detalii](docs/02-prima-pornire.md)).
4. În tabul **MQTT** pune broker-ul. Placa apare singură în Home Assistant.
5. În tabul **Dispozitive** redenumește canalele și schimbă butoanele dacă vrei ([detalii](docs/04-canale-si-butoane.md)).

## Documentație

| Ghid | Conține |
|---|---|
| [01 – Instalare](docs/01-instalare.md) | Din release fără compilare, cu PlatformIO, prin rețea (OTA), teste pe PC |
| [02 – Prima pornire](docs/02-prima-pornire.md) | AP de configurare, WiFi, MQTT, parolă, ce se întâmplă când pică rețeaua, reset |
| [03 – Interfața web](docs/03-interfata.md) | Ce face fiecare tab, cu capturi; frecvența PWM |
| [04 – Canale și butoane](docs/04-canale-si-butoane.md) | Dimmere, comutatoare, setările de dimming, cablarea butoanelor pe J11 |
| [05 – Home Assistant și MQTT](docs/05-home-assistant-mqtt.md) | Entitățile create, topicurile, comenzile |
| [06 – Hardware](docs/06-hardware.md) | Conectori, pini, I²C, LED-uri, arhitectura firmware-ului |
| [07 – Release](docs/07-release.md) | Cum publici o versiune nouă pe GitHub |
| [08 – Depanare](docs/08-depanare.md) | Probleme frecvente și cum le rezolvi |

## Structura proiectului

```
platformio.ini     mediile led_dimmer (USB) și led_dimmer_ota (rețea)
src/hw_map.*       canalele fizice (IN1-8, CH1-4)
src/hal.*          MCP23017 (filtrare butoane 30 ms) + PWM LEDC + LED de stare
src/logic.*        dimmere și comutatoare (comun cu House Master, testabil pe PC)
src/config*.cpp    configurație JSON + validare + valori implicite
src/storage.cpp    LittleFS (/config.json) + NVS (stări)
src/net.*          WiFi / AP de configurare + captive portal + mDNS
src/mqtt.*         MQTT + Home Assistant discovery
src/web.*          server web, API REST, WebSocket live, OTA
src/ghupdate.*     actualizare din release-urile GitHub (caută / instalează)
src/main.cpp       taskul I/O (10 ms) + bucla principală + LED de stare
web/index.html     interfața (inclusă automat în firmware la compilare)
test/host/         teste unitare pe PC
docs/              documentația și capturile de ecran
```

Workflow-ul de release e în rădăcina repo-ului: `.github/workflows/firmware-release.yml`.
