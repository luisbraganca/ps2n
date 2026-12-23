# SPDX-License-Identifier: GPL-3.0-or-later
#
# Unit tests of the build-time tools, and of the host's rules that need
# nothing of PCSX2. They need no BIOS and no PCSX2.

add_executable(ps2n_core_tests core_tests.cpp)
target_link_libraries(ps2n_core_tests PRIVATE ps2n_core)
ps2n_set_warnings(ps2n_core_tests)
add_test(NAME unit/core COMMAND ps2n_core_tests)

add_executable(ps2n_recomp_tests recomp_tests.cpp)
target_link_libraries(ps2n_recomp_tests PRIVATE ps2n_recomp)
ps2n_set_warnings(ps2n_recomp_tests)
add_test(NAME unit/recompiler COMMAND ps2n_recomp_tests)

# When the pointer hides over a game's picture (host/pointer_hiding.h), and
# when the notice of code met for the first time shows (host/new_code_notice.h):
# headers of their own that need nothing else.
add_executable(ps2n_host_tests host_tests.cpp)
target_include_directories(ps2n_host_tests PRIVATE "${PROJECT_SOURCE_DIR}/host")
ps2n_set_warnings(ps2n_host_tests)
add_test(NAME unit/host COMMAND ps2n_host_tests)

# What a file of C++ includes (wizard/include_closure.h, a header of its own
# that needs neither Qt nor PCSX2), where the headers of a game's code have
# their inline assembly, which records of sessions a compile merges
# (wizard/merge_plan.h), and which release is newer than this PS2Native and how
# it is put in its place (wizard/newer_release.h, wizard/put_in_place.h).
add_executable(ps2n_wizard_tests wizard_tests.cpp)
target_include_directories(ps2n_wizard_tests PRIVATE "${PROJECT_SOURCE_DIR}/wizard")
target_compile_definitions(ps2n_wizard_tests PRIVATE PS2N_HEADERS="${PROJECT_SOURCE_DIR}/runtime/include/ps2n")
ps2n_set_warnings(ps2n_wizard_tests)
add_test(NAME unit/wizard COMMAND ps2n_wizard_tests)
