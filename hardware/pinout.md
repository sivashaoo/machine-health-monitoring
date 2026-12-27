# Hardware connections

Use a classic ESP32 DevKit and 3.3 V compatible breakouts. Disconnect power while wiring. Connect module grounds together. Check the regulator current budget including the screen backlight and Wi-Fi. Keep all GPIO signals at 3.3 V or below.

| Part | Connection |
|---|---|
| MPU6050 | SDA to 21, SCL to 22, AD0 to GND for address 0x68. Use I²C pull-ups to 3V3 if absent on the module |
| DHT22 | DATA to 15. Add a 10 kΩ pull-up to 3V3 if absent. Leave the bare sensor's third pin open |
| Encoder | CLK to 32, switch to 25, common to GND. Both inputs use pull-ups. Leave DT disconnected |
| Status LED | GPIO27 through 330 Ω to the anode, cathode to GND |
| Buzzer | Active-HIGH 3.3 V module with onboard driver. SIG to 14, 10 kΩ pull-down to GND. Supply the module from 3V3 |
| ILI9341 | SCK 18, MOSI 23, optional MISO 19, CS 5, DC 2, RESET 4. Use the default SPI bus |

Use a TFT breakout with a regulated or current-limited backlight input. Follow its backlight rating. Do not drive a bare backlight from a GPIO. Pins 2, 5 and 15 affect startup on classic ESP32 boards. If boot fails, check the attached module pull resistors.

Use a hand-operated encoder for bench testing. No motor terminal or mains connection is needed. [View wiring diagram](circuit-diagram.svg)
