#!/bin/sh
# dcrun_verdict.sh - dcrun with the script's own verdict as the exit status.
#
#   dcrun_verdict.sh DCRUN FLYCAST.so IMAGE [dcrun options]
#
# The pinned Flycast core sometimes crashes while it unloads, after a script
# has passed (SIGILL, exit 132: README.md). As in the dc/tests runners, such a
# run counts as passed when its last verdict line says "0 failures". Any other
# failure keeps its status.
log=$(mktemp) || exit 2
trap 'rm -f "$log"' EXIT
"$@" >"$log" 2>&1
rc=$?
cat "$log"
if [ $rc -eq 132 ] && grep -q '^dcrun: .* 0 failures$' "$log"; then
    echo "dcrun_verdict: the core crashed while unloading; the script had passed"
    rc=0
fi
exit $rc
