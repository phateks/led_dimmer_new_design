# 06 – Hardware

[← Home Assistant și MQTT](05-home-assistant-mqtt.md) · [README](../README.md) · [Următorul: Release →](07-release.md)

Harta e fixă și vine din schema `led_dimmer_new_design.kicad_sch`. Firmware-ul o descrie în `src/hw_map.h` și `src/hal.cpp`. Configurația din interfață poate folosi doar aceste canale, nu le poate schimba.

## Placa

| Componentă | Rol |
|---|---|
| ESP32-C3-WROOM-02-N4 (IC2) | Microcontroler, WiFi, 4 MB flash |
| L6983N33 (IC1) + XAL6060 4,7 µH | Buck VCC → 3,3 V |
| AP2112K-3.3 (U5) + SS14 (D1) | 3,3 V din USB-C (pentru programare fără VCC) |
| USBLC6-2SC6 (U2) | Protecție ESD pe USB |
| MCP23017 (U1) | Expander I²C pentru cele 8 butoane |
| 4× IRLR7843 (Q1–Q4) | MOSFET-uri low-side pentru canale |

## Alimentare și LED-uri

| Conector | Pin 1 | Pin 2 |
|---|---|---|
| **J7** – alimentare | VCC (+12 / +24 V) | GND |
| **J1** – CH1 | VCC (+ bandă) | − bandă (drena Q1) |
| **J2** – CH2 | VCC | drena Q3 |
| **J3** – CH3 | VCC | drena Q2 |
| **J4** – CH4 | VCC | drena Q4 |

Banda LED primește + permanent din VCC, iar MOSFET-ul comută minusul (low-side). Tensiunea benzii e aceeași cu alimentarea plăcii.

## Pinii ESP32-C3

| GPIO | Funcție | Detalii |
|---|---|---|
| 7 | CH1 | R4 220 Ω → gate Q1, R5 10 kΩ pull-down |
| 6 | CH2 | R6 → Q3 |
| 5 | CH3 | R8 → Q2 |
| 4 | CH4 | R10 → Q4 |
| 0 | I²C SDA | pull-up 4,7 kΩ |
| 1 | I²C SCL | pull-up 4,7 kΩ |
| 10 | LED stare (LED1) | activ pe HIGH |
| 9 | BOOT (S2) | activ pe LOW; ținut 10 s = mod configurare |
| EN | RESET (S1) | |
| 18 / 19 | USB D− / D+ | USB nativ (CDC), fără convertor |
| 2, 8 | – | pull-up la 3,3 V (pini de boot) |

PWM-ul folosește perifericul LEDC: 100–20000 Hz, rezoluție automată până la 13 biți (la 14 biți, cât ar permite ESP32-C3, 100% nu merge: canalul s-ar stinge la maxim). La pornire pinii sunt intrări, iar pull-down-urile de 10 kΩ țin MOSFET-urile închise, deci LED-urile nu clipesc la boot.

## I²C

| Adresă | Cip | Note |
|---|---|---|
| 0x20 | MCP23017 | A0–A2 la GND. Intrări pe GPA0–3 și GPB0–3, pull-up 10 kΩ pe placă + pull-up intern. Citit la fiecare 10 ms. |

Pinii GPA4–7 și GPB4–7 nu sunt folosiți.

> Atenție la schemă: etichetele de net `gpb0`…`gpb3` sunt inversate față de pinii reali (eticheta `gpb3` e pe pinul GPB0). Firmware-ul merge după pin, așa că IN5…IN8 corespund pozițiilor 5…8 de pe J11, în ordine.

## LED-uri pe placă

| LED | Ce arată |
|---|---|
| LED2 | Alimentare 3,3 V prezentă |
| LED1 (stare) | Vezi tabelul de mai jos |

| LED1 | Stare |
|---|---|
| Clipește rar (1 s) | AP de configurare |
| Clipește repede (4×/s) | Fără rețea, încearcă să se conecteze |
| Un fulger scurt la 2 s | Rețea OK, MQTT activat dar deconectat |
| Aprins continuu | Totul în regulă |
| Stins, apoi pâlpâie | BOOT ținut apăsat; la pâlpâire, eliberează pentru modul de configurare |

## Arhitectura firmware-ului

| Task | Perioadă | Ce face |
|---|---|---|
| `io` (prioritate 5) | 10 ms | Citește butoanele, filtrează 30 ms, rulează logica de dimming, scrie PWM. Nu depinde de rețea. |
| bucla Arduino | ~2 ms | WiFi, MQTT, actualizări live în interfață, salvarea stărilor, LED de stare. |
| `async_tcp` | la cerere | Server web, API, WebSocket, OTA. |

ESP32-C3 are un singur nucleu. Task-ul `io` are prioritate mai mare decât bucla, așa că butoanele răspund la fel de repede și când rețeaua e încărcată.

| Fișier | Conține |
|---|---|
| `src/hw_map.*` | Canalele fizice (nume ↔ index) |
| `src/hal.*` | MCP23017, PWM LEDC, LED de stare |
| `src/logic.*` | Dimmere și comutatoare (fără Arduino, testabil pe PC; comun cu House Master) |
| `src/config*.cpp` | Configurația JSON, validare, valori implicite |
| `src/storage.cpp` | LittleFS `/config.json` + NVS (stări, flag-uri) |
| `src/net.*` | WiFi, AP de configurare, captive portal, mDNS |
| `src/mqtt.*` | MQTT și Home Assistant discovery |
| `src/web.*` | Server web, API REST, WebSocket, OTA |
| `src/main.cpp` | Task-ul I/O, bucla principală, butonul BOOT, LED-ul de stare |
| `web/index.html` | Interfața (comprimată automat în firmware) |

Partițiile sunt `min_spiffs.csv`: două partiții de aplicație de 1,9 MB (pentru OTA) și un LittleFS mic pentru configurație. Firmware-ul ocupă ~75% dintr-o partiție de aplicație (include clientul HTTPS pentru actualizarea de pe GitHub).
