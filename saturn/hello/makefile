# saturn/hello: phase S0 (docs/SATURN.md). make -C saturn/hello [JO_ROOT=/opt/joengine]
JO_ROOT ?= /opt/joengine
JO_COMPILE_WITH_VIDEO_MODULE = 0
JO_COMPILE_WITH_3D_MODULE = 0
JO_COMPILE_USING_SGL = 0
JO_FRAMERATE = 2
JO_DEBUG = 1
JO_GAME_TITLE = BOREAGOTCHI SATURN HELLO
JO_GAME_VERSION = V0.001
SRCS = main.c core_bits.c
_CCFLAGS += -I../../core/include
JO_ENGINE_SRC_DIR = $(JO_ROOT)/jo_engine
COMPILER_DIR = $(JO_ROOT)/Compiler
include $(COMPILER_DIR)/COMMON/jo_engine_makefile
