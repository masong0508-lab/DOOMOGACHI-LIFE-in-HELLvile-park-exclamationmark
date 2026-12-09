# Home Together save feedback

Actual GBA cartridge captures from the December 8, 2026 follow-up, using
libmGBA 0.10.5 and the ordinary controller harness. The game was built with
Arm GNU 13.2.Rel1. Cartridge SHA-256:

`b93870eeb5e16c0834005939bb1c28f1129b52971ac956519a82e6096453dad6`

## Saving while choosing a plan

START saves the current world and briefly replaces the footer with the
result of that attempt. Selecting or reading a plan does not spend a day.

![Home Together, Day 0, with Fieldwork saved in the footer](plan-saved.png)

## A new day still needs its own save

Confirming supper creates Day 1 and clears the older save confirmation.
The result shows the actual resident needs and kitchen return, with START
available to save the new state.

![Home Together, Day 1, with the normal START Save footer](day-unsaved.png)

The same footer path also shows a failed save attempt. Controller tests
cover success, unavailable and foreign media, held START, both plans and
results, cancellation, notice expiry, and a cold restart. The checkpoint
format is unchanged. These screenshots establish the GBA presentation;
the other console builds have their own controller and storage gates.
