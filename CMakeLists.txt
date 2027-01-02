cmake_minimum_required(VERSION 3.20 FATAL_ERROR)
project(Diaulos VERSION 0.0.1 LANGUAGES C CXX ASM)
# Diaulos: a PC port of Pokemon Stadium 2 (USA) on libultraship. The game code is the pokestadiumgs decomp, vendored
# in game/ (game/UPSTREAM.md); the port layer is src/port/, derived from Plethron (Stadium Zero) and Stadion
# (Stadium 1). The ROM is read at runtime; nothing taken from it is part of the build.
set(PORT_VERSION "${PROJECT_VERSION}" CACHE STRING "Version of this build")
if(NOT PORT_VERSION)
  set(PORT_VERSION "${PROJECT_VERSION}")
endif()
# Redact builder paths in every build, including ordinary local and CI builds.
include(cmake/BuildPaths.cmake)

if(APPLE)
  enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_C_STANDARD 11)
set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
# Windows: the static C runtime, as libultraship and the vcpkg x64-windows-static libraries use
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Compiler driver: clang/AppleClang (macOS, Linux) or clang-cl (Windows). The flags below are spelled for the driver.
if(CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
  set(PORT_FORCE_INCLUDE "/FI")
  set(PORT_DEBUG_INFO /Z7)
  set(PORT_NO_WARNINGS /w)
  set(PORT_ALL_WARNINGS /W4)
  set(PORT_UNSIGNED_CHAR /J)
  set(PORT_NO_BUILTIN /clang:-fno-builtin)
  set(PORT_GNU_BITFIELDS /clang:-mno-ms-bitfields)
else()
  set(PORT_FORCE_INCLUDE "-include")
  set(PORT_DEBUG_INFO -g)
  set(PORT_NO_WARNINGS -w)
  set(PORT_ALL_WARNINGS -Wall -Wextra)
  set(PORT_UNSIGNED_CHAR -funsigned-char)
  set(PORT_NO_BUILTIN -fno-builtin)
  set(PORT_GNU_BITFIELDS -mno-ms-bitfields)
endif()
# The game code uses the GCC bitfield layout on every host (Windows targets default to the Microsoft one).
if(NOT WIN32)
  set(PORT_GNU_BITFIELDS "")
endif()

set(GBI_UCODE F3DEX_GBI_2 CACHE STRING "" FORCE)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # fmt 10.1 (distro spdlog) + clang 20: FMT_STRING's consteval check fails to compile; plain constexpr is enough
  add_compile_definitions(FMT_CONSTEVAL=)
endif()
if(ANDROID)
  set(USE_OPENGLES ON CACHE BOOL "" FORCE)
endif()
add_subdirectory(libultraship ${CMAKE_BINARY_DIR}/libultraship)
# hippodrome-utils (submodule): the team's enhancement library shared by the ports
add_subdirectory(hippodrome-utils ${CMAKE_BINARY_DIR}/hippodrome-utils)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(PORT_MAIN_SOURCES
  src/port/main.cpp
  src/port/Engine.cpp
  src/port/touch_controls.cpp
  src/port/pacing.cpp
  src/port/interp.cpp
  src/port/rom_check.cpp
  src/port/european_rom.cpp
  src/port/shader_warmup.cpp
  src/port/stubs.c
  src/port/bot_state.c
  src/port/xcheck.c
  src/port/replay_steer.c
  # Showdown Gen 2 replays in Mobile Stadium's Watch Battle (dropped onto the window)
  src/port/showdown_replay.cpp
  src/port/showdown_replay_game.cpp
  # battles Showdown's simulator decides (docs/SHOWDOWN_BATTLES.md)
  src/port/showdown_battle.cpp
  src/port/simulator_setup.cpp
  src/port/showdown_rules.cpp
  src/port/showdown_player.cpp
  src/port/showdown_lines.cpp
  src/port/showdown_gimmicks.cpp
  # Pokémon and moves from outside the game (docs/MODS.md)
  src/port/mods.cpp
  src/port/mod_glb.cpp
  src/port/mod_texture.cpp
  # and cups made of them (docs/CUP_MODS.md)
  src/port/com_weights.cpp
  src/port/mod_cups.cpp
  src/port/cup_select.cpp
  src/port/cup_saves.cpp
  src/port/saved_mons.cpp
  # and battle stages (docs/ARENA_MODS.md)
  src/port/arena.cpp
  src/port/port_platform.c
  src/port/app_file.cpp
  src/port/save_file.cpp
  # the launcher's save editor (Debug): Stadium 2's progress record
  src/port/save_editor/stadium2_progress.cpp
  # and Stadion's save editor for the Game Boy saves (Red, Blue, Yellow; Stadion's own library)
  src/port/save_editor/stadium_save.cpp
  src/port/save_editor/gen2_save.cpp
  src/port/save_editor/save_editor_ui.cpp
  # the launcher shown in the game window when no ROM is given (from Stadion; Game Boy cartridge art from the GB ROM)
  src/port/launcher.cpp
  src/port/launcher_files.cpp
  src/port/launcher_reliability.cpp
  # the launcher's words in the eight languages (translation/launcher.csv)
  src/port/launcher_text.cpp
  src/port/system_language.cpp
  src/port/gb_cart_art.cpp
  src/port/graphics_advisor.cpp
  src/port/pad_assign.cpp
  # the hippodrome-utils enhancements' settings and side files (the game-side parts are with the game code below)
  src/port/enhancements/enhancements.cpp
  src/port/enhancements/summary_bars.cpp
  src/port/enhancements/gsc_shiny.cpp
  src/port/enhancements/memory_screen.cpp
  src/port/enhancements/seed_entry.cpp
  src/port/enhancements/game_glyphs.cpp
  # the battle rules (src/port/rules/rules.json, tools/gen_rules.py)
  src/port/rules/rules.cpp
  # the port's own strings (translation/port.csv, port_kana.csv)
  src/port/port_text.cpp
  # the moves' Portuguese names in the Portuguese text (translation/pt_moves.csv)
  src/port/portuguese_moves.cpp
  # the Unicode glyphs (Unifont, Pop) the Portuguese, Japanese and Korean translations are drawn with
  src/port/text_glyphs.cpp
  # pictures with words on them drawn per language (the Mobile Stadium banners, assets/textures)
  src/port/localized_textures.cpp
  # data the decomp keeps in assembly: host storage for it, filled from the ROM at runtime (tools/lift/gen_lift.py,
  # src/port/data_lift.c). Compiled without the game headers: the storage is plain bytes.
  src/port/data_lift.c
  src/port/generated/lift_data.c
  src/port/generated/abs_syms.S
)
if(ANDROID)
  add_library(diaulos SHARED ${PORT_MAIN_SOURCES} src/port/pacing_android.cpp)
  set_target_properties(diaulos PROPERTIES OUTPUT_NAME main)
  target_link_libraries(diaulos PRIVATE android log EGL)
  # Keep the absolute N64 addresses in abs_syms.S bound within libmain.so.
  target_link_options(diaulos PRIVATE -Wl,-Bsymbolic)
else()
  add_executable(diaulos ${PORT_MAIN_SOURCES})
endif()
# Disable builtin folding for compatibility routines that supply libc aliases.
set_property(SOURCE src/port/stubs.c APPEND PROPERTY COMPILE_OPTIONS ${PORT_NO_BUILTIN})
# tools/showdown_replay/gen2.tsv (pret/pokecrystal's species, moves, items and type chart) as a string for
# src/port/showdown_replay.cpp
set(PORT_SHOWDOWN_TSV ${CMAKE_CURRENT_SOURCE_DIR}/tools/showdown_replay/gen2.tsv)
file(READ ${PORT_SHOWDOWN_TSV} PORT_SHOWDOWN_TSV_TEXT)
file(WRITE ${CMAKE_BINARY_DIR}/generated/showdown_gen2_tsv.h.new
  "static const char kShowdownGen2Tsv[] = R\"GEN2TSV(${PORT_SHOWDOWN_TSV_TEXT})GEN2TSV\";\n")
configure_file(${CMAKE_BINARY_DIR}/generated/showdown_gen2_tsv.h.new ${CMAKE_BINARY_DIR}/generated/showdown_gen2_tsv.h COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PORT_SHOWDOWN_TSV})
# tools/showdown_replay/trainer_portraits.tsv (Showdown trainer sprites -> Stadium 2 trainer pictures), the same way
set(PORT_SHOWDOWN_PORTRAITS_TSV ${CMAKE_CURRENT_SOURCE_DIR}/tools/showdown_replay/trainer_portraits.tsv)
file(READ ${PORT_SHOWDOWN_PORTRAITS_TSV} PORT_SHOWDOWN_PORTRAITS_TSV_TEXT)
file(WRITE ${CMAKE_BINARY_DIR}/generated/showdown_trainer_portraits_tsv.h.new
  "static const char kShowdownTrainerPortraitsTsv[] = R\"PORTRAITSTSV(${PORT_SHOWDOWN_PORTRAITS_TSV_TEXT})PORTRAITSTSV\";\n")
configure_file(${CMAKE_BINARY_DIR}/generated/showdown_trainer_portraits_tsv.h.new
  ${CMAKE_BINARY_DIR}/generated/showdown_trainer_portraits_tsv.h COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PORT_SHOWDOWN_PORTRAITS_TSV})
# the converter on its own (tools/showdown_replay/showdown_to_mobile.cpp): cmake --build build --target showdown_to_mobile
add_executable(showdown_to_mobile EXCLUDE_FROM_ALL
  tools/showdown_replay/showdown_to_mobile.cpp src/port/showdown_replay.cpp)
target_include_directories(showdown_to_mobile PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/port ${CMAKE_BINARY_DIR}/generated)
target_include_directories(diaulos PRIVATE
  ${CMAKE_BINARY_DIR}/generated
  ${CMAKE_CURRENT_SOURCE_DIR}/src/port
  ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include
  ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include/libultraship)
target_compile_definitions(diaulos PRIVATE F3DEX_GBI_2)
target_link_libraries(diaulos PRIVATE libultraship hippodrome::utils stb) # stb: PNG decoding (localized_textures.cpp)
# the decomp's alias names (tools/lift/gen_lift.py, src/port/generated/lift_aliases.ld)
if(NOT APPLE AND NOT WIN32 )
  target_link_options(diaulos PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_aliases.ld)
  set_property(TARGET diaulos APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_aliases.ld)
endif()
if(WIN32 AND NOT MSVC)
  # MinGW: ld.lld's COFF driver takes no linker script, so the same aliases are generated as weak externals and as
  # .set lines next to the lifted storage (tools/gen_coff_aliases.py); the wrapper replaces lift_data.c
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(PORT_COFF_ALIASES_S ${CMAKE_BINARY_DIR}/generated/lift_aliases_coff.S)
  set(PORT_COFF_LIFT_DATA ${CMAKE_BINARY_DIR}/generated/lift_data_coff.c)
  execute_process(COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_coff_aliases.py
      ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_aliases.ld
      ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_data.c ${PORT_COFF_ALIASES_S} ${PORT_COFF_LIFT_DATA}
      RESULT_VARIABLE PORT_COFF_ALIASES_RESULT)
  if(NOT PORT_COFF_ALIASES_RESULT EQUAL 0)
    message(FATAL_ERROR "Could not generate the MinGW alias sources")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_coff_aliases.py
      ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_aliases.ld
      ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_data.c)
  get_target_property(PORT_MAIN_TARGET_SOURCES diaulos SOURCES)
  list(REMOVE_ITEM PORT_MAIN_TARGET_SOURCES src/port/generated/lift_data.c)
  set_property(TARGET diaulos PROPERTY SOURCES ${PORT_MAIN_TARGET_SOURCES} ${PORT_COFF_LIFT_DATA} ${PORT_COFF_ALIASES_S})
endif()
if(APPLE)
  # macOS: Apple's linker reads no GNU linker scripts either, so the plain aliases go to an -alias_list file and the
  # aliases into lifted storage are .set lines next to it (tools/gen_macho_aliases.py); the wrapper replaces
  # lift_data.c
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(PORT_MACHO_ALIAS_LIST ${CMAKE_BINARY_DIR}/generated/lift_aliases_macho.txt)
  set(PORT_MACHO_LIFT_DATA ${CMAKE_BINARY_DIR}/generated/lift_data_macho.c)
  execute_process(COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_macho_aliases.py
      ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_aliases.ld
      ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_data.c ${PORT_MACHO_ALIAS_LIST} ${PORT_MACHO_LIFT_DATA}
      RESULT_VARIABLE PORT_MACHO_ALIASES_RESULT)
  if(NOT PORT_MACHO_ALIASES_RESULT EQUAL 0)
    message(FATAL_ERROR "Could not generate the macOS alias list")
  endif()
  include(${CMAKE_BINARY_DIR}/generated/lift_data_macho.cmake)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_macho_aliases.py
      ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_aliases.ld
      ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/lift_data.c)
  get_target_property(PORT_MAIN_TARGET_SOURCES diaulos SOURCES)
  list(REMOVE_ITEM PORT_MAIN_TARGET_SOURCES src/port/generated/lift_data.c)
  set_property(TARGET diaulos PROPERTY SOURCES ${PORT_MAIN_TARGET_SOURCES} ${PORT_MACHO_LIFT_DATA})
  # Apple's clang makes the storage common symbols by default, and an assembler .set cannot point into a common
  # symbol (the aliases would stay undefined): give the storage a real zero-fill section
  set_source_files_properties(${PORT_MACHO_LIFT_DATA} PROPERTIES COMPILE_OPTIONS -fno-common)
  target_link_options(diaulos PRIVATE "LINKER:-alias_list,${PORT_MACHO_ALIAS_LIST}"
      # libultraship's optional hooks (weak references, null when undefined); Apple's linker wants them named
      "LINKER:-U,_Port_DlBufferBase" "LINKER:-U,_Port_DlBufferWhere" "LINKER:-U,_Port_DlBufferActive")
  set_property(TARGET diaulos APPEND PROPERTY LINK_DEPENDS ${PORT_MACHO_ALIAS_LIST})
endif()
if(APPLE)
  target_sources(diaulos PRIVATE src/port/pacing_mac.mm)
  target_link_libraries(diaulos PRIVATE "-framework CoreVideo" "-framework QuartzCore" "-framework Metal")
endif()

# ---------------------------------------------------------------------------------------------
# Game code: the decompiled Pokemon Stadium 2 (USA) sources, compiled for the host.
# Flags mirror tools/compile_flags.txt (used by tools/syntax_check.sh).
# ---------------------------------------------------------------------------------------------
file(GLOB_RECURSE PORT_GAME_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/game/src/*.c)
# of the decomp's libultra sources, only the ones listed are compiled; libultraship and src/port provide the rest
file(STRINGS cmake/ultralib_sources.txt PORT_ULTRALIB_SOURCES REGEX "^[^#]")
list(TRANSFORM PORT_ULTRALIB_SOURCES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/game/lib/ultralib/src/)
list(APPEND PORT_GAME_SOURCES ${PORT_ULTRALIB_SOURCES})
# tables generated from the decomp's link map (tools/gen_func_table.py, tools/gen_fragment_entries.py) and the C
# versions of the functions the decomp still has in assembly; compiled with the game code but kept in the port, so
# game/ holds only decomp code
list(APPEND PORT_GAME_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/port_func_table.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/generated/port_fragment_entries.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/game_asm.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/bot_state_game.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/bot_state_minigames.c
     # the debug menu's own rows (Battle Debug, Move Debug, Credits)
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/debug_menu_extras.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/debug_battle.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/mod_cup_game.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/cup_select_game.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/simulator_setup_game.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/mod_rentals.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/debug_move.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/debug_credits.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/debug_options.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/showdown_residual.c
      # enhancements that read and draw the battle's own state (hippodrome-utils docs/specs)
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/order_queue.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/combo_button.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/subtitles.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/battle_cards.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/fairy_type.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/card_models.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/memory_screen.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/glc_extra_trainers.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/glc_cups.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/glc_kanto_balance.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/glc_cup_cards.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/hue_choice.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/harder_rival.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/gags.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/rocket_executive_music.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/uber_rentals.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/easy_rentals.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/japanese_decor.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/sleep_clause.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/statexp_difficulty.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/seeded_cup.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/legal_moves.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/level_adjustment.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/suspend_on_changed_save.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/enhancements/cheats_battle.c
     # the battle rules' functions (src/port/rules/port_rules.h)
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/rules/battle.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/rules/damage.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/rules/latest.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/rules/moves.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/rules/random.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/rules/status.c
     ${CMAKE_CURRENT_SOURCE_DIR}/src/port/rules/types.c)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ultralib_sources.txt)
# Game-code diagnostics: -Wall -Wextra without -Werror, minus the warnings decompiled code produces by design.
set(PORT_GAME_WARNINGS
  ${PORT_ALL_WARNINGS} -Wno-error
  -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable
  -Wno-missing-field-initializers -Wno-missing-braces -Wno-parentheses -Wno-sign-compare
  -Wno-int-conversion -Wno-incompatible-function-pointer-types -Wno-incompatible-pointer-types
  -Wno-unknown-warning-option -Wno-return-mismatch -Wno-return-type -Wno-implicit-int
  -Werror=implicit-function-declaration)
set_source_files_properties(${PORT_ULTRALIB_SOURCES} PROPERTIES COMPILE_OPTIONS ${PORT_NO_WARNINGS})
add_library(diaulos_game STATIC ${PORT_GAME_SOURCES})
if(ANDROID)
  # The vendored game passes ROM string tables to sprintf. Keep the NDK format diagnostics as warnings here.
  target_compile_options(diaulos_game PRIVATE -Wno-error=format-security)
endif()
if(WIN32)
  target_compile_definitions(diaulos_game PRIVATE NOGDI)
endif()
# Type-safety ratchet: files in cmake/strict_sources.txt keep the 64-bit pointer/integer mismatch groups as errors.
set(PORT_STRICT_WARNINGS int-conversion incompatible-pointer-types incompatible-function-pointer-types
    pointer-to-int-cast int-to-pointer-cast return-type shorten-64-to-32)
list(TRANSFORM PORT_STRICT_WARNINGS PREPEND -Werror=)
file(STRINGS cmake/strict_sources.txt PORT_STRICT_SOURCES REGEX "^[^#]")
if(PORT_STRICT_SOURCES)
  list(TRANSFORM PORT_STRICT_SOURCES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/)
  set_property(SOURCE ${PORT_STRICT_SOURCES} APPEND PROPERTY COMPILE_OPTIONS ${PORT_STRICT_WARNINGS})
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cmake/strict_sources.txt)
set_target_properties(diaulos_game PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
target_link_libraries(diaulos_game PRIVATE hippodrome::utils)
target_include_directories(diaulos_game PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src/port # DiaulosPort.h: the game/port boundary
  ${CMAKE_CURRENT_SOURCE_DIR}/hippodrome-utils/include
  ${CMAKE_CURRENT_SOURCE_DIR}/game
  ${CMAKE_CURRENT_SOURCE_DIR}/src/port/sdk
  ${CMAKE_CURRENT_SOURCE_DIR}/src/port/sdk/PR
  ${CMAKE_CURRENT_SOURCE_DIR}/game/include
  ${CMAKE_CURRENT_SOURCE_DIR}/game/src
  ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include
  ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include/libultraship
  ${CMAKE_CURRENT_SOURCE_DIR}/game/lib/ultralib/include
  ${CMAKE_CURRENT_SOURCE_DIR}/game/lib/ultralib)
target_compile_definitions(diaulos_game PRIVATE
  LANGUAGE_C _LANGUAGE_C F3DEX_GBI_2 NDEBUG _FINALROM N_MICRO NON_MATCHING AVOID_UB
  BUILD_VERSION=VERSION_I_P VERSION_US=1
  PORT_STATIC_FRAGMENTS)
target_compile_options(diaulos_game PRIVATE
  ${PORT_DEBUG_INFO} ${PORT_NO_BUILTIN} ${PORT_UNSIGNED_CHAR} ${PORT_GNU_BITFIELDS} ${PORT_GAME_WARNINGS}
  # keep a symbol per static array: arm64 global merging folds them into _MergedGlobals
  $<$<AND:$<C_COMPILER_ID:Clang,AppleClang>,$<STREQUAL:${CMAKE_SYSTEM_PROCESSOR},arm64>>:-mno-global-merge>
  $<$<AND:$<C_COMPILER_ID:Clang,AppleClang>,$<STREQUAL:${CMAKE_SYSTEM_PROCESSOR},aarch64>>:-mno-global-merge>
  ${PORT_FORCE_INCLUDE}${CMAKE_CURRENT_SOURCE_DIR}/src/port/sdk/port_compat.h)

# libultra runtime for the game (threads, message queues, devices). This target sees the game's SDK shim
# headers (src/port/sdk/ultra64.h etc.); the LUS-facing code in the executable must not, because libultraship
# headers include <ultra64.h> themselves.
add_library(port_os STATIC src/port/os_thread.cpp src/port/os_devices.cpp src/port/audio_out.cpp
  src/port/sound_settings.cpp src/port/audio_hle.cpp src/port/jpeg_task.cpp src/port/gfx_translate.cpp src/port/mod_model.cpp src/port/arena_draw.cpp
  src/port/transfer_pak.cpp src/port/boot_scene.cpp src/port/gb_jp_save.cpp src/port/gb_kr_names.cpp src/port/gb_gen2_save.cpp src/port/gb_mon_origin.cpp src/port/gb_audio_out.cpp src/port/language_rom.cpp
  src/port/cheats.cpp src/port/announcer_voice.cpp src/port/announcer_system_voice.cpp src/port/announcer_tts.cpp
  src/port/announcer_recordings.cpp src/port/mod_sounds.cpp src/port/mod_music.cpp)
# stb_vorbis, the .ogg decoder for the music of mods: the stb commit libultraship has stb_image.h from
set(PORT_STB_VORBIS_DIR ${CMAKE_BINARY_DIR}/_deps/stb_vorbis)
file(DOWNLOAD "https://raw.githubusercontent.com/nothings/stb/0bc88af4de5fb022db643c2d8e549a0927749354/stb_vorbis.c"
  ${PORT_STB_VORBIS_DIR}/stb_vorbis.c
  EXPECTED_HASH SHA256=4c7cb2ff1f7011e9d67950446b7eb9ca044f2e464d76bfbb0b84dd2e23e65636
  TLS_VERIFY ON)
add_library(stb_vorbis STATIC ${PORT_STB_VORBIS_DIR}/stb_vorbis.c)
target_compile_definitions(stb_vorbis PRIVATE STB_VORBIS_NO_STDIO)
target_compile_options(stb_vorbis PRIVATE -w)
target_include_directories(stb_vorbis INTERFACE ${PORT_STB_VORBIS_DIR})
target_link_libraries(port_os PRIVATE stb_vorbis)
target_include_directories(port_os PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src/port
  ${CMAKE_CURRENT_SOURCE_DIR}/src/port/sdk
  ${CMAKE_CURRENT_SOURCE_DIR}/src/port/sdk/PR
  ${CMAKE_CURRENT_SOURCE_DIR}/game
  ${CMAKE_CURRENT_SOURCE_DIR}/game/lib/ultralib/include
  ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include
  ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include/libultraship)
# Game headers use quotes; their math.h must not shadow libc++'s <math.h>.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(port_os PRIVATE "-iquote${CMAKE_CURRENT_SOURCE_DIR}/game/include")
else()
  target_include_directories(port_os PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/game/include)
endif()
set(PORT_BUILD_DESCRIPTION "${PORT_VERSION} (${CMAKE_SYSTEM_NAME}/${CMAKE_SYSTEM_PROCESSOR}, ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION})")
target_compile_definitions(diaulos PRIVATE PORT_BUILD_VERSION="${PORT_BUILD_DESCRIPTION}")
# The simulator the game offers to download (src/port/simulator_setup.cpp) is the submodule's commit, checked out or not
execute_process(COMMAND git ls-files --stage -- pokemon-showdown-stateful WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  OUTPUT_VARIABLE PORT_SIMULATOR_COMMIT ERROR_QUIET)
if(PORT_SIMULATOR_COMMIT MATCHES "^160000 ([0-9a-f]+) ")
  set(PORT_SIMULATOR_COMMIT "${CMAKE_MATCH_1}")
else() # not a git checkout: the newest
  message(WARNING "No commit known for pokemon-showdown-stateful: the game will offer to download its master branch")
  set(PORT_SIMULATOR_COMMIT "master")
endif()
set_source_files_properties(src/port/simulator_setup.cpp PROPERTIES COMPILE_DEFINITIONS "PORT_SIMULATOR_COMMIT=\"${PORT_SIMULATOR_COMMIT}\"")
target_compile_definitions(port_os PRIVATE LANGUAGE_C _LANGUAGE_C F3DEX_GBI_2 NDEBUG _FINALROM N_MICRO VERSION_US=1 BUILD_VERSION=VERSION_I_P)
target_compile_options(port_os PRIVATE ${PORT_DEBUG_INFO} ${PORT_FORCE_INCLUDE}${CMAKE_CURRENT_SOURCE_DIR}/src/port/sdk/port_compat.h
  ${PORT_ALL_WARNINGS} -Wno-error)
if(ANDROID)
  target_link_libraries(port_os PRIVATE SDL3::Headers)
else()
  find_path(PORT_SDL3_INCLUDE SDL3/SDL.h HINTS /opt/homebrew/include /usr/local/include)
  set_source_files_properties(src/port/audio_out.cpp src/port/gb_audio_out.cpp src/port/announcer_voice.cpp
    src/port/announcer_system_voice.cpp src/port/announcer_tts.cpp src/port/mod_sounds.cpp src/port/mod_music.cpp PROPERTIES INCLUDE_DIRECTORIES "${PORT_SDL3_INCLUDE}")
endif()
target_link_libraries(port_os PRIVATE hippodrome_utils) # os_devices.cpp: the combo button
target_link_libraries(diaulos PRIVATE port_os diaulos_game port_os)
if(WIN32)
  target_link_libraries(diaulos PRIVATE winmm ole32 sapi) # timeBeginPeriod (pacing.cpp)
  # the icon and version information from src/port/diaulos.rc.in (release builds pass -DPORT_VERSION)
  string(REGEX MATCHALL "[0-9]+" _v "${PORT_VERSION}.0.0.0.0")
  list(SUBLIST _v 0 4 _v)
  list(JOIN _v "," PORT_VERSION_RC)
  set(PORT_ICON ${CMAKE_CURRENT_SOURCE_DIR}/tools/launcher/assets/diaulos.ico)
  set(PORT_RC_NAME "diaulos")
  set(PORT_RC_DESCRIPTION "Diaulos")
  configure_file(src/port/diaulos.rc.in ${CMAKE_BINARY_DIR}/generated/diaulos.rc @ONLY)
  target_sources(diaulos PRIVATE ${CMAKE_BINARY_DIR}/generated/diaulos.rc)
endif()
if(WIN32 AND NOT MSVC) # mingw (gcc or clang)
  target_link_libraries(diaulos PRIVATE d3dcompiler dwmapi ksuser dbghelp)
  target_link_options(diaulos PRIVATE -static)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # lld resolves symbols across the static libraries in any order
  target_link_options(diaulos PRIVATE -fuse-ld=lld -Wl,--error-limit=0)
endif()

# Runtime resources (shaders, the shader warm-up lists, the launcher pictures) packed into diaulos.o2r and built into the executable as a
# C array (tools/make_o2r.py --c).
file(GLOB_RECURSE PORT_O2R_INPUTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/src/fast/shaders/*
     ${CMAKE_CURRENT_SOURCE_DIR}/tools/launcher/assets/*.png
     ${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/*.png)
add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/generated/diaulos_o2r.c
  COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/make_o2r.py
          ${CMAKE_BINARY_DIR}/generated/diaulos.o2r --c ${CMAKE_BINARY_DIR}/generated/diaulos_o2r.c
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/make_o2r.py ${CMAKE_CURRENT_SOURCE_DIR}/translation/port.csv ${CMAKE_CURRENT_SOURCE_DIR}/translation/port_kana.csv ${CMAKE_CURRENT_SOURCE_DIR}/translation/pt_moves.csv ${CMAKE_CURRENT_SOURCE_DIR}/translation/kanji.csv ${CMAKE_CURRENT_SOURCE_DIR}/translation/launcher.csv ${CMAKE_CURRENT_SOURCE_DIR}/translation/rules.csv ${CMAKE_CURRENT_SOURCE_DIR}/translation/en.csv ${CMAKE_CURRENT_SOURCE_DIR}/src/port/shader_warmup.txt
          ${CMAKE_CURRENT_SOURCE_DIR}/hippodrome-utils/assets/font/unifont_subset.hex
          ${CMAKE_CURRENT_SOURCE_DIR}/hippodrome-utils/assets/font/unifont_subset.otf
          ${CMAKE_CURRENT_SOURCE_DIR}/hippodrome-utils/assets/font/pop_subset.ttf
          ${CMAKE_CURRENT_SOURCE_DIR}/src/port/vulkan_pipeline_warmup.txt ${PORT_O2R_INPUTS}
  COMMENT "Packing diaulos.o2r")
target_sources(diaulos PRIVATE ${CMAKE_BINARY_DIR}/generated/diaulos_o2r.c)

# Debug aid: cmake -DPORT_ASAN=ON builds the game code and the port layer with AddressSanitizer.
option(PORT_ASAN "Build game code with AddressSanitizer" OFF)
if(PORT_ASAN)
  foreach(t diaulos_game port_os)
    target_compile_options(${t} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
  endforeach()
  target_link_options(diaulos PRIVATE -fsanitize=address)
endif()

if(NOT ANDROID AND NOT EMSCRIPTEN)
  include(cmake/TechDemo.cmake)
endif()
