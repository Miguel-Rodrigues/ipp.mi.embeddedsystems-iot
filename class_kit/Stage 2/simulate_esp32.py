#!/usr/bin/python3

"""Pretend to be an ESP32 on a Helsinki tram: publish fake tram positions to a public MQTT broker.

Use it to test the tram map before your own ESP32 works, or to see what a
correct ESP32 message looks like. The tram drives back and forth along
Mannerheimintie in central Helsinki.

The message is the same shape as the real HSL feed, so the same parse_message()
reads both. Every message goes to the topic  <prefix>/<student id>  and looks like:

    {"VP": {"oper": 99, "veh": "7", "desi": "4", "headsign": "Munkkiniemi",
            "lat": 60.1712, "long": 24.9411, "spd": 6.2, "dl": -45,
            "tst": "2026-12-03T10:00:00.000Z", "tsi": 1796292000}}

    oper      always 99 for ESP32 trams
    veh       your student id (a string); it must be different for every student
    desi      the line number shown on the tram
    headsign  destination text (optional)
    lat,long  position in degrees (long, not lon)
    spd       speed in metres per second
    dl        schedule delay in seconds (negative = late, positive = early)
    tst       UTC time as an ISO string ending in Z; tsi is the same time in whole seconds 
              (tsi=the standard UNIX timestamp)

Run this simulator:
    python3 simulate_esp32.py --id 7                 # one tram, student id 7
    python3 simulate_esp32.py --id 20 --count 5      # five trams, ids 20 to 24
    python3 simulate_esp32.py --id 7 --dry-run       # print the messages, publish nothing
    python3 simulate_esp32.py --host localhost       # use your own local broker instead

The default broker is public: anyone can read and publish on it, so never send
anything private. Stop with Ctrl+C.

Install:  pip install paho-mqtt
"""

import argparse
import json
import math
import random
import time
from datetime import datetime, timezone

import paho.mqtt.client as mqtt

HOST = "test.mosquitto.org" #broker.hivemq.com is down
PORT = 1883
PREFIX = "portalegre-iot-tram-2026"  # must match the esp32 topic in hsl_tram_map_lite.py

# Stops along Mannerheimintie, north-west from the railway station. The tram drives
# to the end and back.
ROUTE = [
    (60.1713, 24.9414),  # railway station
    (60.1693, 24.9387),  # Lasipalatsi
    (60.1728, 24.9330),  # Parliament
    (60.1760, 24.9316),  # National Museum
    (60.1835, 24.9270),  # Toolo sports hall
]
EARTH_RADIUS = 6371000.0


def distance(a, b):
    """Metres between two (lat, lon) points (haversine)."""
    la1, lo1, la2, lo2 = map(math.radians, (*a, *b))
    h = math.sin((la2 - la1) / 2) ** 2 + math.cos(la1) * math.cos(la2) * math.sin((lo2 - lo1) / 2) ** 2
    return 2 * EARTH_RADIUS * math.asin(math.sqrt(h))


class FakeTram:
    """A tram that moves along ROUTE, turning around at each end."""

    def __init__(self, veh, line, headsign, offset_m):
        self.veh = str(veh)
        self.line = line
        self.headsign = headsign
        self.speed = random.uniform(5.0, 9.0)  # m/s, about 18 to 32 km/h
        self.delay = random.randint(-120, 180)  # seconds
        self.leg = 0  # driving from ROUTE[leg] to the next stop...
        self.step = 1  # ...forward (+1) or backward (-1)
        self.along = 0.0  # metres travelled along the current leg
        self.advance(offset_m)  # so several trams don't start on top of each other

    def _leg_points(self):
        a, b = ROUTE[self.leg], ROUTE[self.leg + 1]
        return (a, b) if self.step == 1 else (b, a)

    def advance(self, metres):
        while metres > 0:
            start, end = self._leg_points()
            left = distance(start, end) - self.along
            if metres < left:
                self.along += metres
                return
            metres -= left
            self.along = 0.0
            self.leg += self.step
            if self.leg < 0 or self.leg >= len(ROUTE) - 1:  # reached an end: turn around
                self.step = -self.step
                self.leg = max(0, min(self.leg, len(ROUTE) - 2))

    def position(self):
        start, end = self._leg_points()
        f = self.along / max(distance(start, end), 1.0)
        return (start[0] + (end[0] - start[0]) * f, start[1] + (end[1] - start[1]) * f)

    def message(self):
        lat, lon = self.position()
        self.delay += random.randint(-5, 5)
        now = datetime.now(timezone.utc)
        return {"VP": {
            "oper": 99,
            "veh": self.veh,
            "desi": self.line,
            "headsign": self.headsign,
            "lat": round(lat, 6),
            "long": round(lon, 6),
            "spd": round(self.speed + random.uniform(-0.5, 0.5), 1),
            "dl": self.delay,
            "tst": now.isoformat(timespec="milliseconds").replace("+00:00", "Z"),
            "tsi": int(now.timestamp()),
        }}


def main():
    p = argparse.ArgumentParser(description="Publish fake ESP32 tram positions to an MQTT broker.")
    p.add_argument("--id", type=int, default=1, help="student id of the first tram (default 1)")
    p.add_argument("--count", type=int, default=1, help="how many trams to simulate (ids id, id+1, ...)")
    p.add_argument("--line", default="4", help='line number shown on the tram (default "4")')
    p.add_argument("--headsign", default="Munkkiniemi", help="destination text")
    p.add_argument("--interval", type=float, default=1.0, help="seconds between messages (default 1)")
    p.add_argument("--host", default=HOST, help=f"MQTT broker (default {HOST})")
    p.add_argument("--mqtt-port", type=int, default=PORT)
    p.add_argument("--prefix", default=PREFIX, help=f"topic prefix (default {PREFIX})")
    p.add_argument("--dry-run", action="store_true", help="print messages instead of publishing")
    args = p.parse_args()

    trams = [FakeTram(args.id + i, args.line, args.headsign, offset_m=300 * i) for i in range(args.count)]

    client = None
    if not args.dry_run:
        client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
        print(f"Connecting to {args.host}:{args.mqtt_port} ...")
        client.connect(args.host, args.mqtt_port, keepalive=60)
        client.loop_start()
        print(f"Publishing {args.count} tram(s) to {args.prefix}/<id> every {args.interval} s (Ctrl+C to stop)")

    sent = 0
    try:
        while True:
            for tram in trams:
                topic = f"{args.prefix}/{tram.veh}"
                body = json.dumps(tram.message())
                if client:
                    client.publish(topic, body, qos=0)
                else:
                    print(topic, body)
                sent += 1
                tram.advance(tram.speed * args.interval)
            if client and sent % (20 * args.count) == 0:
                print(f"{sent} messages sent")
            time.sleep(args.interval)
    except KeyboardInterrupt:
        print(f"Stopped after {sent} messages.")
    finally:
        if client:
            client.loop_stop()
            client.disconnect()


if __name__ == "__main__":
    main()
