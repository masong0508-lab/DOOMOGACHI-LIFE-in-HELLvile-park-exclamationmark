# Original game and ports: save and controller recovery

The owner asked to continue both games, improve the original game and its
ports, preserve older content, and push verified updates directly to main.
Integrate first-game PR #18 (`91bd4d6d`) and sequel PR #16 (`bec3930`) without
replacing their newer work with older implementations. The sequel remains a
separate native prototype under `sequel/`; this does not make it a console ROM.

## Preserve the existing work

The audit of all 14 open PRs found no submitted reviews or unresolved inline
threads. PR #18 includes the exact heads of #7–#15 and #17. The seven remaining
#5 changes are retained or evolved in that integration; #6's card repair is a
patch duplicate of integrated `97c0826e`. Preserve those newer implementations.
Retain PR #16's 20 commits, 52-file change set, tests, and preproduction notes.

PR #18 already repairs the older PS2 bank-selection fault: a transient read
must not authorize truncating the sole good save. Preserve that repair, its
fault-injection and large-save tests, and its single-payload load optimization.
The new source changes below address still-open save and input problems.

## Free Play quick save

When the current island is known not to own an occupied slot, START in its
open START menu must ask the existing default-No overwrite question. A later
failed read must not erase that knowledge or bypass the question. Cancel keeps
the old save and current binding. Accept uses the ordinary save routine; only
success binds the new island and closes its menu.

Bound islands and slots known to be empty keep the existing two-press shortcut.
A successful explicit erase can authorize the next manual quick save, while
automatic saving stays disabled so the erased island is not recreated merely
by waiting. An unsuccessful erase cannot authorize a silent replacement.
Keep menu order, save formats, and the J7 input budget unchanged.

The erase menu refreshes its preview before authorizing the empty-slot
shortcut. A positively observed old save overrides a reported erase success.
On PS1, require the BIOS to acknowledge each observed file's deletion before
accepting an absent directory entry; exercise both save filenames through the
public platform adapter in a host regression.

Exercise real scene input, saved contents, default-No and B cancellation,
acceptance, repeated quick saves, explicit erase, failed reads and failure
paths. Capture the settled confirmation at both 240x160 and 320x240.
The existing initial new-island probe still cannot distinguish a missing save
from unreadable media through the current platform API; this pass must not
claim a universal guarantee for initially unreadable or swapped media.

## GBA input

A physical A or B held across `input_eat()` stays swallowed until that key is
released, even when SELECT changes its synthetic X/Y meaning. A swallowed
SELECT still modifies a genuinely fresh face-button press. Cover both keys
and both release orders, the actual city-return scene, and separate PS1
Triangle behavior. Keep normal remapping and repeat behavior.

## Dreamcast recovery

START plus both analog triggers above the existing halfway threshold provides
the stock controller's emergency return. Keep START+Y as logical SELECT. Use
an out-of-band raw flag and the existing 45-tick global recovery timer. At 44
ticks stay in the scene; at 45 return to the hub or from a hub to the title.
Trigger once per hold, and reset the timer on release.

No gameplay button or analog movement should occur during the rescue hold.
Afterward, the held START/Y and trigger components stay consumed until release.
Suppress both a trigger's digital button and analog pressure while waiting
for it to return to rest, including 150→127→128 threshold rebound. A fresh
squeeze after rest must work. Preserve other ports' START+SELECT behavior.

## Verification and publication

Use regression failures before fixes and an independent review. Run the full
native core suite, scripted playthroughs and journeys at both resolutions,
generated-file checks, Dreamcast and PS2 host checks, and every Hoof prototype
suite against the integrated core. Keep memory, performance, content and
rendering gates intact. No heap allocations or framebuffers are added.

Publish the verified tree and both histories by a normal fast-forward of main,
checking its expected head immediately before the update. Run the real console
CI builds afterward and report actual outcomes. Never force-push or drop older
content to make a merge pass.
