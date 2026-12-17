#!/usr/bin/python3

"""STARTER: Show trams moving on a live map in the browser.

The web page, the map, the MQTT connection and the web server are provided.
You write three small functions that turn the raw feed into a list of trams:

    parse_message()   one MQTT message  ->  one tram (or None to ignore it)
    update_tram()     remember the newest position of each tram
    current_trams()   the trams to show now, without the ones gone silent

How it fits together:

    MQTT broker --> on_message() --> parse_message() --> update_tram()
                                                                  |
                                                            trams dict
                                                                  |
          browser (polls every second) <-- /trams.json <-- current_trams()

Where the trams come from (the program asks when it starts):
    1) Helsinki live feed        mqtt.hsl.fi, real trams
    2) ESP32 trams (class feed)  a public broker where your classmates' ESP32s publish

Run it:
    python3 hsl_tram_map_lite.py                       # asks which source, opens http://localhost:8000
    python3 hsl_tram_map_lite.py --source hsl          # skip the question: Helsinki
    python3 hsl_tram_map_lite.py --source esp32        # skip the question: ESP32 class feed
    python3 hsl_tram_map_lite.py --source hsl --host localhost   # replayed feed on your own laptop
    python3 hsl_tram_map_lite.py --port 8080 --no-browser

Check your work without the network or a browser:
    python3 test_tram_map.py

Install:  pip install paho-mqtt folium
Docs:     https://digitransit.fi/en/developers/apis/5-realtime-api/vehicle-positions/high-frequency-positioning/
"""

from datetime import datetime
from numbers import Number

import argparse
import json
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import folium
from branca.element import MacroElement
from jinja2 import Template
import paho.mqtt.client as mqtt

# The two places trams can come from. Both brokers are open (no account needed).
SOURCES = {
    "hsl": {
        "name": "Helsinki live feed",
        "host": "mqtt.hsl.fi",
        "port": 1883,
        "topic": "/hfp/v2/journey/ongoing/vp/tram/#",
    },
    "esp32": {
        "name": "ESP32 class feed (public broker)",
        "host": "test.mosquitto.org", #broker.hivemq.com is down
        "port": 1883,
        # Every ESP32 publishes to <this prefix>/<student id>. The prefix is
        # shared by the whole class so strangers on the public broker are ignored.
        "topic": "portalegre-iot-tram-2026/#",
    },
}
HELSINKI = [60.1699, 24.9384]
STALE_AFTER = 60  # seconds without an update before a tram is removed from the map

# Shared state. The MQTT thread writes it and the web server threads read it,
# so every access must hold the lock.
trams = {}  # tram id (a string like "40/23") -> the tram dict from parse_message()
trams_lock = threading.Lock()


# ---------------------------------------------------------------------------
# YOUR WORK: three functions. Do them in order.
# ---------------------------------------------------------------------------

def validate_message(message, topic):
    rules = [
        (lambda m, t: m.get("oper") not in (None, "") or t[7] not in (None, ""),
            "'oper' is required"),
        (lambda m, t: m.get("veh") not in (None, "") or t[8] not in (None, ""),
            "'veh' is required"),
        (lambda m, t: isinstance(m.get("lat"), Number),
            "'lat' is a required number"),
        (lambda m, t: isinstance(m.get("long"), Number),
            "'long' is a required number"),
        (lambda m, t: m.get("spd") in (None, "") or isinstance(m["spd"], Number),
            "'spd' is numeric"),
        (lambda m, t: m.get("dl") in (None, "") or isinstance(m["dl"], Number),
            "'spd' is numeric"),
        (lambda m, t: m.get("tst") in (None, "") or datetime.fromisoformat(m["tst"]),
            "'tst' must be a timestamp")
    ]

    errors = [msg for check, msg in rules if not check(message, topic)]
    return errors  # [] means valid

def parse_message(topic, payload):
    """TODO 1: Turn one MQTT message into a tram dict, or return None.

    `topic` is a string and `payload` is bytes. The payload is JSON like
    {"VP": {...}}. Inside "VP", the useful fields are:
        oper, veh   operator and vehicle number (together they identify a tram)
        desi        line number shown on the tram, e.g. "4"
        lat, long   position (can be null if the GPS has no fix!)
        spd         speed in m/s
        dl          schedule delay in seconds (negative = late, positive = early)
        tst         ISO timestamp of the position
    The headsign (destination) is in the topic for the Helsinki feed: split it
    on "/" and pick the right part. You found its position in Step 1. The ESP32
    feed has a short topic, so there the headsign (if any) is an optional
    "headsign" field inside "VP" instead. Use the topic when it is long enough,
    otherwise the VP field, otherwise "".

    Return None (ignore the message) when:
      a) the payload is not valid JSON, or has no "VP" key
      b) lat or long is None

    Otherwise return a dict with exactly these keys, because the web page
    reads them by name:
        id        string "<oper>/<veh>", e.g. "40/23"
        line      the desi value, or "?" if it is missing
        headsign  from the topic, else VP "headsign", else ""
        lat, lon  the position (note: the payload calls longitude "long")
        spd, dl   as in the payload (may be None)
        tst       the timestamp string, or "" if missing
        seen      time.time(), the moment you received it
    """

    try:
        message = json.loads(payload) 
    except json.JSONDecodeError as e:
        # print(f"Bad JSON at line {e.lineno}, col {e.colno}: {e.msg}")
        return None

    if not isinstance(message, dict) or message.get("VP") is None:
        # print("Payload is empty")
        return None

    tram_data = message["VP"]
    topic = topic.split("/")
    errors = validate_message(tram_data, topic)

    if (errors):
        # print(tram_data)
        # print("\n".join(errors))
        return None

    if (tram_data.get("oper") not in (None, "") or tram_data.get("veh") not in (None, "")):
        tram_id = f'{tram_data.get("oper")}/{tram_data.get("veh")}'
    else:
        tram_id = f'{topic[7].strip("0")}/{topic[8].strip("0")}'
    

    
    tram = {
        "id": tram_id,
        "line": tram_data.get("desi") or "?",
        "headsign": topic[11] if len(topic) >= 11 else tram_data.get("headsign") or "",
        "lat": tram_data.get("lat"),
        "lon": tram_data.get("long"),
        "spd": tram_data.get("spd"),
        "dl":  tram_data.get("dl"),
        "tst": tram_data.get("tst") or "",
        "seen": time.time()
    }

    return tram


def update_tram(tram):
    """TODO 2: Remember this tram, keeping only the newest position.

    `tram` is a dict returned by parse_message(). Store it in `trams` under
    tram["id"]. But the feed delivers each message several times and can
    deliver them out of order, so if you already hold this tram with a "tst"
    that is the same or later, do nothing.

    Hold `trams_lock` while you touch `trams`. (Why? on_message runs in
    paho's thread and current_trams() runs in a web server thread.)
    """

    with trams_lock:
        old_tram = trams.get(tram["id"])
        if old_tram is None or datetime.fromisoformat(old_tram["tst"]) < datetime.fromisoformat(tram["tst"]):
            trams[tram["id"]] = tram


def current_trams():
    """TODO 3: Return the trams to show, as a list of dicts.

    First remove every tram whose "seen" time is more than STALE_AFTER seconds
    ago, then return the remaining ones as a list. Hold `trams_lock`.

    Careful: Python raises an error if you delete from a dict while looping
    over it. Collect the keys to delete first.
    """

    expiration_time = time.time() - STALE_AFTER

    with trams_lock:
        keys_to_delete = [
            key for key, tram in trams.items()
            if tram["seen"] < expiration_time
        ]

        for key in keys_to_delete:
            del trams[key]

    return list(trams.values())


# ---------------------------------------------------------------------------
# Everything below is provided. Read it, but you do not need to change it.
# ---------------------------------------------------------------------------

def on_connect(client, userdata, flags, reason_code, properties):
    if reason_code.is_failure:
        print(f"Connection failed: {reason_code}")
        return
    topic = userdata  # the topic we passed to mqtt.Client(userdata=...) in main()
    print(f"Connected, subscribing to {topic}")
    client.subscribe(topic)  # subscribing here means it also happens after a reconnect


def on_message(client, userdata, msg):
    tram = parse_message(msg.topic, msg.payload)
    if tram is not None:
        update_tram(tram)


# Runs in the browser: poll /trams.json and move one labelled marker per tram
LIVE_JS = """
const map = {{ this._parent.get_name() }};
const markers = {};
const palette = ["#e6194b", "#3cb44b", "#4363d8", "#f58231", "#911eb4", "#008080",
                 "#f032e6", "#9a6324", "#800000", "#808000", "#000075", "#e6a100", "#469990"];

function colorFor(line) {
    let h = 0;
    for (const c of line) h = (h * 31 + c.charCodeAt(0)) >>> 0;
    return palette[h % palette.length];
}

function describe(t) {
    const kmh = t.spd == null ? "?" : Math.round(t.spd * 3.6);
    let delay = "";
    if (t.dl != null) {
        const min = Math.round(Math.abs(t.dl) / 60);
        delay = t.dl < 0 ? `${min} min late` : (t.dl > 0 ? `${min} min early` : "on time");
    }
    return `<b>Line ${t.line}</b> → ${t.headsign}<br>${kmh} km/h · ${delay}<br>Vehicle ${t.id}`;
}

async function refresh() {
    const status = document.getElementById("status");
    try {
        const trams = await (await fetch("trams.json")).json();
        const seen = new Set();
        for (const t of trams) {
            seen.add(t.id);
            let m = markers[t.id];
            if (!m) {
                const icon = L.divIcon({
                    className: "tram-icon",
                    html: `<div class="tram${t.line.length > 2 ? " long" : ""}" style="background:${colorFor(t.line)}">${t.line}</div>`,
                    iconSize: [26, 26],
                });
                m = L.marker([t.lat, t.lon], {icon: icon}).addTo(map).bindTooltip("");
                markers[t.id] = m;
            } else {
                m.setLatLng([t.lat, t.lon]);
            }
            m.setTooltipContent(describe(t));
        }
        for (const id of Object.keys(markers)) {
            if (!seen.has(id)) { markers[id].remove(); delete markers[id]; }
        }
        status.textContent = `${trams.length} trams · updated ${new Date().toLocaleTimeString()}`;
    } catch (e) {
        status.textContent = "Lost connection to the Python server";
    }
}

refresh();
setInterval(refresh, 1000);
"""


class LiveTrams(MacroElement):
    """Adds LIVE_JS to the page after the map it belongs to has been created."""

    _template = Template("{% macro script(this, kwargs) %}" + LIVE_JS + "{% endmacro %}")


STYLE = """
<style>
  .tram { width: 26px; height: 26px; border-radius: 50%; border: 2px solid white;
          box-sizing: border-box; color: white; font: bold 11px/22px sans-serif;
          text-align: center; box-shadow: 0 1px 3px rgba(0,0,0,.5); }
  .tram.long { font-size: 8px; }
  /* Glide between the once-a-second updates, but not while zooming */
  .tram-icon { transition: transform 1s linear; }
  .leaflet-zoom-anim .tram-icon { transition: none; }
  #status { position: fixed; top: 10px; right: 10px; z-index: 1000; background: white;
            padding: 6px 10px; border-radius: 4px; font: 13px sans-serif;
            box-shadow: 0 1px 4px rgba(0,0,0,.3); }
</style>
"""


def build_page():
    m = folium.Map(location=HELSINKI, zoom_start=13, tiles="OpenStreetMap")
    root = m.get_root()
    root.header.add_child(folium.Element(STYLE))
    root.html.add_child(folium.Element('<div id="status">Connecting…</div>'))
    m.add_child(LiveTrams())
    return root.render().encode("utf-8")


def make_handler(page):
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path == "/":
                body, ctype = page, "text/html; charset=utf-8"
            elif self.path == "/trams.json":
                body, ctype = json.dumps(current_trams()).encode("utf-8"), "application/json"
            else:
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, format, *args):
            pass  # keep the terminal quiet; the page polls every second

    return Handler


def choose_source():
    """Ask which feed to use. Returns a key of SOURCES."""
    print("Where should the trams come from?")
    print("  1) Helsinki live feed (mqtt.hsl.fi)")
    print("  2) ESP32 class feed (public broker, trams published by your ESP32s)")
    while True:
        answer = input("Choose 1 or 2: ").strip().lower()
        if answer in ("1", "hsl", "h"):
            return "hsl"
        if answer in ("2", "esp32", "e"):
            return "esp32"
        print("Please type 1 or 2.")


def main():
    parser = argparse.ArgumentParser(description="Live map of trams from MQTT.")
    parser.add_argument("--source", choices=sorted(SOURCES),
                        help="hsl = Helsinki live feed, esp32 = class ESP32 feed (default: ask)")
    parser.add_argument("--host", help="MQTT broker host (default: the one for the chosen source)")
    parser.add_argument("--mqtt-port", type=int, help="MQTT broker port (default: the source's port)")
    parser.add_argument("--topic", help="MQTT topic filter (default: the source's topic)")
    parser.add_argument("--port", type=int, default=8000, help="local web server port")
    parser.add_argument("--no-browser", action="store_true", help="don't open a browser")
    args = parser.parse_args()

    source = SOURCES[args.source or choose_source()]
    host = args.host or source["host"]
    mqtt_port = args.mqtt_port or source["port"]
    topic = args.topic or source["topic"]
    print(f"Source: {source['name']}")

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, userdata=topic)
    client.on_connect = on_connect
    client.on_message = on_message
    print(f"Connecting to {host}:{mqtt_port} ...")
    client.connect(host, mqtt_port, keepalive=60)
    client.loop_start()  # paho runs its network loop in a background thread

    server = ThreadingHTTPServer(("localhost", args.port), make_handler(build_page()))
    url = f"http://localhost:{args.port}"
    print(f"Tram map running at {url} (Ctrl+C to stop)")
    if not args.no_browser:
        webbrowser.open(url)

    try:
        server.serve_forever()  # the program blocks here until Ctrl+C
    except KeyboardInterrupt:
        print("Stopping.")
    finally:
        server.server_close()
        client.loop_stop()
        client.disconnect()


if __name__ == "__main__":
    main()
