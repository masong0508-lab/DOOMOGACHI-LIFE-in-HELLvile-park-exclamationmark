#!/usr/bin/env python3
"""ovl_plan.py - split the PS1 game's scene code into CD-loaded overlays
(owner: ps1). Stdlib only, deterministic.

    ovl_plan.py --readelf R --out-ld F.ld --out-c F.c [--report] OBJ...

The whole EXE (code, const data, BSS) must fit in the console's 2 MB of
RAM, and the game's scenes no longer do (docs/PS1.md section 3). Most of
that code only runs while its own scene is on screen, so it is linked
into overlays: groups of input sections that share one address range
(two "slots", see src/overlay.c) and are read from the disc when a scene
of the group is entered.

What may go into an overlay is decided from the relocations of the
object files (built with -ffunction-sections -fdata-sections), not by
hand:

  * every .text.* / .rodata.* section of a group's objects (GROUPS below)
    is a candidate; .data / .bss always stay resident;
  * a section is RESIDENT if resident code or data can reach it. The
    roots are everything outside the groups (platform, foundation, the
    SDK) and every section whose address escapes into memory at run
    time (a function or table address taken by code: a callback that
    resident code may call later). The only edges that are NOT followed
    are the four function pointers of a scene's `const DoomoScene`
    (SCENE_*), because scene.c calls those through plat_scene_code(),
    which loads the scene's overlay first;
  * the rest of a group is reachable only through its scenes' entry
    points; a section that two groups need is made resident;
  * a call listed in GUARDED (resident platform code calling a group's
    function only after ovl_code_in() said the group is in the slot) is
    not followed either: its target belongs to its own group.
  * a shared core file named in SHARED is no root: each of its sections
    is resident or joins the one group that reaches it, by the same rules;
  * a group named in HOLD takes nothing new (its loads stay as long as
    they were): its held callbacks, table strings and shared code stay
    resident;
  * the string literals of a file's tables arrive one per section
    (tools/strsec.py), so only the strings resident code or data can
    reach stay resident (STR_WHOLE below: the groups that set the slot's
    size keep an object's strings together, as before the split).

Outputs: a linker script fragment (OVERLAY statement with one output
section per group, inserted before .ctors) and a C table mapping scene
structs to overlay ids (src/overlay.c reads it).
"""
import argparse
import os
import collections
import re
import subprocess
import sys

# object basename (without .c.obj) -> group; first match wins
GROUPS = [
    ("creator",  r"creator(_\w+)?$|part_meta(_data)?$|part_icons(_rle)?$"),   # CR1 catalog; CR6 grid; CR7 icons
    ("studio",   r"studio(_\w+)?$"),
    ("concert",  r"concert_\w+$"),
    ("dream",    r"dream(_gfx)?$"),
    ("exorcism", r"exorcism(_gfx|_scene)?$|backdrop$"),   # SP7: the retained stage only the exorcism uses
    ("pet",      r"pet(_gfx|_scene)?$"),
    ("fishcook", r"fish_\w+$|cook_\w+$"),
    ("minigame", r"mg(_\w+)?$"),
    ("library",  r"lib_\w+$"),
    ("combat",   r"levels(_\w+)?$|lv_script$|arena(_modes)?$|combat(_\w+)?$|actor(_\w+)?$|weld_gfx$"),
    ("workshop", r"workshop$|weld_game$|weld_slice$"),   # S2-9: the sliced weapon picture is the workshop's
    ("island",   r"fp_island(_gfx)?$"),
    ("freeplay", r"fp_(apartments|family|graveyard|newisland|news|options|resident|roster|saveload|shop|title|unlocks)$|playas_scene$"),
    # the story's cutscenes with their Grumbleguts renderer are a group of
    # their own: story.c only pushes SCENE_CUTSCENE (a scene edge), so the
    # story group stays under the slot with them out
    ("cutscene", r"cutscene(_\w+)?$|story_feast$|grumbleguts_gfx$"),   # S2: cutscene_ch12
    # --- S3: SCENE_CUTX (the Ch3-4 stages) and the Say It picks: a scene
    # edge from the story like SCENE_CUTSCENE, but a group of its own so the
    # cutscene group does not grow (C4); it draws with its own primitives ---
    # (2026-12-29) the credits too: a scene of their own, and the story group had become the one that sets the slot
    ("cutx",     r"cutstage$|story_summit$|credits$"),
    # --- end S3 ---
    # --- S2 (for H3, SPEC C4/C5): the story's minigames (SCENE_STORY_MG, its
    # S4 / S5 registry rows, SCENE_STORY_TIMING) are scene edges from the
    # story, so they are a group of their own and the story group stays in
    # its slot ---
    ("storymg",  r"story_mg(_\w+)?$|story_timing$"),
    # --- end S2 ---
    ("story",    r"story(_\w+)?$|overworld(_\w+)?$"),
    ("gallery",  r"ui_gallery$"),
    # --- H4 (for H3, SPEC C3/C6): the dream house; house_api.c stays resident ---
    ("home",     r"home(_\w+)?$|room_ref$|furn_data$"),
    # Keep conversation-only sections in the Talk scene's slot. The
    # planner still traces resident callers such as saves, the sim and
    # the story quest log, and keeps their dependencies resident.
    ("talk",     r"talk_(act|db|dm|gen|lex|outcome|plan|quest|safe|save|scene|traits)$"),
    # --- end H4 ---
]
OVL_KINDS = (".text", ".rodata")

# --- SP3 / P-I1: groups whose scene keeps tables in the slot after its code
# (plat_scene_scratch(), src/overlay.c): bytes the slot must leave free after
# the group. The island's recorded rect lists (fp_island_gfx.c,
# FP_ISLAND_SCRATCH in fp_island.h; keep the two equal). The linker script
# grows the slot if a group gets too big to leave it (it never does today:
# the slot is set by bigger groups), so the room is there by construction. ---
# S2-9: the workshop's sliced weapon picture keeps its state there (weld_slice.c
# struct Ws, ~100 B: no resident BSS; WS_SCRATCH there asserts that it fits:
# keep the two equal).
SCRATCH = {"island": 20480, "workshop": 256}
# --- end SP3 ---

# --- H3 (SPEC C4/C5): the house group borrows the 3D views' tables. Its
# code and catalog do not fit the slot (the slot is the biggest group and
# every KB more is resident headroom lost), so the group is linked lower,
# over these .bss sections, which the linker script puts right below the
# slot: world.c's per-map light / wall-height tables and view3d.c's
# visibility stamps. They are only ever written by world_sync() and
# plat_view3d(), and nothing of the house draws a 3D view; both call
# ovl_borrow_take() (src/overlay.c) first, which unloads the house and has
# them rebuilt. A lender may also be plain scratch that its code clears
# before every use and that only runs while the house is out (H4: the
# combat bot's path search). Object base -> its borrowed sections; then the
# groups that load at the start of the borrowed range. ---
BORROW = (("world", (".bss.g_world_wtop", ".bss.g_world_corner")),
          ("view3d", (".bss.s_vis", ".bss.s_vlist")),
          # H4: the combat bot's path search (combat_bot.c): scratch that
          # every search clears and fills, and only combat searches
          ("combat_bot", (".bss.first_dir", ".bss.queue", ".bss.target_bits")),
          # G0: the memory card's block buffer (memcard.c): scratch that
          # every card read / write fills first. Card I/O runs only from
          # save_game() / load_game() and the harness, never from the
          # house's code (its group is out first: ovl_borrow_take()), and
          # the 8 KB it lends cut the slot to the combat group's size
          ("memcard", (".bss.s_blk",)))
# CR7/CR9: the creator borrows the same .bss too (its part icons and catalog made it the biggest
# group): nothing of it draws a 3D view, syncs the world or touches the card, and the scenes under
# it rebuild what it overwrote (ovl_borrow_take) like after the house
# ST-ADV PS1 pages (third try): the studio borrows it too. With ST-ADV in, the studio group is 170,176 B and set the slot
# (172,032 B; the second try failed on CI with 37,920 B left). Linked over the 53,776 B of .borrow it needs only
# about 116 KB of the slot, so the biggest non-borrowing group (story, 129,912 B) sets it again. Nothing of the studio
# draws a 3D view (levels_select / combat do), syncs the world, runs the combat bot or touches the card (save_game is
# called by freeplay / story code, and memcard.c calls ovl_borrow_take() first): the same reading as the creator's
BORROW_GROUPS = ("home", "creator", "studio")
# --- end H3 ---

# --- H4 (for H3, SPEC C4): parts of a group. Code that only one mode of
# a group's scene needs (a visit, Hold the Door), or only one of its
# scenes (HomeMart), is linked into PARTS that all start where the rest
# of the group (its common code) ends: they overlap, so the group costs its
# common code plus its biggest part. src/overlay.c loads a part after its
# group: for a scene whose entry points are in it (ps1_ovl_scene_part), or
# when the group's common code asks (plat_code_part(): core part id =
# position in the list, from 1, platform.h PLAT_PART_*). A part's section
# that another part can reach (through any path) is common code instead,
# and the parts are NOCROSSREFS. The common code calls into a part only
# while that part is in (home_draw.c: H->part); --report lists those
# edges for review. Only for BORROW_GROUPS (linked last). ---
PARTS = {
    "home": (("visit", r"home_visit$"), ("defend", r"home_defend$"), ("mart", r"home_mart$"),
             ("roomtest", r"room_test$"),
             # H4: the own house's Build-mode operations (home_build.c: walls,
             # themes, the door / window skins, groups, blueprints), asked for
             # by home_draw.c (want_build) when the owner opens one of them
             ("build", r"home_build$")),
}
# --- end H4 ---

# Callbacks that never escape their group: functions whose address is taken
# only to be called back SYNCHRONOUSLY by code of the same file, before that
# code returns (a draw function handed to a cache builder, a per-item hook
# of a loop), and never stored where resident code could call it later.
# Every entry is reviewed by hand; the planner still checks that each taker
# of the address is in the function's own group, and anything a resident
# taker reaches stays resident through the normal closure, so a wrong entry
# can only cost RAM, never put a live callback into an unloaded slot -
# except for the one thing the planner cannot see: a pointer passed on to
# resident code and stored. Do not list a function whose pointer goes to a
# ui_* / scene / save callback, a registry or any variable.
#   object base -> function names
LOCAL_CALLBACKS = {
    # grumbleguts_gfx.c: fig_fn goes to gg_build / gg_blit (the layer cache
    # renders it at once); hang_direct / hang_blit go to lantern_string,
    # which calls them per lantern. All three in the cutscene group.
    "grumbleguts_gfx": ("fig_fn", "hang_direct", "hang_blit"),
    # story_feast.c: lantern_fn goes to gg_cache_image (renders at once).
    "story_feast": ("lantern_fn",),
    # the Library wings: row goes to lib_list(), which draws the visible
    # rows with it and returns (lib_common.c).
    "lib_almanac": ("row",), "lib_bestiary": ("row",), "lib_gallery": ("row",),
    "lib_items": ("row",), "lib_jukebox": ("row",), "lib_trophies": ("row",),
    "lib_weapons": ("row",),
    # (CL4) the Field Guide's list rows: the same lib_list() callback.
    "lib_help": ("row",),
    # fp_roster.c: cmp_res is the comparator of fp_sort_u16() (a shell sort).
    "fp_roster": ("cmp_res",),
    # H4: home_draw.c's menu rows: label_* go to its own draw_list_rows(),
    # which draws the visible rows with them and returns (home group).
    "home_draw": ("label_main", "label_catalog", "label_theme", "label_bp",
                  "label_room", "label_group"),
    # RAM headroom 2026-11-12. fp_island_gfx.c: the draw_*_body functions go to
    # its own lr_run(), which runs the body at once (or replays its recorded
    # rects) and returns. lr_tap is put into ui_raster.c's ur_tap by C() / E()
    # around ONE ui_fill_circle / ui_fill_ellipse call and taken out again
    # before they return: the resident rasteriser calls it only inside that
    # call, with the island group in the slot. 10.6 KB of the island's drawing
    # were resident for these seven addresses.
    "fp_island_gfx": ("draw_glints_body", "draw_land_body", "draw_patches_body", "draw_roads_body",
                      "draw_walkers_body", "draw_weather_body", "lr_tap"),
    # fp_title.c: pc_* go to its own logo_snap(), which paints the piece
    # with them twice (measure, then into the logo's image) and returns.
    "fp_title": ("pc_pill", "pc_in", "pc_vile"),
}

# --- G0 (task #79): callbacks of a scene's modals. A function whose address
# is handed to a resident modal scene (ui_modal.c: ui_confirm, ui_text_entry;
# ui_dialog.c: ui_choice, ui_say_done) is called back by that modal once it
# closes - from resident code, but only through scene_callback_begin() /
# scene_callback_end() (scene.h), which load the code of the scene the modal
# was opened over (the first non-overlay scene of the stack: the modals are
# the only overlay scenes) for the call. A function whose address the group
# keeps in state only its own code reads and calls (the studio's st_popup /
# st_pick_citizen / ask_dirty: studio.pop_done, pk.done) is just as safe.
# So these do not escape. Every entry is reviewed by hand against its call
# sites; the planner still checks that every taker of the address is code of
# the function's own group, and keeps the function resident otherwise. Not
# listed (they stay resident): callbacks given to fp_pick / fp_pick_act (the
# picker is a scene of the freeplay group: the caller's group is not in the
# slot when it calls back), to ui_list hooks kept in resident variables
# (ui_list_locked_fn), to a registry or to the harness (hcmd.c), and the
# combat group's (combat is the biggest group: what it would take in makes
# the slot bigger).
#   object base -> function names
MODAL_CALLBACKS = {
    # Both are passed only to ui_confirm while Concert remains the owner.
    # Chart removal's refresh must stay with its song/lyrics overlay closure.
    "concert_scene": ("confirm_stop", "confirm_remove_single"),
    "creator": ("cb_discard", "cb_name", "cb_nick", "cb_reset"),
    "creator_grid": ("cb_find",),                 # CR6: the grid's search (ui_text_entry)
    "exorcism_scene": ("cb_exit", "cb_name", "cb_prayer", "cb_to_tools", "cb_water",
                       "cb_lost_choice", "cb_lost_confirm", "cb_typed"),
    # SP7: the church backdrop's painter and key list (backdrop.h): handed to stage_begin /
    # plat_stage_begin (on the PS1 the weak default, which never calls it) and kept in the
    # const exo_church_family, which only backdrop.c (same group) reads; the GBA and the
    # native runner call them, never the PS1
    "exorcism_gfx": ("exo_church_backdrop", "exo_church_keys"),
    # F-phase family wizard + member screens: every callback goes to ui_choice / ui_confirm /
    # ui_text_entry only (wz_neighbour goes to fp_pick: PICK_CALLBACKS below)
    "fp_apartments": ("house_pick",),
    # (RAM headroom 2026-11-12) mem_flowers: the memorial's ui_choice
    "fp_family": ("care_all", "care_top_pick", "do_remove", "do_renamed", "do_uplift", "member_act",
                  "role_done", "role_more", "will_pick", "will_recall", "wz_kind", "wz_named", "wz_pron",
                  "wz_stage", "mem_flowers", "family_time_pick", "meal_pick",
                  "help_send", "help_pick", "help_cancel", "help_away_pick"),
    "fp_graveyard": ("cb_grave",),
    "fp_island": ("cb_name_island", "cb_pet_name", "cb_title"),
    "fp_newisland": ("cb_ask_name", "cb_name", "cb_seed"),
    # E11: cb_adult is the Mature row's "Are you 18 or older?" confirm
    # U2: cb_preset is the Quick page's "Apply this preset?" confirm
    # CL4: cb_tips_reset is "Show all tips again?" (ui_confirm only)
    "fp_options": ("cb_adult", "cb_defaults", "cb_monster_final", "cb_monster_typed", "cb_preset",
                   "cb_tips_reset"),
    # (RAM headroom 2026-11-12) cb_manage is the citizen page's "What would you like to do?"
    # (ui_choice only): with it resident, do_action and everything it opens were too (6 KB)
    "fp_resident": ("cb_advice", "cb_help_choice", "cb_monster_typed", "cb_rest_final",
                    "cb_rest_first", "cb_manage"),
    "fp_roster": ("cb_search",),
    "fp_saveload": ("cb_erase1", "cb_erase2", "cb_load", "cb_overwrite"),
    # (RAM headroom 2026-11-12) the finished-story menu (ui_choice) and its "A new world as a
    # villager?" (ui_confirm; finished_pick also calls it directly)
    "fp_title": ("finished_pick", "fresh_world_go"),
    "overworld": ("title_yes",),
    "pet_scene": ("on_named",),
    # new-life confirms (ui_confirm only); (RAM headroom 2026-11-12) the profile row's leave
    # confirm and its two name entries (ui_text_entry)
    "playas_scene": ("nl_done", "nl_start", "pf_leave", "pf_renamed", "pf_join"),
    "story_mg": ("te_cb",),
    "studio": ("leave_choice",),
    # ST-ADV (PS1 pages, second try): the Advanced ORDER screen's popup callbacks. Each is passed to st_popup() only
    # (studio.pop_done, read by the studio group's own st_popup code), all inside studio_adv.c
    "studio_adv": ("name_done", "key_done", "tempo_done", "fade_done", "newpart_done", "arrange_tools", "part_tools",
                   "ly_tools", "box_tools", "grid_more", "grid_tools"),
    "studio_edit": ("notes_tools", "order_tools", "song_tools", "title_done", "range_tools", "helper_tools", "chord_pick",
                    "chord_all_pick", "phrase_pick", "groove_pick", "groove_page2_pick", "harm_pick"),
    "studio_grid": ("drum_tools", "chord_tools"),
    # ask_dirty forwards do_new / do_template / inspire_begin only to the
    # studio's own st_popup, or invokes the clean-song path immediately.
    "studio_file": ("confirm_delete", "confirm_load", "confirm_overwrite", "do_new",
                    "do_template", "slot_menu", "muse_done", "inspire_begin"),
    "studio_play": ("play_menu_done",),
    "studio_words": ("fill_menu", "choir_tools", "harmony_chosen", "voice_part_chosen", "lyric_tools",
                     "member_menu", "lyric_done", "pick_done"),
    "ui_gallery": ("on_choice", "on_confirm", "on_hell_done", "on_name"),
    "workshop": ("scrap_done", "weld_go"),
}
# --- end G0 ---

# --- HOUSE CHARACTERS FLAT (owner 2026-11-12; docs/PS1.md "No 3D models in houses"): platform files
# that belong to a group, and the guarded calls that reach them.
# PLAT_GROUPS: ps1/src object base -> group. model.c is the player's third-person chibi. Since the
# house draws everyone as a billboard, only plat_view3d (view3d.c, resident) calls it, and only for a
# CAM_THIRD_PERSON view with a player sprite: the combat group's views (combat.c; levels_select.c's
# preview has no player sprite). prims.c (3.6 KB, the chibi's boxes and blobs) is NOT listed: with
# it the combat group would pass the slot's size and the slot grows in 2 KB steps. Add it here when
# the combat group has 3.7 KB to spare under the slot (--report: "slot demand").
# GUARDED: (caller object base, callee object base, callee function). The caller is resident code
# that calls the function only when ovl_code_in(k) (src/overlay.c; k = the entry's position here,
# ps1.h OVL_CODE_*) says the callee's group is in the slot, and does without it otherwise (view3d.c
# falls back to the player's billboard). So the call does not make the callee resident, and a wrong
# guess about who calls plat_view3d can cost a picture, never a jump into another group's code. The
# planner fails the build when the callee would be resident after all: its address escapes, or
# something else reaches it (resident code, or another group's: house code calling the model, say).
# The owner's rule and 4 KB of RAM would otherwise go quietly. ---
PLAT_GROUPS = {"model": "combat"}
GUARDED = (("view3d", "model", "model_player_draw"),)
# --- end HOUSE CHARACTERS FLAT ---

# --- RAM headroom 2026-11-12: callbacks given to the citizen picker by its own group. fp_pick() /
# fp_pick_act() (fp_roster.c) keep the function in the picker's state, and the picker's finish_pick()
# calls it from the picker's own update, i.e. with the picker's group (free play) in the slot. So a
# callback of a free-play screen is called with its code loaded and need not be resident; one of
# another group (the island's cb_treat / cb_exorcise / cb_open) is not listed and stays resident.
# The planner checks that every taker is code of the function's group AND that this group is the
# picker's (PICKER below); anything else stays resident.
#   object base -> function names
PICKER = "fp_roster"
PICK_CALLBACKS = {
    "fp_family": ("wz_neighbour",),     # the family wizard's "Who moves in?"
    "fp_resident": ("cb_introduce",),   # the citizen page's "Introduce to..."
}

# --- RAM headroom 2026-11-12: the string literals of file-scope tables. tools/strsec.py gives each
# its own section (.rodata.str1.4.LC<n>), so the closure below keeps resident exactly the strings
# resident code or data can reach, and the rest move with their group. A group that sets the slot's
# size must not grow by its strings (the slot grows in 2 KB steps, and every step is resident RAM
# lost): for the groups named here an object's table strings stay together, all resident as soon as
# one of them is (what the linker did before the split). Take a group off the list when it has
# room under the slot again. The HOLD groups below keep theirs together too.
STR_WHOLE = ("story", "home")
RX_STR = re.compile(r"\.rodata\.str1\.\d+\.LC\d+$")

# --- RAM headroom 2026-11-12: shared modules. A core file outside the GROUPS (the UI kit, the item
# catalog, the fishing / cooking effects, free play's helpers) was resident as a whole, the parts
# only one screen family calls included. For the files named here (object base; core/src and
# core/gen) every .text / .rodata section is a candidate like a group's own:
# resident when resident code or data can reach it or its address escapes; else, when the scenes of
# exactly ONE group reach it, it joins that group (it only runs, or is read, with that group in the
# slot: the argument that holds for the group's own files); reached by two groups it stays resident.
# The file's .data / .bss stay resident, and a scene defined in such a file is a resident scene.
# SHARED_NOT: groups that take none: they set the slot's size or are within a few KB of it, where a
# KB more is a KB of slot, not of room found (free play keeps its 10 KB for its own screens). The
# HOLD groups below take none either.
# To add a file: OVL_WHY=1 lists the resident core objects; a file is worth listing when part of it
# is reached by one group only AND not through another resident file (its accessors must be listed
# too: the sprite name table is read by the library alone, but through sprites.c).
# Song-extension editing helpers are only reachable from Studio. Save,
# playback and cross-group dependencies still trace back to resident code;
# mutable data never enters an overlay. The matched full-disc measurement
# recovered 4384 resident bytes without enlarging the shared overlay slot.
# Allow workshop-only weld helpers to live in their scene group. The
# relocation closure still keeps combat stats, shared tables, callbacks
# and any cross-group/resident dependencies resident. No RAM gate change.
SHARED = r"fishcook$|catalog$|ui$|song_player$|fp_common$|audio$|song_ext$|weld$"
SHARED_NOT = ("story", "home", "combat", "freeplay")
SHARED_TAG = "+"                # what grp() says for a candidate section of a shared file

# --- RAM headroom 2026-11-12: HOLD. What a group takes out of resident RAM is read with it from
# then on: about 2 ms of its load per KB at the drive's 2x speed (docs/PS1.md "RAM headroom
# 2026-11-12", the cost table). The groups named here are the ones the player crosses all the
# time (the title and the free-play screens, the island hub). They take NOTHING new, so their loads are as long
# as before:
#   * their callbacks in HELD_CALLBACKS stay resident. Each is also listed in LOCAL_CALLBACKS /
#     MODAL_CALLBACKS / PICK_CALLBACKS above, reviewed against its call sites, so the hold is the
#     only thing that keeps it resident;
#   * their objects' table strings stay together, like STR_WHOLE's;
#   * they take no part of a shared file, like SHARED_NOT's.
# Taking a group off HOLD is all it needs to release it. Measured on the 2026-11-12 tree: free
# play gives 13.5 KB of resident RAM for +26 ms on each of its loads (314 -> 340 ms on PCSX-Redux),
# the island 13.1 KB for +20 ms (206 -> 226). The cutscenes can load their
# own table strings (+7 ms on that tree) to make room for the boot FMV.
HOLD = ("island",)
#   object base -> function names
HELD_CALLBACKS = {
    # The land recorder and its private river/span helpers now load with the
    # island. draw_land passes it only to synchronous lr_run (LOCAL_CALLBACKS
    # above); no callback pointer survives the call. This recovers resident
    # headroom for shared homes while retaining the other held callbacks,
    # table strings and shared helpers, and changes no drawing instructions.
    # The road/patch/walker painters and glints likewise only enter
    # lr_run synchronously. Release their reviewed callbacks while
    # keeping HOLD on the remaining weather/tap callbacks and strings.
    "fp_island_gfx": ("draw_weather_body", "lr_tap"),
}
# --- end RAM headroom ---

# --- S4: registries read only by their own group (object base -> symbol).
# doomo_story_mg_a / _b point at the S4 / S5 story minigames; their only
# reader is story_mg.c's story_mg_find (the storymg scene, group loaded).
# The planner checks the readers (see main); a wrong entry stays resident. ---
LOCAL_REGISTRIES = {
    "story_mg_a": "doomo_story_mg_a",
    "story_mg_b": "doomo_story_mg_b",
}
# --- end S4 ---


def run(cmd):
    return subprocess.run(cmd, check=True, capture_output=True, text=True).stdout


def base(path):
    b = path.rsplit("/", 1)[-1]
    for ext in (".c.obj", ".s.obj", ".obj", ".o"):
        if b.endswith(ext):
            return b[: -len(ext)]
    return b


def group_of(path):
    # --- H4 (for H3, SPEC C3): the generated catalog joins the home group ---
    if "/core/gen/" in path and base(path) == "furn_data":
        return "home"
    # --- end H4 ---
    # --- CR7/CR9: the creator's generated part icons (and its part catalog, as far as only the
    # creator reads it) join the creator group instead of staying resident ---
    if "/core/gen/" in path and base(path) in ("part_icons_rle", "part_meta_data"):
        return "creator"
    # --- end CR7 ---
    # --- S2-3: the Prize Wheel's generated tables (angles, pie rows, rim rects) join the minigame group ---
    if "/core/gen/" in path and base(path) == "mg_wheel_tab":
        return "minigame"
    # --- end S2-3 ---
    # --- H3 (SPEC C3): the PS1 house renderer is house code too ---
    if "/core/" not in path and "/src/" in path and base(path) in ("room", "room_test"):
        return "home"
    # --- end H3 ---
    if "/core/" not in path and "/src/" in path and base(path) in PLAT_GROUPS:
        return PLAT_GROUPS[base(path)]      # HOUSE CHARACTERS FLAT
    if "/core/src/" not in path:
        return None                     # platform, generated data, SDK
    b = base(path)
    for g, rx in GROUPS:
        if re.fullmatch(rx, b):
            return g
    return None


def is_shared(path):
    """a core file of no group whose sections may join the one group that reaches them (SHARED)"""
    return (group_of(path) is None and ("/core/src/" in path or "/core/gen/" in path)
            and re.fullmatch(SHARED, base(path)) is not None)


class Obj:
    def __init__(self, path, readelf):
        self.path = path
        self.secs = {}      # index -> (name, size, alloc)
        self.syms = []      # (name, ndx, bind, type, value)
        self.rels = collections.defaultdict(list)   # target sec name -> [(type, symidx)]
        out = run([readelf, "-S", "-s", "-r", "-W", path])
        mode = None
        cur = None
        for line in out.splitlines():
            if line.startswith("Section Headers:"):
                mode = "S"; continue
            if line.startswith("Symbol table"):
                mode = "s"; continue
            if line.startswith("Relocation section"):
                mode = "r"
                cur = re.search(r"'\.rel(\S*)'", line).group(1)
                continue
            if mode == "S":
                m = re.match(r"\s*\[\s*(\d+)\]\s+(\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)\s+[0-9a-f]+\s+(\S*)", line)
                if m:
                    self.secs[int(m.group(1))] = (m.group(2), int(m.group(3), 16), "A" in m.group(4))
            elif mode == "s":
                m = re.match(r"\s*(\d+):\s+([0-9a-f]+)\s+\d+\s+(\w+)\s+(\w+)\s+\w+\s+(\w+)\s*(\S*)", line)
                if m:
                    ndx = int(m.group(5)) if m.group(5).isdigit() else m.group(5)
                    self.syms.append((m.group(6), ndx, m.group(4), m.group(3), int(m.group(2), 16)))
            elif mode == "r":
                m = re.match(r"([0-9a-f]+)\s+[0-9a-f]+\s+(R_MIPS_\w+)\s+[0-9a-f]+\s+(\S+)", line)
                if m:
                    self.rels[cur].append((m.group(2), m.group(3)))
        self.secname = {i: s[0] for i, s in self.secs.items()}
        # symbol name -> section name (local + global); section symbols too
        self.symsec = {}
        self.globals = {}
        self.weak = set()
        for name, ndx, bind, typ, val in self.syms:
            if not isinstance(ndx, int) or ndx == 0:
                continue
            sec = self.secname.get(ndx)
            if sec is None:
                continue
            if typ == "SECTION":
                self.symsec.setdefault(sec, sec)
            if name:
                self.symsec.setdefault(name, sec)
                if bind in ("GLOBAL", "WEAK"):
                    self.globals[name] = sec
                    if bind == "WEAK":
                        self.weak.add(name)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--readelf", required=True)
    ap.add_argument("--out-ld")
    ap.add_argument("--out-c")
    ap.add_argument("--report", action="store_true")
    ap.add_argument("objs", nargs="+")
    a = ap.parse_args(argv[1:])

    objs = [Obj(p, a.readelf) for p in a.objs]
    # global symbol -> (obj index, section); strong wins over weak
    gdef = {}
    for oi, o in enumerate(objs):
        for name, sec in o.globals.items():
            if name not in gdef or (name not in o.weak and gdef[name][2]):
                gdef[name] = (oi, sec, name in o.weak)

    def node_size(n):
        o = objs[n[0]]
        for s in o.secs.values():
            if s[0] == n[1]:
                return s[1]
        return 0

    alloc = set()
    for oi, o in enumerate(objs):
        for name, size, al in o.secs.values():
            if al and size and not name.startswith((".pdr", ".MIPS", ".reginfo", ".gnu.attributes")):
                alloc.add((oi, name))

    # edges: node -> [(target node, reloc type)]
    edges = collections.defaultdict(list)
    for oi, o in enumerate(objs):
        for sec, rels in o.rels.items():
            src = (oi, sec)
            if src not in alloc:
                continue
            for typ, sym in rels:
                if sym in o.symsec and (sym not in o.globals or sym not in gdef or gdef[sym][0] == oi):
                    tgt = (oi, o.symsec[sym])
                elif sym in gdef:
                    tgt = (gdef[sym][0], gdef[sym][1])
                else:
                    continue            # SDK libraries (resident anyway)
                if tgt != src:
                    edges[src].append((tgt, typ))

    shared_objs = {oi for oi, o in enumerate(objs) if is_shared(o.path)}

    def grp(n):
        # the group a section may live in: its file's group, SHARED_TAG (the one group that reaches
        # it, SHARED above), or None (always resident)
        o = objs[n[0]]
        if not n[1].startswith(OVL_KINDS):
            return None
        if n[0] in shared_objs:
            return SHARED_TAG
        return group_of(o.path)

    # scene structs: sections named .rodata.SCENE_* (their function
    # pointers are the cut edges); they stay resident themselves
    scene_secs = {n for n in alloc if re.fullmatch(r"\.rodata\.SCENE_\w+", n[1])}

    def is_code(n):
        return n[1].startswith(".text")

    # escaping addresses: a code section takes the address of a function
    # (HI16/LO16, not a jal) -> that function may be called by anyone later
    escaped = set()
    takers = collections.defaultdict(set)
    for src, lst in edges.items():
        if not is_code(src):
            continue
        for tgt, typ in lst:
            if typ in ("R_MIPS_HI16", "R_MIPS_LO16", "R_MIPS_32") and is_code(tgt):
                escaped.add(tgt)
                takers[tgt].add(src)
    # LOCAL_CALLBACKS / MODAL_CALLBACKS (above): not escaped when every taker
    # is in their group
    picker_group = {group_of(o.path) for o in objs if base(o.path) == PICKER}
    for f in sorted(escaped):
        o = objs[f[0]]
        names = LOCAL_CALLBACKS.get(base(o.path), ()) + MODAL_CALLBACKS.get(base(o.path), ())
        picks = PICK_CALLBACKS.get(base(o.path), ())
        if f[1] not in tuple(".text." + n for n in names + picks):
            continue
        g = group_of(o.path)
        if g in HOLD and f[1] in tuple(".text." + n for n in HELD_CALLBACKS.get(base(o.path), ())):
            continue                # reviewed, but its group takes nothing new (HOLD): resident
        if f[1] in tuple(".text." + n for n in picks) and picker_group != {g}:
            print("ovl_plan: %s:%s is not in the picker's group; it stays resident" % (base(o.path), f[1]))
            continue
        if g and all(group_of(objs[t[0]].path) == g and t[1].startswith(OVL_KINDS) for t in takers[f]):
            escaped.discard(f)
        else:
            print("ovl_plan: %s:%s is taken outside its group; it stays resident" % (base(o.path), f[1]))


    def closure_all(start):
        seen = set(start)
        todo = list(start)
        while todo:
            n = todo.pop()
            for t, _ in edges.get(n, ()):
                if t not in seen:
                    seen.add(t)
                    todo.append(t)
        return seen

    def closure(start, follow_scene_ptrs, cut_all=frozenset()):
        # A scene struct's code pointers are not followed (scene.c loads the
        # scene's group before calling them); its data (the name string,
        # read by scene_by_name() at any time) is.
        seen = set(start)
        todo = list(start)
        while todo:
            n = todo.pop()
            if n in cut_all:
                continue
            cut = n in scene_secs and not follow_scene_ptrs
            for t, _ in edges.get(n, ()):
                if cut and is_code(t):
                    continue
                if t not in seen:
                    seen.add(t)
                    todo.append(t)
        return seen

    # what the final link keeps (--gc-sections): everything reachable from
    # main() and the constructor tables
    entry = {(gdef["main"][0], gdef["main"][1])}
    entry |= {n for n in alloc if n[1].startswith((".ctors", ".dtors"))}
    live = closure_all(entry)
    # --- HOUSE CHARACTERS FLAT: the guarded calls (GUARDED). The edge is taken out of the graph (the
    # link still keeps the callee: `live` is already known) and the callee is claimed for its group
    # below, like a scene's entry point: from a node that stands for the guarded call. ---
    guards = []                           # per GUARDED entry: its callee's section, or None
    guard_src = []                        # the nodes that stand for the live guarded calls
    for caller, callee, fn in GUARDED:
        tgt = next(((oi, ".text." + fn) for oi, o in enumerate(objs)
                    if base(o.path) == callee and group_of(o.path) and (oi, ".text." + fn) in alloc), None)
        guards.append(tgt if tgt in live else None)
        if tgt not in live:
            continue
        for n in live:
            if base(objs[n[0]].path) == caller and group_of(objs[n[0]].path) is None and n in edges:
                edges[n] = [e for e in edges[n] if e[0] != tgt]
        guard_src.append((tgt[0], ".text..guard." + fn))
        edges[guard_src[-1]] = [(tgt, "R_MIPS_26")]
    # --- end HOUSE CHARACTERS FLAT ---
    roots = {n for n in live if grp(n) is None} | (set() if os.environ.get("OVL_NOESC") else (escaped & live))
    # --- S4: group-local registries (LOCAL_REGISTRIES). The pointer itself
    # is small data (.sdata under -G8) and stays resident, but when only its
    # own group's code reads it, what it points to (the game table and the
    # games) is not followed into the resident set: it is reached, and
    # owned, through the group's scene like any other group code. If a
    # reader is outside the group, or ends up resident, the cut is dropped. ---
    regs = {}
    for n in live:
        sym = LOCAL_REGISTRIES.get(base(objs[n[0]].path))
        if sym and n[1] in (".sdata." + sym, ".data." + sym, ".rodata." + sym):
            regs[n] = [s for s in live if any(t == n for t, _ in edges.get(s, ()))]
    for n in sorted(regs):
        g = group_of(objs[n[0]].path)
        if not g or not regs[n] or any(grp(s) != g for s in regs[n]):
            print("ovl_plan: %s:%s is read outside its group; it stays resident" % (base(objs[n[0]].path), n[1]))
            del regs[n]
    while True:
        resident = closure(roots, False, frozenset(regs))
        bad = sorted(n for n in regs if any(s in resident for s in regs[n]))
        if not bad:
            break
        for n in bad:
            print("ovl_plan: %s:%s is read by resident code; it stays resident" % (base(objs[n[0]].path), n[1]))
            del regs[n]
    # --- end S4 ---
    # A scene's entry points run with its group loaded; everything they
    # reach that is not resident must be of that same group. Whatever two
    # groups (or a resident scene) reach becomes resident, and so does all
    # it reaches; repeat until stable.
    scene_live = sorted(n for n in scene_secs if n in live)
    # RAM headroom 2026-11-12 (STR_WHOLE above): the table strings of each object of those groups
    str_whole = collections.defaultdict(set)
    for n in live:
        if grp(n) in STR_WHOLE + HOLD and RX_STR.search(n[1]):
            str_whole[n[0]].add(n)
    while True:
        owner = {}
        clash = set()
        for s in scene_live + guard_src:
            g = grp(s)
            for t, _ in edges.get(s, ()):
                if t in resident or not is_code(t):
                    continue
                if g is None or g == SHARED_TAG:        # a resident scene (one in a shared file too)
                    clash.add(t)
                    continue
                for r in closure({t}, False):
                    if r in resident:
                        continue
                    gr = grp(r)
                    mine = gr == g or (gr == SHARED_TAG and g not in SHARED_NOT + HOLD)
                    if not mine or owner.get(r, g) != g:
                        clash.add(r)
                    else:
                        owner[r] = g
        for ss in str_whole.values():
            if (ss & resident or ss & clash) and not ss <= resident:
                clash |= ss - resident
        if not clash:
            break
        resident |= closure(clash, False)

    why = os.environ.get("OVL_WHY_OBJ")
    if why:
        # reverse edges; BFS from roots recording parents
        par = {}
        todo = [r for r in roots]
        for r in roots:
            par[r] = None
        while todo:
            n = todo.pop(0)
            if n in scene_secs:
                continue
            for t, _ in edges.get(n, ()):
                if t not in par:
                    par[t] = n
                    todo.append(t)
        shown = collections.Counter()
        for n in sorted(resident, key=lambda x: -node_size(x)):
            if base(objs[n[0]].path) != why or n not in live:
                continue
            chain = []
            m = n
            while m is not None and len(chain) < 8:
                chain.append("%s:%s%s" % (base(objs[m[0]].path), m[1], "*" if m in escaped else ""))
                m = par.get(m)
            print("why %6d %s" % (node_size(n), " <- ".join(chain)))
    # --- HOUSE CHARACTERS FLAT: a guarded callee must have ended up in its group ---
    bad = 0
    for (caller, callee, fn), t in zip(GUARDED, guards):
        if t is None or t in owner:
            continue
        users = sorted({"%s:%s" % (base(objs[n[0]].path), n[1]) for n in live
                        if n not in guard_src and any(x == t for x, _ in edges.get(n, ()))})
        print("ovl_plan: ERROR: %s:%s must be in the %s group (PLAT_GROUPS) but would be resident: %s. "
              "Only %s may call it, behind ovl_code_in()" % (
                  callee, fn, group_of(objs[t[0]].path),
                  "its address is taken" if t in escaped else "called by " + ", ".join(users), caller))
        bad = 1
    if bad:
        return 1
    # --- end HOUSE CHARACTERS FLAT ---
    groups = collections.defaultdict(list)
    for r, g in owner.items():
        groups[g].append(r)
    for g in groups:
        groups[g] = sorted(n for n in groups[g] if n in live)

    # --- H3 (SPEC C3, C6): nothing of the house may be pinned resident:
    # a resident caller into the home group would keep catalog / layout
    # code in RAM for good (or call an unloaded slot). Fail and print the
    # edge that pulled it in. ---
    # The 'HOME' save chunk's callbacks (home.c, doomo_save_ext_home) are
    # called by the resident save code at any time: they, and only what they
    # reach, may stay (about 2 KB, H1's ledger line).
    # Scene structs and their name strings are resident by design.
    save_ok = closure({n for n in live if n[1] == ".sdata.doomo_save_ext_home"
                       and base(objs[n[0]].path) == "home"} | set(scene_secs), False)
    # (RAM headroom 2026-11-12) an object's table strings stay together (STR_WHOLE): they may be
    # resident when one of them is one of those names, as the object's one string section was
    str_ok = {n[0] for n in save_ok if RX_STR.search(n[1])}
    pinned = sorted(n for n in resident if n in live and grp(n) == "home" and node_size(n)
                    and n not in save_ok and not (n[0] in str_ok and RX_STR.search(n[1])))
    if pinned:
        par = {r: None for r in roots}
        todo = list(roots)
        while todo:
            n = todo.pop(0)
            for t, _ in edges.get(n, ()):
                if t not in par and not (n in scene_secs and is_code(t)):
                    par[t] = n
                    todo.append(t)
        for n in pinned[:12]:
            chain, m = [], n
            while m is not None and len(chain) < 8:
                chain.append("%s:%s%s" % (base(objs[m[0]].path), m[1], "*" if m in escaped else ""))
                m = par.get(m)
            print("ovl_plan: ERROR: home code kept resident (%d B): %s" % (node_size(n), " <- ".join(chain)))
        print("ovl_plan: %d home section(s) resident; nothing but house_api.c may be" % len(pinned))
        return 1
    # --- end H3 ---
    # --- H4: the parts (PARTS above) ---
    part_of = {}                          # node -> (group, part number from 1)
    for g, plist in PARTS.items():
        if g not in groups:
            continue
        if g not in BORROW_GROUPS:
            print("ovl_plan: ERROR: PARTS: %s is not a BORROW group" % g)
            return 1
        for k, (pname, rx) in enumerate(plist, 1):
            for n in groups[g]:
                if re.fullmatch(rx, base(objs[n[0]].path)):
                    part_of[n] = (g, k)
    # what a part's code can reach is its own or common code: anything of
    # another part that it reaches (through common code too) becomes common
    while True:
        moved = set()
        for g, plist in PARTS.items():
            for k in range(1, len(plist) + 1):
                start = {n for n, gk in part_of.items() if gk == (g, k)}
                for r in closure(start, False):
                    pk = part_of.get(r)
                    if pk and pk[0] == g and pk[1] != k:
                        moved.add(r)
        if not moved:
            break
        for r in moved:
            del part_of[r]
    # --- end H4 ---
    names = sorted(groups)
    gid = {g: i + 1 for i, g in enumerate(names)}
    # --- H4: OVL.BIN entries after the groups: the parts, in PARTS order ---
    pid, core_part = {}, [0]
    for g in sorted(PARTS):
        for k in range(1, len(PARTS[g]) + 1):
            if any(v == (g, k) for v in part_of.values()):
                pid[(g, k)] = len(names) + len(pid) + 1
            core_part.append(pid.get((g, k), 0))
    # --- end H4 ---
    in_ovl = {}
    for g in names:
        for n in groups[g]:
            in_ovl[n] = g
    # the objects the linker script names section by section: the groups' files, and the shared
    # files that have a section in a group
    grp_objs = [oi for oi, o in enumerate(objs)
                if group_of(o.path) or (oi in shared_objs and any(n[0] == oi for n in in_ovl))]

    def pat(oi):
        # the object as the link command names it: a unique path suffix
        p = objs[oi].path
        k = p.find("/core/")
        if k < 0:
            k = p.rfind("/")
        return "*" + p[k:]

    def secs_of(oi, kinds, want):
        # the object's sections that stay resident (want None) or are in group `want` (a shared
        # file's sections can be in several groups)
        out = []
        for name, size, al in objs[oi].secs.values():
            if not al or not name.startswith(kinds):
                continue
            if in_ovl.get((oi, name)) == want:
                out.append(name)
        return sorted(set(out))

    # --- H3: the borrowed .bss (BORROW above) ---
    borrow = []                          # (obj index, its borrowed sections)
    for bname, bsecs in BORROW:
        # (.bss is resident whatever group the object's code is in)
        cand = [oi for oi, o in enumerate(objs) if base(o.path) == bname]
        if len(cand) != 1:
            print("ovl_plan: ERROR: BORROW: %d objects named %s" % (len(cand), bname))
            return 1
        have = {s[0] for s in objs[cand[0]].secs.values()}
        for s in bsecs:
            if s not in have:
                print("ovl_plan: ERROR: BORROW: %s has no section %s" % (bname, s))
                return 1
        borrow.append((cand[0], list(bsecs)))
    borrow_bytes = sum(node_size((oi, s)) for oi, ss in borrow for s in ss)
    lenders = {oi for oi, _ in borrow}
    # --- end H3 ---
    if a.out_ld:
        L = []
        L.append("/* generated by ps1/tools/ovl_plan.py - do not edit. The PSn00bSDK")
        L.append(" * exe.ld with the scene overlays (docs/PS1.md section 3). */")
        L.append("ENTRY(_start)")
        L.append("MEMORY {")
        L.append("\tAPP_RAM (rwx) : ORIGIN = 0x80010000, LENGTH = 0x7f0000")
        L.append("}")
        L.append("SECTIONS {")
        excl = " ".join(pat(oi) for oi in grp_objs)
        for out, kinds, extra in ((".text", (".text",), "\t\t*(.plt .MIPS.stubs)"),
                                  (".rodata", (".rodata",), None)):
            L.append("\t%s : {" % out)
            if out == ".text":
                L.append("\t\t__text_start = .;")
            L.append("\t\tEXCLUDE_FILE(%s) *(%s %s.* .gnu.linkonce.%s.*)" % (
                excl, out, out, "t" if out == ".text" else "r"))
            for oi in grp_objs:
                ss = secs_of(oi, kinds, None)
                if ss:
                    L.append("\t\t%s(%s)" % (pat(oi), " ".join(ss)))
            if extra:
                L.append(extra)
            L.append("\t} > APP_RAM")
        L.append("""\t.ctors : ALIGN(16) {
\t\t__CTOR_LIST__ = .;
\t\tLONG(((__CTOR_END__ - __CTOR_LIST__) / 4) - 2)
\t\tKEEP(*(SORT(.ctors.*)))
\t\tKEEP(*(.ctors))
\t\tLONG(0)
\t\t__CTOR_END__ = .;
\t} > APP_RAM
\t.dtors : ALIGN(16) {
\t\t__DTOR_LIST__ = .;
\t\tLONG(((__DTOR_END__ - __DTOR_LIST__) / 4) - 2)
\t\tKEEP(*(SORT(.dtors.*)))
\t\tKEEP(*(.dtors))
\t\tLONG(0)
\t\t__DTOR_END__ = .;
\t} > APP_RAM
\t.data : {
\t\t*(.data .data.* .gnu.linkonce.d.*)
\t} > APP_RAM
\tHIDDEN(_gp = ALIGN(16) + 0x7ff0);
\t.sdata : {
\t\t*(.sdata .sdata.* .gnu.linkonce.s.*)
\t} > APP_RAM
\t. = ALIGN((. != 0) ? 4 : 1);
\t__bss_start = .;
\t.sbss (NOLOAD) : {
\t\t*(.sbss .sbss.* .gnu.linkonce.sb.*)
\t\t*(.scommon)
\t} > APP_RAM
\t.bss (NOLOAD) : {""")
        # --- H3: the lenders' other .bss stays in .bss; the borrowed
        # sections go last, right below the slot ---
        if borrow:
            L.append("\t\tEXCLUDE_FILE(%s) *(.bss .bss.* .gnu.linkonce.b.*)" %
                     " ".join(pat(oi) for oi in sorted(lenders)))
            for oi, ss in borrow:
                rest = sorted({s[0] for s in objs[oi].secs.values()
                               if (s[0] == ".bss" or s[0].startswith(".bss.")) and s[0] not in ss})
                if rest:
                    L.append("\t\t%s(%s)" % (pat(oi), " ".join(rest)))
        else:
            L.append("\t\t*(.bss .bss.* .gnu.linkonce.b.*)")
        L.append("""\t\t*(COMMON)
\t} > APP_RAM""")
        if borrow:
            L.append("""\t/* H3: what the house group borrows (ovl_plan.py BORROW) */
\t.borrow (NOLOAD) : ALIGN(16) {
\t\t__ovl_borrow = .;""")
            for oi, ss in borrow:
                L.append("\t\t%s(%s)" % (pat(oi), " ".join(ss)))
            L.append("""\t\t. = ALIGN(16);
\t} > APP_RAM""")
        # --- end H3 ---
        L.append("""\t. = ALIGN(16);
\t__bss_end = .;
\t/* the overlay slot: every group is linked here; src/overlay.c reads
\t * the one a scene needs from OVL.BIN on the disc (load addresses are
\t * outside RAM: elf2exe.py leaves them out of the EXE) */
\t__ovl_slot = .;
\tOVERLAY __ovl_slot : NOCROSSREFS AT (0x10000000) {""")
        last = None
        for g in names:
            if borrow and g in BORROW_GROUPS:
                continue
            L.append("\t\t.ovl_%02d {\t/* %s */" % (gid[g], g))
            for oi in sorted({n[0] for n in groups[g]}):
                ss = secs_of(oi, (".text", ".rodata"), g)
                if ss:
                    L.append("\t\t\t%s(%s)" % (pat(oi), " ".join(ss)))
            L.append("\t\t\t. = ALIGN(4);")
            L.append("\t\t}")
            last = ".ovl_%02d" % gid[g]
        L.append("\t} > APP_RAM")
        # --- SP3: the room a group's scene keeps after its code (SCRATCH) ---
        for g in names:
            if g in SCRATCH and not (borrow and g in BORROW_GROUPS):
                L.append("\t. = MAX(., ADDR(.ovl_%02d) + SIZEOF(.ovl_%02d) + %d);\t/* SP3: %s's scene scratch */" % (
                    gid[g], gid[g], SCRATCH[g], g))
        # --- end SP3 ---
        # --- H3: the borrowing groups start at __ovl_borrow, their load
        # addresses after the others'; the slot ends past the larger end ---
        if borrow:
            L.append("\t__ovl_main_end = .;")
            # (the running end of the slot: the next borrowing group's sections move "." back, so a
            # larger end of an earlier group is kept in a symbol, not in ".")
            L.append("\t__ovl_hi = .;")
            for g in names:
                if g not in BORROW_GROUPS:
                    continue
                sec = ".ovl_%02d" % gid[g]
                L.append("\t%s __ovl_borrow : AT (LOADADDR(%s) + SIZEOF(%s)) {\t/* %s */" % (sec, last, last, g))
                for oi in sorted({n[0] for n in groups[g]}):
                    ss = [s for s in secs_of(oi, (".text", ".rodata"), g) if (oi, s) not in part_of]
                    if ss:
                        L.append("\t\t%s(%s)" % (pat(oi), " ".join(ss)))
                L.append("\t\t. = ALIGN(4);")
                L.append("\t}")
                last = sec
                # --- H4: its parts, all at the end of its common code ---
                ks = sorted(k for (pg, k) in pid if pg == g)
                if ks:
                    L.append("\t__ovl_part_%s = .;" % g)
                    # (an explicit start: without one the region's own
                    # pointer, past the slot's groups, would place them)
                    L.append("\tOVERLAY __ovl_part_%s : NOCROSSREFS AT (LOADADDR(%s) + SIZEOF(%s)) {" % (g, sec, sec))
                    for k in ks:
                        L.append("\t\t.ovl_%02d {\t/* %s.%s */" % (pid[(g, k)], g, PARTS[g][k - 1][0]))
                        for oi in sorted({n[0] for n, v in part_of.items() if v == (g, k)}):
                            ss = sorted(n[1] for n, v in part_of.items() if v == (g, k) and n[0] == oi)
                            L.append("\t\t\t%s(%s)" % (pat(oi), " ".join(ss)))
                        L.append("\t\t\t. = ALIGN(4);")
                        L.append("\t\t}")
                        last = ".ovl_%02d" % pid[(g, k)]
                    L.append("\t} > APP_RAM")
                    # each part's raw read is whole sectors from __ovl_part_*
                    L.append("\t__ovl_hi = MAX(__ovl_hi, MAX(__ovl_borrow + ((SIZEOF(%s) + 2047) & ~2047),"
                             " __ovl_part_%s + ((. - __ovl_part_%s + 2047) & ~2047)));" % (sec, g, g))
                    L.append("\t. = __ovl_hi;")
                else:
                    # a raw (unpacked) read of it is whole sectors from __ovl_borrow
                    L.append("\t__ovl_hi = MAX(__ovl_hi, __ovl_borrow + ((. - __ovl_borrow + 2047) & ~2047));")
                    L.append("\t. = __ovl_hi;")
                # --- end H4 ---
        # --- end H3 ---
        L.append("""\t/* whole sectors: the CD reads 2048-byte units into the slot */
\t. = __ovl_slot + ((. - __ovl_slot + 2047) & ~2047);
\t__ovl_slot_end = .;
\t_end = .;
\t.dummy (NOLOAD) : {
\t\tKEEP(*(.dummy))
\t} > APP_RAM
\t/DISCARD/ : {
\t\t*(.note.* .gnu_debuglink .gnu.lto_*)
\t\t*(.MIPS.abiflags)
\t}
}""")
        with open(a.out_ld, "w") as f:
            f.write("\n".join(L) + "\n")

    if a.out_c:
        rows = []
        for sct in scene_live:
            g = grp(sct)
            sg = sp = 0
            for t, _ in edges.get(sct, ()):
                if t in in_ovl:
                    if sg and gid[in_ovl[t]] != sg:
                        sys.exit("ovl_plan: scene %s spans two overlays" % sct[1])
                    sg = gid[in_ovl[t]]
                    # H4: a scene whose entry points are in a part loads it
                    if t in part_of:
                        if sp and pid[part_of[t]] != sp:
                            sys.exit("ovl_plan: scene %s spans two parts" % sct[1])
                        sp = pid[part_of[t]]
            if sg:
                rows.append((sct[1][len(".rodata."):], sg, sp))
        C = ["/* generated by ps1/tools/ovl_plan.py - do not edit */",
             '#include "doomo/scene.h"', ""]
        for sym, _, _ in rows:
            C.append("extern const DoomoScene %s;" % sym)
        C.append("")
        C.append("const DoomoScene *const ps1_ovl_scene[] = {")
        for sym, _, _ in rows:
            C.append("    &%s," % sym)
        C.append("    0\n};")
        C.append("const unsigned char ps1_ovl_scene_grp[] = {")
        C.append("    " + ", ".join(str(g) for _, g, _ in rows) + (", 0" if rows else "0"))
        C.append("};")
        # --- H4: the parts are OVL.BIN entries after the groups ---
        C.append("const unsigned char ps1_ovl_scene_part[] = {")
        C.append("    " + ", ".join(str(p) for _, _, p in rows) + (", 0" if rows else "0"))
        C.append("};")
        C.append("const unsigned ps1_ovl_ngroups = %d;   /* entries: the groups, then the parts */" %
                 (len(names) + len(pid)))
        C.append("const unsigned ps1_ovl_nparts = %d;" % len(pid))
        parent = [0] * (len(names) + len(pid) + 1)
        for (g, k), e in pid.items():
            parent[e] = gid[g]
        C.append("const unsigned char ps1_ovl_part_group[] = { %s };   /* entry -> its group, 0 = a group */" %
                 ", ".join(str(x) for x in parent))
        C.append("const unsigned char ps1_ovl_part_core[] = { %s };   /* platform.h PLAT_PART_* -> entry */" %
                 ", ".join(str(x) for x in core_part))
        C.append("const unsigned ps1_ovl_ncore_parts = %d;" % len(core_part))
        C.append("const char *const ps1_ovl_name[] = {")
        C.append('    "-", ' + ", ".join('"%s"' % g for g in names) +
                 "".join(', "%s.%s"' % (g, PARTS[g][k - 1][0]) for (g, k) in sorted(pid, key=pid.get)))
        C.append("};")
        # --- end H4 ---
        # HOUSE CHARACTERS FLAT: GUARDED entry -> the group its callee is in (0 = not linked, or no entry)
        C.append("const unsigned char ps1_ovl_code_grp[] = { %s };   /* ps1.h OVL_CODE_* -> group, 0 = none */" %
                 (", ".join(str(gid[in_ovl[t]] if t in in_ovl else 0) for t in guards) or "0"))
        with open(a.out_c, "w") as f:
            f.write("\n".join(C) + "\n")

    if a.report:
        rs = sum(node_size(n) for n in resident if n in live and n[1].startswith(OVL_KINDS))
        print("ovl_plan: resident text+rodata %d KB" % (rs // 1024))
        tot = 0
        for g in sorted(groups):
            sz = sum(node_size(n) for n in groups[g])
            tot += sz
            print("ovl_plan:   %-10s %4d KB  %d sections" % (g, sz // 1024, len(groups[g])))
        print("ovl_plan: overlays total %d KB" % (tot // 1024))
        # RAM headroom 2026-11-12: what the shared files (SHARED) gave to the groups
        for g in sorted(groups):
            c = collections.Counter()
            for n in groups[g]:
                if n[0] in shared_objs:
                    c[base(objs[n[0]].path)] += node_size(n)
            if c:
                print("ovl_plan: shared code and data in %s: %d B (%s)" % (
                    g, sum(c.values()), ", ".join("%s %d" % kv for kv in c.most_common())))
        if borrow:
            print("ovl_plan: %s load%s %d B lower, over borrowed .bss (BORROW)" % (
                ", ".join(g for g in sorted(groups) if g in BORROW_GROUPS),
                "s" if len(BORROW_GROUPS) == 1 else "", borrow_bytes))
        # --- H4: the parts and the common code's calls into them ---
        for g in sorted(PARTS):
            if g not in groups:
                continue
            common = sum(node_size(n) for n in groups[g] if n not in part_of)
            sizes = [(PARTS[g][k - 1][0], sum(node_size(n) for n, v in part_of.items() if v == (g, k)))
                     for k in range(1, len(PARTS[g]) + 1)]
            print("ovl_plan: %s = common %d KB + the biggest of %s; in RAM %d KB" % (
                g, common // 1024, ", ".join("%s %d KB" % (p, s // 1024) for p, s in sizes),
                (common + max((s for _, s in sizes), default=0)) // 1024))
            if os.environ.get("OVL_PART_EDGES"):
                for n in sorted(groups[g]):
                    if n in part_of:
                        continue
                    for t, _ in edges.get(n, ()):
                        if t in part_of:
                            print("ovl_plan:   %s:%s -> %s %s:%s" % (base(objs[n[0]].path), n[1],
                                  PARTS[g][part_of[t][1] - 1][0], base(objs[t[0]].path), t[1]))
        # --- end H4 ---
        # which group sets the slot: each group's RAM need (the house is linked lower, over its borrowed
        # .bss, so it is shown net of that; the rest of the slot is the biggest of these)
        dem = []
        for g in sorted(groups):
            sz = sum(node_size(n) for n in groups[g] if n not in part_of)
            if g in PARTS:
                sz += max((sum(node_size(n) for n, v in part_of.items() if v == (g, k))
                           for k in range(1, len(PARTS[g]) + 1)), default=0)
            if borrow and g in BORROW_GROUPS:
                sz -= borrow_bytes
            dem.append((sz, g))
        dem.sort(reverse=True)
        print("ovl_plan: slot demand (estimate, house net of borrowed .bss): " +
              ", ".join("%s %d B" % (g, sz) for sz, g in dem[:6]))
        # --- SP3: the scene scratch after a group (SCRATCH) ---
        for g in sorted(SCRATCH):
            if g in groups:
                sz = sum(node_size(n) for n in groups[g] if n not in part_of)
                print("ovl_plan: %s keeps %d B of scene scratch after its %d B (needs %d B of the slot)" % (
                    g, SCRATCH[g], sz, sz + SCRATCH[g]))
        # --- end SP3 ---
        # HOUSE CHARACTERS FLAT: what the guarded calls (GUARDED) took out of resident RAM
        for (caller, callee, fn), t in zip(GUARDED, guards):
            if t in in_ovl:
                own = [n for n in groups[in_ovl[t]] if base(objs[n[0]].path) in PLAT_GROUPS]
                print("ovl_plan: guarded call %s -> %s:%s: in %s (platform code in that group: %d B)" % (
                    caller, callee, fn, in_ovl[t], sum(node_size(n) for n in own)))
        if os.environ.get("OVL_WHY"):
            c = collections.Counter()
            for n in resident:
                if n in live and n[1].startswith(OVL_KINDS) and group_of(objs[n[0]].path):
                    c[base(objs[n[0]].path)] += node_size(n)
            for k, v in c.most_common(40):
                print("ovl_plan:   resident from group objs: %6d %s" % (v, k))
            c = collections.Counter()
            for n in resident:
                if n in live and n[1].startswith(OVL_KINDS) and not group_of(objs[n[0]].path):
                    c[base(objs[n[0]].path)] += node_size(n)
            for k, v in c.most_common(60):
                print("ovl_plan:   resident core: %6d %s" % (v, k))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
