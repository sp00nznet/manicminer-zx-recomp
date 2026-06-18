# manicminer-zx-recomp - Manic Miner recompiled to native C on the zxrecomp runtime.
#
# Consumes the zxrecomp toolkit (git submodule) for the Z80 runtime + ULA the
# recompiled program links against. Bring your own Manic Miner .z80 snapshot.
cmake_minimum_required(VERSION 3.16)
project(manicminer_zx_recomp C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# SDL play window: -DMANICMINER_PLAY=ON (pulls in the toolkit's SDL frontend).
option(MANICMINER_PLAY "Build the SDL play frontend (needs SDL2 via vcpkg)" OFF)
if(MANICMINER_PLAY)
    set(ZXRECOMP_FRONTEND ON CACHE BOOL "" FORCE)
    find_package(SDL2 REQUIRED)
endif()

add_subdirectory(zxrecomp)

# The host links the runtime and compiles the decoder/interpreter/snapshot reader
# from the toolkit (for the interpreter fallback + snapshot loading).
set(TC zxrecomp/tools/z80recomp)
add_executable(manicminer
    games/manicminer/src/host.c
    ${TC}/decode.c
    ${TC}/interp.c
    ${TC}/snapshot.c
)
target_include_directories(manicminer PRIVATE ${TC} zxrecomp/include)
target_link_libraries(manicminer PRIVATE zxrecomp)

# When the emitter has produced generated/recomp_funcs.c, configure with
# -DMANICMINER_HAVE_RECOMP=ON to compile and register it.
option(MANICMINER_HAVE_RECOMP "Build the recompiled program C" OFF)
if(MANICMINER_HAVE_RECOMP)
    target_sources(manicminer PRIVATE games/manicminer/generated/recomp_funcs.c)
    target_compile_definitions(manicminer PRIVATE MANICMINER_HAVE_RECOMP=1)
    target_include_directories(manicminer PRIVATE games/manicminer/generated)
endif()

if(MANICMINER_PLAY)
    target_link_libraries(manicminer PRIVATE zxrecomp_frontend)
    target_include_directories(manicminer PRIVATE zxrecomp/frontend)
    target_compile_definitions(manicminer PRIVATE MANICMINER_PLAY=1)
    add_custom_command(TARGET manicminer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:manicminer>)
endif()
