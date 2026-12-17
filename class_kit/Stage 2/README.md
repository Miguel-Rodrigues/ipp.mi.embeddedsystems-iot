# Class kit: tram map from MQTT

Files you use:

| File | What it is |
| --- | --- |
| `check_setup.py` | Checks that your laptop is ready: `python3 check_setup.py` |
| `hsl_tram_map_lite.py` | Python starter for the live tram map. You write three functions (TODO 1-3). It asks whether to show the Helsinki feed or the ESP32 class feed. |
| `test_tram_map.py` | Checks your three functions without network or browser: `python3 test_tram_map.py` |
| `simulate_esp32.py` | Pretends to be an ESP32 on a tram and publishes to the public broker, so you can test the map before your own ESP32 works |
| `hfp_recording.jsonl`, `replay_hfp.py` | Backup: a recording of the live Helsinki feed, and the script that plays it back |
| `docker-compose.yml`, `mosquitto.conf` | Optional: Docker version of the local MQTT broker for the backup replay (the `amqtt` option below needs no Docker) |

## Install

    pip install paho-mqtt folium

For the backup replay you need a local MQTT broker. The easiest is `pip install amqtt==0.12.2` (pure Python, no Docker). Docker or a native Mosquitto also work. Check everything:

    python3 check_setup.py

On Windows the command may be `python` or `py` instead of `python3`.

## Python tram map

    python3 test_tram_map.py                   # after each TODO
    python3 hsl_tram_map_lite.py               # asks: 1) Helsinki live feed  2) ESP32 class feed
    python3 hsl_tram_map_lite.py --source hsl  # skip the question (hsl or esp32)

It opens http://localhost:8000.

## The ESP32 class feed

Your ESP32 publishes to the public broker `broker.hivemq.com`, port 1883 (no account), topic

    portalegre-iot-tram-2026/<your student id>

The message is JSON in the same shape as the Helsinki feed:

    {"VP": {"oper": 99, "veh": "7", "desi": "4", "headsign": "Munkkiniemi",
            "lat": 60.1712, "long": 24.9411, "spd": 6.2, "dl": -45,
            "tst": "2026-12-03T10:00:00.000Z", "tsi": 1796292000}}

`oper` is always 99, `veh` is your student id (unique per student), `spd` is metres per
second, `long` is longitude. The public broker is open to everyone, so never send anything private.

To test the map without an ESP32:

    python3 simulate_esp32.py --id 7           # one tram with student id 7
    python3 simulate_esp32.py --id 20 --count 5

Then start the map in another terminal and choose 2.

## Backup: replay the recorded Helsinki feed

Use this if the live HSL feed or the network is not working.

Start a local broker in its own terminal (leave it running). Pick one:

    amqtt                                      # option 1: pip install amqtt==0.12.2, no Docker
    docker compose up -d                       # option 2: Docker (stop later with: docker compose down)
    mosquitto -c mosquitto.conf                # option 3: Mosquitto installed natively

Then, in other terminals:

    python3 replay_hfp.py hfp_recording.jsonl --loop
    python3 hsl_tram_map_lite.py --source hsl --host localhost

Stop `amqtt` or Mosquitto with Ctrl+C. amqtt listens on port 1883 and accepts anonymous connections, so use it only on your own laptop.
