cmake_minimum_required(VERSION 3.21)
project(hoof_ps1 LANGUAGES C ASM)

set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(CORE "${ROOT}/core")
set(SLICE "${ROOT}/sequel/slice")
set(PROTO "${ROOT}/sequel/prototype")
foreach(src aging campaign control household life_ledger rehearsal research resident successors traits vice world world_actions)
    list(APPEND PROTOTYPES "${PROTO}/${src}.c")
endforeach()
file(GLOB SHARED_CORE "${CORE}/src/portrait*.c")
foreach(src part_meta catalog palette font ui_fmt game map texbank textures resident look_pool options_store)
    list(APPEND SHARED_CORE "${CORE}/src/${src}.c")
endforeach()
file(GLOB PARTS "${CORE}/gen/parts_*.c")
list(APPEND SHARED_CORE "${CORE}/gen/part_meta_data.c" "${CORE}/gen/art_data.c" ${PARTS})
# Draw from the shared texture, palette, font and resident-art implementations.
# The archive and section GC keep the first game's menus and data out of Hoof.
psn00bsdk_add_library(hoof_art STATIC ${SHARED_CORE})
target_include_directories(hoof_art PRIVATE ${CORE}/include ${CORE}/gen)
target_compile_options(hoof_art PRIVATE -Os -ffunction-sections -fdata-sections)
# HOOF_PS1_FIELD=gpu (default): the GTE/GPU field in field3d/ draws the
# park; park_view.c keeps its entry points as *_soft for the first frames
# and as the fallback. HOOF_PS1_FIELD=soft builds the old CPU field only.
# HOOF_PS1_TOUR=ON builds a capture tour of the named field views instead
# of the game (ps1 harness; see field3d/README.md).
set(HOOF_PS1_FIELD gpu CACHE STRING "Hoof PS1 field renderer: gpu or soft")
option(HOOF_PS1_TOUR "Build the field view capture tour instead of the game" OFF)
set(FIELD3D)
if(HOOF_PS1_FIELD STREQUAL "gpu")
    set(FIELD3D field3d/p3_world.c field3d/p3_gpu.c field3d/p3_hook.c)
    set_source_files_properties(${SLICE}/park_view.c PROPERTIES COMPILE_DEFINITIONS
        "hoof_park_view=hoof_park_view_soft;hoof_park_prepare=hoof_park_prepare_soft")
endif()
add_executable(hoof main.c card.c ${FIELD3D} ../ground.c ${ROOT}/ps1/src/pad.c ${ROOT}/ps1/src/libgcc_r3000.c ${SLICE}/park_view.c ${SLICE}/peg_watch.c
    ${ROOT}/ps1/src/spu.c ${ROOT}/ps1/src/adpcm.c ${SLICE}/score.c ${SLICE}/studio.c
    ${SLICE}/game.c ${SLICE}/slice.c ${SLICE}/slice_save.c ${PROTOTYPES})
target_include_directories(hoof PRIVATE ${CORE}/include ${CORE}/gen ${SLICE} ${ROOT}/ps1/src)
if(HOOF_PS1_FIELD STREQUAL "gpu")
    target_compile_definitions(hoof PRIVATE HOOF_PS1_GPU_FIELD=1)
endif()
if(HOOF_PS1_TOUR)
    target_compile_definitions(hoof PRIVATE HOOF_PS1_TOUR=1)
endif()
set_target_properties(hoof PROPERTIES PSN00BSDK_TARGET_TYPE EXECUTABLE_GPREL SUFFIX ".elf")
target_link_libraries(hoof PRIVATE hoof_art ${PSN00BSDK_EXECUTABLE_LINK_LIBRARIES})
target_link_options(hoof PRIVATE -T${PSN00BSDK_LDSCRIPTS}/exe.ld)
target_compile_options(hoof PRIVATE -O2 -g -ffunction-sections -fdata-sections)
target_link_options(hoof PRIVATE -Wl,--gc-sections)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_command(TARGET hoof POST_BUILD
    COMMAND ${Python3_EXECUTABLE} ${ROOT}/ps1/tools/elf2exe.py
            $<TARGET_FILE:hoof> ${CMAKE_CURRENT_BINARY_DIR}/hoof.exe
    COMMAND ${CMAKE_NM} -f posix -n $<TARGET_FILE:hoof> > ${CMAKE_CURRENT_BINARY_DIR}/hoof.map
    COMMAND ${Python3_EXECUTABLE} ${ROOT}/ps1/tools/check_isa.py ${CMAKE_OBJDUMP} $<TARGET_FILE:hoof>
    BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/hoof.exe ${CMAKE_CURRENT_BINARY_DIR}/hoof.map VERBATIM)
psn00bsdk_add_cd_image(hoof_disc hoof "${CMAKE_CURRENT_SOURCE_DIR}/iso.xml" DEPENDS hoof)
