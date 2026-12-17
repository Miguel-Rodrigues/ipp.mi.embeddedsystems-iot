#!/usr/bin/python3

"""Check your three functions without the network or a browser.

    python3 test_tram_map.py                    # tests hsl_tram_map_lite.py
    python3 test_tram_map.py my_other_file      # tests my_other_file.py (leave off .py)

Each test is named after the TODO it checks. Fix them in order: TODO 1 first.
"""

import importlib
import json
import os
import sys
import time
import unittest

sys.path.insert(0, os.getcwd())  # so a file in the folder you run from can be tested

MODULE = "hsl_tram_map_lite"

# A topic in the real HFP v2 format. Parts, counting from 0 after splitting on "/":
# 0 "" | 1 hfp | 2 v2 | 3 journey | 4 ongoing | 5 vp | 6 tram | 7 oper | 8 veh |
# 9 route | 10 direction | 11 headsign | ...
TOPIC = "/hfp/v2/journey/ongoing/vp/tram/0040/00023/1004/1/Katajanokka/12:00/1000001/4/60;24/19/73/87"


def payload(**overrides):
    vp = {"desi": "4", "oper": 40, "veh": 23, "lat": 60.1712, "long": 24.9411,
          "spd": 5.0, "dl": -90, "tst": "2026-12-03T10:00:00.000Z"}
    vp.update(overrides)
    return json.dumps({"VP": vp}).encode()


class Base(unittest.TestCase):
    def setUp(self):
        self.m = importlib.import_module(MODULE)
        with self.m.trams_lock:
            self.m.trams.clear()


class Todo1ParseMessage(Base):
    def test_good_message(self):
        t = self.m.parse_message(TOPIC, payload())
        self.assertIsNotNone(t, "parse_message returned None for a good message")
        self.assertEqual(t["id"], "40/23")
        self.assertEqual(t["line"], "4")
        self.assertEqual(t["headsign"], "Katajanokka", "headsign: check the index into the split topic")
        self.assertEqual((t["lat"], t["lon"]), (60.1712, 24.9411), 'the payload calls longitude "long"')
        self.assertEqual(t["spd"], 5.0)
        self.assertEqual(t["dl"], -90)
        self.assertEqual(t["tst"], "2026-12-03T10:00:00.000Z")
        self.assertAlmostEqual(t["seen"], time.time(), delta=5)

    def test_headsign_from_payload_when_topic_is_short(self):
        # The ESP32 feed uses short topics like "portalegre-iot-tram-2026/7"
        t = self.m.parse_message("portalegre-iot-tram-2026/7", payload(oper=99, veh="7", headsign="Munkkiniemi"))
        self.assertIsNotNone(t)
        self.assertEqual(t["id"], "99/7")
        self.assertEqual(t["headsign"], "Munkkiniemi", 'short topic: use the "headsign" field inside VP')

    def test_exact_keys(self):
        t = self.m.parse_message(TOPIC, payload())
        self.assertIsNotNone(t)
        self.assertEqual(set(t), {"id", "line", "headsign", "lat", "lon", "spd", "dl", "tst", "seen"})

    def test_null_gps_ignored(self):
        self.assertIsNone(self.m.parse_message(TOPIC, payload(lat=None)))
        self.assertIsNone(self.m.parse_message(TOPIC, payload(long=None)))

    def test_bad_json_ignored(self):
        self.assertIsNone(self.m.parse_message(TOPIC, b"this is not json"))

    def test_missing_vp_ignored(self):
        self.assertIsNone(self.m.parse_message(TOPIC, b'{"something": "else"}'))
        self.assertIsNone(self.m.parse_message(TOPIC, b"[1, 2, 3]"))

    def test_missing_optional_fields(self):
        t = self.m.parse_message("/hfp/v2/journey/ongoing/vp/tram/0040/00023", payload(desi=None, tst=None))
        self.assertIsNotNone(t)
        self.assertEqual(t["line"], "?", 'a missing "desi" should give "?"')
        self.assertEqual(t["headsign"], "", "a short topic should give an empty headsign, not an error")
        self.assertEqual(t["tst"], "")


class Todo2UpdateTram(Base):
    def tram(self, tst, lat=60.17, ident="40/23"):
        return {"id": ident, "line": "4", "headsign": "", "lat": lat, "lon": 24.9,
                "spd": 1, "dl": 0, "tst": tst, "seen": time.time()}

    def test_stores_tram(self):
        self.m.update_tram(self.tram("2026-12-03T10:00:00Z"))
        self.assertEqual(len(self.m.trams), 1)

    def test_newer_replaces_older(self):
        self.m.update_tram(self.tram("2026-12-03T10:00:00Z", lat=1.0))
        self.m.update_tram(self.tram("2026-12-03T10:00:01Z", lat=2.0))
        self.assertEqual(len(self.m.trams), 1, "one entry per tram, not per message")
        self.assertEqual(list(self.m.trams.values())[0]["lat"], 2.0)

    def test_older_ignored(self):
        self.m.update_tram(self.tram("2026-12-03T10:00:05Z", lat=2.0))
        self.m.update_tram(self.tram("2026-12-03T10:00:01Z", lat=1.0))
        self.assertEqual(list(self.m.trams.values())[0]["lat"], 2.0, "an older position replaced a newer one")

    def test_duplicate_ignored(self):
        self.m.update_tram(self.tram("2026-12-03T10:00:00Z", lat=1.0))
        self.m.update_tram(self.tram("2026-12-03T10:00:00Z", lat=9.0))
        self.assertEqual(list(self.m.trams.values())[0]["lat"], 1.0, "a message with the same tst should be ignored")

    def test_two_trams(self):
        self.m.update_tram(self.tram("2026-12-03T10:00:00Z", ident="40/23"))
        self.m.update_tram(self.tram("2026-12-03T10:00:00Z", ident="40/24"))
        self.assertEqual(len(self.m.trams), 2)


class Todo3CurrentTrams(Base):
    def put(self, ident, age):
        with self.m.trams_lock:
            self.m.trams[ident] = {"id": ident, "line": "4", "headsign": "", "lat": 60.1, "lon": 24.9,
                                   "spd": 1, "dl": 0, "tst": "x", "seen": time.time() - age}

    def test_returns_a_list(self):
        self.put("40/1", 0)
        result = self.m.current_trams()
        self.assertIsInstance(result, list)
        self.assertEqual(len(result), 1)
        self.assertEqual(result[0]["id"], "40/1")

    def test_stale_trams_removed(self):
        self.put("40/1", 0)
        self.put("40/2", self.m.STALE_AFTER + 30)
        ids = sorted(t["id"] for t in self.m.current_trams())
        self.assertEqual(ids, ["40/1"], "a tram unseen for longer than STALE_AFTER must not be returned")

    def test_stale_trams_deleted(self):
        self.put("40/2", self.m.STALE_AFTER + 30)
        self.m.current_trams()
        self.assertNotIn("40/2", self.m.trams, "stale trams should also be deleted from the dict")

    def test_empty(self):
        self.assertEqual(self.m.current_trams(), [])


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        MODULE = sys.argv.pop(1)
    unittest.main(verbosity=2)
