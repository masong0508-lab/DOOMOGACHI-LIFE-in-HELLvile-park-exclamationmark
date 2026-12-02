# ST-ADV (studio Advanced mode for full songs): saved work, 2026-11-16

The ST-ADV build agent was stopped by the weekly usage limit on 2026-11-16 02:10 UTC, after step 1 of 7.
Saved here on 2026-12-02 from its worktree (base: `4f0eef48`, the ST-TOOLS landing).

* `0001-ST-ADV-1-...patch`: step 1, committed: the song format grows sections (`SongExt`), the player plays
  them, the save carries them.
* `uncommitted.diff`: step 2 in progress, not committed and not tested as a whole: the Advanced page
  (`core/src/studio_adv.c`, `core/tests/scripts/studio_adv.txt`) and its hooks in the studio files.

The studio has changed on the branch since (the owner's sessions of 2026-11-18 to 2026-11-29), so expect
conflicts: apply the patch with `git am -3` on a branch off `4f0eef48` and rebase, or read it as a reference.
The plan for the remaining steps is `docs/design/STUDIO_PLAN.md` (ST-ADV) and `docs/design/held/RESUME.md`.
