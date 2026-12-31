# SPDX-License-Identifier: GPL-3.0-or-later
#
# A game's folder for the test of the compile beside a running program
# (tests/guest_test.cmake, BESIDE; tests/programs/beside.s; docs/adr/0108): as
# much of one as that compile takes, made in the build tree from what the tree
# and deps hold. A game's folder is where its runtime is, and the runtime
# compiles beside itself where its folder has ps2n-remake, make.txt and a
# toolchain (host/compile_beside.cpp, Set()): so the folder gets a copy of the
# host, with PCSX2's resources, of ps2n-remake, and a toolchain put together
# as the folder for others has it (scripts/windows/kit.ps1, scripts/linux/kit.sh:
# what goes into toolchain there goes in here, by the same names, and a test
# that no longer compiles says that the two have parted). The modules of
# compiled code stay where the tree has them (ps2n-host -modules).
#
#   BESIDE_BIN     the tree's folder of programs (ps2n/bin): ps2n-host,
#                  ps2n-remake, resources
#   BESIDE_FOLDER  the folder to make
#   BESIDE_ROOT    the repository
#   BESIDE_RECOMP  ps2n-recomp
#   BESIDE_IMPLIB  on Windows: the runtime's import library (ps2n-host.lib)
#   ELF            the program, which the folder holds as the executable its
#                  disc would boot (work/disc/BESIDE.ELF: what ps2n-remake --more
#                  ties the code the program ran beside it to)
#   BIOS           the BIOS image, for make.txt
#
# Sets BESIDE_HOST, the host in the folder; or BESIDE_MISSING, what the folder
# could not be made without (LLVM's own compiler, which the scripts that make a
# PS2Native folder fetch into deps).

set(BESIDE_MISSING "")
set(BESIDE_HOST "")

# LLVM's release, where kit.ps1 and kit.sh keep it: its version is theirs.
if(WIN32)
	file(STRINGS "${BESIDE_ROOT}/scripts/windows/kit.ps1" beside_version REGEX "^\\$llvmVersion = '[0-9.]+'" LIMIT_COUNT 1)
	string(REGEX REPLACE "^\\$llvmVersion = '([0-9.]+)'.*$" "\\1" beside_version "${beside_version}")
	set(beside_llvm "${BESIDE_ROOT}/deps/llvm-${beside_version}/clang+llvm-${beside_version}-x86_64-pc-windows-msvc")
	set(beside_programs clang-cl.exe lld-link.exe)
	set(beside_exe ".exe")
else()
	file(STRINGS "${BESIDE_ROOT}/scripts/linux/kit.sh" beside_version REGEX "^llvm_version=[0-9.]+" LIMIT_COUNT 1)
	string(REGEX REPLACE "^llvm_version=([0-9.]+).*$" "\\1" beside_version "${beside_version}")
	set(beside_llvm "${BESIDE_ROOT}/deps/llvm-${beside_version}-linux")
	set(beside_programs clang ld.lld)
	set(beside_exe "")
endif()
string(REGEX REPLACE "\\..*$" "" beside_major "${beside_version}")
foreach(program IN LISTS beside_programs)
	if(NOT EXISTS "${beside_llvm}/bin/${program}")
		set(BESIDE_MISSING "${beside_llvm}/bin/${program}")
	endif()
endforeach()
if(NOT IS_DIRECTORY "${beside_llvm}/lib/clang/${beside_major}/include")
	set(BESIDE_MISSING "${beside_llvm}/lib/clang/${beside_major}/include")
endif()
if(BESIDE_MISSING)
	return()
endif()

# What an earlier run left of its compiles goes; the copies stay where they are
# as they were (file(COPY) writes a file only where the one there is older).
file(REMOVE_RECURSE "${BESIDE_FOLDER}/work")
file(MAKE_DIRECTORY "${BESIDE_FOLDER}/work/disc" "${BESIDE_FOLDER}/toolchain/bin" "${BESIDE_FOLDER}/toolchain/lib/clang/${beside_major}"
	"${BESIDE_FOLDER}/toolchain/include/ps2n" "${BESIDE_FOLDER}/toolchain/include/runtime" "${BESIDE_FOLDER}/toolchain/src")
file(COPY "${BESIDE_BIN}/ps2n-host${beside_exe}" "${BESIDE_BIN}/ps2n-remake${beside_exe}" DESTINATION "${BESIDE_FOLDER}")
file(COPY "${BESIDE_BIN}/resources" DESTINATION "${BESIDE_FOLDER}")

# The toolchain.
foreach(program IN LISTS beside_programs)
	if(WIN32)
		file(COPY "${beside_llvm}/bin/${program}" DESTINATION "${BESIDE_FOLDER}/toolchain/bin")
	else()
		# In its own place, where it finds its libraries and its headers.
		file(REMOVE "${BESIDE_FOLDER}/toolchain/bin/${program}")
		file(CREATE_LINK "${beside_llvm}/bin/${program}" "${BESIDE_FOLDER}/toolchain/bin/${program}" SYMBOLIC)
	endif()
endforeach()
file(COPY "${BESIDE_RECOMP}" DESTINATION "${BESIDE_FOLDER}/toolchain/bin")
file(COPY "${beside_llvm}/lib/clang/${beside_major}/include" DESTINATION "${BESIDE_FOLDER}/toolchain/lib/clang/${beside_major}")
if(WIN32)
	file(COPY "${BESIDE_IMPLIB}" DESTINATION "${BESIDE_FOLDER}/toolchain/lib")
endif()
file(GLOB beside_headers "${BESIDE_ROOT}/runtime/include/ps2n/*.h")
file(COPY ${beside_headers} "${BESIDE_ROOT}/core/include/ps2n/r3000a.h" "${BESIDE_ROOT}/core/include/ps2n/vu_step.h" "${BESIDE_ROOT}/core/include/ps2n/vu_steps.inc"
	DESTINATION "${BESIDE_FOLDER}/toolchain/include/ps2n")
file(COPY "${BESIDE_ROOT}/runtime/game_module.h" DESTINATION "${BESIDE_FOLDER}/toolchain/include/runtime")
file(COPY "${BESIDE_ROOT}/runtime/module_entry.cpp" "${BESIDE_ROOT}/runtime/module_counts.cpp" DESTINATION "${BESIDE_FOLDER}/toolchain/src")

# The executable as the folder's compile would have taken it from the disc, and
# how the folder's modules are made.
file(COPY_FILE "${ELF}" "${BESIDE_FOLDER}/work/disc/BESIDE.ELF")
file(TO_NATIVE_PATH "${ELF}" beside_image)
file(TO_NATIVE_PATH "${BIOS}" beside_bios)
file(WRITE "${BESIDE_FOLDER}/make.txt"
	"# How this folder's modules are made: written by tests/beside_folder.cmake, as a game's folder has it.\n"
	"title=beside\n"
	"image=${beside_image}\n"
	"bios=${beside_bios}\n"
	"executable=BESIDE.ELF\n")

set(BESIDE_HOST "${BESIDE_FOLDER}/ps2n-host${beside_exe}")
