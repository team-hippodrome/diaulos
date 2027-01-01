# mods/diaulos-tech-demo: the mod loader, an arena and a voice without a ROM (src/tech_demo). A program of its own that has
# none of the game's code: every file of the port it shares is listed here.
file(GLOB_RECURSE PORT_MOD_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/mods/*.json ${CMAKE_CURRENT_SOURCE_DIR}/mods/*.glb)
file(GLOB_RECURSE PORT_SHADER_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/src/fast/shaders/*)
set(TECH_DEMO_O2R_C ${CMAKE_BINARY_DIR}/generated/tech_demo_o2r.c)
add_custom_command(
  OUTPUT ${TECH_DEMO_O2R_C}
  COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/make_o2r.py
          ${CMAKE_BINARY_DIR}/generated/diaulos-tech-demo.o2r --tech-demo --c ${TECH_DEMO_O2R_C}
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/make_o2r.py ${CMAKE_CURRENT_SOURCE_DIR}/translation/launcher.csv
          ${CMAKE_CURRENT_SOURCE_DIR}/hippodrome-utils/assets/font/unifont_subset.otf ${PORT_MOD_FILES} ${PORT_SHADER_FILES}
  COMMENT "Packing diaulos-tech-demo.o2r")

# the files that see the game's SDK headers are compiled as port_os is
add_library(tech_demo_os STATIC src/tech_demo/scene.cpp src/port/mod_model.cpp src/port/arena_draw.cpp src/port/sound_settings.cpp src/port/mod_sounds.cpp
  src/port/announcer_voice.cpp src/port/announcer_system_voice.cpp src/port/announcer_tts.cpp)
foreach(property INCLUDE_DIRECTORIES COMPILE_DEFINITIONS COMPILE_OPTIONS)
  get_target_property(value port_os ${property})
  set_target_properties(tech_demo_os PROPERTIES ${property} "${value}")
endforeach()

add_executable(diaulos-tech-demo src/tech_demo/main.cpp src/tech_demo/demo.cpp ${TECH_DEMO_O2R_C}
  src/port/mods.cpp src/port/mod_glb.cpp src/port/mod_texture.cpp src/port/arena.cpp src/port/app_file.cpp src/port/launcher_text.cpp
  src/port/port_text.cpp src/port/system_language.cpp)
set_target_properties(diaulos-tech-demo PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/mods)
target_include_directories(diaulos-tech-demo PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src/port
  ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include
  ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include/libultraship)
target_compile_definitions(diaulos-tech-demo PRIVATE F3DEX_GBI_2)
target_link_libraries(diaulos-tech-demo PRIVATE tech_demo_os libultraship hippodrome::utils stb)
if(WIN32)
  target_link_libraries(diaulos-tech-demo PRIVATE winmm ole32 sapi)
  set(PORT_RC_NAME "diaulos-tech-demo")
  set(PORT_RC_DESCRIPTION "Diaulos Tech Demo (not the game)")
  configure_file(src/port/diaulos.rc.in ${CMAKE_BINARY_DIR}/generated/diaulos-tech-demo.rc @ONLY)
  target_sources(diaulos-tech-demo PRIVATE ${CMAKE_BINARY_DIR}/generated/diaulos-tech-demo.rc)
endif()
if(WIN32 AND NOT MSVC)
  target_link_libraries(diaulos-tech-demo PRIVATE d3dcompiler dwmapi ksuser dbghelp)
  target_link_options(diaulos-tech-demo PRIVATE -static)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  target_link_options(diaulos-tech-demo PRIVATE -fuse-ld=lld)
endif()
if(APPLE)
  target_link_options(diaulos-tech-demo PRIVATE "LINKER:-U,_Port_DlBufferBase" "LINKER:-U,_Port_DlBufferWhere" "LINKER:-U,_Port_DlBufferActive")
endif()
