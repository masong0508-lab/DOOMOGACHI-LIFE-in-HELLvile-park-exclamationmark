"""Independent console fixtures: rates are EE time, never a screenshot FPS."""
import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from cadence_log import summarize_cadence


def record(window, **changes):
    values = dict(mode="480p", window=window, elapsed_us=4004000,
                  vblank_irqs=240, logic_ticks=120, gs_uploads=12,
                  gs_flips=120, refresh_holds=120, skipped_refreshes=0,
                  max_vblank_gap=1, zero_vblank_iterations=0,
                  update_draw_max_us=5000, audio_max_us=500,
                  frame_prepare_max_us=1000, gs_submit_wait_max_us=15000,
                  hold_wait_max_us=16667)
    values.update(changes)
    return "PS2_CADENCE " + " ".join(f"{k}={v}" for k, v in values.items()) + "\n"


class CadenceLogTests(unittest.TestCase):
    def test_requires_three_complete_windows_after_warmup(self):
        result = summarize_cadence("boot\n" + "".join(record(i) for i in range(1, 5)))
        self.assertEqual(result["status"], "cadence_recorded")
        self.assertEqual(result["count"], 4)
        self.assertEqual(result["measured_windows"], 3)
        totals = result["totals"]
        self.assertEqual(totals["elapsed_us"], 12012000)
        self.assertEqual(totals["logic_ticks"], 360)
        self.assertEqual(totals["gs_uploads"], 36)
        self.assertAlmostEqual(result["rates_per_ee_second"]["logic_ticks"], 29.97002997)
        self.assertAlmostEqual(result["rates_per_ee_second"]["vblank_irqs"], 59.94005994)
        self.assertNotIn("fps", result)
        self.assertEqual(result["phase_maxima_us"]["hold_wait_max_us"], 16667)

    def test_missing_truncated_or_unavailable_is_not_a_measurement(self):
        self.assertEqual(summarize_cadence("Qt: 60 FPS\n")["status"], "not_forwarded")
        for count in (1, 2, 3):
            with self.subTest(count=count):
                self.assertEqual(summarize_cadence("".join(record(i) for i in range(1, count+1)))["status"],
                                 "insufficient_windows")
        self.assertEqual(summarize_cadence("PS2_CADENCE unavailable=timer\n")["status"], "unavailable")
        self.assertEqual(summarize_cadence(record(1) + "PS2_CADENCE mode=480p window=2\n")["status"],
                         "invalid_samples")
        self.assertEqual(summarize_cadence("".join(record(i) for i in (1, 2, 3)) + record(4).rstrip("\n"))["status"],
                         "invalid_samples")
        self.assertEqual(summarize_cadence("".join(record(i) for i in (1, 2, 3)) + record(4)[:-2])["status"],
                         "invalid_samples")

    def test_broken_counters_cannot_become_rates(self):
        cases = [dict(gs_uploads=121), dict(logic_ticks=0), dict(elapsed_us=0),
                 dict(elapsed_us=3999999), dict(mode="480x"),
                 dict(vblank_irqs=239), dict(skipped_refreshes=1),
                 dict(max_vblank_gap=0), dict(zero_vblank_iterations=241),
                 dict(gs_flips=119), dict(refresh_holds=118),
                 dict(audio_max_us=4004001), dict(logic_ticks="-1")]
        cases.append(dict(vblank_irqs=481, skipped_refreshes=241, max_vblank_gap=2))
        cases.append(dict(vblank_irqs=4, skipped_refreshes=3,
                          zero_vblank_iterations=239, max_vblank_gap=2))
        for change in cases:
            with self.subTest(change=change):
                result = summarize_cadence(record(1, **change))
                self.assertEqual(result["status"], "invalid_samples")
                self.assertNotIn("rates_per_ee_second", result)

    def test_window_reset_duplicate_and_mode_switch_are_rejected(self):
        for tail in (record(1), record(3), record(2, mode="480i", gs_flips=240,
                                                refresh_holds=0, hold_wait_max_us=0)):
            with self.subTest(tail=tail):
                self.assertEqual(summarize_cadence(record(1)+tail)["status"], "invalid_samples")

    def test_valid_interrupt_gaps_and_zeros_are_retained_not_hidden(self):
        result = summarize_cadence(record(1) + "".join(
            record(i, vblank_irqs=242, skipped_refreshes=3,
                   zero_vblank_iterations=1, max_vblank_gap=4) for i in (2, 3, 4)))
        self.assertEqual(result["status"], "cadence_recorded")
        self.assertEqual(result["totals"]["skipped_refreshes"], 9)
        self.assertEqual(result["totals"]["zero_vblank_iterations"], 3)
        self.assertEqual(result["max_vblank_gap"], 4)

    def test_interlaced_flips_are_separate_from_logic_and_uploads(self):
        result = summarize_cadence("".join(record(i, mode="480i", gs_flips=240,
                                                 refresh_holds=0, hold_wait_max_us=0)
                                           for i in range(1, 5)))
        self.assertEqual(result["status"], "cadence_recorded")
        self.assertAlmostEqual(result["rates_per_ee_second"]["gs_flips"], 59.94005994)
        self.assertAlmostEqual(result["rates_per_ee_second"]["gs_uploads"], 2.997002997)

    def test_known_warmup_is_discarded_and_complete_raw_samples_remain(self):
        result = summarize_cadence(record(1, elapsed_us=9000000, update_draw_max_us=8000000) +
                                   "".join(record(i) for i in (2, 3, 4)))
        self.assertEqual(len(result["samples"]), 4)
        self.assertEqual(result["discarded_warmup_windows"], 1)
        self.assertEqual(result["phase_maxima_us"]["update_draw_max_us"], 5000)

    def test_windows_overlapping_controller_input_stay_out_of_aggregate(self):
        text = "".join(record(i, elapsed_us=9000000 if i <= 3 else 4004000,
                              update_draw_max_us=8000000 if i <= 3 else 5000)
                       for i in range(1, 7))
        result = summarize_cadence(text, warmup_windows=3)
        self.assertEqual(result["status"], "cadence_recorded")
        self.assertEqual(result["discarded_warmup_windows"], 3)
        self.assertEqual(result["measured_windows"], 3)
        self.assertEqual(result["totals"]["elapsed_us"], 12012000)
        self.assertEqual(result["phase_maxima_us"]["update_draw_max_us"], 5000)
        self.assertEqual(summarize_cadence(text, warmup_windows=4)["status"], "insufficient_windows")
        self.assertEqual(summarize_cadence(text, warmup_windows=20)["status"], "insufficient_windows")


if __name__ == "__main__":
    unittest.main()
