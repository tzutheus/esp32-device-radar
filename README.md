# 📡 ESP32 Device Radar

A ~$5 ESP32 that shows how many Bluetooth devices and WiFi networks are around you, live on a radar on your phone.

Phones, earbuds, smartwatches, laptops and trackers constantly broadcast Bluetooth signals. This project listens to them and visualizes how busy a place is.

![screenshot](screenshot.png)

## Features

- **Live radar or sonar view** with a big counter and a beep for every new device
- **Color changes** with the crowd: green → yellow → red
- **Brands**: Apple, Samsung, Google, Microsoft, other
- **Distance rings**: near / same room / far (estimated from signal strength)
- **Tracker warning**: AirTag, Samsung SmartTag or Tile nearby for more than 10 minutes
- **Place leaderboard**: save the peak count for each place you visit
- **Share card**: one tap creates a 9:16 image of your result
- **WiFi channel chart**: shows which 2.4 GHz channel is least crowded for your router

No internet needed. The ESP32 hosts its own WiFi and web page.

## What you need

| Part | Price |
|---|---|
| ESP32 dev board (classic ESP32 or ESP32-S3) | ~$3–10 |
| USB cable (matching your board: USB-C or Micro-USB) | ~$2 (or use one you have) |
| **Power for on the go**, pick one: | |
| ↳ Any USB power bank (easiest, plug and go) | ~$10–20 (or use one you have) |
| ↳ *Optional DIY:* 18650 Li-ion battery + charger/boost module (e.g. TP4056 + 5 V boost) | ~$5–10 |

> ⚠️ **ESP32-S2 does not work.** It has no Bluetooth.

> 🔋 The scanner uses roughly 100–200 mA. A 10,000 mAh power bank lasts a full day or more. Some power banks switch off at low current. If yours does, try another one or use the DIY battery option.
>
> ⚡ **If you build the DIY battery version:** Li-ion cells can be dangerous if short-circuited or damaged. Use a protected cell and a charger module with protection, and don't leave it charging unattended.

## Setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. In **Boards Manager**, install **esp32 by Espressif Systems**.
3. Open `esp32-device-radar/esp32-device-radar.ino`.
4. **Change the WiFi password** (`AP_PASS`, at least 8 characters).
5. Select your board (e.g. *ESP32 Dev Module* or *ESP32 Wrover Module*).
6. Set **Tools → Partition Scheme → Huge APP (3MB No OTA)**. Otherwise you'll get "Sketch too big".
7. Click **Upload**.

## Usage

1. Power the ESP32 with USB or a power bank.
2. On your phone, join the WiFi **Scanner**.
3. Open **http://192.168.4.1** in your browser. On iPhone, use Safari and type the full address.
4. Tap **TAP TO START** to enable sound.
5. Use the **☰** menu for sonar view, leaderboard, share card and WiFi channels.

## Troubleshooting

| Problem | Fix |
|---|---|
| `Sketch too big` | Set Partition Scheme to **Huge APP** |
| Upload stuck at `Connecting...` | Hold the **BOOT / IO0** button while uploading |
| `Lost connection` during upload | Set **Tools → Upload Speed → 115200** |
| No COM port | Install the CH340 or CP210x USB driver for your board |
| Page doesn't load | Check you're connected to "Scanner" and turn off mobile data |
| Tracker LED does nothing | The LED pin is `2` by default. Change `LED_PIN` for your board |

## How accurate is it?

- **Device count**: fairly accurate. Some devices change their Bluetooth address for privacy, so the number can be slightly off.
- **Distance**: a rough estimate from signal strength. Pockets, bodies and walls make devices look farther away.
- **Direction on the radar is not real.** It's a visualization. A single ESP32 antenna can't detect where a signal comes from. Use the **sonar view** for an honest, distance-only display.
- **Range**: roughly 10–30 m indoors, more outdoors.
- Only **2.4 GHz** WiFi is visible, no 5 GHz.

## Privacy

This scanner **only listens** (passive scan) and **only keeps counts**. It does not store, display or send device names, MAC addresses or any personal data. Please use it responsibly and respect local privacy laws.

## License

MIT, do whatever you want, just keep the license notice.
