# Hoof field camera on Dreamcast and PlayStation 2

The perspective walk renders the midpoint of a collision-checked move, then its endpoint on the following refresh. One game tick still advances the resident four world units. Both ports sample button edges on the intermediate refresh. The simulation, Studio sequencer and audio producer advance once per game tick. Contact with a wall produces no artificial camera movement.

The Dreamcast uses the SH-4 timer for the 30 Hz simulation. On a 60 Hz output it occasionally gives one refresh to a tick to stay synchronized with the audio clock. PAL 50 Hz retains the previous timer-paced presentation. The PS2 ISO uses NTSC interlaced output and updates the GS texture on the intermediate field when the perspective camera moves. Both overhead maps retain their integer pixel grid. Static notebook, Studio and title UI retain their existing schedules.

## Disc measurements on December 2, 2026

The baseline discs came from revision `66b0c904`. Both verifiers boot the production disc, drive its controller path and sample the displayed park between the HUD bars. The counters below measure changes between adjacent images during steady directional input. They exclude button transitions, saves and loading.

| Target and route | Baseline changed / refreshes | Updated changed / refreshes | Logic |
| --- | ---: | ---: | --- |
| Flycast NTSC, home → west rim → east soil → specimen → lab → home | 728 / 1,451 | 1,518 / 1,518 | 728 and 760 measured game ticks respectively |
| Play! NTSC fields, east from home, north to the rim, south, west | 608 / 1,220 | 1,219 / 1,220 | One update per two GS fields |

Flycast core `12a7f18` reported 59.83 Hz. The baseline delivered 30.02 distinct field pictures per emulated second and the updated disc delivered 59.83. The verifier reads actual Dreamcast VBlank interrupts from guest RAM since Flycast can emit just one video callback for two display refreshes. The final run passed all route actions, including delivery and switching residents, with zero dropped PVR primitives or AICA underruns.

Play! 0.70 on Linux used Qt OpenGL and Mesa llvmpipe. The probe hashes pixels immediately before each emulator window swap. The 520×418 capture window delivered 26.16 and 56.88 different images per wall-clock second respectively. Scaled to 60 display fields, the measurements correspond to 29.90 and 59.95 distinct images. A second updated-disc run at the larger default window changed on every one of its 1,220 measured fields. A 60 Hz interlaced display presents two fields per complete scan. These counts describe different camera images on successive fields. Physical consoles and PAL displays were not measured.

| Disc | SHA-256 |
| --- | --- |
| Baseline Dreamcast CDI | `72be5e11483be55c7d55f1f554f42f8219699e060cc774a3872beafbb0cb2ce5` |
| Updated Dreamcast CDI | `46468435f4c2de42778b47d5b8323067a805c80a19a4687c3062eee92c97c004` |
| Baseline PS2 ISO | `410e7d36310694283fdeef3770173c3b4b6b2e5bbafc96b867c98107c14b16e2` |
| Updated PS2 ISO | `9a917f93863029a10c6b16b78f7da3c2c2be6a5426e71fec76df5eb47e51ed55` |

## December 3 field study build

The discs with the south-peg tracing, its choir phrase and the revised terrain renderer were built from the source at `d4e5dfbe`. The same controller routes produced the following results.

| Disc and emulator | Changed camera images | Timing |
| --- | ---: | --- |
| Dreamcast CDI, Flycast NTSC | 1,518 of 1,518 refreshes | 59.83 Hz output and 760 simulation ticks in the measured walking windows. The route had zero dropped drawing primitives and zero audio underruns. |
| PS2 ISO, Play! NTSC | 1,219 of 1,220 interlaced fields | 59.95 different images per 60 fields and 59.56 per wall-clock second at a 520×418 emulator window size. |

These measurements cover walking in the opening district. The Dreamcast CDI SHA-256 is `18a5da0c314a66e74822406025a8eec7315ea69de01b7d3903855aa0edef3f63` and the PS2 ISO SHA-256 is `4373e43f5fd364a92186cf0dc328e6a14b340b618e693d4201c3049d3bb53680`. The GBA cartridge follows a separate 30 Hz schedule. [GBA terrain measurements](benchmarks/hoof-field-terrain-batching-2026-12-03.json)

### Drum kit and direct bandstand entrance

The December 3 drum-kit build repeated the controller walks on its shipping discs. Flycast showed distinct terrain on all 1,518 of 1,518 measured refreshes at 59.83 Hz while the household simulation advanced 760 ticks. Play! showed distinct camera images on all 1,220 measured interlaced fields, at 59.60 per wall-clock second. The Dreamcast CDI SHA-256 is `4175bd9b05e58498d1f6cbd1aaad277437f5135ecd4918c69c56e6fee2a4398b` and the PS2 ISO SHA-256 is `e77a0f4249d92653bdc49f9b804e3a8e7226f8d2db7b8f5eb018a661a6ef1538`.

On mGBA the solo drum loop drew 30.0 FPS at 30.0 logic ticks per second over 90 ticks. Frame work averaged 6.5 ms and peaked at 8.6 ms. The controller test also restored the grid from cartridge flash and compared its picture with the saved edit. [Controller route](../sequel/slice/test_gba.py)

## Reproduce

With KallistiOS and the Flycast libretro core configured, run the Dreamcast target from the repository root.

```sh
make -C dc hoof-cadence FLYCAST=/path/to/flycast_libretro.so
```

It writes `dc/build/hoof/hoof-cadence.csv` with the guest VBlank count, logic count, draw count, controller mask and field hash. Each walking leg must change the image on at least 97% of refreshes, while the tick count remains within 49–51% of the refresh count across the route.

For PS2, build the disc with PS2SDK and gsKit, then run the Linux Play! binary under X11. The test requires a C compiler, OpenGL development headers and libraries, xdotool, and an unused output directory for its memory card and controller profile.

```sh
make -C ps2 hoof-disc
xvfb-run -a python3 ps2/tests/hoof_cadence.py /path/to/Play ps2/build/hoof_ps2.iso /tmp/hoof-ps2-cadence
```

The test waits for displayed fields before changing direction, so a slower host still walks the intended distances. The output directory contains the raw scanout timestamps and hashes in `swaps.csv` and the four measured intervals in `windows.csv`. Each interval must change on at least 97% of output refreshes. The script also reports wall-clock throughput so host slowdown is visible.
