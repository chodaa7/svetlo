# Svetlo

Servo motor koji pali i gasi običan zidni prekidač. Komande stižu IR daljinskim (bez računara i telefona), sa telefona ili računara preko Bluetooth-a (BLE), a sa telefona i sa bilo kog mesta preko Tailscale-a.

```
IR daljinski ─────────────────────────────────────IR──▶ Arduino Nano ──▶ servo ──▶ prekidač
telefon (aplikacija) ──Tailscale/HTTPS──▶ računar ──BLE──▶ BT05 ──▶ Arduino Nano
telefon (BLE terminal) ─────────────────────────BLE──▶ BT05 ──▶ Arduino Nano
```

## Hardver

| Deo | Napomena |
|---|---|
| Arduino Nano (klon, CH340) | stari bootloader: `arduino:avr:nano:cpu=atmega328old` |
| BT05 BLE modul | samo BLE (ne HC-05), 9600 baud, PIN `123456` |
| Servo 360° (kontinualni) | brzina/smer, ne ugao — vidi [Ograničenja](#ograničenja) |
| IR prijemnik VS1838B + „Car MP3” daljinski | paljenje bez računara i telefona |

### Povezivanje

| Od | Do |
|---|---|
| BT05 TXD (zelena) | Nano **D10** |
| BT05 RXD (plava) | Nano **D11** |
| BT05 VCC / GND | Nano 5V / GND |
| Servo signal (narandžasta) | Nano **D9** |
| Servo + (crvena) / − (braon) | Nano 5V / GND |
| IR prijemnik OUT / GND / VCC | Nano **D4** / **D3** / **D2** (napaja ga kod, 5V i GND su zauzeti) |

BT05 RXD radi na 3.3V; preporuka je delitelj napona na liniji D11 → RXD (1kΩ od D11 do RXD, 2kΩ od RXD do GND).

## Fajlovi

| Fajl | Šta radi |
|---|---|
| `servo_bt/servo_bt.ino` | glavni sketch na Nanu: prima komande sa BT05 i IR daljinskog i pomera servo |
| `prekidac` | komanda za računar: šalje jednu komandu BT05-u preko BLE (BlueZ D-Bus) |
| `prekidac_server.py` | web strana sa dugmićima (Upali/Ugasi/korekcija), poziva `prekidac` |
| `prekidac.service` | systemd user servis koji drži server upaljenim |
| `icon-192.png`, `icon-512.png` | ikonice za instalaciju kao aplikacija (PWA) |
| `bt_test/`, `bt_bridge/`, `bt_listen/`, `servo_sweep/`, `ir_test/` | pomoćni sketch-evi za dijagnostiku (BT ping, AT komande, test servoa, traženje pinova IR prijemnika) |

## Komande

Šalju se kao jedan znak (sa telefona, iz `prekidac` ili sa web strane):

| Znak | Akcija |
|---|---|
| `1` | na stranu 1 (upali) |
| `2` | na stranu 2 (ugasi) |
| `0` | sredina |
| `a` / `b` | mala ručna korekcija kad servo odluta |
| `w` / `s` | korak ±5° (do restarta Nana) |
| `]` / `[` | fino podešavanje brzine smera 1 (do restarta) |
| `+` / `-` | fino podešavanje brzine smera 2 (do restarta) |

Na daljinskom: **1** = upali, **2** = ugasi, **0** = sredina, **VOL−** / **VOL+** = korekcija `a` / `b`.

Servo na početku pretpostavlja da stoji na strani `2` (na prekidaču), pa prvi `1` ide odmah na drugu stranu.

## Postavljanje

### 1. Arduino

```bash
arduino-cli lib install Servo IRremote
arduino-cli compile --upload -p /dev/ttyUSB0 --fqbn arduino:avr:nano:cpu=atmega328old servo_bt
```

(Sa Flatpak Arduino IDE-om CLI je u `flatpak run --command=/app/arduino-ide/resources/app/lib/backend/resources/arduino-cli cc.arduino.IDE2`.)

### 2. Računar (Linux, BlueZ)

Potrebno: `python3`, `python3-dbus`. MAC adresu svog BT05 modula upiši u `~/.config/prekidac/mac` (van repoa):

```bash
mkdir -p ~/.config/prekidac && echo "AA:BB:CC:DD:EE:FF" > ~/.config/prekidac/mac
ln -s "$PWD/prekidac" ~/.local/bin/prekidac
prekidac 1
```

Veza ostaje otvorena između komandi, pa su sve posle prve trenutne. Dok je računar povezan, telefon ne može direktno na BT05 (modul prima jednu vezu):

```bash
bluetoothctl disconnect <MAC>
```

### 3. Aplikacija na telefonu (Tailscale)

```bash
cp prekidac.service ~/.config/systemd/user/   # prilagodi putanju u ExecStart (%h = kucni folder)
systemctl --user enable --now prekidac.service
sudo tailscale set --operator=$USER            # jednom
tailscale serve --bg http://127.0.0.1:8780
```

Server sluša samo na `127.0.0.1:8780`; `tailscale serve` ga daje telefonima u tvojoj Tailscale mreži preko HTTPS-a (`https://<racunar>.<tailnet>.ts.net`). Nije dostupno sa interneta.

Svaka komanda traži token (`X-Token`), da prekidač ne bi mogao da pokrene svaki uređaj u Tailscale mreži. Servis ga pravi pri prvom pokretanju u `~/.config/prekidac_token` (chmod 600, van repoa). Prebaci ga na telefon preko Taildrop-a ili ručno (bez QR koda); stranica ga pita pri prvom pritisku i pamti. Pogrešan token se briše i pita ponovo.

Na telefonu: uključi Tailscale, otvori link, pa **Instaliraj aplikaciju** (Chrome) ili **Dodaj na početni ekran** (Safari).

> Xiaomi: Chrome-u treba dozvola **Prečice na početnom ekranu** (Podešavanja → Aplikacije → Chrome → Druge dozvole).

## Ograničenja

- **Servo od 360° ne zna gde se nalazi.** Ugao se pogađa vremenom okretanja, pa posle više pritisaka malo odluta — ispravlja se sa `a` / `b`. Obični servo od 180° (SG90 / MG90S) bi išao tačno na isti ugao svaki put.
- **Smer BT05 → telefon ne radi** na ovom klonu (BLE notify ne stiže); za prekidač nije potreban.
- Računar mora biti uključen i prijavljen da bi aplikacija na telefonu radila. Bez računara rade IR daljinski i direktna BLE veza sa telefona (samo u dometu).
- IR prijemnik se napaja sa D2/D3 (kod ih drži na 5V/GND), jer su pravi 5V i GND pinovi zauzeti; to je u redu samo za male potrošače (~1.5 mA), ne za servo ili modul.
- Servo sa 5V pina Nana može da „zaglavi“ zbog slabe struje — posebno napajanje 5V (sa zajedničkim GND) to rešava.
