"""Independent wire checks shared by the console home-day journeys."""
import re
import struct
import zlib


def require(ok, message):
    if not ok:
        raise AssertionError(message)


def home_snapshot(wire):
    """Decode the saved HFS1/HFW1/HFH1 layout without the game decoder."""
    require(len(wire) == 512 and wire[:8] == b"HFS1HFW1", "expected a 512-byte Hoof checkpoint")
    require(zlib.crc32(wire[:508]) == struct.unpack_from("<I", wire, 508)[0], "checkpoint CRC changed")
    at = 4 + 16
    require(wire[at:at + 8] == b"HFH1HFC1", "household/campaign header changed")
    require(wire[at + 84] == 2, "the field study must keep both real residents")
    people = []
    for i in range(2):
        pos = at + 88 + 16*i
        values = struct.unpack_from("<II8B", wire, pos)
        people.append(dict(zip(("id", "peer", "flags", "hunger", "energy", "social",
                                "health", "action", "wage_skill", "reserved"), values)))
    return {"generation": struct.unpack_from("<I", wire, 8)[0],
            "serial": struct.unpack_from("<I", wire, at + 8)[0],
            "day": struct.unpack_from("<I", wire, at + 72)[0],
            "funds": struct.unpack_from("<I", wire, at + 76)[0],
            "food": struct.unpack_from("<H", wire, at + 80)[0],
            "materials": struct.unpack_from("<H", wire, at + 82)[0],
            "people": people}


def home_events(log):
    return [(plan, *map(int, values)) for plan, *values in re.findall(
        r"Hoof: home day plan=(supper|routine) day=(\d+) food=(\d+) serial=(\d+) kitchen=(\d+)", log)]


def check_home_cancel(before, after):
    old, new = home_snapshot(before), home_snapshot(after)
    require(all(new[k] == old[k] for k in ("day", "funds", "food", "materials")),
            "opening or cancelling plans must not spend a day or household resources")
    # Arrival changes the active person's PRESENT flag; the menu must not
    # change either resident's needs, identity, peer or featured activity.
    for a, b in zip(old["people"], new["people"]):
        require(all(b[k] == a[k] for k in a if k != "flags") and b["flags"] == (a["flags"] | 1),
                "cancelled plans changed a resident beyond arriving home")
    require(after[460:508] == before[460:508], "cancelled plans changed field or relief credits")
    return new


def check_home_supper(before, after, kitchen):
    old, new = home_snapshot(before), home_snapshot(after)
    # These routes keep the shipped Riley/Jules seeds and make their first
    # supper on day one. That fixed encounter returns two portions; do
    # not trust a self-reported kitchen=0 and silently accept its absence.
    require(old["day"] == 0 and kitchen == 1, "the founders' first supper must include the day-one kitchen return")
    require(new["day"] == 1 and new["serial"] == old["serial"] + 1,
            "one supper must commit exactly one day and one event")
    require(new["funds"] == old["funds"] and new["materials"] == old["materials"] and
            new["food"] == min(99, old["food"] - 2 + 2*kitchen),
            "supper must spend two food, with only the bounded kitchen return")
    for i, (a, b) in enumerate(zip(old["people"], new["people"])):
        require(b["id"] == a["id"] and b["peer"] == new["people"][1-i]["id"] and b["action"] == 5,
                "both residents must record reciprocal SOCIAL activities")
        require(b["hunger"] == min(100, max(0, a["hunger"] - 12) + 35) and
                b["energy"] == max(0, a["energy"] - 14) and
                b["social"] == min(100, max(0, a["social"] - 8) + 25),
                "supper needs must include the ordinary daily costs and the shared meal")
    require(after[460:492] == before[460:492] and after[492:508] == bytes(16),
            "supper must preserve HFX5, music, witness and relief credits without using reserved bytes")
    return new


def check_home_routine(before, after):
    old, new = home_snapshot(before), home_snapshot(after)
    require(old["day"] == 1 and new["day"] == 2 and new["serial"] == old["serial"] + 1,
            "ordinary R Rest must still commit exactly one home day")
    # These controller routes have just shared their first meal. Both
    # healthy adults have enough food/rest/social to work on day two;
    # the shipped Riley/Jules seed has no kitchen return on that day.
    wages = sum(8 + p["wage_skill"] // 20 for p in old["people"])
    require(new["food"] == old["food"] and new["materials"] == old["materials"] and
            new["funds"] == old["funds"] + wages,
            "reopening plans or resting repeated a meal/kitchen/relief reward")
    for a, b in zip(old["people"], new["people"]):
        require(a["hunger"] >= 57 and a["energy"] >= 50 and a["social"] >= 58 and a["health"] >= 35,
                "the routine checkpoint no longer starts with two rested, fed adults")
        require(b["id"] == a["id"] and b["peer"] == 0xFFFFFFFF and b["action"] == 6 and
                b["hunger"] == a["hunger"] - 12 and b["energy"] == a["energy"] - 28 and
                b["social"] == a["social"] - 8 and b["health"] == a["health"],
                "R Rest did not preserve the normal needs-first household routine")
    require(after[460:508] == before[460:508], "the routine changed completed story/music credits")
    return new
