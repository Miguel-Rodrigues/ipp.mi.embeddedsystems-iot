#!/usr/bin/python3

"""Replay a recorded HSL tram feed (from record_hfp.py) to an MQTT broker.

Messages are published with the same topics, payloads and spacing as the
recording. The timestamps inside each payload ("tst" and "tsi") are shifted so
they look like they were taken just now. Without that, a looping replay would
send timestamps that jump backwards, and any program that ignores "older"
positions (like the tram map) would stop updating.

Usage:
    python3 replay_hfp.py hfp_recording.jsonl                # to localhost:1883
    python3 replay_hfp.py hfp_recording.jsonl --loop
    python3 replay_hfp.py hfp_recording.jsonl --speed 4      # 4x faster
    python3 replay_hfp.py hfp_recording.jsonl --host 192.168.1.20
"""

import argparse
import json
import time
from datetime import datetime, timezone

import paho.mqtt.client as mqtt


def parse_tst(text):
    """ISO timestamp like 2026-01-10T13:43:22.000Z -> (epoch seconds, had_fraction)."""
    dt = datetime.fromisoformat(text.replace("Z", "+00:00"))
    return dt.timestamp(), "." in text


def format_tst(epoch, with_fraction):
    dt = datetime.fromtimestamp(epoch, tz=timezone.utc)
    s = dt.isoformat(timespec="milliseconds" if with_fraction else "seconds")
    return s.replace("+00:00", "Z")


def load(path):
    records = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if line:
                records.append(json.loads(line))
    if not records:
        raise SystemExit(f"{path} contains no messages")
    return records


def first_timestamp(records):
    """Epoch time of the earliest 'tst' in the recording, or None."""
    for rec in records:
        vp = rec["payload"].get("VP") if isinstance(rec["payload"], dict) else None
        if vp and isinstance(vp.get("tst"), str):
            try:
                return parse_tst(vp["tst"])[0]
            except ValueError:
                continue
    return None


def shifted_payload(rec, base_epoch, loop_start_wall, speed):
    """Return the payload as a string, with tst/tsi moved to the present."""
    payload = rec["payload"]
    if not isinstance(payload, dict):
        return payload if isinstance(payload, str) else json.dumps(payload)
    vp = payload.get("VP")
    if base_epoch is not None and isinstance(vp, dict):
        vp = dict(vp)
        if isinstance(vp.get("tst"), str):
            try:
                orig, frac = parse_tst(vp["tst"])
                vp["tst"] = format_tst(loop_start_wall + (orig - base_epoch) / speed, frac)
            except ValueError:
                pass
        if isinstance(vp.get("tsi"), (int, float)) and not isinstance(vp.get("tsi"), bool):
            vp["tsi"] = int(loop_start_wall + (vp["tsi"] - base_epoch) / speed)
        payload = dict(payload, VP=vp)
    return json.dumps(payload, separators=(",", ":"))


def main():
    p = argparse.ArgumentParser(description="Replay a recorded HSL tram feed.")
    p.add_argument("file", help="recording from record_hfp.py")
    p.add_argument("--host", default="localhost")
    p.add_argument("--port", type=int, default=1883)
    p.add_argument("--speed", type=float, default=1.0, help="1 = real time, 2 = twice as fast")
    p.add_argument("--loop", action="store_true", help="start over when the file ends")
    args = p.parse_args()
    if args.speed <= 0:
        raise SystemExit("--speed must be greater than 0")

    records = load(args.file)
    base_epoch = first_timestamp(records)
    duration = records[-1]["t"] / args.speed
    print(f"Loaded {len(records)} messages covering {records[-1]['t'] / 60:.1f} min")
    if base_epoch is None:
        print("Warning: no usable 'tst' found; timestamps will not be shifted")

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.connect(args.host, args.port, keepalive=60)
    client.loop_start()
    print(f"Publishing to {args.host}:{args.port}  (Ctrl+C to stop)")

    sent = 0
    try:
        while True:
            loop_start_wall = time.time()
            loop_start = time.monotonic()
            for rec in records:
                delay = loop_start + rec["t"] / args.speed - time.monotonic()
                if delay > 0:
                    time.sleep(delay)
                body = shifted_payload(rec, base_epoch, loop_start_wall, args.speed)
                client.publish(rec["topic"], body, qos=0)
                sent += 1
                if sent % 1000 == 0:
                    print(f"  {sent} messages sent", flush=True)
            print(f"Reached the end after {duration:.0f} s ({sent} messages sent)")
            if not args.loop:
                break
    except KeyboardInterrupt:
        print("Stopping.")
    finally:
        client.loop_stop()
        client.disconnect()


if __name__ == "__main__":
    main()
