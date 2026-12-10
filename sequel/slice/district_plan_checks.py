"""Controller routes and independent saved-state receipts for the district plans.

These branch existing earned saves. They never change needs or resources to
make a plan succeed. The small table describes these specific five workdays,
not a second implementation of the household scheduler.
"""
import struct

from home_day_checks import home_snapshot, require


PLAN_ROUTES = {
    "bulk": "hold RIGHT 105\nhold UP 32\nshot market-front\npress A\npress DOWN\n",
    "shift": "hold DOWN 32\nhold RIGHT 152\nshot lab-work-front\npress A\n",
    "learn": "press L\npress A\npress R\npress DOWN\n",
    "personal": "press A\npress R\n",
    "outing": "press A\npress R\npress DOWN\npress DOWN\n",
}
PLAN_RESULTS = {"bulk": 13, "shift": 9, "learn": 10, "personal": 11, "outing": 12}


def plan_route(plan):
    """Read/cancel/reopen through the actual menu, then commit and save once."""
    entry = PLAN_ROUTES[plan]
    reopen = "press A\n" + ("press DOWN\n" if plan == "bulk" else "")
    if plan in ("learn", "personal", "outing"):
        reopen += "press R\n" + "press DOWN\n" * (0 if plan == "personal" else 1 if plan == "learn" else 2)
    return (entry + f"shot {plan}-plan\npress SELECT\n"
            f"expect-log Hoof: home preview result={PLAN_RESULTS[plan]}\nshot {plan}-preview\n"
            f"press A\nshot {plan}-preview-returned\npress B\n" + reopen +
            f"hold A 12\nwait 1\nexpect-log Hoof: home day plan={plan}\nshot {plan}-result\n"
            "press START\nexpect-log Hoof: save ok\nhold A 12\nwait 80\n"
            f"press B\npress LEFT\nshot {plan}-household\npress B\n")


def restart_route(plan):
    return (f"wait 80\npress B\npress LEFT\nshot {plan}-restored-household\npress B\n"
            "press START\nexpect-log Hoof: save ok\n")


def check_district_day(before, after, plan, position_tolerance=0):
    old, new = home_snapshot(before), home_snapshot(after)
    # day, funds, food, serial increment, final position, active flag;
    # each resident's fullness, energy, social, health, action, work skill.
    expected = {
        "bulk": (1, 59, 14, 2, (640, 736), 6,
                 ((73, 70, 77, 85, 3, 20), (73, 57, 77, 85, 6, 30))),
        "shift": (2, 77, 14, 1, (1248, 864), 6,
                  ((61, 42, 69, 85, 6, 20), (61, 29, 69, 85, 6, 30))),
        "learn": (2, 83, 8, 2, (220, 864), 7,
                  ((61, 35, 81, 85, 7, 30), (61, 41, 81, 85, 7, 40))),
        "personal": (3, 83, 7, 1, (220, 864), 7,
                     ((89, 60, 73, 89, 4, 30), (49, 66, 73, 89, 4, 40))),
        "outing": (4, 83, 7, 1, (220, 864), 7,
                   ((77, 36, 100, 89, 5, 30), (37, 42, 100, 89, 5, 40))),
    }
    day, funds, food, events, position, flags, people = expected[plan]
    if plan == "bulk" and struct.unpack_from("<I", before, 40)[0] == 1:
        events += 1  # DC reuses its saved, read-only Jules work-menu checkpoint.
    require(old["day"] == day - 1 and new["day"] == day and new["serial"] == old["serial"] + events,
            f"{plan}: navigation/confirmation repeated or skipped a real day/event")
    require((new["funds"], new["food"], new["materials"]) == (funds, food, 6),
            f"{plan}: the real fee, wages, portions or kitchen return is wrong")
    actual_position = struct.unpack_from("<HH", after, 436)
    require(sum(abs(a-b) for a, b in zip(actual_position, position)) <= position_tolerance and
            struct.unpack_from("<I", after, 40)[0] == 0,
            f"{plan}: the journey did not reach its real station as Riley")
    # The home route stops four units west of the actual home anchor.
    # Timing tolerance must still stay within the real interaction radius.
    station = (224, 864) if plan in ("learn", "personal", "outing") else position
    require(sum(abs(a-b) for a, b in zip(actual_position, station)) <= 40,
            f"{plan}: the final position is outside the station interaction range")
    keys = ("hunger", "energy", "social", "health", "action", "wage_skill")
    for i, (person, values) in enumerate(zip(new["people"], people)):
        require(tuple(person[k] for k in keys) == values and person["id"] == i and
                person["flags"] == (7 if i else flags) and person["reserved"] == 0,
                f"{plan}: resident {i} did not complete the expected actual activity")
        require(person["peer"] == (1-i if plan == "outing" else 0xFFFFFFFF),
                f"{plan}: shared activity peer changed")
    require(before[440:508] == after[440:508] and after[492:508] == bytes(16),
            f"{plan}: field, music, witness or relief history changed, or reserved save bytes were used")
    # Switching the active resident legitimately changes HFL1's actor and
    # checksum, while its life budget/death event and all research stay put.
    require(before[32:40] == after[32:40] and before[44:48] == after[44:48] and
            before[52:88] == after[52:88], f"{plan}: life history or institutional research changed")
    return new


def check_district_restart(before, after):
    require(after[12:432] == before[12:432] and after[436:508] == before[436:508],
            "cold restart/resave changed a district day, needs, resources, presence or credits")
    return home_snapshot(after)
