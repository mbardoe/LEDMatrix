
from machine import UART, Pin
from wifi import connect
from secrets import SSID, PASSWORD

import requests
import ntptime
import time

uart = UART(0, baudrate=9600,
            tx=Pin(0), rx=Pin(1))

WEATHER_INTERVAL = 300
CLOCK_INTERVAL = 3600
SEND_INTERVAL = 1
RETRY_INTERVAL = 30

URL = (
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=39.96&longitude=-83.00"
    "&current=temperature_2m,relative_humidity_2m"
    "&temperature_unit=fahrenheit"
    "&timezone=America%2FNew_York"
)

temperature = -999
humidity = -1
utc_offset = None
clock_synced = False


def update_weather():
    global temperature, humidity, utc_offset

    response = requests.get(URL)

    try:
        data = response.json()
        weather = data["current"]

        temperature = round(weather["temperature_2m"])
        humidity = round(weather["relative_humidity_2m"])

        utc_offset = data["utc_offset_seconds"]

        print("Weather updated:")
        print("Temperature:", temperature)
        print("Humidity:", humidity)
        print("UTC offset:", utc_offset)

    finally:
        response.close()


def synchronize_clock():
    global clock_synced

    ntptime.settime()
    clock_synced = True

    print("Clock synchronized")


def send_data():
    if clock_synced and utc_offset is not None:
        local = time.localtime(
            time.time() + utc_offset
        )

        month = local[1]
        day = local[2]
        hour = local[3]
        minute = local[4]

    else:
        hour = -1
        minute = 0
        month = 0
        day = 0

    message = (
        f"{hour},{minute},{month},{day},"
        f"{temperature},{humidity}\n"
    )

    uart.write(message)
    print("Sent:", message.strip())


# Connect to Wi-Fi
wlan = connect(SSID, PASSWORD)

next_weather = time.ticks_ms()
next_clock = time.ticks_ms()
next_send = time.ticks_ms()

while True:

    # Update weather information
    if time.ticks_diff(time.ticks_ms(), next_weather) >= 0:
        try:
            connect(SSID, PASSWORD)
            update_weather()
            interval = WEATHER_INTERVAL

        except Exception as error:
            print("Weather error:", error)
            interval = RETRY_INTERVAL

        next_weather = time.ticks_add(
            time.ticks_ms(), interval * 1000
        )

    # Synchronize internal clock
    if time.ticks_diff(time.ticks_ms(), next_clock) >= 0:
        try:
            connect(SSID, PASSWORD)
            synchronize_clock()
            interval = CLOCK_INTERVAL

        except Exception as error:
            print("Clock error:", error)
            interval = RETRY_INTERVAL

        next_clock = time.ticks_add(
            time.ticks_ms(), interval * 1000
        )

    # Send latest information to Arduino
    if time.ticks_diff(time.ticks_ms(), next_send) >= 0:
        send_data()

        next_send = time.ticks_add(
            time.ticks_ms(), SEND_INTERVAL * 1000
        )

    time.sleep_ms(100)
