# 4Channel LED Controller (ESP32-C3)

Placă de dimming pentru benzi LED de 12 / 24 V: 4 canale PWM cu MOSFET-uri low-side, 8 intrări pentru butoane de perete, WiFi, integrare cu Home Assistant.

<table>
	<tr>
		<td><img src="Images/pcb.png" alt="PCB Top" width="420" /></td>
		<td><img src="firmware/docs/img/01-stare-telefon.png" alt="Interfața web" width="220" /></td>
	</tr>
</table>

## Pe scurt

| | |
|---|---|
| Microcontroler | ESP32-C3-WROOM-02-N4 (WiFi, 4 MB flash), USB-C nativ pentru programare |
| Alimentare | 12 sau 24 V DC pe **J7**; buck L6983 la 3,3 V. Prin USB-C se alimentează doar partea de 3,3 V (pentru programare). |
| Canale | 4 × IRLR7843 low-side pe **J1…J4** (+VCC / − canal), ~4 A pe canal |
| Butoane | 8 intrări pe **J11** (push-in), prin MCP23017; butonul leagă intrarea la GND |
| Firmware | Propriu, cu interfață web și MQTT pentru Home Assistant: **[firmware/](firmware/README.md)** |

## Conectori

| Conector | Rol |
|---|---|
| J7 | Alimentare: pin 1 VCC, pin 2 GND |
| J1 / J2 / J3 / J4 | CH1 / CH2 / CH3 / CH4: pin 1 + bandă (VCC), pin 2 − bandă (MOSFET) |
| J11 | Butoane: pozițiile 1…8 = IN1…IN8, pozițiile 9–10 = GND comun |
| J5 (USB-C) | Programare, log serial, alimentare 3,3 V |
| S1 / S2 | RESET / BOOT |

## Pinii ESP32-C3

| GPIO | Funcție |
|---|---|
| 7 / 6 / 5 / 4 | Gate CH1 / CH2 / CH3 / CH4 (220 Ω serie, 10 kΩ pull-down) |
| 0 / 1 | I²C SDA / SCL → MCP23017 la 0x20 |
| 10 | LED de stare |
| 9 | BOOT |
| 18 / 19 | USB D− / D+ |

Butoanele: IN1…IN4 pe MCP23017 GPA0…GPA3, IN5…IN8 pe GPB0…GPB3. Harta completă: [firmware/docs/06-hardware.md](firmware/docs/06-hardware.md).

## Fișiere

| Cale | Conține |
|---|---|
| `led_dimmer_new_design.kicad_*` | Proiectul KiCad (schemă, PCB) |
| `gerbers/`, `production/` | Fișiere de fabricație, BOM, poziții |
| `Images/` | Randări ale plăcii |
| `firmware/` | Firmware-ul, documentația lui și capturile de ecran ([README](firmware/README.md)) |
| `.github/workflows/` | Release automat de firmware la tag-urile `fw-v*` |

## Release-uri

- `4ch_dimmer`: fișierele de hardware (KiCad).
- `fw-v…`: firmware-ul, cu `.bin` de actualizare și imagine completă pentru o placă nouă ([cum se face](firmware/docs/07-release.md)).
