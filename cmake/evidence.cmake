# Replay-coverage ("evidence") build (tools/evidence/README.md): configure a separate build directory with
#   cmake -S . -B build-evidence -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PROJECT_INCLUDE=$PWD/cmake/evidence.cmake
# It compiles the game sources matching PORT_EVID_FILES (a regex on the source path, default all of game/src/) with
# -finstrument-functions (call data: tools/evidence/run.py) and clang source coverage (llvm-cov), adds the hook runtime
# src/port/evidence/evidence_rt.c and defines PORT_EVIDENCE for the port, whose _exit paths then write the data
# (Port_EvidenceFlush). An ordinary build is unchanged: it does not include this file.
set(PORT_EVID_FILES "game/src/" CACHE STRING "regex of the game sources to instrument")
# branch and line coverage of the same files (clang source coverage: LLVM_PROFILE_FILE, llvm-cov)
option(PORT_EVID_COVERAGE "also compile the instrumented files with -fprofile-instr-generate -fcoverage-mapping" ON)
# tools/evidence/callgraph.py and frontier.py read the compile commands of the game sources
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "" FORCE)

function(port_evidence_apply)
  get_target_property(_srcs diaulos_game SOURCES)
  set(_n 0)
  foreach(_s IN LISTS _srcs)
    if(_s MATCHES "${PORT_EVID_FILES}")
      set_property(SOURCE "${_s}" TARGET_DIRECTORY diaulos_game APPEND PROPERTY COMPILE_OPTIONS
                   -finstrument-functions -fno-omit-frame-pointer -fno-optimize-sibling-calls)
      if(PORT_EVID_COVERAGE)
        set_property(SOURCE "${_s}" TARGET_DIRECTORY diaulos_game APPEND PROPERTY COMPILE_OPTIONS
                     -fprofile-instr-generate -fcoverage-mapping)
      endif()
      math(EXPR _n "${_n} + 1")
    endif()
  endforeach()
  target_sources(diaulos_game PRIVATE ${CMAKE_SOURCE_DIR}/src/port/evidence/evidence_rt.c)
  target_compile_definitions(diaulos PRIVATE PORT_EVIDENCE)
  target_compile_definitions(diaulos_game PRIVATE PORT_EVIDENCE)
  target_compile_definitions(port_os PRIVATE PORT_EVIDENCE)
  if(PORT_EVID_COVERAGE)
    target_link_options(diaulos PRIVATE -fprofile-instr-generate)
  endif()
  message(STATUS "evidence: instrumenting ${_n} game sources matching '${PORT_EVID_FILES}'")
endfunction()

# (this file runs at every project() call, libultraship's included: schedule the setup once)
get_property(_port_evid_done GLOBAL PROPERTY PORT_EVID_SCHEDULED)
if(NOT _port_evid_done)
  set_property(GLOBAL PROPERTY PORT_EVID_SCHEDULED TRUE)
  cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL port_evidence_apply)
endif()
