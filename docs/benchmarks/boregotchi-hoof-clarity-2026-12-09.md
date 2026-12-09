# Creator controls, household receipts and terminal wall work

Base: main `1cf1a4764dc2afa3ac99f509a71244a61a10d0e3`.
Scope: original BOREagotchi and Universe's Hoof on GBA, PlayStation,
PlayStation 2 and Dreamcast.

## Creator: keep the useful controls visible

The original editor's rotating hints replaced its editing and menu controls
for three of four hint periods. On the smaller screen, even the ordinary
prompt priorities could discard START Menu before a secondary shortcut.
The real input/frame regression reproduced the missing menu route before
the fix.

The main bar now retains the selected row's action and START Menu.
Secondary turn, section and available undo/redo hints use the remaining
space. Handheld row help moves to the existing detail footer after four
seconds on an unchanged row; changing the value or selection restores its
immediate detail. Long help scrolls from its beginning, while preset and
locked-part browsing retain their apply/unlock feedback. The larger layout
keeps its second help line.

The reused marquee also measures the actual width of its final suffix.
Button icons are wider than ordinary letters; a character-count-only limit
could otherwise leave the last letter of the explanation permanently hidden.

The review's final row names the actual action, Move in! or Save changes,
instead of Open. Input mappings, every option, story unlocks, confirmation,
undo history and save behavior are unchanged. The retained bar's cache key
uses the prompt contents rather than the address of a temporary array.

## Hoof: explain the selected plan and its outcome

The preview names its selected plan within the existing header. Accepted
work practice shows the real predicted skill and next-work wage in the
same positions as the committed receipt. Preview and receipt share the
resident/resource rendering helpers. The preview combines its return
prompts, and the receipt drops the practice fee already quoted by the menu.
The menu still states the six-fund cost and one-day commitment.

The work menu's existing explanatory row gives the number of successful
practices needed for the next wage tier. It derives this from the current
skill and the existing `8 + skill / 20` wage rule. A first practice can
increase skill without increasing wages. At skill 100 it reports completion;
refused and cancelled previews do not display a fictitious skill gain.

The preview-only notice, live-save feedback and separate confirmation stay
visible. No new commands, simulation rules, cached model state or checkpoint
fields are introduced. Native captures cover all three button-label sets,
the centered 320x240 viewport, both residents, unchanged and increased
wages, the final capped gain, refusal, cancellation, need-driven housemate
actions and maximum resource/day counters. These native images are layout
evidence; they do not substitute for the console journeys.

## GBA: terminal columns already close an open window

Every production column begins with a positive-height viewport. Both the
assembly partial-boundary path and the C fallback finish immediately when
the remaining window closes. Consequently, the terminal wall/map-edge path
always starts from an open window. Once it sets top equal to bottom, that
window necessarily differs from its saved pre-boundary state.

Four redundant ARM instructions which compare those windows are removed.
The clipping checkpoint is still written, including the existing full-list
overwrite behavior. Partial boundaries keep their original comparison.
There is no new cache, reduced detail, smaller viewport or omitted scene
content. The actual ARM oracle covers the terminal path independently of
the face sampler and existing outdoor-to-door fixtures.

The paired measurement workflow builds baseline and candidate with the
same compiler and emulator. It checks ARM pixels/calling conventions,
engine DDA fixtures, both memory ledgers, every ordinary moving census
window and complete deterministic combat/Library frame parity. Helper
cycle savings and linked memory changes must be reported separately from
ordinary drawn FPS. Removing four instructions does not establish a
whole-game speedup.

## Verification and scope

The focused creator suite passes 74 tests. Its new regressions first
reproduce the disappearing Menu route and hidden final help letter, then
cover prompt fitting with three controller layouts, both resolutions and
English/Spanish bold text. Another check compares 350 retained and fully
redrawn frames per resolution without changing the draft. The story-lock
captures remain byte-identical. Pick, Hear and Save changes retain the
existing English fallback in Spanish; this is not a completed translation.

The complete Hoof slice suite passes locally with PlayStation prompts under
ASan/UBSan, including 11,377 real controller/save-feedback checks, 11,934
footprint-journey checks and 3,151 journal checks. Default and Dreamcast
prompt controller runs also pass. Local LeakSanitizer is disabled because
this executor runs under ptrace; address and undefined-behavior checks
remain active, and CI retains its existing sanitizer configuration.

The integration review and release manifest record the exact combined
source, paired rendering results, four console workflows and artifact
hashes. No existing memory, frame-rate, full-image, save or controller gate
is relaxed. Steady 30 drawn FPS, the 120x80 GBA minimum, physical-console
verification, larger households and the remaining Hoof campaign remain on
the [objective ledger](../PORT_OBJECTIVES.md).
