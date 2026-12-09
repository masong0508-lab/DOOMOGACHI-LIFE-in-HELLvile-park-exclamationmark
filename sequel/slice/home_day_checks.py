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
        r"Hoof: home day plan=(supper|routine|care|shop) day=(\d+) food=(\d+) serial=(\d+) kitchen=(\d+)", log)]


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


def check_home_care(before, after, kitchen=None):
    """Check the care day independently of the game's decoder and log.

    The encounter comes from the saved HFP1/HFT1 founder seeds and date.
    Callers without a serial log (PS2) still verify its exact food effect.
    """
    old, new = home_snapshot(before), home_snapshot(after)
    require(new["day"] == old["day"] + 1 and new["serial"] == old["serial"] + 1,
            "Rest and eat must commit one actual day and one event")
    require(old["food"] >= 2 and new["funds"] == old["funds"] and new["materials"] == old["materials"],
            "care needs two real servings, preserves materials and cannot also pay wages")
    require(before[272:280] == before[352:360] == b"HFP1HFT1" and before[489] == 4,
            "care requires the two saved founders and filed relief order")
    seeds = [struct.unpack_from("<I", before, pos)[0] for pos in (292, 372)]
    roll = seeds[0] ^ ((seeds[1] * 0x85ebca77) & 0xFFFFFFFF) ^ ((new["day"] * 0x9e3779b1) & 0xFFFFFFFF)
    roll ^= roll >> 16
    roll = (roll * 0x7feb352d) & 0xFFFFFFFF
    roll ^= roll >> 15
    portions = 2 if (roll & 3) == 0 else 0
    require(kitchen is None or kitchen == portions // 2,
            "care's kitchen log disagrees with the saved founders and actual day")
    require(new["food"] == min(99, old["food"] - 2 + portions),
            "care must spend two servings and apply only the existing day's bounded kitchen return")
    for a, b in zip(old["people"], new["people"]):
        require((a["flags"] & 3) == 3 and b["flags"] == a["flags"] and b["id"] == a["id"] and
                b["peer"] == 0xFFFFFFFF and b["action"] == 4,
                "both present adults must retain their identities and record existing REST activities")
        health = max(0, a["health"] - (5 if a["hunger"] <= 12 else 0))
        require(b["hunger"] == min(100, max(0, a["hunger"] - 12) + 40) and
                b["energy"] == min(100, max(0, a["energy"] - 10) + 35) and
                b["social"] == max(0, a["social"] - 8) and b["health"] == min(100, health + 4),
                "care must apply daily hunger/energy/social costs before the meal and recovery")
        require(b["wage_skill"] == a["wage_skill"] and b["reserved"] == a["reserved"] == 0,
                "care changed employment skills or consumed reserved household bytes")
    require(after[436:508] == before[436:508] and after[492:508] == bytes(16),
            "care changed position, field/music/relief history or the reserved checkpoint tail")
    require(after[32:88] == before[32:88], "care changed the life ledger, research or learned skills")
    for pos in (272, 352):
        require(after[pos:pos + 64] == before[pos:pos + 64] and
                after[pos + 68:pos + 76] == before[pos + 68:pos + 76],
                "care changed resident identity, ancestry, lifespan or vice history")
    return new


def check_home_shop(before, after, kitchen=None):
    """Verify the actual post-care provision run from the physical save.

    This route has two fed, rested founders; the active adult shops and
    the other takes the existing paid work activity. Its expected costs,
    activity IDs and needs are independent of the C model and console log.
    """
    old, new = home_snapshot(before), home_snapshot(after)
    actor = struct.unpack_from("<I", before, 40)[0]
    require(actor in (0, 1) and before[489] == 4,
            "shopping route requires a founder and the filed relief order")
    require(new["day"] == old["day"] + 1 and new["serial"] == old["serial"] + 1,
            "shopping must commit exactly one actual day and event")
    require(old["funds"] >= 12 and old["food"] <= 97,
            "purchase needs twelve opening funds and space for both portions")
    seeds = [struct.unpack_from("<I", before, pos)[0] for pos in (292, 372)]
    roll = seeds[0] ^ ((seeds[1] * 0x85ebca77) & 0xFFFFFFFF) ^ ((new["day"] * 0x9e3779b1) & 0xFFFFFFFF)
    roll ^= roll >> 16
    roll = (roll * 0x7feb352d) & 0xFFFFFFFF
    roll ^= roll >> 15
    portions = 2 if (roll & 3) == 0 else 0
    require(kitchen is None or kitchen == portions // 2,
            "shopping's kitchen log disagrees with saved seeds and day")
    wage = 8 + old["people"][1-actor]["wage_skill"] // 20
    require(new["funds"] == old["funds"] - 12 + wage and
            new["food"] == min(99, old["food"] + 2 + portions) and
            new["materials"] == old["materials"],
            "shopping must charge twelve, buy two portions, and pay only the other resident's actual wage")
    for i, (a, b) in enumerate(zip(old["people"], new["people"])):
        require(a["hunger"] >= 57 and a["energy"] >= 50 and a["social"] >= 58 and a["health"] >= 35,
                "the shopping route must begin with fed, rested founders")
        require((a["flags"] & 7) == 7 and b["flags"] == a["flags"] and b["id"] == a["id"] and
                b["peer"] == 0xFFFFFFFF and b["action"] == (3 if i == actor else 6),
                "active founder must SHOP while the other founder WORKs, without social peers")
        require(b["hunger"] == a["hunger"] - 12 and b["energy"] == a["energy"] - (15 if i == actor else 28) and
                b["social"] == a["social"] - 8 and b["health"] == a["health"],
                "shopping/work must apply ordinary daily needs and the real activity's energy cost")
        require(b["wage_skill"] == a["wage_skill"] and b["reserved"] == a["reserved"] == 0,
                "shopping altered employment skill or consumed reserved bytes")
    require(after[436:508] == before[436:508] and after[492:508] == bytes(16),
            "shopping changed position, story/score/witness credits or the reserved tail")
    require(after[32:88] == before[32:88], "shopping changed the life ledger, research or learned skills")
    for pos in (272, 352):
        require(after[pos:pos + 64] == before[pos:pos + 64] and
                after[pos + 68:pos + 76] == before[pos + 68:pos + 76],
                "shopping changed resident identity, ancestry, lifespan or vice history")
    return new


def check_shop_negative_controls(before, after):
    """The wire oracle must reject plausible wrong results with valid CRCs."""
    actor = struct.unpack_from("<I", before, 40)[0]
    cases = [(96, "<I", 12, "free purchase"), (96, "<I", -12, "double charge"),
             (100, "<H", -2, "missing provisions"), (92, "<I", 1, "duplicate day"),
             (28, "<I", 1, "duplicate event"),
             (108 + actor*16 + 10, "B", 5, "missing shopping energy cost"),
             (108 + actor*16 + 13, "B", 3, "shopper also worked"),
             (489, "B", -1, "lost relief credit")]
    for at, fmt, delta, label in cases:
        bad = bytearray(after)
        struct.pack_into(fmt, bad, at, struct.unpack_from(fmt, bad, at)[0] + delta)
        for start, stop in ((24, 88), (20, 268), (4, 432), (0, 508)):
            struct.pack_into("<I", bad, stop, zlib.crc32(bad[start:stop]))
        try:
            check_home_shop(before, bytes(bad))
        except AssertionError:
            continue
        raise AssertionError(f"shopping wire checker accepted {label}")
    return len(cases)
