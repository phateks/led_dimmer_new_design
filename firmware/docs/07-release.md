# 07 – Release

[← Hardware](06-hardware.md) · [README](../README.md) · [Următorul: Depanare →](08-depanare.md)

Release-urile se fac automat cu GitHub Actions (`.github/workflows/firmware-release.yml`, în rădăcina repo-ului).

## Cum faci un release

1. Commit și push la modificări pe `main`.
2. Pui un tag care începe cu `fw-v` și îl trimiți:
   ```bash
   git pull
   git tag fw-v1.0.1
   git push origin fw-v1.0.1
   ```
3. În tabul **Actions** apare rularea **Firmware release** (~6 minute). Ea:
   1. ia versiunea din tag (`fw-v1.0.1` → `1.0.1`) și o scrie în `FW_VERSION`;
   2. rulează testele de pe PC;
   3. compilează `led_dimmer`;
   4. construiește imaginea completă (`-factory.bin`);
   5. publică release-ul **Firmware 1.0.1**.

Dacă testele sau compilarea pică, nu se publică nimic.

Din site merge la fel: **Releases → Draft a new release**, la „Choose a tag” scrii `fw-v1.0.1`, alegi **Create new tag on publish** pe `main` și publici. Workflow-ul atașează fișierele după câteva minute.

## Ce conține un release

| Fișier | Pentru |
|---|---|
| `led_dimmer-1.0.1.bin` | Actualizare: **Sistem → Actualizare firmware** sau OTA |
| `led_dimmer-1.0.1-factory.bin` | Placă nouă, prin USB-C, la adresa `0x0` |
| `SHA256SUMS.txt` | Sumele de control |

Textul release-ului are două părți:

- **### Modificări**: mesajele commit-urilor tale (titlu + descriere) de la release-ul `fw-v*` anterior, doar cele care ating `firmware/` sau workflow-ul. Liniile automate (`Co-Authored-By`, `Claude-Session`) sunt scoase. Asta e și lista pe care o arată placa la **Caută actualizare**, așa că merită descrieri clare în commit-uri.
- **### Instalare**: instrucțiunile pentru placă existentă (actualizare) și placă nouă (`-factory.bin`).

Placa găsește singură release-ul nou: caută pe `https://api.github.com/repos/phateks/led_dimmer_new_design/releases/latest` fișierul `led_dimmer-<versiune>.bin`. Pentru asta repo-ul trebuie să rămână **public**. Un release marcat „pre-release” sau „draft” nu e văzut de plăci.

## Versiunea

Versiunea afișată în interfață și în Home Assistant vine din tag. Nu trebuie schimbată de mână în `src/app.h`. Valoarea de acolo apare doar în compilările locale.

Folosește [versiuni semantice](https://semver.org/lang/ro/):

| Schimbare | Exemplu |
|---|---|
| Reparație, fără schimbări de configurație | `1.0.0` → `1.0.1` |
| Funcție nouă, configurația veche merge în continuare | `1.0.1` → `1.1.0` |
| Configurația veche trebuie refăcută sau topicurile MQTT se schimbă | `1.1.0` → `2.0.0` |

Prefixul `fw-` ține tag-urile de firmware separate de cele de hardware (ex. `4ch_dimmer`, release-ul PCB-ului).

## Compilare de probă, fără release

**Actions → Firmware release → Run workflow** pe `main`. Compilează și rulează testele, dar nu publică nimic. Fișierele `.bin` rămân atașate la rulare, ca artifact (versiunea apare ca `1.0.0-dev+<commit>`).

## Dacă un release a ieșit greșit

Șterge release-ul și tag-ul din GitHub (**Releases → … → Delete**, apoi **Tags → … → Delete**), repară, și pune din nou tag-ul. Mai simplu e să publici direct versiunea următoare.
