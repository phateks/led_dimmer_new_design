# 01 – Instalare

[← Înapoi la README](../README.md) · [Următorul: Prima pornire →](02-prima-pornire.md)

Ai trei variante de a pune firmware-ul pe placă:

| Variantă | Când | Ce îți trebuie |
|---|---|---|
| [A. Din release (fără compilare)](#a-din-release-fără-compilare) | Placă nouă, vrei doar să meargă | Un browser (Chrome/Edge) și cablu USB-C |
| [B. Compilezi și încarci cu PlatformIO](#b-compilezi-și-încarci-cu-platformio) | Modifici codul | VS Code + PlatformIO |
| [C. Actualizare prin rețea (OTA)](#c-actualizare-prin-rețea-ota) | Placa are deja firmware-ul și e în rețea | Browser sau PlatformIO |

Configurația (rețea, MQTT, canale) se păstrează la orice actualizare. E salvată separat, în memoria plăcii.

---

## A. Din release (fără compilare)

1. Pe GitHub, la **Releases**, deschide ultimul **Firmware x.y.z** și descarcă `led_dimmer-x.y.z-factory.bin`.
2. Conectează placa prin **USB-C**. Pentru programare nu e nevoie de alimentarea de 12/24 V: USB-ul alimentează partea de 3,3 V.
3. Deschide <https://espressif.github.io/esptool-js/> în Chrome sau Edge și apasă **Connect**. Alege portul plăcii („USB JTAG/serial debug unit”).
4. La **Flash Address** pune `0x0`, alege fișierul `-factory.bin`, apoi **Program**.
5. La final apasă **RESET** (S1) pe placă.

Dacă placa nu apare ca port sau conectarea eșuează, intră manual în modul de programare: ține apăsat **BOOT** (S2), apasă și eliberează **RESET** (S1), apoi eliberează BOOT.

Din linia de comandă, același lucru:

```bash
esptool --chip esp32c3 write-flash 0x0 led_dimmer-x.y.z-factory.bin
```

> Fișierul `-factory.bin` conține bootloader-ul, tabelul de partiții și aplicația. Se scrie **doar** la `0x0`. Fișierul fără `-factory` e numai aplicația: e pentru actualizări (varianta C).

---

## B. Compilezi și încarci cu PlatformIO

### Ce îți trebuie

- **VS Code** cu extensia **PlatformIO**.
- Cablu USB-C.

Platforma e **pioarduino 55.03.35** (Arduino-ESP32 3.3.5), aceeași ca la House Master. E fixată în `platformio.ini`. La prima compilare platforma, compilatorul și bibliotecile se descarcă singure (câteva sute de MB, 5–10 minute).

### Mediile din `platformio.ini`

| Mediu | Ce face la upload |
|---|---|
| `led_dimmer` | Încarcă prin **USB-C** |
| `led_dimmer_ota` | Trimite firmware-ul **prin rețea**, la `http://leddimmer.local/update` |

Codul compilat e același în ambele. Diferă doar felul în care ajunge pe placă. Un `pio run` fără `-e` compilează **ambele** medii. Ca să lucrezi doar cu unul, alege-l din bara de jos a VS Code („env:…”) sau dă-l explicit cu `-e`.

### Compilare și prima încărcare

Din terminalul VS Code, în folderul `firmware/`:

```bash
pio run -e led_dimmer -t upload
pio device monitor
```

Dacă `pio` nu e recunoscut în PowerShell:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e led_dimmer -t upload
```

La fiecare compilare, `scripts/embed_web.py` comprimă `web/index.html` în `src/web_index.h`. Interfața ajunge astfel în firmware fără pași separați. `src/web_index.h` e generat, nu se pune în git.

În log apare:

```
[sys] LED Dimmer 1.0.0
[cfg] no config, using defaults (4 dimmers, IN1/IN2 -> CH1 ...)
[hw] 0x20 MCP23017 butoane IN1-8         OK
[hw] PWM 1000 Hz, 13 bit
[net] setup AP 'LedDimmer-91C4' started (pass 'leddimmer') -> http://192.168.4.1
```

`LIPSĂ` la MCP23017 înseamnă că expanderul de butoane nu răspunde pe I²C. Canalele merg în continuare din interfață și din Home Assistant. Placa reîncearcă expanderul la fiecare 5 secunde.

> Serialul merge prin USB-ul nativ al ESP32-C3. Dacă placa repornește, portul COM dispare câteva secunde și monitorul se reconectează singur.

---

## C. Actualizare prin rețea (OTA)

1. **Direct de pe GitHub (cel mai simplu):** interfața plăcii → **Sistem → Actualizare firmware** → **Caută actualizare**. Dacă există un release mai nou, apare cu lista de modificări și butonul **Actualizează la x.y.z**. Placa descarcă singură `led_dimmer-x.y.z.bin` prin HTTPS, verifică amprenta SHA-256 publicată de GitHub, îl scrie și repornește. Dacă descărcarea se întrerupe sau amprenta nu se potrivește, rămâne firmware-ul vechi. Luminile și butoanele merg în timpul descărcării. Cu **Reinstalează** pui din nou ultimul release (și peste o compilare locală `-local`). Placa trebuie să aibă acces la internet.

   ![Actualizare de pe GitHub](img/07-actualizare.png)

2. **Din browser, manual:** aceeași secțiune → **Încarcă manual un fișier .bin** → `led_dimmer-x.y.z.bin` din release (nu cel `-factory`) sau `.pio/build/led_dimmer/firmware.bin` din compilarea ta. Placa repornește singură după încărcare.
3. **Din PlatformIO:**
   ```bash
   pio run -e led_dimmer_ota -t upload
   ```
   Dacă `leddimmer.local` nu se rezolvă pe PC, ai schimbat numele plăcii sau ai pus parolă pe interfață, modifică `upload_command` în `platformio.ini`: pune IP-ul plăcii și adaugă `-u admin:PAROLA`. Nu da commit cu parola în fișier.

---

## Teste pe PC

Logica de dimming și validarea configurației se testează fără placă:

```bash
g++ -std=c++17 -I src -I .pio/libdeps/led_dimmer/ArduinoJson/src test/host/test_main.cpp \
    src/logic.cpp src/hw_map.cpp src/config_json.cpp -o ldtest
./ldtest
```

Calea spre ArduinoJson există după prima compilare cu PlatformIO. Aceleași teste rulează automat la fiecare release (vezi [07 – Release](07-release.md)).
