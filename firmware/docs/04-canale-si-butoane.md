# 04 – Canale și butoane

[← Interfața web](03-interfata.md) · [README](../README.md) · [Următorul: Home Assistant și MQTT →](05-home-assistant-mqtt.md)

Un **dispozitiv** leagă un canal (CH1…CH4) de unul sau mai multe butoane (IN1…IN8). Fiecare canal poate fi folosit de un singur dispozitiv. Un buton poate comanda mai multe canale (de exemplu „stinge tot” pe IN8 pus pe toate patru).

## Configurația implicită

| Canal | Conector | Buton ▲ (sus) | Buton ▼ (jos) |
|---|---|---|---|
| CH1 | J1 | IN1 | IN2 |
| CH2 | J2 | IN3 | IN4 |
| CH3 | J3 | IN5 | IN6 |
| CH4 | J4 | IN7 | IN8 |

Toate patru sunt dimmere, cu curbă 2.0 și revenire la ultima stare după pana de curent.

## Editorul

![Editor dimmer](img/03-editor-dimmer.png)

| Câmp | Ce înseamnă |
|---|---|
| **Nume** | Apare în interfață și în Home Assistant. |
| **ID** | Folosit în topicurile MQTT și ca `unique_id` în HA. Doar `a-z`, `0-9`, `_`. Se completează singur din nume. **Dacă îl schimbi, HA vede o entitate nouă.** |
| **Tip** | Dimmer sau Comutator (doar on/off). |
| **Canal** | CH1…CH4. Canalele ocupate de alt dispozitiv apar dezactivate. |
| **Butoane** | Alegi din listă sau apeși **Învață** și apoși butonul fizic: firmware-ul îl recunoaște singur. Până la 8 pe listă (mai multe = comandă din mai multe locuri). |
| **Revine la ultima stare** | După o pană de curent, canalul revine aprins/stins și la luminozitatea de dinainte. Starea se salvează la 3 s după ultima schimbare. |

## Dimmer cu două butoane (sus / jos)

| Acțiune | Rezultat |
|---|---|
| Apăsare scurtă pe **oricare** buton | Aprinde / stinge. Se aprinde la ultima luminozitate. |
| Ții apăsat **▲** | Crește luminozitatea în trepte până la 100%. Dacă era stins, pornește de la treapta minimă și urcă. |
| Ții apăsat **▼** | Scade luminozitatea până la treapta minimă. **Nu stinge** canalul. |
| Ții apăsat ▼ cu canalul stins | Nu face nimic. |

## Dimmer cu un singur buton

Lași lista „Butoane jos” goală.

| Acțiune | Rezultat |
|---|---|
| Apăsare scurtă | Aprinde / stinge. |
| Apăsare lungă | Dimează, **alternând direcția** la fiecare apăsare lungă: dacă data trecută a urcat, acum coboară. La 100% coboară mereu, la minim urcă mereu. Stins: aprinde de la minim și urcă. |

## Setările de dimming

| Setare | Implicit | Ce face |
|---|---|---|
| **Pas dim (%)** | 5 | Cât se schimbă luminozitatea la fiecare treaptă. Treapta minimă a canalului e egală cu pasul. |
| **Interval pas (ms)** | 100 | Timpul dintre trepte cât ții apăsat. 5% la 100 ms = de la minim la maxim în ~2 s. |
| **Apăsare lungă după (ms)** | 400 | Sub acest timp apăsarea e scurtă (on/off), peste e lungă (dim). |
| **Ieșire minimă (%)** | 0 | PWM-ul la 1% luminozitate. Ridică-l (2–5%) dacă banda pâlpâie sau nu aprinde la luminozitate mică. |
| **Ieșire maximă (%)** | 100 | PWM-ul la 100%. Coboară-l ca să limitezi curentul sau căldura benzii. |
| **Tranziție (ms)** | 1000 | Aprinderea, stingerea și schimbarea luminozității din HA sau din interfață se fac lin, în timpul ăsta (pentru 0 → 100%; o schimbare mai mică durează proporțional mai puțin). 0 = instant. Comutatoarele on/off nu au tranziție. |
| **Curbă (gamma)** | 2.0 | Ochiul vede luminozitatea neliniar. Cu 2.0, pașii par egali pe toată plaja. 1.0 = liniar (jumătate din slider = jumătate din PWM, dar pare aproape la fel de luminos ca maximul). |

Formula: `PWM = min + (max − min) × luminozitate^gamma` (canal aprins), `PWM = 0` (stins).

## Comutator (on/off)

Pentru canale unde nu vrei dimming (o bandă fără sens să fie dimată, un ventilator 12 V mic, o electrovalvă). PWM-ul e 0% sau 100%.

| Tip întrerupător | Comportament |
|---|---|
| **Buton cu revenire** | Fiecare apăsare comută. |
| **Întrerupător clasic** | Fiecare schimbare de poziție comută (merge și cu mai multe întrerupătoare, ca la scară). |
| **Urmărește intrarea** | Canalul e aprins cât timp intrarea e activă (oricare din listă). |

În Home Assistant comutatorul poate apărea ca **lumină** sau ca **switch**.

## Cablarea butoanelor

Butoanele se leagă pe **J11** între intrare și **GND** (pozițiile 9–10, comune). Intrările au pull-up de 10 kΩ pe placă, deci butonul apăsat = intrare la GND = activă. Merg butoane cu revenire obișnuite, de perete. **Nu pune tensiune** pe intrări: sunt direct pe pinii MCP23017, la 3,3 V.

| J11 poziție | Intrare | MCP23017 |
|---|---|---|
| 1 | IN1 | GPA0 |
| 2 | IN2 | GPA1 |
| 3 | IN3 | GPA2 |
| 4 | IN4 | GPA3 |
| 5 | IN5 | GPB0 |
| 6 | IN6 | GPB1 |
| 7 | IN7 | GPB2 |
| 8 | IN8 | GPB3 |
| 9, 10 | GND comun | – |

Fiecare poziție are două găuri (x.1 și x.2) legate împreună, ca să poți duce două fire pe aceeași intrare. Intrările sunt filtrate 30 ms (anti-bounce).

> Pentru cabluri lungi spre butoane (zeci de metri), folosește cablu torsadat cu GND alături și ține-le departe de cablurile de 230 V.
