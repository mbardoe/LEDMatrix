# Home Lab Weather and Clock Display

**Status:** Working prototype — verified November 30, 2026  
**Location:** Columbus, Ohio  
**Platform:** Raspberry Pi Pico W + Arduino Uno + HT1632C LED matrix

## Overview

This project repurposes a 2010-era 24 × 16 LED matrix as an internet-connected information display for a home electronics lab. It alternates between outdoor weather information and a local clock every 30 seconds.

The Raspberry Pi Pico W handles networking, weather retrieval and time synchronization. The Arduino Uno receives the information over a one-way UART connection and handles graphics and display timing. Both programs have been tested together on the physical hardware and are running well. The compact clock font is somewhat compressed but readable.

## Current features

- Outdoor temperature in degrees Fahrenheit, rounded to a whole degree.
- Relative humidity as a percentage.
- Local time in 12-hour format with AM/PM, and month/day date.
- Automatic alternation between clock and weather screens every 30 seconds.
- Weather updates every five minutes using Open-Meteo.
- Clock synchronization using NTP, nominally once per hour.
- Local time conversion using the UTC offset returned by Open-Meteo.
- Latest clock and weather values transmitted to the Arduino approximately once per second.
- Low display brightness during prototype testing.
- Serial diagnostic output on both microcontrollers.

Example weather screen (sample data from testing):

```text
  41F
  85%
```

Example clock screen:

```text
10:00PM
 11/30
```

The clock uses a custom compact 3 × 5 font to fit the available pixels. These examples are illustrative, not live readings.

## Hardware

| Component | Description |
| --- | --- |
| Raspberry Pi Pico W | RP2040 microcontroller with 2.4 GHz Wi-Fi; MicroPython 1.29 |
| Arduino Uno | Standard 5 V ATmega328P-based Uno assumed by the wiring design |
| LED matrix | 24 × 16 monochrome matrix, six 8 × 8 blocks, 384 pixels |
| Display controller | Holtek HT1632C |
| Matrix PCB | Marked `XSP16*24(F3.75)-002`, dated March 10, 2010 |
| Ribbon cable and jumper wires | Connections to the matrix and between boards |
| USB cables | Programming and powering the microcontrollers |
| Display power | Regulated 5 V supply recommended; actual prototype supply arrangement not recorded |

No dedicated logic level shifter or bench power supply was needed to reach the working prototype. The Uno provides the 5 V logic signals used by the matrix. The Pico sends 3.3 V logic only to the Uno's receive input.

## System architecture

```text
      Open-Meteo API          NTP server
             |                     |
             +------ Internet -----+
                         |
                  2.4 GHz Wi-Fi
                         |
                  Raspberry Pi Pico W
                  MicroPython 1.29
                         |
                 UART TX, 9600 baud
                         |
                    Arduino Uno
              SoftwareSerial + graphics
                         |
                   DATA / WR / CS
                         |
                 HT1632C LED matrix
                      24 x 16
```

The boards have separate responsibilities so that a network request does not stop the Arduino from switching screens. The Uno retains the last received values while the Pico performs its network operations.

## Wiring

### Pico W to Arduino Uno

| Pico W | Physical Pico pin | Arduino Uno | Function |
| --- | --- | --- | --- |
| GP0 (UART0 TX) | 1 | D8 | One-way serial data |
| GND | 3 | GND | Common reference |

UART is configured for 9600 baud, with standard 8N1 framing. GP1 is configured as the Pico UART receive pin but is not connected. The Uno uses `SoftwareSerial(8, 9)`; D9 is its unused transmit pin. The sketch disables the internal pull-up on D8 after initializing SoftwareSerial.

**Electrical precautions:** Do not connect Uno TX to Pico RX directly, because Pico GPIO is not 5 V tolerant. Do not tie the two boards' positive power rails together when separately USB-powered. Avoid driving signal pins into an unpowered board. The direct one-way connection assumes the standard 5 V Uno R3-style ATmega328P input thresholds; verify compatibility if substituting a different board.

### Arduino Uno to LED matrix

| Arduino Uno | Matrix signal |
| --- | --- |
| D2 | DATA |
| D3 | WR (write clock) |
| D4 | CS (chip select) |
| GND | GND |
| Regulated 5 V supply | VCC |

The display is initialized with `ADA_HT1632_COMMON_16NMOS`. These signal assignments were used in the successful test programs. The exact numbered ribbon-header pinout and physical power arrangement have not been recorded; verify connector orientation, voltage and ground before rebuilding. Do not infer a physical pin number from this signal-level table.

Use a suitably rated regulated 5 V supply for the matrix, with common ground to the Uno. Do not power the matrix from the Pico's 3V3 pin. Keep brightness low until the display current draw and power supply capacity have been checked.

## Software environment

### Pico W

- MicroPython 1.29 (Pico W firmware)
- Thonny
- `machine`, `network`, `time`, `requests`, `ntptime`

### Arduino Uno

- Desktop Arduino IDE (Arduino AVR Boards / Arduino Uno target)
- Adafruit HT1632
- Adafruit GFX Library
- Adafruit BusIO
- SoftwareSerial (included with the AVR Arduino platform)

The desktop IDE replaced the Arduino Cloud Editor after a library conflict involving `EIS` and duplicate copies of Adafruit GFX. The desktop environment successfully compiled and uploaded the display tests and final sketch.

## Suggested repository layout

```text
weather-display/
├── README.md
├── pico/
│   ├── main.py
│   ├── wifi.py
│   ├── secrets.py          # Local only; do not commit
│   └── secrets.example.py  # Suggested template
├── arduino/
│   └── weather_display/
│       └── weather_display.ino
└── .gitignore              # Suggested: exclude secrets.py
```

This is a suggested organization for saving the existing programs, not a claim that these directories or example files already exist. The README documents the working sketches developed in the project session; source code files are not bundled with this README.

| File | Responsibility |
| --- | --- |
| `main.py` | Retrieve weather, synchronize RTC, calculate local time and transmit UART records |
| `wifi.py` | Reusable Wi-Fi connection helper with a timeout |
| `secrets.py` | Local SSID and password |
| `weather_display.ino` | Receive serial records, draw text and compact clock font, switch screens |

## Setup and operation

1. Install Pico W MicroPython firmware (the tested version is 1.29) and connect using Thonny.
2. Ensure `requests` and `ntptime` are available on the Pico; install missing modules if necessary.
3. Save the existing `wifi.py`, `secrets.py` and `main.py` programs to the Pico filesystem.
4. Configure `secrets.py` with the dedicated lab network credentials. Never commit the real password to a repository.
5. Install the Arduino libraries listed above in the desktop IDE, select the Uno board and USB port, and upload the display sketch.
6. With power disconnected, verify the display power and connector pinout, then connect the signal and common-ground wires as described above.
7. Power both boards and the display using the verified supply arrangement. Run `main.py` or allow it to start automatically when the Pico boots.
8. Verify the Pico's Thonny shell and the Uno's 9600-baud Serial Monitor. Confirm that the screen alternates every 30 seconds.

Example credentials file (replace the placeholder locally):

```python
SSID = "gochoate_lab"
PASSWORD = "YOUR_WIFI_PASSWORD"
```

Suggested `.gitignore` entry:

```gitignore
secrets.py
```

## Network configuration

The working connection uses a dedicated WPA2 guest/lab network on an AT&T BGW320-500 gateway. The existing main household network was left unchanged. The Pico W requires 2.4 GHz Wi-Fi, and the lab network was successfully tested with internet access.

The initial connection attempts to the home network returned status `-1`. A phone hotspot with 2.4 GHz compatibility enabled worked and demonstrated that the Pico hardware and MicroPython networking were functional. After reconfiguring the guest network, the Pico successfully connected to the home gateway and retrieved weather data. The exact cause of the original failures was not established.

Guest access was intended to remain Internet Only, which is sufficient for this project. Local communication from other computers on the main LAN may be restricted by guest-network isolation.

## Weather data and time

Weather provider: [Open-Meteo](https://open-meteo.com/), using the forecast API's current weather fields.

```text
https://api.open-meteo.com/v1/forecast?latitude=39.96&longitude=-83.00&current=temperature_2m,relative_humidity_2m&temperature_unit=fahrenheit&timezone=America%2FNew_York
```

The coordinates represent Columbus, Ohio. The response supplies `current.temperature_2m`, `current.relative_humidity_2m`, and the top-level `utc_offset_seconds`. The weather values are rounded to integers for display. The current weather values are provider estimates, not measurements from a local sensor.

The Pico uses `ntptime.settime()` to synchronize its RTC to UTC and applies the weather response's UTC offset when calculating local time. This is intended to handle daylight saving time as the offset is refreshed; transition behavior has not yet been tested. The clock is not derived from the weather observation timestamp.

## UART protocol

Each record is a newline-terminated ASCII string containing six comma-separated integers:

```text
hour,minute,month,day,temperature,humidity\n
```

Example:

```text
22,5,11,30,41,85
```

| Field | Example | Meaning |
| --- | --- | --- |
| hour | 22 | Hour in 24-hour format |
| minute | 5 | Minute |
| month | 11 | Month |
| day | 30 | Day of month |
| temperature | 41 | Whole degrees Fahrenheit |
| humidity | 85 | Relative humidity percent |

The Arduino converts the hour to 12-hour format for display. Before successful synchronization, the Pico sends hour `-1` and the clock screen shows `SYNC`. Before the first successful weather reading, temperature `-999` is a sentinel and the weather screen shows `WAIT`.

The Arduino accumulates incoming characters in a 64-byte buffer, parses completed records with `sscanf`, and refreshes the screen when values change or the screen switches. The protocol does not currently include checksums, acknowledgements, or robust validation of field ranges.

## Timing and display logic

| Setting | Value | Location |
| --- | --- | --- |
| `SCREEN_INTERVAL` | 30,000 ms | Arduino |
| `WEATHER_INTERVAL` | 300 s | Pico |
| `CLOCK_INTERVAL` | 3,600 s | Pico |
| `SEND_INTERVAL` | 1 s | Pico |
| `RETRY_INTERVAL` | 30 s | Pico |
| UART baud rate | 9600 | Both |
| Matrix brightness | 1 | Arduino |

The Arduino uses `millis()` rather than a blocking 30-second delay. The Pico uses `ticks_ms()`, `ticks_diff()` and `ticks_add()` to schedule network and UART tasks. Network operations are synchronous and may temporarily delay serial messages.

## Development history — November 30, 2026

- Installed MicroPython 1.29 after troubleshooting firmware transfer through a USB hub.
- Confirmed Wi-Fi scanning, then isolated home-network connection failures with a phone hotspot.
- Established a working dedicated home lab Wi-Fi connection and retrieved weather data.
- Identified the legacy HT1632C display and chose an Uno to avoid needing a logic level shifter for display testing.
- Encountered a duplicate Adafruit GFX / EIS library linker conflict in Arduino Cloud Editor; switched to desktop Arduino IDE.
- Successfully blinked one LED, scanned the entire matrix, and displayed hardcoded temperature and humidity.
- Integrated the Pico and Uno over UART and implemented alternating weather and clock screens.
- Verified the combined programs on the physical hardware. Both screens are functioning well; the clock font is slightly compressed but acceptable.

## Known limitations and next steps

- [ ] Improve the clock font and layout for readability on the 24 × 16 display.
- [ ] Add a stale-data indicator and a serial timeout so old readings are not mistaken for current information.
- [ ] Improve startup recovery: the current Pico program makes an initial Wi-Fi connection outside its retry loop, so a startup failure can stop the program.
- [ ] Test Wi-Fi outages, API failures, NTP failures, power cycles and daylight saving transitions.
- [ ] Verify rendering of extreme temperatures (including negative three-digit values) and humidity at 100%.
- [ ] Record the exact matrix ribbon pinout, actual power supply arrangement and measured current draw.
- [ ] Develop a permanent, safe power distribution and soldered wiring arrangement.
- [ ] Design a protective enclosure in Onshape.
- [ ] Consider automatic brightness adjustment, forecast high/low, temperature history graphs and general-purpose lab messages.

## References

- [Raspberry Pi Pico W MicroPython firmware](https://micropython.org/download/RPI_PICO_W/)
- [Open-Meteo](https://open-meteo.com/)
- [Adafruit 16 × 24 LED matrix guide](https://learn.adafruit.com/16x24-led-matrix)
- [Adafruit HT1632 Arduino library](https://github.com/adafruit/HT1632)
- [Arduino IDE](https://www.arduino.cc/en/software)

The Adafruit matrix guide describes a similar reference board; it is not independent confirmation of every connector assignment on this particular legacy PCB.
