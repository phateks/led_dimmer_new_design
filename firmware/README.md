# LED Dimmer – firmware

Firmware propriu pentru placa **4Channel LED Controller** din acest repo (ESP32-C3-WROOM-02, 4 MOSFET IRLR7843, MCP23017 pentru butoane). Are aceeași arhitectură și aceeași interfață web ca firmware-ul **House Master**, limitate la ce face placa: **dimming PWM pe 4 canale**, comandat din butoane locale și din Home Assistant.

- Butoanele comandă luminile **local, pe placă**. Merg și fără rețea, MQTT sau Home Assistant.
- Configurarea se face din **interfața web servită de placă**: rețea, MQTT, ce buton comandă ce canal. Nu e nevoie de recompilare.
- Fiecare canal apare automat în **Home Assistant** ca lumină cu luminozitate (MQTT discovery).

![Interfața – tabul Stare](docs/img/01-stare.png)

## Ce face

| Funcție | Pe scurt |
|---|---|
| Canale | 4 ieșiri PWM pe MOSFET (CH1…CH4 = J1…J4), 100 – 20000 Hz, până la 14 biți. Curbă gamma, ieșire minimă/maximă pe canal. |
| Butoane | 8 intrări pe J11 (IN1…IN8). Dimmer cu 2 butoane (sus/jos) sau cu 1 buton (apăsare scurtă = on/off, lungă = dim, alternează direcția). Un canal poate fi și comutator simplu on/off. |
| Implicit | La prima pornire: IN1 ▲ / IN2 ▼ → CH1, IN3 / IN4 → CH2, IN5 / IN6 → CH3, IN7 / IN8 → CH4. |
| Rețea | WiFi, DHCP sau IP fix. AP de configurare la prima pornire și când rețeaua lipsește 60 s. |
| Home Assistant | MQTT discovery: `light` cu luminozitate pe fiecare canal, plus IP, uptime, semnal WiFi, buton Restart. |
| Întreținere | Backup/restaurare configurație, actualizare firmware din browser (OTA), parolă pe interfață, stare live a butoanelor și canalelor. Revine la ultima stare după o pană de curent. |

## Harta hardware (fixă, din schemă)

| Funcție | Pin ESP32-C3 | Pe placă |
|---|---|---|
| CH1 | GPIO7 | Q1 → J1 |
| CH2 | GPIO6 | Q3 → J2 |
| CH3 | GPIO5 | Q2 → J3 |
| CH4 | GPIO4 | Q4 → J4 |
| I²C SDA / SCL | GPIO0 / GPIO1 | MCP23017 la adresa 0x20 |
| IN1…IN4 | MCP23017 GPA0…GPA3 | J11 pozițiile 1…4 |
| IN5…IN8 | MCP23017 GPB0…GPB3 | J11 pozițiile 5…8 |
| GND comun butoane | – | J11 pozițiile 9-10 |
| LED stare | GPIO10 | LED1 |
| BOOT | GPIO9 | S2 |
| USB | GPIO18/19 | USB-C (USB nativ al C3) |

Butoanele leagă intrarea la GND (au pull-up de 10k pe placă).

**LED-ul de stare:** clipește rar (1 s) = AP de configurare · clipește repede = fără rețea · scurt la 2 s = rețea OK dar MQTT deconectat · aprins continuu = totul OK.

## Pornire rapidă

1. **Compilează și încarcă** prin USB-C, din acest folder (`firmware/`):
   ```bash
   pio run -e led_dimmer -t upload
   pio device monitor
   ```
   Dacă placa nu intră singură în modul de programare: ține **BOOT** (S2), apasă **RESET** (S1), eliberează BOOT.
2. **Conectează-te la AP-ul plăcii** `LedDimmer-XXXX` (parola `leddimmer`). Interfața se deschide singură, sau mergi la `http://192.168.4.1`.
3. În tabul **Rețea** alege WiFi-ul și salvează. Placa repornește și intră în rețea (`http://leddimmer.local`).
4. În tabul **MQTT** pune broker-ul. Placa apare singură în Home Assistant.
5. În tabul **Dispozitive** redenumește canalele și schimbă butoanele dacă vrei (butonul **Învață**: apeși butonul fizic și îl recunoaște).

Butonul **BOOT ținut 10 s** cu placa pornită repornește în AP-ul de configurare.

## Actualizări prin rețea

- Din PlatformIO: `pio run -e led_dimmer_ota -t upload` (trimite la `http://leddimmer.local/update`; pune IP-ul și `-u admin:PAROLA` în `platformio.ini` dacă e cazul).
- Din browser: **Sistem → Actualizare firmware**, fișierul `.pio/build/led_dimmer/firmware.bin`.

Configurația se păstrează la actualizare.

## Release

Release-urile se fac automat de GitHub Actions (`.github/workflows/firmware-release.yml`):

1. Pui un tag `fw-v<versiune>` și îl trimiți:
   ```bash
   git tag fw-v1.0.1
   git push origin fw-v1.0.1
   ```
2. GitHub rulează testele, compilează și publică release-ul **Firmware 1.0.1** cu:
   - `led_dimmer-1.0.1.bin`: pentru actualizare (Sistem → Actualizare firmware, sau OTA);
   - `led_dimmer-1.0.1-factory.bin`: imagine completă pentru o placă nouă, la adresa `0x0`;
   - `SHA256SUMS.txt`.

Versiunea afișată în interfață și în Home Assistant se ia din tag, deci nu trebuie schimbată de mână în `src/app.h`. Pentru o compilare de probă fără release: **Actions → Firmware release → Run workflow**. Fișierele apar ca artifact al rulării.

## Home Assistant / MQTT

| Topic | Conținut |
|---|---|
| `leddimmer/status` | `online` / `offline` |
| `leddimmer/<id>/state` | `{"state":"ON","brightness":184,"color_mode":"brightness"}` |
| `leddimmer/<id>/set` | același JSON, sau `ON` / `OFF` / `TOGGLE` |
| `leddimmer/diag` | IP, uptime, RSSI, stare expander |
| `leddimmer/cmd` | `restart` |

Prefixul `leddimmer` se schimbă din tabul MQTT (util dacă ai mai multe plăci).

## Teste pe PC

```bash
g++ -std=c++17 -I src -I <ArduinoJson>/src test/host/test_main.cpp \
    src/logic.cpp src/hw_map.cpp src/config_json.cpp -o ldtest
./ldtest
```

## Structura

```
src/hw_map.*       canalele fizice (IN1-8, CH1-4)
src/hal.*          MCP23017 (filtrare butoane 30 ms) + PWM LEDC + LED stare
src/logic.*        dimmere și comutatoare (identic cu House Master, testabil pe PC)
src/config*.cpp    configurație JSON + validare + valori implicite
src/storage.cpp    LittleFS (/config.json) + NVS (stări)
src/net.*          WiFi / AP de configurare + captive portal + mDNS
src/mqtt.*         MQTT + Home Assistant discovery
src/web.*          server web, API REST, WebSocket live, OTA
src/main.cpp       taskul I/O (10 ms) + bucla principală + LED stare
web/index.html     interfața (inclusă automat în firmware la compilare)
test/host/         teste unitare pe PC
```
