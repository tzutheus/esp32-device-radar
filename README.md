### ESP32 Device Radar

A small ESP32 that shows how many Bluetooth devices and WiFi networks are around you, live on your phone. The ESP32 costs about $5.

Phones, earbuds, smartwatches, laptops and trackers constantly broadcast short Bluetooth messages. This project listens to them, sorts them by signal strength and shows how busy a place is.

![](screenshot.png)

### How it works

```mermaid
flowchart TD
    A[Bluetooth devices nearby] -->|advertising messages| C
    B[WiFi networks nearby] -->|network scan| C
    C[ESP32: count and sort by signal strength] -->|JSON at /data| D[Web page on the phone]
```

1. The ESP32 opens its own WiFi network and hosts the web page. No internet is needed.
2. It listens for Bluetooth messages for 3 seconds. The scan is passive, so it never contacts another device.
3. I sorted the devices into three categories by signal strength (RSSI): above -60 dBm is near, -60 to -80 dBm is same room and below -80 dBm is far.
4. The manufacturer ID inside the message shows the brand, for example `0x004C` for Apple.
5. It then counts the WiFi networks on channels 1 to 13.
6. The phone asks for the new numbers every 2 seconds and draws them.

All of the code, including the web page, is in one file: `esp32-device-radar/esp32-device-radar.ino`.

I used AI to help me write the code. I built and tested the device myself.

### Features

\- Radar and sonar view with a counter and a beep when the count goes up  
\- Colors that change with the number of devices: green, yellow, red  
\- Brands: Apple, Samsung, Google, Microsoft, other  
\- Tracker warning when AirTag, SmartTag or Tile signals stay visible for more than 10 minutes  
\- Leaderboard with the highest count for each place you save  
\- Share card: creates a 9:16 image of your result  
\- WiFi channel chart that shows the least crowded 2.4 GHz channel for your router  

### Limits

\- Count: Many devices change their Bluetooth address for privacy, and some do not broadcast at all.  
\- Distance: Signal strength only gives a rough idea. Pockets, bodies and walls make devices look farther away.  
\- Direction is not real. One antenna cannot tell where a signal comes from, so the angle in the radar view is only a visual feature. The sonar view shows distance only.  
\- Tracker warning: It cannot tell whether it sees the same tracker for 10 minutes or several different ones.  
\- WiFi: Only 2.4 GHz networks are visible, not 5 GHz.  

### What you need

\- ESP32 dev board, classic ESP32 or ESP32-S3 (about $3 to $10)  
\- USB cable that fits your board (about $2)  
\- 18650 Li-ion battery with a charger and 5 V boost module, for example TP4056 plus boost converter (about $5 to $10)  

If you don't have a battery, you can also use a USB power bank. Then no wiring or soldering is needed.

Be careful with the battery. It can catch fire if it is damaged or if plus and minus touch. Buy a battery and a charger with protection, and don't leave it unattended when it charges.

I got the feedback that some power banks switch off because the ESP32 uses very little power. If yours does, try another one.

### Setup

1. Install the Arduino IDE from arduino.cc.
2. In Boards Manager, install esp32 by Espressif Systems.
3. Open `esp32-device-radar/esp32-device-radar.ino`.
4. Change the WiFi password (`AP_PASS`). It needs at least 8 characters, but I would recommend a longer one.
5. Select your board, for example ESP32 Dev Module.
6. Go to Tools, then open Partition Scheme and then choose Huge APP (3MB No OTA).
7. Click Upload (the arrow pointing right).

### Usage

1. Power the ESP32 with the battery or a power bank.
2. On your phone, join the WiFi network Scanner.
3. Open `http://192.168.4.1` in the browser. If you have an iPhone like me, use Safari and type the full address.
4. Tap "Tap to start" to turn on the sound.
5. Use the menu for the sonar view, leaderboard, share card and WiFi channels.

### Troubleshooting

(These are only the problems I had)

1. `Sketch too big`: Set the partition scheme to Huge APP.
2. The page does not load: Check that you are connected to "Scanner" and turn off mobile data.
3. The upload is stuck at `Connecting...`: Hold the BOOT / IO0 button while uploading.
4. No COM port: Install the CH340 or CP210x USB driver for your board.
5. `Lost connection` during the upload: Go to Tools, then open Upload Speed and then choose 115200.
6. The tracker LED does nothing: The LED pin is `2` by default. Change `LED_PIN` for your board.

If you had or still have a different problem, write me a comment under Issues here on GitHub.

### Privacy

The scanner only listens and only keeps counts. It does not store, show or send device names or MAC addresses. Please use it responsibly and follow your local privacy laws.

### Next steps

\- Use it with a dual band WiFi antenna (2.4 and 5.8 GHz) that I ordered  
\- Compare the count with a phone scanner app in different places  
\- Print a case for the board and the battery with my 3D printer  

### License

MIT, see the LICENSE file.
