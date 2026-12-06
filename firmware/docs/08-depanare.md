# 08 – Depanare

[← Release](07-release.md) · [README](../README.md)

## Programare și pornire

| Problemă | Ce verifici |
|---|---|
| Placa nu apare ca port COM | Cablu USB-C de date, nu doar de încărcare. Intră manual în programare: ține **BOOT** (S2), apasă **RESET** (S1), eliberează BOOT. |
| `pio device monitor` nu arată nimic după upload | Apasă **RESET**. Portul USB nativ dispare la repornire; monitorul se reconectează după câteva secunde. |
| Log-ul arată `MCP23017 … LIPSĂ` | Expanderul nu răspunde pe I²C. Verifică lipiturile la U1 și la rezistențele de pull-up R12/R13. Canalele merg în continuare din interfață și HA. |
| Placa repornește în buclă | Pune firmware-ul din nou cu `-factory.bin` la `0x0` (varianta A din [Instalare](01-instalare.md)). Dacă persistă, uită-te în log după `Guru Meditation`. |

## Rețea

| Problemă | Ce verifici |
|---|---|
| Nu găsesc AP-ul `LedDimmer-XXXX` | LED-ul de stare trebuie să clipească rar. Dacă clipește repede, placa are o rețea salvată: așteaptă 60 s (pornește AP-ul de rezervă) sau ține **BOOT** 10 s. |
| `leddimmer.local` nu se deschide | mDNS nu merge pe toate telefoanele și rețelele. Folosește IP-ul din router sau din **bara de sus** a interfeței. |
| Semnal slab, deconectări, comenzi din HA care ajung cu întârziere | Uită-te la **Semnal WiFi** în HA: sub −75 dBm e la limită. Firmware-ul emite deja la puterea maximă (20 dBm) și fără economie de energie pe WiFi, la fel ca LedController_V2; în **Sistem → Hardware** apare „WiFi 20.0 dBm TX, fără economie energie”. Antena modulului (capătul fără ecran metalic) nu trebuie acoperită de metal; o carcasă metalică sau o doză în perete de beton scad mult semnalul. |
| Am uitat parola interfeței | Ține **BOOT** 10 s: în modul AP interfața nu cere parolă. Schimbă sau șterge parola din **Sistem**. |

## Home Assistant

| Problemă | Ce verifici |
|---|---|
| Placa nu apare în HA | Bara de sus trebuie să arate **MQTT conectat**. Integrarea MQTT din HA trebuie să aibă discovery activat, cu prefixul `homeassistant` (sau cel din tabul MQTT). |
| „MQTT deconectat” | Adresa broker-ului, portul, utilizatorul și parola. Broker-ul trebuie să fie accesibil din rețeaua plăcii (atenție la VLAN-uri / rețele IoT separate). |
| Entități duplicate după schimbarea ID-ului | Schimbarea ID-ului creează o entitate nouă. Cea veche e ștearsă automat la următoarea conectare; dacă rămâne, șterge-o manual din HA. |
| Două plăci se „bat” între ele | Au același prefix MQTT. Dă fiecăreia alt prefix în tabul MQTT. |

## Lumini

| Problemă | Ce verifici |
|---|---|
| Butonul nu face nimic | În tabul **Stare**, la **Butoane**: intrarea se aprinde galben când apeși? Dacă nu, e cablajul (butonul trebuie să lege intrarea la GND, J11 pozițiile 9–10). Dacă da, verifică în **Dispozitive** că intrarea e pusă pe canalul corect. |
| Lumina se aprinde/stinge singură | Fir lung de buton care culege zgomot: cablu torsadat cu GND, departe de 230 V. |
| Banda pâlpâie la luminozitate mică | Ridică **Ieșire minimă** la 2–5%. |
| Banda „cântă” | Schimbă **Frecvența PWM** în **Sistem** (ex. 2000–4000 Hz). |
| Pași inegali de luminozitate | Curba (gamma): 2.0 e potrivită pentru majoritatea benzilor; urc-o la 2.2–2.5 dacă jumătatea de jos pare tot prea luminoasă. |
| MOSFET-ul se încălzește tare | IRLR7843 duce ~4 A/canal continuu fără radiator. Peste asta, împarte banda pe mai multe canale. Frecvențele PWM mari cresc și ele încălzirea. |
| După pana de curent canalul nu revine | Bifează **Revine la ultima stare** în editor. Starea se salvează la 3 s după ultima schimbare. |
