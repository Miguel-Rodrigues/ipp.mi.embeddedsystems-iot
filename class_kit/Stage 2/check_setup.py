#!/usr/bin/python3

"""Check that your laptop is ready for the Helsinki tram project.

Run it from the class_kit folder:

    python3 check_setup.py          (on Windows: python check_setup.py, or py check_setup.py)

It prints one line per check:

    [PASS] fine
    [FAIL] you must fix this before the first session
    [WARN] worth a look, but it will not stop you

Copy the whole output into your reply to your instructor if anything fails.
It only reads things and opens a short network connection. It changes nothing.
"""

import os
import platform
import shutil
import socket
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
KIT_FILES = [
    "README.md",
    "hsl_tram_map_lite.py",
    "test_tram_map.py",
    "simulate_esp32.py",
    "replay_hfp.py",
    "docker-compose.yml",
    "mosquitto.conf",
    "hfp_recording.jsonl",
]

statuses = []


def report(status, name, detail=""):
    statuses.append(status)
    print(f"[{status}] {name}" + (f": {detail}" if detail else ""))


def run(cmd, timeout=30):
    """Run a command; return (exit code, first line of output) or (None, reason)."""
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
    except FileNotFoundError:
        return None, "command not found"
    except subprocess.TimeoutExpired:
        return None, f"no answer after {timeout} s"
    out = (p.stdout or p.stderr or "").strip().splitlines()
    return p.returncode, (out[0] if out else "")


def check_python():
    v = sys.version_info
    text = f"Python {v.major}.{v.minor}.{v.micro}"
    if (v.major, v.minor) >= (3, 9):
        report("PASS", "Python 3.9 or newer", text)
    else:
        report("FAIL", "Python 3.9 or newer", f"{text}. Install a newer Python from python.org")


def check_paho():
    try:
        import paho.mqtt as paho
    except ImportError:
        report("FAIL", "paho-mqtt", "not installed. Run: pip install paho-mqtt")
        return
    version = getattr(paho, "__version__", "unknown")
    try:
        major = int(version.split(".")[0])
    except ValueError:
        report("WARN", "paho-mqtt", f"cannot read version ({version}); it must be 2.0 or newer")
        return
    if major >= 2:
        report("PASS", "paho-mqtt 2.0 or newer", f"version {version}")
    else:
        report("FAIL", "paho-mqtt 2.0 or newer", f"version {version}. Run: pip install --upgrade paho-mqtt")


def check_folium():
    try:
        import folium
    except ImportError:
        report("FAIL", "folium", "not installed. Run: pip install folium")
        return
    report("PASS", "folium", f"version {getattr(folium, '__version__', 'unknown')}")


def check_docker():
    """Docker is only needed for the local backup broker, so problems here are warnings."""
    if shutil.which("docker") is None:
        report("WARN", "Docker (optional)", "not found. Only needed for the local backup broker. Install Docker Desktop if you can")
        return
    code, line = run(["docker", "--version"])
    if code == 0:
        report("PASS", "Docker installed (optional)", line)
    else:
        report("WARN", "Docker installed (optional)", line)
        return
    code, line = run(["docker", "compose", "version"])
    if code == 0:
        report("PASS", "docker compose", line)
    else:
        report("WARN", "docker compose", "not available. Update Docker Desktop (the old docker-compose is not enough)")
    code, line = run(["docker", "info"], timeout=40)
    if code == 0:
        report("PASS", "Docker is running")
    else:
        report("WARN", "Docker is running", "start Docker Desktop and wait until it says it is running")


def check_mosquitto_tools():
    if shutil.which("mosquitto_sub"):
        report("PASS", "mosquitto_sub (optional)", "found")
    else:
        report("WARN", "mosquitto_sub (optional)", "not found. Fine: Step 1 has a Python alternative")


def check_amqtt():
    """amqtt is the no-install local broker for the backup replay, so problems here are warnings."""
    if shutil.which("amqtt"):
        report("PASS", "amqtt local broker (optional)", "found")
    else:
        report("WARN", "amqtt local broker (optional)", "not found. For the backup replay: pip install amqtt==0.12.2")


def check_broker(host, label, required_for):
    try:
        socket.create_connection((host, 1883), timeout=6).close()
        report("PASS", f"{label} reachable ({host} port 1883)")
    except OSError as e:
        report("FAIL", f"{label} reachable ({host} port 1883)",
               f"{e}. Needed for {required_for}. Try another network or a phone hotspot")


def check_feeds():
    check_broker("mqtt.hsl.fi", "HSL feed", "the Helsinki source (the recorded backup works without it)")
    check_broker("broker.hivemq.com", "Public class broker", "the ESP32 source")


def check_ports():
    for port, what in [(8000, "the tram map"), (1883, "the local backup broker")]:
        s = socket.socket()
        try:
            s.bind(("127.0.0.1", port))
            report("PASS", f"port {port} is free", f"for {what}")
        except OSError:
            report("WARN", f"port {port} is in use",
                   f"needed for {what}. Fine if it is this project already running; otherwise stop the other program")
        finally:
            s.close()


def check_files():
    missing = [f for f in KIT_FILES if not os.path.exists(os.path.join(HERE, f))]
    if not missing:
        report("PASS", "class kit files", "all present")
        return
    hard = [f for f in missing if f != "hfp_recording.jsonl"]
    if hard:
        report("FAIL", "class kit files", "missing: " + ", ".join(hard) + ". Run this from the class_kit folder")
    if "hfp_recording.jsonl" in missing:
        report("WARN", "hfp_recording.jsonl", "missing. You only need it if the live feed fails; ask your instructor")


def main():
    print(f"Tram project setup check\n{platform.platform()}\nPython: {sys.executable}\n")
    check_python()
    check_paho()
    check_folium()
    check_docker()
    check_mosquitto_tools()
    check_amqtt()
    check_feeds()
    check_ports()
    check_files()
    fails = statuses.count("FAIL")
    warns = statuses.count("WARN")
    print()
    if fails == 0:
        print(f"Ready. {warns} warning(s)." if warns else "Ready. Everything passed.")
        return 0
    print(f"Not ready: {fails} check(s) failed. Fix the [FAIL] lines above and run this again.")
    return 1


if __name__ == "__main__":
    sys.exit(main())
