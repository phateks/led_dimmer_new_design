# 05 – Home Assistant și MQTT

[← Canale și butoane](04-canale-si-butoane.md) · [README](../README.md) · [Următorul: Hardware →](06-hardware.md)

## Ce apare în Home Assistant

Cu MQTT activat, placa se înregistrează singură (MQTT discovery) ca un singur device, cu numele din **Sistem → Nume placă**:

| Entitate | Tip | Note |
|---|---|---|
| Fiecare dimmer | `light` | Luminozitate 0–255, on/off. |
| Fiecare comutator | `light` sau `switch` | După alegerea din editor. |
| IP | `sensor` (diagnostic) | |
| Uptime | `sensor` (diagnostic) | secunde |
| Semnal WiFi | `sensor` (diagnostic) | dBm |
| Expander butoane | `sensor` (diagnostic) | `OK` / `lipsă` |
| Restart | `button` (configurare) | Repornește placa. |

Pe pagina device-ului, **Vizitează** deschide direct interfața web a plăcii.

Fiecare lumină are și atributele `output` (canalul, ex. `CH1`) și `inputs` (butoanele legate), ca să știi din HA ce fir e unde.

Când ștergi sau redenumești (ID nou) un dispozitiv, entitatea veche e scoasă automat din HA.

## Topicuri

Prefixul implicit e `leddimmer` (se schimbă din tabul MQTT). Dacă ai mai multe plăci, dă fiecăreia alt prefix.

| Topic | Direcție | Conținut |
|---|---|---|
| `leddimmer/status` | placă → | `online` / `offline` (retained; `offline` vine și ca last will dacă placa dispare) |
| `leddimmer/<id>/state` | placă → | `{"state":"ON","color_mode":"brightness","brightness":184}` (retained) |
| `leddimmer/<id>/set` | → placă | vezi mai jos |
| `leddimmer/<id>/attr` | placă → | `{"output":"CH1","inputs":["IN1","IN2"]}` |
| `leddimmer/diag` | placă → | `{"ip":"…","up":93784,"rssi":-58,"chips":"OK","heap":181240}`, la fiecare minut |
| `leddimmer/cmd` | → placă | `restart` |

Pentru un comutator expus ca `switch`, `state` e simplu `ON` / `OFF`.

### Comenzi pe `leddimmer/<id>/set`

| Mesaj | Efect |
|---|---|
| `{"state":"ON"}` | Aprinde la ultima luminozitate |
| `{"state":"ON","brightness":128}` | Aprinde la ~50% |
| `{"brightness":64}` | Setează luminozitatea și aprinde |
| `{"state":"OFF"}` | Stinge (luminozitatea se ține minte) |
| `ON` / `OFF` / `TOGGLE` | Text simplu, merge și pentru dimmere |

Exemplu din linia de comandă:

```bash
mosquitto_pub -h 192.168.0.197 -u mqtt -P parola -t leddimmer/canal_1/set -m '{"state":"ON","brightness":200}'
```

## Când HA repornește

Placa ascultă `homeassistant/status`. Când HA anunță `online`, placa retrimite discovery și stările, deci entitățile apar imediat după repornirea HA, fără să repornești placa.

## Automatizări

Butoanele de pe placă nu sunt expuse ca entități separate: comandă canalele local, iar HA vede schimbarea pe lumină. Dacă vrei o automatizare pe „cineva a aprins lumina din perete”, folosește trigger-ul de stare pe entitatea `light`.
