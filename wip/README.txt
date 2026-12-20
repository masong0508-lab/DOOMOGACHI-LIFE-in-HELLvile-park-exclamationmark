Work in progress from agent worktrees is saved here automatically. Apply with git am / git apply.
Not merged: unreviewed.

Reviewed 2026-12-20 (Claude, Hoof checks task). The ten files that were here are in git history
(before this commit). Nothing in them was left to apply:
- agent-a1c4d1b2f86205fff, agent-a90ecc4e47f715a12, agent-a954f5d63309cbc3b, agent-af954f85ce71ffafe:
  every commit had already landed on main under the same subject.
- agent-a67a7b4d89ff02552: landed, including both Dreamcast audit notes in SPRITES.md.
- agent-ae9ce6686a6d3b3c7: the billboard UV fix and the matte landed; the PS1 640x480 2x picture
  was tried and reverted inside the same patch set, so it adds nothing.
- agent-aa4a735d56295f3d0: main.c already has plat_checker. Its uncommitted diff builds a PS1
  field3d/p3_*.c renderer whose files were never saved, so it cannot build. Dropped.
- agent-a6b0d4e58e91cd776: moves the PS2 GS field to sequel/slice/field3d. It was cut from an
  older tree: it no longer applies, and redoing it would drop the Dreamcast in-place sort
  (b0cae6e) and the 19:35 field additions. Dropped; redo the move from main if it is still wanted.
  Its uncommitted Dreamcast diff depends on that move. Dropped with it.

Still being written (2026-12-20 00:54): the save job keeps updating agent-a6b0d4e58e91cd776
(shared field3d move) and agent-aa4a735d56295f3d0 (PS1 GTE/GPU field), and added
agent-a01ae4b7a42d92739. Other sessions are working on these right now, so they are kept here
unapplied. Review them again once their sessions finish.
