import network
import time

def connect(ssid, password, timeout=30):
    wlan = network.WLAN(network.STA_IF)

    if wlan.isconnected():
        return wlan

    wlan.active(True)
    wlan.connect(ssid, password)

    start = time.ticks_ms()

    while not wlan.isconnected():
        if time.ticks_diff(time.ticks_ms(), start) > timeout * 1000:
            raise RuntimeError("Wi-Fi connection timed out")

        time.sleep(0.5)

    print("Wi-Fi connected:", wlan.ifconfig()[0])
    return wlan