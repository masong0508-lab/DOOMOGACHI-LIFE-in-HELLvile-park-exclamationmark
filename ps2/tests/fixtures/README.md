# Hoof home-day controller checkpoint

`hoof_home_plans.hfs` is the unchanged 512-byte HFS1 checkpoint produced by
the real GBA cartridge after completing fieldwork, both observations and the
linen relief order, then walking home, opening and cancelling Home Together,
and pressing Start to save. It has both original residents at home on day
zero. No saved flags, needs, food, IDs, position or checksum were synthesized.

Source: `b481127c1553e574197c1048ca2736d024d8d083`. The frozen cartridge's
SHA256 is `5e97145878d866f2570f436df292142146657fc899399b76bd58ff245496d99c`.
The fixture's SHA256 is
`0b374e9817b544f38b3aeb6812a1e0c4bf6a8371148ff137a7ba4a006fa08e21`.
`hoof_home_plans.json` records the complete input flash checksum, exact
controller route and decoded household state.

To reproduce from this source using the GBA compiler and libmGBA harness:

```sh
make -C gba hoof harness
python3 sequel/slice/test_gba.py --rom gba/build/hoof.gba \
  --harness gba/build/harness --out /tmp/hoof-controller-source
python3 ps2/tests/fixtures/make_hoof_home_fixture.py \
  --rom gba/build/hoof.gba --harness gba/build/harness \
  --relief-save /tmp/hoof-controller-source/relief.sav \
  --out /tmp/hoof-home-fixture \
  --fixture /tmp/hoof_home_plans.hfs \
  --source-commit b481127c1553e574197c1048ca2736d024d8d083
sha256sum /tmp/hoof_home_plans.hfs
```

The PS2 journey copies this genuine portable checkpoint into a separate
file-backed Play! memory card. Every subsequent state is produced by the
shipping PS2 ISO through mapped controller input and normal libmc saves.
The independent `sequel/slice/home_day_checks.py` decoder checks the saved
effects of cancellation, supper, the kitchen return, menu routine and R1
Rest. Card generation and the preserved rollback bank are checked separately.
The cold-boot test checks that reading plans does not auto-write the card, then
explicitly saves the running game's memory and compares all persisted fields
to the pre-boot checkpoint. The original fresh-disc/walking/card test remains
separate and its card must remain unchanged by the home-day runs.
