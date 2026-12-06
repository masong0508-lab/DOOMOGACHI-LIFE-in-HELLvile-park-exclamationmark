#!/bin/sh
# selftest.sh BUILD - dcrun's own tests against the mock core (owner:
# dreamcast). Checks the script commands, the mailbox, PNG writing,
# determinism (two runs, byte-identical PNGs) and the exit status on
# failures and timeouts.
set -u
B=${1:-build}
here=$(cd "$(dirname "$0")" && pwd)
out=$B/selftest
rm -rf "$out"
mkdir -p "$out/a" "$out/b"
run() { "$B/dcrun" "$B/mockcore.so" mock.elf --mailbox 8c010000 --run-dir "$out/run" --fresh "$@"; }
ok=0; bad=0
check() { if [ "$1" = "$2" ]; then ok=$((ok+1)); else echo "selftest: $3 (exit $1, wanted $2)"; bad=$((bad+1)); fi; }

run --script "$here/selftest.txt" --shots "$out/a" >"$out/a.log" 2>&1; check $? 0 "selftest.txt run 1"
run --script "$here/selftest.txt" --shots "$out/b" --quiet >"$out/b.log" 2>&1; check $? 0 "selftest.txt run 2"
for f in title held_up vmu; do
    [ -s "$out/a/$f.png" ] || { echo "selftest: $f.png missing"; bad=$((bad+1)); continue; }
    if cmp -s "$out/a/$f.png" "$out/b/$f.png"; then ok=$((ok+1)); else echo "selftest: $f.png differs between runs"; bad=$((bad+1)); fi
done
cmp -s "$out/a/title.png" "$out/a/held_up.png" && { echo "selftest: title and held_up are the same picture"; bad=$((bad+1)); }
run --script "$here/selftest.txt" --shots "$out/h" --half --quiet >/dev/null 2>&1; check $? 0 "--half run"
run --script "$here/sync.txt" --sync --shots "$out/s" >"$out/sync.log" 2>&1; check $? 0 "sync.txt (--sync)"
run --script "$here/fail_log.txt" --quiet >/dev/null 2>&1; check $? 1 "expect-log failure"
run --script "$here/fail_scene.txt" --quiet >/dev/null 2>&1; check $? 1 "expect-scene failure"
run --script "$here/fail_ticks.txt" --quiet >/dev/null 2>&1; check $? 1 "expect-ticks failure"
run --script "$here/fail_load.txt" --quiet >/dev/null 2>&1; check $? 1 "failed load"
run --script "$here/fail_towncrc.txt" --quiet >/dev/null 2>&1; check $? 1 "expect-town-crc failure"
run --script "$here/fail_savefail.txt" --quiet >/dev/null 2>&1; check $? 1 "save-must-fail on a save that works"
run --script "$here/story_cmds.txt" --quiet >"$out/story.log" 2>&1; check $? 0 "story_cmds.txt (lang, hero, ending-seen, story-done, story-fp)"
run --script "$here/fail_item_count.txt" --quiet >/dev/null 2>&1; check $? 1 "expect-item count mismatch"
run --script "$here/fail_item_unknown.txt" --quiet >/dev/null 2>&1; check $? 1 "expect-item unknown item"
run --script "$here/fail_lang.txt" --quiet >/dev/null 2>&1; check $? 1 "expect-lang failure"
run --script "$here/fail_hero.txt" --quiet >/dev/null 2>&1; check $? 1 "expect-hero failure"
run --script "$here/fail_storyfp.txt" --quiet >/dev/null 2>&1; check $? 1 "story-fp failure"
run --script "$here/console.txt" --console --quiet >/dev/null 2>&1; check $? 0 "--console: test flags 0 but the FMV bit"
run --script "$here/console_fmv.txt" --console --fmv --quiet >/dev/null 2>&1; check $? 0 "--console --fmv: test flags 0"
run --script "$here/console_fmv.txt" --fmv --console --quiet >/dev/null 2>&1; check $? 0 "--fmv --console: test flags 0"
run --script "$here/fmv_only.txt" --fmv --quiet >/dev/null 2>&1; check $? 0 "--fmv: test flags 3"
run --script "$here/waitlog.txt" --quiet >"$out/waitlog.log" 2>&1; check $? 0 "wait-log, print-frames"
grep -q '^frames boot: [0-9]* video frames since power-on' "$out/waitlog.log"; check $? 0 "print-frames printed"
run --script "$here/fail_waitlog.txt" --quiet >/dev/null 2>&1; check $? 1 "wait-log timeout"
run --script "$here/fail_towncrc2.txt" --quiet >/dev/null 2>&1; check $? 1 "expect-town-crc 0xCRC mismatch"
run --frames 100000 --timeout 1 --quiet >/dev/null 2>&1; check $? 1 "timeout"
"$B/dcrun" "$B/mockcore.so" mock.elf --mailbox 8c020000 --run-dir "$out/run" --frames 30 --quiet >/dev/null 2>&1
check $? 1 "no mailbox magic"
"$B/dcrun" /nonexistent.so mock.elf >/dev/null 2>&1; check $? 2 "missing core"
echo "selftest: $ok ok, $bad failed"
[ "$bad" = 0 ]
