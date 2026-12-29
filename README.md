# ESP32 machine health monitor

Track vibration, ambient temperature, humidity and rotational speed on an ILI9341 display. A local LED and buzzer flag critical readings and missing sensors. Monitoring works without Wi-Fi.

**[Arduino sketch](MachineHealth/MachineHealth.ino)** · [Pin connections](hardware/pinout.md) · [Bench tests](docs/testing-procedure.md)

![Machine health monitor wiring](hardware/circuit-diagram.svg)

## Components Required

| Quantity | Component | Purpose |
| --- | --- | --- |
| 1 | Classic ESP32 DevKit | Controller |
| 1 | MPU6050 breakout (3.3 V compatible) | Acceleration measurement |
| 1 | DHT22 | Ambient temperature and humidity |
| 1 | Rotary encoder with push switch | Hand-operated speed input and buzzer mute |
| 1 | ILI9341 SPI TFT breakout (3.3 V logic, rated backlight supply) | Local dashboard |
| 1 | LED and 330 Ω resistor | Status indicator |
| 1 | Active-HIGH 3.3 V buzzer module with driver | Local alert |
| 1 | 10 kΩ resistor | Buzzer input pull-down |
| 1, if absent | 10 kΩ resistor | DHT22 data pull-up |
| 2, if absent | I²C pull-up resistors suitable for 3.3 V bus | SDA/SCL pull-ups |
| 1 | USB cable / suitable USB power supply | Board power and programming |
| As needed | Breadboard and jumper wires | Low-voltage bench connections |

## Getting started

1. Wire a classic ESP32 DevKit using the diagram and pin guide. Begin with the MPU6050 resting on a stable surface and a hand-operated encoder.
2. Install **esp32 by Espressif Systems** in Arduino IDE. Install Adafruit MPU6050, Adafruit Unified Sensor, Adafruit ILI9341, Adafruit GFX Library and DHT sensor library by Adafruit with their dependencies.
3. Open `MachineHealth/MachineHealth.ino`. Choose your board and serial port. Leave `CLOUD_ENABLED` at 0 and upload.
4. Open Serial Monitor at 115200 baud. Allow several seconds for the first complete sample window. Check for stable readings before adjusting thresholds.

## Reading the display

| State | Example trigger | Local response |
|---|---|---|
| NORMAL | Valid readings below thresholds | LED and buzzer off |
| WARNING | At least 35 °C or 0.0575 g RMS | Blinking LED |
| CRITICAL | At least 45 °C or 0.065 g RMS | Steady LED and intermittent buzzer |
| SENSOR FAULT | A required sensor value is missing | Blinking LED and intermittent buzzer |

The encoder switch silences the buzzer until the status changes. A valid critical reading takes priority over a missing sensor. Sensor fault labels stay visible. Temperature means ambient air temperature.

The monitor targets one acceleration reading every 10 ms with the MPU6050 filter set to 21 Hz. Each second it subtracts the mean of each axis and combines the three variances into an RMS acceleration in g. This reduces the influence of fixed gravity. Fewer than 75 readings invalidate the window. The DHT22 updates every 2.5 seconds.

These thresholds are examples. This prototype cannot predict remaining machine life or replace industrial vibration analysis. It does not control or stop machinery.

## Optional ThingSpeak dashboard

Create six fields in this order: RMS acceleration in g, ambient °C, relative humidity, RPM, status and missing sensor mask. Status codes 0 through 3 follow the table above. Mask 1 indicates the MPU6050, 2 the DHT22 and 3 both.

Set `CLOUD_ENABLED` to 1 in a private copy only. Fill in SSID, PASSWORD and WRITE_KEY. Place the trusted root CA certificate for api.thingspeak.com in PEM format inside the ROOT_CA raw string. Never commit credentials. An HTTPS task sends the latest sample about every 20 seconds once the clock synchronizes. Failed sensor fields are omitted. No offline backlog is stored.

**Author** Sivasahoo · [Original collection](https://github.com/sivashaoo/major-projects-/tree/main/machine-health-monitoring)
