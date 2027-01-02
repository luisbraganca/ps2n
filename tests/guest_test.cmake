# SPDX-License-Identifier: GPL-3.0-or-later
#
# Runs one PS2 test program on ps2n-host and compares what it printed between
# "-- TEST BEGIN" and "-- TEST END" with a recorded output. Run by CTest as
#   cmake -DHOST=... -DELF=... -DWORK_DIR=... [-DEXPECTED=...] -P guest_test.cmake
#
# With -DSELFTEST=1 and no ELF it runs the host's self-test instead, which
# passes or fails by its exit code.
#
# With -DLOCKSTEP=1 it runs the program twice on PS2Native's EE provider:
# interpreted, recording every event test, and then with the code compiled
# ahead of time, compared event test by event test with that record. The test
# passes if the two runs never differ. The first run carries out every time
# round a loop the program only waits in; the second lets pass at once those
# that an event test finds by looking ahead (docs/adr/0106). It looks at every
# chance there is, where a game's run does so seldom while it finds nothing;
# so does the run that is checked in each of the comparisons below.
#
# With -DSAME_AS_STOCK=1 it runs the program twice as well: on stock PCSX2
# with its recompilers, recording every sync point (the moments the core lets
# the IOP catch up with the EE), and then on PS2Native's EE provider with the
# code compiled ahead of time, compared sync point by sync point with that
# record: where the EE is, its cycle count, its registers. The test passes if
# the two runs never differ (ADR 0011).
#
# Variables:
#   HOST       ps2n-host executable
#   ELF        the program to boot
#   SELFTEST   run ps2n-host -selftest instead of a program
#   SELFTEST_TRIALS  with SELFTEST: random cases per instruction against PCSX2's
#              recompiler (ten times as many against its interpreter)
#   SELFTEST_VU  with SELFTEST: only the random micro programs, the first so
#              many for each VU and setting (ps2n-host -selftest-vu)
#   SELFTEST_IOP  with SELFTEST: only the random IOP programs, so many of them
#              (ps2n-host -selftest-iop)
#   IOP_REQUIRE_COMPILED  with SELFTEST_IOP: the run fails if a block of those
#              programs had to be interpreted, and is skipped by a host built
#              without them (ps2n-host -iop-require-compiled)
#   VU_REQUIRE_COMPILED  with SELFTEST_VU: the run fails if a block of those
#              programs had to be interpreted, and is skipped by a host built
#              without them (ps2n-host -vu-require-compiled)
#   LOCKSTEP   compare a compiled run with an interpreted one
#   INTERPRETERS  compare a run interpreted by the interpreters' own forms of
#              the code with one interpreted by their loops, the reference
#              (ps2n-host -interpreters reference; docs/adr/0080)
#   SAME_AS_STOCK  compare a compiled run with a run of stock PCSX2
#   REGISTERS  with SAME_AS_STOCK: "report" lets the runs differ in registers
#              as long as place and time are the same at every sync point, and
#              prints which registers differ and how often: for a game, where
#              an instruction that follows the console on purpose (ADR 0005)
#              leaves something else in a register than stock PCSX2 does.
#              Without it the registers must be the same as well
#   WORK_DIR   scratch directory for this test; emptied first
#   EXPECTED   file the output must equal (a console recording)
#   EE         jit, interp or ps2n (default jit)
#   IOP        jit, interp or ps2n (default jit). ps2n: the IOP's code on
#              PS2Native's IOP provider in the runs PS2Native makes, with
#              PCSX2's IOP recompiler under the stock run they are compared
#              with (ps2n-host -iop-ps2n)
#   IOP_STATIC with IOP=ps2n: off to have every block of IOP code interpreted
#              (ps2n-host -iop-static off)
#   IOP_CAPTURE with IOP=ps2n: a file to write the blocks of IOP code that
#              were interpreted to, for the recompiler (ps2n-host -iop-capture)
#   IOP_FUNCTIONS_RAN  with IOP=ps2n: write the compiled blocks of IOP code
#              that ran, as a game's folder places its IOP module by
#              (ps2n-host -iop-functions-ran, docs/adr/0097), and check the list
#   VU         jit, interp or ps2n (default jit). ps2n: both VUs' micro programs
#              on PS2Native's VU provider, as VU_PS2N=both, in the runs PS2Native
#              makes; a stock run they are compared with has PCSX2's recompiler
#   STATIC     with EE=ps2n: on or off, whether compiled code is used (default
#              on); off, the VU provider interprets every block as well
#   BIOS_STATIC  with EE=ps2n: off to leave the BIOS to the interpreter even
#              where the host has it compiled (ps2n-host -bios-static off)
#   CALL_SITES  with EE=ps2n: off to send every call through a register to the
#              runtime's dispatcher (ps2n-host -call-sites off)
#   IMAGE      with EE=ps2n or LOCKSTEP: the id of the compiled image to use
#   STACK_BUDGET  with LOCKSTEP: the host's -stack-budget for the compiled run
#   CAPTURE_EXPECTED  with EE=ps2n: a capture file; what the run reports for
#              the recompiler (ps2n-host -capture) must equal it
#   CAPTURE    with EE=ps2n: write what the run reports for the recompiler to
#              capture.toml in the scratch directory, without comparing it.
#              (What a run with compiled code had to interpret of the BIOS
#              goes to bios-capture.toml there whatever this says.)
#   REQUIRE_REPORT, REQUIRE_REPORT_2  regular expressions that what the host
#              prints about the run must match
#   REFUSE_REPORT  one that it must not match
#   SECONDS    wall-clock limit (default 60)
#   FRAMES     frame limit (default 3600)
#   UNTIL      the text of the last line the program prints, where the run
#              stops (default "-- TEST END")
#   WHOLE      compare everything the machine printed, the BIOS's lines
#              included, instead of the text between "-- TEST BEGIN" and
#              "-- TEST END": for programs that print no such lines
#   HOSTFS     let the program open files beside its executable ("host:")
#   RENDERER   the GS renderer (ps2n-host -renderer; default null). With one
#              that draws, the last displayed frame is written to frame.png in
#              the scratch directory
#   UPSCALE    internal resolution multiplier for a hardware renderer
#   SETTLE     frames to run on after the program's last line
#   PAD        a script of controller input for port 1 (ps2n-host -pad)
#   PACE       a file for the pace the run keeps, every 300 frames (ps2n-host -pace)
#   PACE_FROM  with PACE, the first boundary for individual frame timings
#   PACE_INTERVALS  with PACE, a file for every interval measured, with the
#              frame it ends at (ps2n-host -pace-intervals)
#   CONSOLE_PACE_FROM  the run held to the console's pace from this frame on,
#              as fast as it goes before it (ps2n-host -console-pace-from)
#   PATCHES    the game's patches to apply (ps2n-host -patches: widescreen,
#              fps, or both)
#   PATCH_ARCHIVE  PCSX2's archive of patches to take the game's file from
#              (ps2n-host -patch-archive)
#   EE_CYCLE_RATE  PCSX2's EE cycle rate setting, its overclock (ps2n-host
#              -ee-cycle-rate)
#   PCSX2_SETTINGS  PCSX2's settings for every run, a list of
#              <section>/<key>=<value> (ps2n-host -pcsx2-setting, once each)
#   INPUT      a session played in the window and written down, to run again
#              (ps2n-host -input): its controller, its clock, its frames; one
#              played from a game's folder the wizard made (its "packaged"
#              line) is run with the game's settings file and patch file
#              found beside it, in the run's data folder
#   HARD_DISK  a hard disk switched on for every run (PCSX2's DEV9/Hdd): an
#              image of 1 MB with nothing on it
#   MEMCARDS_FROM  a folder whose Mcd001.ps2 and Mcd002.ps2 every run gets a
#              copy of, in the slots (ps2n-host -memcards); a slot the folder
#              has no card for gets a new one, as in a window
#   NVRAM_FROM a folder whose NVRAM files for the BIOS (<bios>.nvm, .mec)
#              every run gets a copy of, in place of a fresh NVRAM
#   FRAME_EVERY  with a renderer that draws: also fingerprint the frame on
#              display every so many frames, and write each as
#              frame-<number>.png in the scratch directory
#   EXPECT_EXIT  how the host is expected to end (default 0, the program's last
#              line was seen). 2: at the frame limit, for a program that
#              prints no last line, such as a game run for a number of frames
#   TIMES      also write times.txt in the scratch directory: the program's
#              output with the frame and EE cycle count at which each line was
#              printed (ps2n-host -times), to see where two runs part in time
#   PROFILE    also write profile.txt in the scratch directory: where the CPU
#              thread's time went (ps2n-host -profile)
#   PROFILE_FROM  with PROFILE: the frame from which to look (ps2n-host
#              -profile-from), to leave a game's startup out
#   VU_REPORT  also write vu-report.txt in the scratch directory: what was
#              written into the VUs' micro memory and what they ran, with
#              vu-report-frames.csv and vu-report-uploads.bin beside it
#              (ps2n-host -vu-report)
#   IOP_REPORT also write iop-report.txt in the scratch directory: what the
#              IOP ran, which modules were loaded where, how often its memory
#              was written, with iop-report-frames.csv beside it (ps2n-host
#              -iop-report)
#   VU_PS2N    0, 1 or both: run those VUs' micro programs on PS2Native's VU
#              provider in the runs PS2Native makes, never in a stock run
#              they are compared with (ps2n-host -vu-ps2n), and write the
#              programs it records to vu-programs-0 and -1. VU=ps2n is both
#   VU_STATIC  with VU_PS2N or SELFTEST: off to have every block of micro code
#              interpreted, the ones the host has compiled too (ps2n-host
#              -vu-static off)
#   VU_CAPTURE with VU_PS2N or SELFTEST: a file to write the blocks of micro
#              code that were interpreted to, for the recompiler (ps2n-host
#              -vu-capture)
#   MARKS      frames at which the wall-clock time is noted and reported
#              (ps2n-host -mark, once each), a list: to time parts of a run
#   FAST_CORES keep the run on the processor's fastest cores, so that its time
#              repeats (ps2n-host -fast-cores): for runs that are timed
#   LOOK_AHEAD on, off or places: whether an event test looks ahead for a loop the
#              program only waits in (ps2n-host -look-ahead)
#   SYSCALLS_IN_PLACE on or off: whether the kernel's handler of a system call is
#              run where compiled code made the call (ps2n-host -syscalls-in-place)
#   INTERPRETERS_REFERENCE  reference, reference-ee, reference-vu, generic-vu or unpaired-vu: PS2Native's
#              interpreters (or the EE's, or the VUs') carry code out as they did
#              before they had ways of their own to go faster (ps2n-host
#              -interpreters): to time the one against the other
#   VU_STEP_COUNTS  with VU_PS2N: a file to write how often the VU interpreter
#              carried out each kind of step to (ps2n-host -vu-step-counts)
#   PCSX2_VU_THREAD  VU1 on PCSX2's own VU thread, as PCSX2 has it by default
#              where there are three cores or more (ps2n-host -pcsx2-vu-thread):
#              by PCSX2's VU recompiler or by PS2Native's VU provider. Not for
#              a comparison of two runs (LOCKSTEP, SAME_AS_STOCK, SYNC)
#   MODULES    a folder the host loads the modules of compiled code from, in the
#              place of its own (ps2n-host -modules): a game's folder, for a host
#              of a build tree that makes modules
#   SWAP_MODULES  "<frame>;<folder>": at that frame, the modules of compiled
#              code in the folder put in the place of those in use, as a game's
#              folder compiling at the menu does (ps2n-host -swap-modules;
#              docs/adr/0082)
#   COMPILE_BESIDE  on or off: what the run meets for the first time compiled
#              while it goes on, by the game's folder the host is in, and put in
#              use beside its modules (ps2n-host -compile-beside; docs/adr/0102)
#   COMPILE_AT a frame: there, what the menu's Compile new code does, without
#              the menu, in the game's folder the host is in (ps2n-host
#              -compile-at; docs/adr/0082)
#   SWAP       with a host whose compiled code is in modules: the program run
#              compiled, then again with its modules loaded once more from
#              another folder halfway, at an event test, and put in the place of
#              those in use; the second run is compared with the first at every
#              event test (docs/adr/0082)
#   ADDED      the program run compiled, then again with the compiled code it
#              runs outside its executable, its micro code's and its IOP code's
#              withheld, and so interpreted, and put in use beside the rest
#              while it runs (ps2n-host -add-images-event): the IOP's at the
#              event test halfway (ADDED_AT: at that one), the others once code
#              of theirs has run; the second run is compared with the first at
#              every event test (docs/adr/0102)
#   BESIDE     a program that runs code beside its executable, compiled from the
#              executable alone: run with that code interpreted, then again from
#              a game's folder made for the test (tests/beside_folder.cmake, with
#              BESIDE_BIN, BESIDE_FOLDER, BESIDE_ROOT, BESIDE_RECOMP and
#              BESIDE_IMPLIB), held to the console's pace, with what it meets
#              compiled beside it by the folder's own ps2n-remake --more and put
#              in use while it runs (ps2n-host -compile-beside on); the second
#              run is compared with the first at every event test, a module must
#              have been put in use, and the interpreter must have carried out
#              less than in the first (docs/adr/0102, docs/adr/0108)
#   SYNC       also write sync.txt in the scratch directory: the run's record of
#              sync points (ps2n-host -sync), which a stock run can write too
#   SYNC_AGAINST  the sync.txt of an earlier run, to compare this run with; what
#              differs first is reported, and does not fail the run
#   SYNC_DETAIL  with SYNC: the sync point from which the registers are written
#   TRACE      with EE=ps2n: also write run.trace in the scratch directory, the
#              record of event tests (ps2n-host -trace)
#   TRACE_DETAIL  with TRACE: the event test from which the registers are written
#   TRACE_FILE  with EE=ps2n: the record of event tests written to this file in
#              the place of run.trace; NUL writes none. Either way the run's
#              fingerprint at every event test is reported ("fingerprint of the
#              run"): two runtimes held to each other at every event test of a
#              game's long session, where a record of sync points would not fit
#   FRAME_EXPECTED  a file holding the size and fingerprint of the frame the
#              run must end on, as ps2n-host prints them ("640x448, fingerprint
#              0123456789ABCDEF")
#   FRAME_SIZE  the size the frame the run ends on must have ("640x448")
#   DLL_DIR    directory added to PATH for the host's DLLs (Windows)
#
# The BIOS comes from the PS2N_BIOS environment variable. Without it the test
# is reported as skipped, never as passed.
#
# The BIOS image is not copied. The core keeps the console's NVRAM in files
# beside the BIOS image, so the test gives the core a link to the image in its
# own scratch directory: every run then starts from the same fresh NVRAM, and
# nothing is written beside the user's own BIOS files.

cmake_minimum_required(VERSION 3.20)

include("${CMAKE_CURRENT_LIST_DIR}/test_block.cmake")

foreach(required IN ITEMS HOST WORK_DIR)
	if(NOT DEFINED ${required})
		message(FATAL_ERROR "guest_test.cmake: ${required} is not set")
	endif()
endforeach()
foreach(flag IN ITEMS SELFTEST LOCKSTEP INTERPRETERS SWAP ADDED BESIDE SAME_AS_STOCK)
	if(NOT DEFINED ${flag})
		set(${flag} 0)
	endif()
endforeach()
if(NOT SELFTEST AND NOT DEFINED ELF)
	message(FATAL_ERROR "guest_test.cmake: ELF is not set")
endif()

foreach(provider IN ITEMS EE IOP VU)
	if(NOT DEFINED ${provider})
		set(${provider} jit)
	endif()
endforeach()
if(NOT DEFINED STATIC)
	set(STATIC on)
endif()
if(NOT DEFINED SECONDS)
	set(SECONDS 60)
endif()
if(NOT DEFINED FRAMES)
	set(FRAMES 3600)
endif()
if(NOT DEFINED EXPECT_EXIT)
	set(EXPECT_EXIT 0)
endif()

if("$ENV{PS2N_BIOS}" STREQUAL "")
	message("PS2N_SKIP: set the PS2N_BIOS environment variable to a PS2 BIOS image to run this test")
	return()
endif()

file(TO_CMAKE_PATH "$ENV{PS2N_BIOS}" bios)
if(NOT EXISTS "${bios}" OR IS_DIRECTORY "${bios}")
	message(FATAL_ERROR "PS2N_BIOS does not name a file: ${bios}")
endif()

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

# Links `source` at `link`: a symbolic link where the platform allows one to an
# unprivileged user, otherwise a hard link. Never a copy.
function(ps2n_link source link result_var)
	file(CREATE_LINK "${source}" "${link}" RESULT result SYMBOLIC)
	if(NOT result STREQUAL "0")
		file(CREATE_LINK "${source}" "${link}" RESULT result)
	endif()
	if(result STREQUAL "0")
		set(${result_var} TRUE PARENT_SCOPE)
	else()
		set(${result_var} FALSE PARENT_SCOPE)
	endif()
endfunction()

# Gives the core a BIOS directory of this test's own, with no NVRAM in it yet,
# and sets `result_var` to the image's path there.
function(ps2n_fresh_bios result_var)
	file(REMOVE_RECURSE "${WORK_DIR}/bios")
	file(MAKE_DIRECTORY "${WORK_DIR}/bios")

	get_filename_component(bios_name "${bios}" NAME)
	get_filename_component(bios_dir "${bios}" DIRECTORY)
	get_filename_component(bios_stem "${bios}" NAME_WLE)

	ps2n_link("${bios}" "${WORK_DIR}/bios/${bios_name}" linked)
	if(linked)
		set(${result_var} "${WORK_DIR}/bios/${bios_name}" PARENT_SCOPE)

		# A session run again starts from the console's NVRAM as it was then.
		if(DEFINED NVRAM_FROM AND NOT "${NVRAM_FROM}" STREQUAL "")
			foreach(extension IN ITEMS nvm mec)
				if(EXISTS "${NVRAM_FROM}/${bios_stem}.${extension}")
					file(COPY "${NVRAM_FROM}/${bios_stem}.${extension}" DESTINATION "${WORK_DIR}/bios")
				endif()
			endforeach()
		endif()

		# The optional ROM1, ROM2 and EROM images the core loads from beside the
		# BIOS image, under either naming the core accepts. A session run again
		# gets the ROM1 and ROM2 it was played with, as its bios-roms line says
		# (host/session_record.h; one written down before has none, and gets
		# what is there): the machine is another one without them.
		set(roms_wanted "")
		set(roms_from_session FALSE)
		if(DEFINED INPUT AND NOT "${INPUT}" STREQUAL "" AND EXISTS "${INPUT}")
			file(STRINGS "${INPUT}" roms_line REGEX "^bios-roms ")
			if(roms_line)
				set(roms_from_session TRUE)
				string(REGEX REPLACE "^bios-roms +" "" roms_line "${roms_line}")
				string(REPLACE "," ";" roms_wanted "${roms_line}")
			endif()
		endif()
		file(GLOB siblings LIST_DIRECTORIES false "${bios_dir}/${bios_stem}.*" "${bios_dir}/${bios_name}.*")
		foreach(sibling IN LISTS siblings)
			get_filename_component(extension "${sibling}" LAST_EXT)
			string(TOLOWER "${extension}" extension)
			string(SUBSTRING "${extension}" 1 -1 kind)
			if(roms_from_session AND kind MATCHES "^rom[12]$" AND NOT kind IN_LIST roms_wanted)
				continue()
			endif()
			if(extension MATCHES "^\\.(rom1|rom2|erom)$")
				# Linked under the extension in lower case, which is the one the
				# core asks for: on a file system that tells cases apart (Linux),
				# the only one it finds.
				get_filename_component(sibling_stem "${sibling}" NAME_WLE)
				ps2n_link("${sibling}" "${WORK_DIR}/bios/${sibling_stem}.${kind}" ignored)
			endif()
		endforeach()
	else()
		# For example a BIOS on another volume on Windows. The run still works, but
		# the core then reads and writes the NVRAM files beside the user's BIOS.
		message(WARNING "Could not link ${bios} into ${WORK_DIR}; using it in place, with its own NVRAM files")
		set(${result_var} "${bios}" PARENT_SCOPE)
	endif()
endfunction()

if(DEFINED DLL_DIR AND NOT "${DLL_DIR}" STREQUAL "")
	file(TO_NATIVE_PATH "${DLL_DIR}" dll_dir_native)
	if(WIN32)
		set(ENV{PATH} "${dll_dir_native};$ENV{PATH}")
	endif()
endif()

# Runs the host once, in a machine of its own: `tag` names the run's files in
# the scratch directory, the remaining arguments go to the host. Sets
# exit_code in the caller's scope and prints what the host reported.
function(ps2n_run tag)
	ps2n_fresh_bios(bios_for_run)
	# Copies of the memory cards a session began with, for this run alone.
	set(memcards "")
	if(DEFINED MEMCARDS_FROM AND NOT "${MEMCARDS_FROM}" STREQUAL "")
		file(REMOVE_RECURSE "${WORK_DIR}/memcards${tag}")
		file(MAKE_DIRECTORY "${WORK_DIR}/memcards${tag}")
		file(GLOB cards LIST_DIRECTORIES false "${MEMCARDS_FROM}/Mcd00?.ps2")
		if(cards)
			file(COPY ${cards} DESTINATION "${WORK_DIR}/memcards${tag}")
		endif()
		set(memcards -memcards "${WORK_DIR}/memcards${tag}")
	endif()
	# A game's own settings file and patch file: those of a session played
	# from a game's folder the wizard made, put back where it had them, and
	# none for any other run (PCSX2 would load a settings file left there).
	set(pcsx2_data "${WORK_DIR}/data${tag}/PCSX2")
	file(REMOVE_RECURSE "${pcsx2_data}/gamesettings")
	if(ps2n_packaged)
		get_filename_component(session_dir "${INPUT}" DIRECTORY)
		file(GLOB settings_files LIST_DIRECTORIES false "${session_dir}/*.ini")
		file(GLOB patch_files LIST_DIRECTORIES false "${session_dir}/*.pnach")
		file(MAKE_DIRECTORY "${pcsx2_data}/gamesettings" "${pcsx2_data}/patches")
		if(settings_files)
			file(COPY ${settings_files} DESTINATION "${pcsx2_data}/gamesettings")
		endif()
		if(patch_files)
			file(COPY ${patch_files} DESTINATION "${pcsx2_data}/patches")
		endif()
	endif()
	# (PCSX2 finds the image by the system's own form of its path alone.)
	set(hard_disk "")
	if(DEFINED HARD_DISK AND HARD_DISK)
		string(REPEAT " " 1048576 nothing)
		file(WRITE "${WORK_DIR}/disk${tag}.raw" "${nothing}")
		file(TO_NATIVE_PATH "${WORK_DIR}/disk${tag}.raw" disk_native)
		set(hard_disk -pcsx2-setting DEV9/Hdd/HddEnable=true -pcsx2-setting "DEV9/Hdd/HddFile=${disk_native}")
	endif()
	execute_process(
		COMMAND "${HOST}"
			-bios "${bios_for_run}"
			-data "${WORK_DIR}/data${tag}"
			-log "${WORK_DIR}/core${tag}.log"
			${memcards}
			${hard_disk}
			${ARGN}
		RESULT_VARIABLE result
		OUTPUT_VARIABLE host_stdout
		ERROR_VARIABLE host_stderr
	)
	# Removes the links and the NVRAM the run created, not what the links point to.
	file(REMOVE_RECURSE "${WORK_DIR}/bios")

	string(STRIP "${host_stderr}" host_stderr)
	message("${host_stderr}")
	set(exit_code "${result}" PARENT_SCOPE)
	set(host_report "${host_stderr}" PARENT_SCOPE)
endfunction()

# Holds the compiled run to the stock run in what both reports say of one kind
# of thing: the lines that match `pattern` in stock_report and in host_report
# must be the same, in the same order. Fails with `complaint` and the first
# pair that differs; otherwise sets `count_var` to how many lines there were.
function(ps2n_same_lines pattern complaint count_var)
	string(REGEX MATCHALL "${pattern}" stock_lines "${stock_report}")
	string(REGEX MATCHALL "${pattern}" compiled_lines "${host_report}")
	list(LENGTH stock_lines stock_count)
	list(LENGTH compiled_lines compiled_count)
	if(NOT stock_lines STREQUAL compiled_lines)
		set(first_stock "(none)")
		set(first_compiled "(none)")
		set(index 0)
		while(index LESS stock_count OR index LESS compiled_count)
			set(first_stock "(none)")
			set(first_compiled "(none)")
			if(index LESS stock_count)
				list(GET stock_lines ${index} first_stock)
			endif()
			if(index LESS compiled_count)
				list(GET compiled_lines ${index} first_compiled)
			endif()
			if(NOT first_stock STREQUAL first_compiled)
				break()
			endif()
			math(EXPR index "${index} + 1")
		endwhile()
		message(FATAL_ERROR "${complaint}. The first that differs:\n  stock:    ${first_stock}\n  compiled: ${first_compiled}")
	endif()
	set(${count_var} ${stock_count} PARENT_SCOPE)
endfunction()

set(image "")
if(DEFINED IMAGE AND NOT "${IMAGE}" STREQUAL "")
	set(image -image ${IMAGE})
endif()

if(SELFTEST)
	set(trials "")
	if(DEFINED SELFTEST_TRIALS)
		set(trials -selftest-trials ${SELFTEST_TRIALS})
	endif()
	if(DEFINED SELFTEST_VU AND NOT "${SELFTEST_VU}" STREQUAL "")
		list(APPEND trials -selftest-vu ${SELFTEST_VU})
	endif()
	if(DEFINED VU_REQUIRE_COMPILED AND VU_REQUIRE_COMPILED)
		list(APPEND trials -vu-require-compiled)
	endif()
	if(DEFINED VU_STATIC AND VU_STATIC STREQUAL "off")
		list(APPEND trials -vu-static off)
	endif()
	if(DEFINED VU_CAPTURE AND NOT "${VU_CAPTURE}" STREQUAL "")
		list(APPEND trials -vu-capture "${VU_CAPTURE}")
	endif()
	if(DEFINED SELFTEST_IOP AND NOT "${SELFTEST_IOP}" STREQUAL "")
		list(APPEND trials -selftest-iop ${SELFTEST_IOP})
	endif()
	if(DEFINED IOP_REQUIRE_COMPILED AND IOP_REQUIRE_COMPILED)
		list(APPEND trials -iop-require-compiled)
	endif()
	if(DEFINED IOP_STATIC AND IOP_STATIC STREQUAL "off")
		list(APPEND trials -iop-static off)
	endif()
	if(DEFINED IOP_CAPTURE AND NOT "${IOP_CAPTURE}" STREQUAL "")
		list(APPEND trials -iop-capture "${IOP_CAPTURE}")
	endif()
	ps2n_run("" -selftest ${trials} -seconds ${SECONDS})
	if(NOT exit_code STREQUAL "0")
		message(FATAL_ERROR "The self-test failed (exit code ${exit_code}; 3 is the time limit, SECONDS). PCSX2's log: ${WORK_DIR}/core.log")
	endif()
	return()
endif()

set(limits -seconds ${SECONDS} -frames ${FRAMES})
if(DEFINED UNTIL AND NOT "${UNTIL}" STREQUAL "")
	list(APPEND limits -until "${UNTIL}")
endif()
if(DEFINED HOSTFS AND HOSTFS)
	list(APPEND limits -hostfs)
endif()
if(DEFINED RENDERER AND NOT "${RENDERER}" STREQUAL "")
	list(APPEND limits -renderer ${RENDERER} -frame "${WORK_DIR}/frame.png")
endif()
if(DEFINED UPSCALE)
	list(APPEND limits -upscale ${UPSCALE})
endif()
if(DEFINED SETTLE)
	list(APPEND limits -settle ${SETTLE})
endif()
if(DEFINED FRAME_EVERY AND NOT "${FRAME_EVERY}" STREQUAL "0")
	list(APPEND limits -frame-every ${FRAME_EVERY})
endif()
if(DEFINED PAD AND NOT "${PAD}" STREQUAL "")
	list(APPEND limits -pad "${PAD}")
endif()
if(DEFINED PACE AND NOT "${PACE}" STREQUAL "")
	list(APPEND limits -pace "${PACE}")
	if(DEFINED PACE_FROM AND NOT "${PACE_FROM}" STREQUAL "")
		list(APPEND limits -pace-from "${PACE_FROM}")
	endif()
	if(DEFINED PACE_INTERVALS AND NOT "${PACE_INTERVALS}" STREQUAL "")
		list(APPEND limits -pace-intervals "${PACE_INTERVALS}")
	endif()
endif()
if(DEFINED CONSOLE_PACE_FROM AND NOT "${CONSOLE_PACE_FROM}" STREQUAL "")
	list(APPEND limits -console-pace-from ${CONSOLE_PACE_FROM})
endif()
set(ps2n_packaged FALSE)
if(DEFINED INPUT AND NOT "${INPUT}" STREQUAL "")
	list(APPEND limits -input "${INPUT}")
	if(EXISTS "${INPUT}")
		file(STRINGS "${INPUT}" packaged_line REGEX "^packaged$")
		if(packaged_line)
			set(ps2n_packaged TRUE)
		endif()
	endif()
endif()
if(DEFINED PATCHES AND NOT "${PATCHES}" STREQUAL "")
	list(APPEND limits -patches ${PATCHES})
endif()
if(DEFINED PATCH_ARCHIVE AND NOT "${PATCH_ARCHIVE}" STREQUAL "")
	list(APPEND limits -patch-archive "${PATCH_ARCHIVE}")
endif()
if(DEFINED EE_CYCLE_RATE AND NOT "${EE_CYCLE_RATE}" STREQUAL "")
	list(APPEND limits -ee-cycle-rate ${EE_CYCLE_RATE})
endif()
if(DEFINED PCSX2_SETTINGS)
	foreach(setting IN LISTS PCSX2_SETTINGS)
		list(APPEND limits -pcsx2-setting "${setting}")
	endforeach()
endif()
if(DEFINED TIMES AND TIMES)
	list(APPEND limits -times "${WORK_DIR}/times.txt")
endif()
if(DEFINED PROFILE AND PROFILE)
	list(APPEND limits -profile "${WORK_DIR}/profile.txt")
	if(DEFINED PROFILE_FROM AND NOT "${PROFILE_FROM}" STREQUAL "")
		list(APPEND limits -profile-from "${PROFILE_FROM}")
	endif()
endif()
if(DEFINED VU_REPORT AND VU_REPORT)
	list(APPEND limits -vu-report "${WORK_DIR}/vu-report.txt")
endif()
if(DEFINED IOP_REPORT AND IOP_REPORT)
	list(APPEND limits -iop-report "${WORK_DIR}/iop-report.txt")
endif()
if(DEFINED MARKS)
	foreach(mark IN LISTS MARKS)
		list(APPEND limits -mark "${mark}")
	endforeach()
endif()
if(DEFINED FAST_CORES AND FAST_CORES)
	list(APPEND limits -fast-cores)
endif()
if(DEFINED PCSX2_VU_THREAD AND PCSX2_VU_THREAD)
	list(APPEND limits -pcsx2-vu-thread)
endif()
if(DEFINED INTERPRETERS_REFERENCE AND NOT "${INTERPRETERS_REFERENCE}" STREQUAL "")
	list(APPEND limits -interpreters "${INTERPRETERS_REFERENCE}")
endif()
if(DEFINED LOOK_AHEAD AND NOT "${LOOK_AHEAD}" STREQUAL "")
	list(APPEND limits -look-ahead "${LOOK_AHEAD}")
endif()
if(DEFINED SYSCALLS_IN_PLACE AND NOT "${SYSCALLS_IN_PLACE}" STREQUAL "")
	list(APPEND limits -syscalls-in-place "${SYSCALLS_IN_PLACE}")
endif()
# The modules of compiled code from another folder than the host's own (a
# game's folder, with another runtime than its own: game.ps1 -Modules).
if(DEFINED MODULES AND NOT "${MODULES}" STREQUAL "")
	list(APPEND limits -modules "${MODULES}")
endif()
if(DEFINED SWAP_MODULES AND NOT "${SWAP_MODULES}" STREQUAL "")
	list(GET SWAP_MODULES 0 swap_frame)
	list(GET SWAP_MODULES 1 swap_dir)
	list(APPEND limits -swap-modules "${swap_frame}" "${swap_dir}")
endif()
if(DEFINED COMPILE_AT AND NOT "${COMPILE_AT}" STREQUAL "")
	list(APPEND limits -compile-at "${COMPILE_AT}")
endif()
if(DEFINED COMPILE_BESIDE AND NOT "${COMPILE_BESIDE}" STREQUAL "")
	list(APPEND limits -compile-beside "${COMPILE_BESIDE}")
endif()

# PS2Native's VU provider, in the runs PS2Native makes (never the stock run
# another is compared with). The core underneath is given its recompiler,
# which the host then puts PS2Native's provider in the place of.
if(VU STREQUAL "ps2n")
	set(VU jit)
	if(NOT DEFINED VU_PS2N OR "${VU_PS2N}" STREQUAL "")
		set(VU_PS2N both)
	endif()
endif()
set(vu_ps2n "")
set(vu_interpreted "")
if(DEFINED VU_PS2N AND NOT "${VU_PS2N}" STREQUAL "" AND NOT "${VU_PS2N}" STREQUAL "none")
	set(vu_ps2n -vu-ps2n ${VU_PS2N} -vu-programs "${WORK_DIR}/vu-programs-")
	if(DEFINED VU_CAPTURE AND NOT "${VU_CAPTURE}" STREQUAL "")
		list(APPEND vu_ps2n -vu-capture "${VU_CAPTURE}")
	endif()
	if(DEFINED VU_STEP_COUNTS AND NOT "${VU_STEP_COUNTS}" STREQUAL "")
		list(APPEND vu_ps2n -vu-step-counts "${VU_STEP_COUNTS}")
	endif()
	# With the EE's compiled code switched off, or by itself: every block of
	# micro code interpreted.
	set(vu_interpreted -vu-static off)
	if((DEFINED VU_STATIC AND VU_STATIC STREQUAL "off") OR STATIC STREQUAL "off")
		list(APPEND vu_ps2n ${vu_interpreted})
		set(vu_interpreted "")
	endif()
endif()

# PS2Native's IOP provider, likewise: in the runs PS2Native makes, with the
# core's recompiler underneath for the stock run it is compared with.
set(iop_ps2n "")
set(iop_interpreted "")
set(iop_functions_ran "")
if(IOP STREQUAL "ps2n")
	set(IOP jit)
	set(iop_ps2n -iop-ps2n)
	if(DEFINED IOP_CAPTURE AND NOT "${IOP_CAPTURE}" STREQUAL "")
		list(APPEND iop_ps2n -iop-capture "${IOP_CAPTURE}")
	endif()
	# Of the run below only, not of the comparisons above.
	if(DEFINED IOP_FUNCTIONS_RAN AND IOP_FUNCTIONS_RAN)
		set(iop_functions_ran -iop-functions-ran "${WORK_DIR}/iop-functions-ran.txt")
	endif()
	set(iop_interpreted -iop-static off)
	if((DEFINED IOP_STATIC AND IOP_STATIC STREQUAL "off") OR STATIC STREQUAL "off")
		list(APPEND iop_ps2n ${iop_interpreted})
		set(iop_interpreted "")
	endif()
endif()

if(DEFINED SYNC AND SYNC)
	list(APPEND limits -sync "${WORK_DIR}/sync.txt")
endif()
if(DEFINED SYNC_AGAINST AND NOT "${SYNC_AGAINST}" STREQUAL "")
	list(APPEND limits -sync-against "${SYNC_AGAINST}")
endif()
if(DEFINED SYNC_DETAIL AND NOT "${SYNC_DETAIL}" STREQUAL "")
	list(APPEND limits -sync-detail ${SYNC_DETAIL})
endif()

# How the run that is checked looks ahead for waits, in the comparisons of two
# runs (LOOK_AHEAD, among the limits, comes after it and has the last word).
set(look_ahead -look-ahead places)

if(SWAP)
	# The program run compiled, then again with the modules of compiled code
	# loaded once more from another folder at its event test halfway and put in
	# the place of those in use (docs/adr/0082); the second run is held to the
	# first at every event test. The modules are the host's own, copied once for
	# every test of the tree (Windows would answer with those loaded for the same
	# file), under a lock: tests run side by side.
	get_filename_component(host_dir "${HOST}" DIRECTORY)
	set(swap_dir "${host_dir}/swap-modules")
	# (GUARD PROCESS: a script run with -P has no file to guard, and CMake 3.31
	# ends at GUARD FILE there, with an access violation.)
	file(LOCK "${host_dir}/swap-modules.lock" GUARD PROCESS TIMEOUT 600 RESULT_VARIABLE locked)
	if(NOT locked STREQUAL "0")
		message(FATAL_ERROR "The copy of the modules for swapping could not be locked: ${locked}")
	endif()
	file(GLOB modules LIST_DIRECTORIES false "${host_dir}/ps2n-game.*" "${host_dir}/ps2n-bios.*" "${host_dir}/ps2n-vu.*" "${host_dir}/ps2n-iop.*")
	list(FILTER modules INCLUDE REGEX "\\.(dll|so)$")
	list(LENGTH modules module_count)
	if(NOT module_count EQUAL 4)
		message(FATAL_ERROR "The host at ${HOST} has ${module_count} modules of compiled code beside it, not 4")
	endif()
	file(MAKE_DIRECTORY "${swap_dir}")
	foreach(module IN LISTS modules)
		get_filename_component(module_name "${module}" NAME)
		if(NOT EXISTS "${swap_dir}/${module_name}" OR "${module}" IS_NEWER_THAN "${swap_dir}/${module_name}")
			file(COPY_FILE "${module}" "${swap_dir}/${module_name}")
		endif()
	endforeach()
	file(LOCK "${host_dir}/swap-modules.lock" RELEASE)

	message("--- compiled ---")
	ps2n_run("-reference"
		-out "${WORK_DIR}/guest-reference.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static on ${image} ${vu_ps2n} ${iop_ps2n}
		-trace "${WORK_DIR}/reference.trace"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The compiled run ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). Log: ${WORK_DIR}/core-reference.log")
	endif()

	# Its event tests: one line each in its record, those of its registers begin
	# with a space.
	file(STRINGS "${WORK_DIR}/reference.trace" tests REGEX "^[0-9]")
	list(LENGTH tests event_tests)
	math(EXPR halfway "(${event_tests} + 1) / 2")
	if(halfway LESS 1)
		set(halfway 1)
	endif()

	message("--- compiled, the modules swapped at event test ${halfway} of ${event_tests} ---")
	ps2n_run(""
		-out "${WORK_DIR}/guest.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static on ${image} ${vu_ps2n} ${iop_ps2n}
		-swap-modules-event ${halfway} "${swap_dir}" ${look_ahead}
		-trace "${WORK_DIR}/swapped.trace"
		-trace-against "${WORK_DIR}/reference.trace"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The run with the modules swapped ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). "
			"Records of both runs: ${WORK_DIR}/reference.trace, ${WORK_DIR}/swapped.trace. Log: ${WORK_DIR}/core.log")
	endif()
	if(NOT host_report MATCHES "event test ${halfway}: the modules of compiled code in [^\n]* put in the place of those in use")
		message(FATAL_ERROR "The modules were not swapped at event test ${halfway} (see \"ps2n-host:\" above). Log: ${WORK_DIR}/core.log")
	endif()

	execute_process(
		COMMAND "${CMAKE_COMMAND}" -E compare_files "${WORK_DIR}/guest-reference.txt" "${WORK_DIR}/guest.txt"
		RESULT_VARIABLE differs)
	if(NOT differs STREQUAL "0")
		message(FATAL_ERROR "The two runs printed different output: ${WORK_DIR}/guest-reference.txt, ${WORK_DIR}/guest.txt")
	endif()

	file(REMOVE "${WORK_DIR}/reference.trace" "${WORK_DIR}/swapped.trace")
	message("The run with the modules swapped at event test ${halfway} and the run without are the same, event test by event test")
	return()
endif()

if(BESIDE)
	# A program that runs code beside its executable, compiled from the
	# executable alone: what a game's folder is in a level it has just loaded.
	# Run once with that code interpreted to its end; then from a folder that
	# compiles beside itself, at the console's pace, so that the compile has the
	# time it has in play (docs/adr/0102). The folder's own ps2n-remake --more
	# translates what the run took, the folder's toolchain compiles and links
	# it, and the host puts the module in use between two frames. No comparison
	# of two runs shows that by itself, the run being the same by design: the
	# host's report has to say that a module was put in use, and that its
	# interpreter carried out less.
	set(BIOS "${bios}")
	include("${CMAKE_CURRENT_LIST_DIR}/beside_folder.cmake")
	if(BESIDE_MISSING)
		message("PS2N_SKIP: ${BESIDE_MISSING} is not there: LLVM's own compiler, which a game's folder compiles with, is fetched into deps "
			"by the script that makes a PS2Native folder (scripts/windows/kit.ps1, scripts/linux/kit.sh). Make one once to run this test")
		return()
	endif()
	set(HOST "${BESIDE_HOST}")
	list(APPEND limits -modules "${BESIDE_BIN}")

	message("--- what it runs beside its executable interpreted ---")
	ps2n_run("-reference"
		-out "${WORK_DIR}/guest-reference.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static on ${image} ${vu_ps2n} ${iop_ps2n}
		-trace "${WORK_DIR}/reference.trace"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The run with the code beside the executable interpreted ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). Log: ${WORK_DIR}/core-reference.log")
	endif()
	if(NOT host_report MATCHES "EE cycles [0-9]+: interpreter ([0-9]+) ")
		message(FATAL_ERROR "The host did not say how much its interpreter carried out (see \"ps2n-host:\" above). Log: ${WORK_DIR}/core-reference.log")
	endif()
	set(reference_interpreted "${CMAKE_MATCH_1}")
	if(reference_interpreted LESS 1000000)
		message(FATAL_ERROR "The interpreter carried out ${reference_interpreted} of the EE's cycles: the program is to spend its time in code no compile has seen, "
			"and the image given (${IMAGE}) has that code compiled. Log: ${WORK_DIR}/core-reference.log")
	endif()

	message("--- the same from a folder that compiles beside itself, at the console's pace ---")
	ps2n_run(""
		-out "${WORK_DIR}/guest.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static on ${image} ${vu_ps2n} ${iop_ps2n}
		-compile-beside on -console-pace-from 1
		-trace "${WORK_DIR}/beside.trace"
		-trace-against "${WORK_DIR}/reference.trace"
		${limits} "${ELF}")
	if(host_report MATCHES "nothing is compiled beside the game: the computer has no processors to spare")
		message("PS2N_SKIP: this computer has no processors to spare for a compile beside a running program (host/beside_plan.h, ProcessorsBeside)")
		return()
	endif()
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The run from a folder that compiles beside itself ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). "
			"Records of both runs: ${WORK_DIR}/reference.trace, ${WORK_DIR}/beside.trace. Log: ${WORK_DIR}/core.log. The folder: ${BESIDE_FOLDER}")
	endif()
	if(NOT host_report MATCHES "new code is compiled beside the game, on the processors")
		message(FATAL_ERROR "The folder made for the test is not one whose runtime compiles beside itself (see \"ps2n-host:\" above): ${BESIDE_FOLDER}")
	endif()
	if(NOT host_report MATCHES "a module compiled beside the game[^\n]* put in use")
		message(FATAL_ERROR "No module compiled beside the program was put in use while it ran (see \"ps2n-host:\" above). The folder, with what its compiles left: ${BESIDE_FOLDER}")
	endif()
	if(host_report MATCHES "compiled beside the game[^\n]*failed ([1-9][0-9]*) times")
		message(FATAL_ERROR "A compile beside the program failed ${CMAKE_MATCH_1} times (see \"ps2n-host:\" above). The folder, with what its compiles left: ${BESIDE_FOLDER}")
	endif()
	if(NOT host_report MATCHES "EE cycles [0-9]+: interpreter ([0-9]+) ")
		message(FATAL_ERROR "The host did not say how much its interpreter carried out (see \"ps2n-host:\" above). Log: ${WORK_DIR}/core.log")
	endif()
	set(beside_interpreted "${CMAKE_MATCH_1}")
	# Compiled within the program's first third and run compiled after, it is a
	# third of the first run's or less; nine tenths says that the code put in
	# use was used at all, on a computer with much else to do.
	math(EXPR beside_most "${reference_interpreted} / 10 * 9")
	if(beside_interpreted GREATER beside_most)
		message(FATAL_ERROR "The interpreter carried out ${beside_interpreted} of the EE's cycles where it carried out ${reference_interpreted} with nothing compiled beside the program: "
			"what was put in use was not used, or came when the program was all but over. Log: ${WORK_DIR}/core.log")
	endif()

	execute_process(
		COMMAND "${CMAKE_COMMAND}" -E compare_files "${WORK_DIR}/guest-reference.txt" "${WORK_DIR}/guest.txt"
		RESULT_VARIABLE differs)
	if(NOT differs STREQUAL "0")
		message(FATAL_ERROR "The two runs printed different output: ${WORK_DIR}/guest-reference.txt, ${WORK_DIR}/guest.txt")
	endif()

	file(REMOVE "${WORK_DIR}/reference.trace" "${WORK_DIR}/beside.trace")
	message("The run with its code compiled beside it and put in use as it went and the run with that code interpreted are the same, event test by event test; "
		"the interpreter carried out ${beside_interpreted} of the EE's cycles where ${reference_interpreted} without")
	return()
endif()

if(ADDED)
	# The program run compiled, then again with the compiled code it runs outside
	# its executable, its micro code's and its IOP code's withheld until its event
	# test halfway, where they are put in use beside the rest, as what is compiled
	# while a game is played is (docs/adr/0102); the second run is held to the
	# first at every event test.
	message("--- compiled ---")
	ps2n_run("-reference"
		-out "${WORK_DIR}/guest-reference.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static on ${image} ${vu_ps2n} ${iop_ps2n}
		-trace "${WORK_DIR}/reference.trace"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The compiled run ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). Log: ${WORK_DIR}/core-reference.log")
	endif()
	# How often the micro code's compiled blocks ran in it: a program that runs
	# some must run some in the second run too (below).
	set(reference_vu_compiled 0)
	foreach(n 0 1)
		if(host_report MATCHES "VU${n}'s blocks of micro code: [^\n]*compiled ahead of time \\(this host has [0-9]+\\), which ran ([0-9]+) times")
			math(EXPR reference_vu_compiled "${reference_vu_compiled} + ${CMAKE_MATCH_1}")
		endif()
	endforeach()
	set(reference_iop_compiled 0)
	set(reference_iop_interpreted 0)
	if(host_report MATCHES "the IOP's blocks: [^\n]*compiled ahead of time \\(this host has [0-9]+\\), which ran ([0-9]+) times; [0-9]+ interpreted, which ran ([0-9]+) times")
		set(reference_iop_compiled "${CMAKE_MATCH_1}")
		set(reference_iop_interpreted "${CMAKE_MATCH_2}")
	endif()

	# Halfway for the IOP's code, which runs from the boot on. The boot is most
	# of a short program's event tests, and its own micro code and the code it
	# loads run in a few of them: the host puts theirs in use once code of
	# theirs has run.
	file(STRINGS "${WORK_DIR}/reference.trace" tests REGEX "^[0-9]")
	list(LENGTH tests event_tests)
	math(EXPR halfway "(${event_tests} + 1) / 2")
	if(halfway LESS 1)
		set(halfway 1)
	endif()
	if(DEFINED ADDED_AT AND NOT "${ADDED_AT}" STREQUAL "")
		set(halfway "${ADDED_AT}")
	endif()

	message("--- compiled, some of it withheld: the IOP's until event test ${halfway} of ${event_tests}, the rest until code of its kind has run ---")
	ps2n_run(""
		-out "${WORK_DIR}/guest.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static on ${image} ${vu_ps2n} ${iop_ps2n}
		-add-images-event ${halfway} ${look_ahead}
		-trace "${WORK_DIR}/added.trace"
		-trace-against "${WORK_DIR}/reference.trace"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The run with compiled code put in use as it went ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). "
			"Records of both runs: ${WORK_DIR}/reference.trace, ${WORK_DIR}/added.trace. Log: ${WORK_DIR}/core.log")
	endif()
	if(NOT host_report MATCHES "event test ${halfway}: the images withheld of the IOP's code put in use beside the others")
		message(FATAL_ERROR "The IOP's compiled code was not put in use at event test ${halfway} (see \"ps2n-host:\" above). Log: ${WORK_DIR}/core.log")
	endif()
	# The two runs are the same whatever carries the blocks out, so the record
	# alone does not say that the code put in use was used. The host's report
	# does, where this host has the IOP's code of this BIOS compiled at all (in
	# the first run its blocks ran compiled more often than interpreted; a tree
	# whose capture of it is of another BIOS runs next to none): the blocks ran
	# interpreted before, more often than in the first run, and compiled after.
	if(reference_iop_compiled GREATER reference_iop_interpreted)
		if(NOT host_report MATCHES "the IOP's blocks: [^\n]*compiled ahead of time \\(this host has [0-9]+\\), which ran ([0-9]+) times; [0-9]+ interpreted, which ran ([0-9]+) times")
			message(FATAL_ERROR "The host did not say how the IOP's blocks ran (see \"ps2n-host:\" above). Log: ${WORK_DIR}/core.log")
		endif()
		if(CMAKE_MATCH_1 EQUAL 0 OR NOT CMAKE_MATCH_2 GREATER reference_iop_interpreted)
			message(FATAL_ERROR "The IOP's compiled code was put in use at event test ${halfway}, yet its blocks ran compiled ${CMAKE_MATCH_1} times and "
				"interpreted ${CMAKE_MATCH_2} times (the first run: compiled ${reference_iop_compiled} times, interpreted ${reference_iop_interpreted} times): "
				"they must run interpreted before and compiled after. Log: ${WORK_DIR}/core.log")
		endif()
		message("The IOP's blocks ran interpreted ${CMAKE_MATCH_2} times and compiled ${CMAKE_MATCH_1} times (all of it from the start: ${reference_iop_interpreted} and ${reference_iop_compiled})")
	else()
		message("This host has next to none of this BIOS's IOP code compiled (${reference_iop_compiled} runs compiled, ${reference_iop_interpreted} interpreted): what the IOP's images put in use were used for is not looked at")
	endif()
	# The micro code's, where the program runs compiled micro code often: put in
	# use, and run.
	if(reference_vu_compiled GREATER 99)
		set(vu_compiled 0)
		foreach(n 0 1)
			if(host_report MATCHES "VU${n}'s blocks of micro code: [^\n]*compiled ahead of time \\(this host has [0-9]+\\), which ran ([0-9]+) times")
				math(EXPR vu_compiled "${vu_compiled} + ${CMAKE_MATCH_1}")
			endif()
		endforeach()
		if(NOT host_report MATCHES "the images withheld of micro code put in use beside the others" OR vu_compiled EQUAL 0)
			message(FATAL_ERROR "The micro code's compiled blocks ran ${reference_vu_compiled} times in the first run, and ${vu_compiled} times in the one "
				"with them withheld and put in use as it went: they must be put in use and run (see \"ps2n-host:\" above). Log: ${WORK_DIR}/core.log")
		endif()
	endif()
	# The code run outside the executable: where its images were put in use,
	# they must have brought functions.
	if(host_report MATCHES "the images withheld of the code run outside the executable put in use beside the others: [0-9]+, ([0-9]+) functions in use at once")
		if(CMAKE_MATCH_1 EQUAL 0)
			message(FATAL_ERROR "The images of the code run outside the executable were put in use and brought no function (see \"ps2n-host:\" above). Log: ${WORK_DIR}/core.log")
		endif()
	endif()

	execute_process(
		COMMAND "${CMAKE_COMMAND}" -E compare_files "${WORK_DIR}/guest-reference.txt" "${WORK_DIR}/guest.txt"
		RESULT_VARIABLE differs)
	if(NOT differs STREQUAL "0")
		message(FATAL_ERROR "The two runs printed different output: ${WORK_DIR}/guest-reference.txt, ${WORK_DIR}/guest.txt")
	endif()

	file(REMOVE "${WORK_DIR}/reference.trace" "${WORK_DIR}/added.trace")
	message("The run with compiled code put in use as it went and the run with all of it from the start are the same, event test by event test")
	return()
endif()

if(INTERPRETERS)
	# Every processor's code interpreted, first by the interpreters' loops, then
	# by their own forms of it; the second run is held to the first at every
	# event test. (The first does not look ahead for waits either: docs/adr/0106.)
	message("--- the interpreters' loops ---")
	ps2n_run("-reference"
		-out "${WORK_DIR}/guest-reference.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static off ${image} ${vu_ps2n} ${vu_interpreted} ${iop_ps2n} ${iop_interpreted}
		-interpreters reference -look-ahead off
		-trace "${WORK_DIR}/reference.trace"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The run by the interpreters' loops ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). Log: ${WORK_DIR}/core-reference.log")
	endif()

	message("--- the interpreters' own forms ---")
	ps2n_run(""
		-out "${WORK_DIR}/guest.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static off ${image} ${vu_ps2n} ${vu_interpreted} ${iop_ps2n} ${iop_interpreted}
		${look_ahead}
		-trace "${WORK_DIR}/forms.trace"
		-trace-against "${WORK_DIR}/reference.trace"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The run by the interpreters' own forms ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). "
			"Records of both runs: ${WORK_DIR}/reference.trace, ${WORK_DIR}/forms.trace. Log: ${WORK_DIR}/core.log")
	endif()

	execute_process(
		COMMAND "${CMAKE_COMMAND}" -E compare_files "${WORK_DIR}/guest-reference.txt" "${WORK_DIR}/guest.txt"
		RESULT_VARIABLE differs)
	if(NOT differs STREQUAL "0")
		message(FATAL_ERROR "The two runs printed different output: ${WORK_DIR}/guest-reference.txt, ${WORK_DIR}/guest.txt")
	endif()

	file(REMOVE "${WORK_DIR}/reference.trace" "${WORK_DIR}/forms.trace")
	message("The run by the interpreters' own forms and the run by their loops are the same, event test by event test")
	return()
endif()

if(LOCKSTEP)
	message("--- interpreted ---")
	ps2n_run("-interpreted"
		-out "${WORK_DIR}/guest-interpreted.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static off ${image} ${vu_ps2n} ${vu_interpreted} ${iop_ps2n} ${iop_interpreted}
		-look-ahead off
		-trace "${WORK_DIR}/interpreted.trace"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The interpreted run ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). Log: ${WORK_DIR}/core-interpreted.log")
	endif()

	set(stack "")
	if(DEFINED STACK_BUDGET)
		set(stack -stack-budget ${STACK_BUDGET})
	endif()

	message("--- compiled ---")
	ps2n_run(""
		-out "${WORK_DIR}/guest.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static on ${image} ${stack} ${vu_ps2n} ${iop_ps2n} ${look_ahead}
		-trace "${WORK_DIR}/compiled.trace"
		-trace-against "${WORK_DIR}/interpreted.trace"
		-capture "${WORK_DIR}/capture.toml"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The compiled run ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). "
			"Records of both runs: ${WORK_DIR}/interpreted.trace, ${WORK_DIR}/compiled.trace. Log: ${WORK_DIR}/core.log")
	endif()

	execute_process(
		COMMAND "${CMAKE_COMMAND}" -E compare_files "${WORK_DIR}/guest-interpreted.txt" "${WORK_DIR}/guest.txt"
		RESULT_VARIABLE differs)
	if(NOT differs STREQUAL "0")
		message(FATAL_ERROR "The two runs printed different output: ${WORK_DIR}/guest-interpreted.txt, ${WORK_DIR}/guest.txt")
	endif()

	# Megabytes each, and equal.
	file(REMOVE "${WORK_DIR}/interpreted.trace" "${WORK_DIR}/compiled.trace")
	message("The compiled run and the interpreted run are the same, event test by event test")
	return()
endif()

if(SAME_AS_STOCK)
	message("--- stock PCSX2 ---")
	ps2n_run("-stock"
		-out "${WORK_DIR}/guest-stock.txt"
		-ee jit -iop ${IOP} -vu ${VU}
		-sync "${WORK_DIR}/stock.sync"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The stock run ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). Log: ${WORK_DIR}/core-stock.log")
	endif()
	set(stock_report "${host_report}")

	message("--- PS2Native, compiled ---")
	ps2n_run(""
		-out "${WORK_DIR}/guest.txt"
		-ee ps2n -iop ${IOP} -vu ${VU} -static on ${image} ${vu_ps2n} ${iop_ps2n}
		${look_ahead}
		-sync-against "${WORK_DIR}/stock.sync"
		${limits} "${ELF}")
	if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
		message(FATAL_ERROR "The compiled run ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). "
			"The stock run's record: ${WORK_DIR}/stock.sync. Log: ${WORK_DIR}/core.log")
	endif()
	if(host_report MATCHES "ps2n-host: sync: the same as the reference run at every sync point")
		message("The compiled run and the stock run are the same, sync point by sync point")
	elseif(DEFINED REGISTERS AND REGISTERS STREQUAL "report"
			AND host_report MATCHES "ps2n-host: sync: place and time are the same as the reference run's at every sync point")
		# A game long enough to meet an instruction where PS2Native follows the
		# console and stock PCSX2 does not (ADR 0005): the registers then differ
		# on purpose, and the host says which and how often.
		message("The compiled run and the stock run are at the same place at the same time at every sync point; "
			"their registers differ as reported above")
	else()
		message(FATAL_ERROR "The compiled run is not the stock run (see \"ps2n-host: sync:\" above). The stock run's record: "
			"${WORK_DIR}/stock.sync; to see the registers, run both again with SYNC and SYNC_DETAIL. Log: ${WORK_DIR}/core.log")
	endif()

	# Megabytes, and compared.
	file(REMOVE "${WORK_DIR}/stock.sync")

	# With a renderer that draws: the frame each run ended on, and those
	# fingerprinted along the way (FRAME_EVERY), by what the host printed of
	# them. The pictures in the scratch directory are the compiled run's.
	ps2n_same_lines("ps2n-host: frame[^\n]*fingerprint [0-9A-F]+"
		"The compiled run does not show the pictures the stock run shows" frame_count)
	if(frame_count GREATER 0)
		message("The compiled run and the stock run show the same picture at each of the ${frame_count} frames fingerprinted")
	endif()

	# The sound hardware, fingerprinted when each run ended and at the same
	# frames along the way: its registers and its memory, which holds what it
	# last mixed.
	ps2n_same_lines("ps2n-host: sound at[^\n]*fingerprint [0-9A-F]+"
		"The compiled run does not leave the sound hardware as the stock run leaves it" sound_count)
	if(sound_count GREATER 0)
		message("The compiled run and the stock run have the sound hardware in the same state at each of the ${sound_count} moments fingerprinted")
	endif()
	return()
endif()

set(static "")
if(EE STREQUAL "ps2n")
	set(static -static ${STATIC} ${image})
	if(DEFINED CAPTURE_EXPECTED OR (DEFINED CAPTURE AND CAPTURE))
		list(APPEND static -capture "${WORK_DIR}/capture.toml")
	endif()
	# What the BIOS's compiled code did not cover, for the next build of it
	# (build.ps1 -BiosCapture): every run with compiled code reports it.
	if(NOT STATIC STREQUAL "off")
		list(APPEND static -bios-capture "${WORK_DIR}/bios-capture.toml")
	endif()
	# The compiled functions whose code ran, by the names the linker knows them
	# by, when asked (game.ps1 -FunctionsRan): what a module's functions can be
	# placed by.
	if(DEFINED FUNCTIONS_RAN AND FUNCTIONS_RAN)
		list(APPEND static -functions-ran "${WORK_DIR}/functions-ran.txt")
	endif()
	# The same samples a profile takes, as a sampled profile of the modules of
	# compiled code for clang, when asked (game.ps1 -SampleProfile).
	if(DEFINED SAMPLE_PROFILE AND SAMPLE_PROFILE)
		list(APPEND static -sample-profile "${WORK_DIR}/sample-profile.txt")
	endif()
	if(DEFINED BIOS_STATIC AND BIOS_STATIC STREQUAL "off")
		list(APPEND static -bios-static off)
	endif()
	if(DEFINED CALL_SITES AND CALL_SITES STREQUAL "off")
		list(APPEND static -call-sites off)
	endif()
	if(DEFINED TRACE_FILE AND NOT "${TRACE_FILE}" STREQUAL "")
		list(APPEND static -trace "${TRACE_FILE}")
	elseif(DEFINED TRACE AND TRACE)
		list(APPEND static -trace "${WORK_DIR}/run.trace")
		if(DEFINED TRACE_DETAIL AND NOT "${TRACE_DETAIL}" STREQUAL "")
			list(APPEND static -trace-detail ${TRACE_DETAIL})
		endif()
	endif()
endif()

ps2n_run(""
	-out "${WORK_DIR}/guest.txt"
	-ee ${EE} -iop ${IOP} -vu ${VU} ${static} ${vu_ps2n} ${iop_ps2n} ${iop_functions_ran}
	${limits} "${ELF}")

if(NOT exit_code STREQUAL "${EXPECT_EXIT}")
	message(FATAL_ERROR "ps2n-host ended with ${exit_code}, not ${EXPECT_EXIT} (0 marker seen, 1 error, 2 frame limit, 3 time limit). Log: ${WORK_DIR}/core.log")
endif()

if(DEFINED REFUSE_REPORT AND "${host_report}" MATCHES "${REFUSE_REPORT}")
	message(FATAL_ERROR "The host's report has what it is not to have: ${REFUSE_REPORT}")
endif()
foreach(requirement IN ITEMS REQUIRE_REPORT REQUIRE_REPORT_2)
	if(DEFINED ${requirement} AND NOT host_report MATCHES "${${requirement}}")
		message(FATAL_ERROR "What the host reported about the run does not match: ${${requirement}}")
	endif()
endforeach()

# The IOP's compiled blocks that ran (IOP_FUNCTIONS_RAN): as many names as the
# host says it wrote, none where no compiled block ran and at least one where
# one did, no more than the compiled blocks formed, each the name the linker
# knows a block's function by on this system (ps2n-recomp iop: iopb_ and the
# key's two halves, in ps2n_iop_image_<id>).
if(NOT "${iop_functions_ran}" STREQUAL "")
	if(NOT host_report MATCHES "ps2n-host: the ([0-9]+) compiled blocks of IOP code that ran: ")
		message(FATAL_ERROR "The host wrote no list of the IOP's compiled blocks that ran. Log: ${WORK_DIR}/core.log")
	endif()
	set(listed "${CMAKE_MATCH_1}")
	if(NOT host_report MATCHES "([0-9]+) of them compiled ahead of time \\(this host has [0-9]+\\), which ran ([0-9]+) times")
		message(FATAL_ERROR "The host's report of the IOP's blocks is missing. Log: ${WORK_DIR}/core.log")
	endif()
	set(compiled "${CMAKE_MATCH_1}")
	set(compiled_runs "${CMAKE_MATCH_2}")
	file(STRINGS "${WORK_DIR}/iop-functions-ran.txt" names)
	list(LENGTH names count)
	if(NOT count EQUAL listed)
		message(FATAL_ERROR "${WORK_DIR}/iop-functions-ran.txt has ${count} names; the host said ${listed}")
	endif()
	if(compiled_runs EQUAL 0 AND NOT count EQUAL 0)
		message(FATAL_ERROR "No compiled block of IOP code ran, and the list has ${count}: ${WORK_DIR}/iop-functions-ran.txt")
	endif()
	if(NOT compiled_runs EQUAL 0 AND (count EQUAL 0 OR count GREATER compiled))
		message(FATAL_ERROR "${compiled} compiled blocks of IOP code formed ran ${compiled_runs} times, and the list has ${count}: ${WORK_DIR}/iop-functions-ran.txt")
	endif()
	if(WIN32)
		set(pattern "^\\?iopb_[0-9A-F]+@ps2n_iop_image_[A-Za-z0-9_]+@@YV_NPEAUBlock@iop@ps2n@@@Z$")
	else()
		set(pattern "^_ZN[0-9]+ps2n_iop_image_[A-Za-z0-9_]+37iopb_[0-9A-F]+EPN4ps2n3iop5BlockE$")
	endif()
	foreach(name IN LISTS names)
		if(NOT name MATCHES "${pattern}")
			message(FATAL_ERROR "Not the name of a compiled block's function: ${name}")
		endif()
	endforeach()
	message("The list of the IOP's compiled blocks that ran: ${count} names, of the ${compiled} compiled blocks formed")
endif()

# The frame the run ended on.
if(DEFINED FRAME_EXPECTED OR DEFINED FRAME_SIZE)
	if(NOT host_report MATCHES "ps2n-host: frame ([0-9]+x[0-9]+), fingerprint ([0-9A-F]+)")
		message(FATAL_ERROR "The run ended with no frame on display. Log: ${WORK_DIR}/core.log")
	endif()
	set(frame_size "${CMAKE_MATCH_1}")
	set(frame "${CMAKE_MATCH_1}, fingerprint ${CMAKE_MATCH_2}")
	file(WRITE "${WORK_DIR}/frame.txt" "${frame}\n")

	if(DEFINED FRAME_SIZE AND NOT frame_size STREQUAL "${FRAME_SIZE}")
		message(FATAL_ERROR "The frame is ${frame_size}, not ${FRAME_SIZE}. Picture: ${WORK_DIR}/frame.png")
	endif()
	if(DEFINED FRAME_EXPECTED)
		if(NOT EXISTS "${FRAME_EXPECTED}")
			message(FATAL_ERROR "The recorded frame is missing: ${FRAME_EXPECTED}. This run: ${frame}")
		endif()
		file(READ "${FRAME_EXPECTED}" frame_expected)
		string(REGEX REPLACE "#[^\n]*" "" frame_expected "${frame_expected}")
		string(STRIP "${frame_expected}" frame_expected)
		if(NOT frame STREQUAL frame_expected)
			message(FATAL_ERROR "The frame differs from ${FRAME_EXPECTED}.\n  recorded: ${frame_expected}\n  this run: ${frame}\nPicture: ${WORK_DIR}/frame.png")
		endif()
		message("The frame equals ${FRAME_EXPECTED}")
	endif()
endif()

if(DEFINED CAPTURE_EXPECTED)
	# Compared without their comments and blank lines: only what the recompiler
	# reads matters.
	function(ps2n_capture_content file result_var)
		file(READ "${file}" text)
		string(REPLACE "\r\n" "\n" text "${text}")
		string(REGEX REPLACE "#[^\n]*" "" text "${text}")
		string(REGEX REPLACE "[ \t]+\n" "\n" text "${text}")
		string(REGEX REPLACE "\n\n+" "\n" text "${text}")
		string(STRIP "${text}" text)
		set(${result_var} "${text}" PARENT_SCOPE)
	endfunction()

	if(NOT EXISTS "${WORK_DIR}/capture.toml")
		message(FATAL_ERROR "The host wrote no capture file")
	endif()
	ps2n_capture_content("${WORK_DIR}/capture.toml" captured)
	ps2n_capture_content("${CAPTURE_EXPECTED}" capture_expected)
	if(NOT captured STREQUAL capture_expected)
		message(FATAL_ERROR "What this run reports for the recompiler is not what ${CAPTURE_EXPECTED} holds. This run: ${WORK_DIR}/capture.toml")
	endif()
	message("The run reports for the recompiler what ${CAPTURE_EXPECTED} holds")
endif()

if(NOT EXISTS "${WORK_DIR}/guest.txt")
	message(FATAL_ERROR "ps2n-host wrote no guest output")
endif()

# Normalizes line endings and keeps the text from the BEGIN line to the END
# line (test_block.cmake), or with WHOLE all of it.
function(ps2n_test_region text result_var)
	if(DEFINED WHOLE AND WHOLE)
		string(REPLACE "\r\n" "\n" text "${text}")
		set(${result_var} "${text}" PARENT_SCOPE)
		return()
	endif()
	ps2n_test_block("${text}" block)
	set(${result_var} "${block}" PARENT_SCOPE)
endfunction()

file(READ "${WORK_DIR}/guest.txt" guest)
ps2n_test_region("${guest}" actual)
if(actual STREQUAL "")
	message(FATAL_ERROR "The program printed no '-- TEST BEGIN' ... '-- TEST END' block. Output: ${WORK_DIR}/guest.txt")
endif()
file(WRITE "${WORK_DIR}/actual.txt" "${actual}")

if(NOT DEFINED EXPECTED OR "${EXPECTED}" STREQUAL "")
	message("No recorded output to compare with; wrote ${WORK_DIR}/actual.txt")
	return()
endif()

if(NOT EXISTS "${EXPECTED}")
	message(FATAL_ERROR "Recorded output is missing: ${EXPECTED}")
endif()
file(READ "${EXPECTED}" recorded)
ps2n_test_region("${recorded}" expected)
if(expected STREQUAL "")
	message(FATAL_ERROR "Recorded output has no '-- TEST BEGIN' ... '-- TEST END' block: ${EXPECTED}")
endif()

if(actual STREQUAL expected)
	message("Output equals ${EXPECTED}")
	return()
endif()

# Find the first line that differs, without CMake lists: output lines may
# hold semicolons and brackets.
set(rest_actual "${actual}")
set(rest_expected "${expected}")
set(line_number 0)
while(TRUE)
	math(EXPR line_number "${line_number} + 1")
	string(FIND "${rest_actual}" "\n" cut_actual)
	string(FIND "${rest_expected}" "\n" cut_expected)
	if(cut_actual LESS 0 OR cut_expected LESS 0)
		set(line_actual "${rest_actual}")
		set(line_expected "${rest_expected}")
		break()
	endif()
	string(SUBSTRING "${rest_actual}" 0 ${cut_actual} line_actual)
	string(SUBSTRING "${rest_expected}" 0 ${cut_expected} line_expected)
	if(NOT line_actual STREQUAL line_expected)
		break()
	endif()
	math(EXPR cut_actual "${cut_actual} + 1")
	math(EXPR cut_expected "${cut_expected} + 1")
	string(SUBSTRING "${rest_actual}" ${cut_actual} -1 rest_actual)
	string(SUBSTRING "${rest_expected}" ${cut_expected} -1 rest_expected)
endwhile()

message("First difference at line ${line_number} of the test block:")
message("  recorded: ${line_expected}")
message("  this run: ${line_actual}")
message(FATAL_ERROR "Output differs from ${EXPECTED}. This run: ${WORK_DIR}/actual.txt")
