# 03 – Interfața web

[← Prima pornire](02-prima-pornire.md) · [README](../README.md) · [Următorul: Canale și butoane →](04-canale-si-butoane.md)

Interfața e servită de placă la `http://leddimmer.local` (sau IP-ul ei). E aceeași interfață ca la House Master, fără tab-urile pe care placa nu le folosește (Modbus, senzori). Se actualizează live prin WebSocket: butoanele apăsate, nivelul canalelor și starea rețelei apar fără refresh.

## Bara de sus

| Indicator | Ce arată |
|---|---|
| **WiFi -58 dBm · 192.168.0.143** | Semnalul și adresa. Galben = mod configurare, roșu = fără rețea. |
| **MQTT conectat** | Starea legăturii cu broker-ul: conectat / deconectat / dezactivat / fără rețea. |
| **hardware OK** | Expanderul de butoane răspunde. Roșu = MCP23017 lipsă. |
| **live** | Legătura WebSocket cu placa. „offline” = interfața nu mai primește date; se reconectează singură. |

## Stare

![Tabul Stare](img/01-stare.png)

- **Dispozitive**: un card pe canal, cu comutator on/off și slider de luminozitate. Comenzile merg direct pe placă, exact ca din Home Assistant.
- **Butoane**: IN1…IN8. Galben = butonul e apăsat **acum**. Sub fiecare apare canalul care îl folosește. E cel mai rapid mod de a verifica firele: apeși butonul din perete și vezi care intrare se aprinde.
- **Canale**: CH1…CH4 cu procentul de PWM trimis **acum** pe MOSFET (după curbă și limite, deci nu e identic cu luminozitatea din slider). Un canal liber, nefolosit de niciun dispozitiv, poate fi testat cu click: îi dai o valoare temporară.

Pe telefon, interfața se așază pe o coloană:

<img src="img/01-stare-telefon.png" width="300" alt="Stare pe telefon">

## Dispozitive

![Tabul Dispozitive](img/02-dispozitive.png)

Lista canalelor configurate: nume, tip, canal, butoane. **Editează** deschide editorul (vezi [04 – Canale și butoane](04-canale-si-butoane.md)), **✕** șterge.

Modificările de aici **nu se aplică imediat**. Jos apare bara galbenă „Ai modificări nesalvate”, cu **Salvează pe placă** și **Renunță**. Așa poți rearanja mai multe canale și le aplici dintr-o dată. Configurația e verificată pe placă la salvare; dacă ceva nu e în regulă (un canal folosit de două ori, aceeași intrare și sus și jos), apare eroarea și nu se salvează nimic.

## Rețea

WiFi, DHCP sau IP fix, numele mDNS. Vezi [02 – Prima pornire](02-prima-pornire.md).

## MQTT

![Tabul MQTT](img/05-mqtt.png)

Broker, port, utilizator, parolă, prefixul topicurilor (implicit `leddimmer`) și prefixul de discovery Home Assistant (implicit `homeassistant`). Parolele nu sunt afișate niciodată: „(setată)” înseamnă că există una, iar un câmp gol la salvare o păstrează.

## Sistem

![Tabul Sistem](img/06-sistem.png)

| Secțiune | Ce face |
|---|---|
| **General** | Numele plăcii (apare în Home Assistant), parola interfeței, frecvența PWM. |
| **Hardware** | Starea expanderului MCP23017, frecvența și rezoluția PWM în uz, versiune firmware, MAC, uptime, RAM. |
| **Backup / restaurare** | Descarcă toată configurația ca JSON, fără parole. La restaurare, parolele existente pe placă se păstrează. |
| **Actualizare firmware** | Versiunea instalată și ultima de pe GitHub. **Caută actualizare** → **Actualizează la x.y.z** instalează direct din release, cu verificare SHA-256. Sub **Încarcă manual un fișier .bin** poți pune un `.bin` de pe PC (vezi [01 – Instalare](01-instalare.md#c-actualizare-prin-rețea-ota)). |
| **Repornire** | Repornire simplă, repornire în modul AP, resetare din fabrică. |

### Frecvența PWM

Implicit **1000 Hz**, la 13 biți (8192 de trepte). Rezoluția e limitată la 13 biți intenționat: la 14 biți canalul s-ar stinge la 100% (la fel ca la LedController_V2). Intervalul permis e 100 – 20000 Hz. Rezoluția scade automat la frecvențe mari: 11 biți la 20 kHz, tot fin pentru LED-uri.

- **Banda „cântă”** (un fluierat slab, de la sursa de alimentare sau de la bandă): urcă frecvența (2000–4000 Hz) sau coboar-o sub pragul de auz.
- **Camera telefonului vede dungi** pe benzi filmate: urcă frecvența.
- MOSFET-urile sunt comandate direct de la 3,3 V, fără driver de gate. Peste câțiva kHz pierderile de comutație cresc, așa că nu urca frecvența mai mult decât e nevoie.

Schimbarea se aplică imediat, fără repornire.
