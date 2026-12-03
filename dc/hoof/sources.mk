# Shared by the KallistiOS target and its software-PVR/VMU verifier.
HOOF_GAME_SRCS := $(addprefix $(ROOT)/sequel/slice/,game.c park_view.c peg_watch.c score.c studio.c slice.c slice_save.c) \
                  $(ROOT)/sequel/ports/ground.c \
                  $(addprefix $(ROOT)/sequel/prototype/,aging.c campaign.c control.c household.c life_ledger.c rehearsal.c \
                      research.c resident.c successors.c traits.c vice.c world.c world_actions.c)
