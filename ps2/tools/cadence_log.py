"""Validate PS2_CADENCE records without treating GS flips as drawn images.

The diagnostic uses the guest EE timer. These rates cannot establish host
emulation speed, actual changed-image scanout, or physical-console speed.
"""
import re

COUNTERS = ("vblank_irqs", "logic_ticks", "gs_uploads", "gs_flips",
            "refresh_holds", "skipped_refreshes", "zero_vblank_iterations")
PHASES = ("update_draw_max_us", "audio_max_us", "frame_prepare_max_us",
          "gs_submit_wait_max_us", "hold_wait_max_us")
FIELDS = frozenset(("mode", "window", "elapsed_us", "max_vblank_gap", *COUNTERS, *PHASES))


def _check(sample):
    """Relationships follow loop boundaries, independent of any FPS target."""
    s = sample
    if s["mode"] not in ("480i", "480p"):
        return "unknown video mode"
    if not 1 <= s["window"] <= 300 or s["elapsed_us"] < 4000000:
        return "incomplete diagnostic window"
    if any(s[name] > 0xffffffff for name in (*COUNTERS, "max_vblank_gap")):
        return "counter exceeds its guest width"
    if not s["logic_ticks"] or not s["gs_flips"] or not s["vblank_irqs"]:
        return "no completed logic, flip or VBlank progress"
    if s["gs_uploads"] > s["logic_ticks"]:
        return "uploads exceed original-game logic ticks"
    iterations = s["gs_flips"] + s["refresh_holds"]
    zeros = s["zero_vblank_iterations"]
    skipped = s["skipped_refreshes"]
    if zeros > iterations or s["vblank_irqs"] != iterations - zeros + skipped:
        return "interrupt and loop-boundary counts disagree"
    gap = s["max_vblank_gap"]
    if not 1 <= gap <= min(s["vblank_irqs"], skipped + 1) or (skipped and gap < 2):
        return "invalid maximum interrupt gap"
    if skipped > (iterations - zeros) * (gap - 1):
        return "skipped interrupts exceed the observed maximum gap"
    if any(s[name] > s["elapsed_us"] for name in PHASES):
        return "phase peak exceeds its complete window"
    if s["mode"] == "480p":
        if s["gs_flips"] != s["logic_ticks"] or abs(s["gs_flips"] - s["refresh_holds"]) > 1:
            return "progressive flips/holds disagree with the original-game schedule"
    elif s["refresh_holds"] or s["hold_wait_max_us"] or abs(s["gs_flips"] - 2*s["logic_ticks"]) > 1:
        return "interlaced flips disagree with the original-game schedule"
    return None


def summarize_cadence(text, *, warmup_windows=1):
    if not isinstance(warmup_windows, int) or warmup_windows < 1:
        raise ValueError("At least the first complete window must be discarded")
    samples, errors, unavailable = [], [], []
    for line_number, line in enumerate(text.splitlines(keepends=True), 1):
        if "PS2_CADENCE" not in line:
            continue
        if not line.endswith("\n"):
            errors.append(f"line {line_number}: unterminated record")
            continue
        record = line[line.index("PS2_CADENCE") + len("PS2_CADENCE"):].strip()
        if record.startswith("unavailable="):
            unavailable.append(record)
            continue
        pairs = re.findall(r"(\w+)=([^\s]+)", record)
        fields = dict(pairs)
        if (len(pairs) != len(FIELDS) or set(fields) != FIELDS or
                " ".join(f"{k}={v}" for k, v in pairs) != record or
                any(not re.fullmatch(r"[0-9]+", value)
                    for key, value in pairs if key != "mode")):
            errors.append(f"line {line_number}: malformed or truncated record")
            continue
        sample = {key: value if key == "mode" else int(value) for key, value in pairs}
        error = _check(sample)
        if sample["window"] != len(samples) + 1:
            error = "missing, duplicate or reset window number"
        if samples and sample["mode"] != samples[0]["mode"]:
            error = "video mode changed within one capture"
        samples.append(sample)
        if error:
            errors.append(f"line {line_number}: {error}")
    measured = samples[warmup_windows:]
    result = dict(status="not_forwarded", count=len(samples), samples=samples,
                  requested_warmup_windows=warmup_windows,
                  discarded_warmup_windows=min(len(samples), warmup_windows),
                  measured_windows=len(measured), required_measured_windows=3,
                  errors=errors, unavailable=unavailable,
                  limitations=["Rates use emulated EE time; host speed is separate.",
                               "GS flips can repeat images; changed uploads are not scanout FPS.",
                               "Phase maxima are peaks, not percentiles or exclusive phase totals."])
    if errors:
        result["status"] = "invalid_samples"
    elif unavailable:
        result["status"] = "unavailable"
    elif samples:
        result["status"] = "insufficient_windows"
        if len(measured) >= 3:
            totals = {name: sum(s[name] for s in measured) for name in ("elapsed_us", *COUNTERS)}
            seconds = totals["elapsed_us"] / 1000000
            result.update(status="cadence_recorded", mode=samples[0]["mode"], totals=totals,
                          rates_per_ee_second={name: totals[name] / seconds for name in COUNTERS},
                          phase_maxima_us={name: max(s[name] for s in measured) for name in PHASES},
                          max_vblank_gap=max(s["max_vblank_gap"] for s in measured))
    return result
