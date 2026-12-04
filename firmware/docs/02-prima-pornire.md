# 02 – Prima pornire

[← Instalare](01-instalare.md) · [README](../README.md) · [Următorul: Interfața web →](03-interfata.md)

## 1. AP-ul de configurare

La prima pornire placa nu știe nicio rețea. Pornește un punct de acces propriu:

| | |
|---|---|
| Rețea WiFi | `LedDimmer-XXXX` (ultimele 4 cifre din MAC) |
| Parolă | `leddimmer` |
| Adresă | `http://192.168.4.1` |

Telefonul sau laptopul deschide de obicei interfața singur (captive portal). Dacă nu, intră manual la adresa de mai sus. LED-ul de stare **clipește rar** (o dată pe secundă) cât timp placa e în modul ăsta.

![Prima pornire](img/00-prima-pornire.png)

> **Butoanele merg de la început.** Logica de dimming rulează pe placă și nu depinde de rețea. Implicit: IN1 ▲ / IN2 ▼ → CH1, IN3 / IN4 → CH2, IN5 / IN6 → CH3, IN7 / IN8 → CH4.

## 2. Rețeaua WiFi

În tabul **Rețea**:

1. Apasă **Caută rețele** și alege rețeaua, sau scrie SSID-ul de mână.
2. Pune parola WiFi.
3. **Adresare**: DHCP, sau IP fix (IP, gateway, mască și opțional DNS; dacă lipsește DNS-ul, se folosește gateway-ul).
4. **Nume în rețea**: implicit `leddimmer`, adică `http://leddimmer.local`. Dacă ai mai multe plăci, dă fiecăreia alt nume (`dimmer-living`, `dimmer-baie`…).
5. **Salvează rețeaua** și confirmă repornirea.

Placa repornește și intră în rețea. AP-ul dispare. Reconectează-te la rețeaua ta și deschide `http://leddimmer.local`, sau IP-ul plăcii din router.

![Tabul Rețea](img/04-retea.png)

## 3. MQTT / Home Assistant

În tabul **MQTT**: activează, pune adresa broker-ului (de obicei IP-ul Home Assistant, cu add-on-ul Mosquitto), utilizatorul și parola, apoi **Salvează MQTT**. Nu e nevoie de repornire.

Placa apare singură în Home Assistant, în **Setări → Dispozitive → MQTT**. Detalii în [05 – Home Assistant și MQTT](05-home-assistant-mqtt.md).

## 4. Parolă pe interfață (opțional)

În **Sistem → Parolă interfață**. Utilizatorul e `admin`. Parola se cere la interfață, la API și la actualizarea firmware-ului. În modul AP de configurare interfața e deschisă, ca să nu rămâi blocat dacă uiți parola.

## Ce se întâmplă când pică rețeaua

| Situație | Ce face placa |
|---|---|
| WiFi-ul lipsește 60 s | Pornește AP-ul `LedDimmer-XXXX`, ca să poți schimba setările. Încearcă în continuare WiFi-ul la fiecare 2 minute, cât timp nu e nimeni conectat la AP. |
| WiFi-ul revine | Se reconectează. AP-ul se oprește singur după 30 s, dacă nu e nimeni conectat la el. |
| Broker-ul MQTT nu răspunde | Reîncearcă la fiecare 5 s. Butoanele și interfața merg normal. |

În toate cazurile butoanele locale comandă canalele fără întrerupere.

## Revenire în modul de configurare

- Ține apăsat **BOOT** (S2) **10 secunde**, cu placa pornită. LED-ul de stare se stinge cât ții apăsat, apoi pâlpâie repede: poți elibera. Placa repornește în AP.
- Sau din interfață: **Sistem → Mod configurare (AP)**.

În modul ăsta setările existente rămân. Dacă salvezi o rețea, placa repornește și se conectează la ea.

## Resetare din fabrică

**Sistem → Resetare din fabrică** șterge toată configurația: rețea, MQTT, parolă, canale. Placa repornește în AP, cu cele 4 dimmere implicite.
