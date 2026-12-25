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
# roster and gene: the town crowd draws the premade citizens (sequel/slice/crowd.inc).
foreach(src part_meta catalog palette font ui_fmt game map texbank textures resident look_pool options_store roster gene)
    list(APPEND SHARED_CORE "${CORE}/src/${src}.c")
endforeach()
file(GLOB PARTS "${CORE}/gen/parts_*.c")
list(APPEND SHARED_CORE "${CORE}/gen/part_meta_data.c" "${CORE}/gen/art_data.c" "${CORE}/gen/roster_data.c" "${CORE}/gen/gene_table.c" ${PARTS})
# Draw from the shared texture, palette, font and resident-art implementations.
# The archive and section GC keep the first game's menus and data out of Hoof.
psn00bsdk_add_library(hoof_art STATIC ${SHARED_CORE})
target_include_directories(hoof_art PRIVATE ${CORE}/include ${CORE}/gen)
target_compile_options(hoof_art PRIVATE -Os -ffunction-sections -fdata-sections)
# HOOF_PS1_FIELD=gte3d (default since Dec 24, 2026) draws the park and town
# as a 3D scene with the GTE and ordering tables (field3d/; park_view.c keeps
# its entry points as *_soft); soft is the CPU field, the fallback; gpu sends
# park_view's polygons to the GPU (field_gpu.c, experimental). HOOF_PS1_TOUR=ON builds a capture
# tour of the named field views instead of the game (see field3d/README.md).
set(HOOF_PS1_FIELD "gte3d" CACHE STRING "Hoof field renderer: gte3d, soft (the CPU fallback) or gpu (experimental)")
set_property(CACHE HOOF_PS1_FIELD PROPERTY STRINGS gte3d soft gpu)
option(HOOF_PS1_TOUR "Build the field view capture tour instead of the game" OFF)
set(FIELD3D)
if(HOOF_PS1_FIELD STREQUAL "gte3d")
    set(FIELD3D field3d/p3_world.c field3d/p3_gpu.c field3d/p3_hook.c)
    set_source_files_properties(${SLICE}/park_view.c PROPERTIES COMPILE_DEFINITIONS
        "hoof_park_view=hoof_park_view_soft;hoof_park_prepare=hoof_park_prepare_soft")
endif()
add_executable(hoof main.c card.c ${FIELD3D} ../ground.c ${ROOT}/ps1/src/pad.c ${ROOT}/ps1/src/libgcc_r3000.c ${SLICE}/park_view.c ${SLICE}/peg_watch.c
    ${ROOT}/ps1/src/spu.c ${ROOT}/ps1/src/adpcm.c ${SLICE}/score.c ${SLICE}/studio.c
    ${SLICE}/game.c ${SLICE}/slice.c ${SLICE}/slice_save.c ${PROTOTYPES})
if(HOOF_PS1_FIELD STREQUAL "gpu")
    target_sources(hoof PRIVATE field_gpu.c)
    target_compile_definitions(hoof PRIVATE HOOF_PS1_FIELD_NATIVE=1)
elseif(NOT HOOF_PS1_FIELD STREQUAL "soft" AND NOT HOOF_PS1_FIELD STREQUAL "gte3d")
    message(FATAL_ERROR "HOOF_PS1_FIELD must be gte3d, soft or gpu")
endif()
target_include_directories(hoof PRIVATE ${CORE}/include ${CORE}/gen ${SLICE} ${ROOT}/ps1/src)
# park_view.c fills the lawn rows and dithered spans through main.c's CPU frame.
target_compile_definitions(hoof PRIVATE HOOF_PS1_SOFT_FILL=1)
if(HOOF_PS1_FIELD STREQUAL "gte3d")
    target_compile_definitions(hoof PRIVATE HOOF_PS1_GPU_FIELD=1)
endif()
if(HOOF_PS1_TOUR)
    target_compile_definitions(hoof PRIVATE HOOF_PS1_TOUR=1)
endif()
set_target_properties(hoof PROPERTIES PSN00BSDK_TARGET_TYPE EXECUTABLE_GPREL SUFFIX ".elf")
target_link_libraries(hoof PRIVATE hoof_art ${PSN00BSDK_EXECUTABLE_LINK_LIBRARIES})
target_link_options(hoof PRIVATE -T${PSN00BSDK_LDSCRIPTS}/exe.ld)
target_compile_options(hoof PRIVATE -O2 -ffunction-sections -fdata-sections)
target_link_options(hoof PRIVATE -Wl,--gc-sections)
# The menus, story and household rules are large and run once a frame at
# most; built small they buy room for them (docs/PS1.md, the 72 KB floor).
# The field renderers and slice.c's terrain stay at -O2.
set_source_files_properties(${SLICE}/studio.c ${SLICE}/slice_save.c ${PROTOTYPES}
    PROPERTIES COMPILE_OPTIONS -Os)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_command(TARGET hoof POST_BUILD
    COMMAND ${Python3_EXECUTABLE} ${ROOT}/ps1/tools/elf2exe.py
            $<TARGET_FILE:hoof> ${CMAKE_CURRENT_BINARY_DIR}/hoof.exe
    COMMAND ${CMAKE_NM} -f posix -n $<TARGET_FILE:hoof> > ${CMAKE_CURRENT_BINARY_DIR}/hoof.map
    COMMAND ${Python3_EXECUTABLE} ${ROOT}/ps1/tools/check_isa.py ${CMAKE_OBJDUMP} $<TARGET_FILE:hoof>
    BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/hoof.exe ${CMAKE_CURRENT_BINARY_DIR}/hoof.map VERBATIM)
psn00bsdk_add_cd_image(hoof_disc hoof "${CMAKE_CURRENT_SOURCE_DIR}/iso.xml" DEPENDS hoof)
