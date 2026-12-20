Work in progress from agent worktrees is saved here automatically. Apply with git am / git apply.
Not merged: unreviewed.

Reviewed 2026-12-20 18:20 (Claude, Hoof checks task). Every patch that was here has landed on the
front branch and in main, so the files were removed (they stay in git history):
- agent-a01ae4b7a42d92739: the PS2 GS town (ps2/src/town3d), merged as commits.
- agent-a6b0d4e58e91cd776: the shared field3d move and the Dreamcast PVR field, merged in e85d759.
- agent-aa4a735d56295f3d0 (+ uncommitted diff): the PS1 GTE 3D field (HOOF_PS1_FIELD=gte3d), merged in 59828b2.
- a1c4d1b2, a67a7b4d, a90ecc4e, a954f5d6, ae9ce668, af954f85: landed earlier (see the 00:54 review in history).
If the save job adds a patch again, check whether its commits are already in main before applying it.
