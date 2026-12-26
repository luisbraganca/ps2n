# PS2Native's changes to PCSX2's code

PS2Native is built on PCSX2's core, which is in this repository as PCSX2
released it: the submodule `third_party/pcsx2`, pinned to a release of
PCSX2's and never edited. What PS2Native changes of PCSX2's code is here, one
patch to a change, applied in the order of their names to a copy when
PS2Native's runtime is built (`cmake/ps2n-pcsx2-patches.cmake`). Each patch
says at its top what it changes, why, and when it was made, and is under
PCSX2's licence, the GNU General Public License, version 3 or later.

| Change | Since | What it does |
|---|---|---|
| `0001-the-vu-thread-is-not-woken-where-it-is-not-in-use` | 2026-11-22 | VIF1's STROW and STCOL commands, and writes of its row and column registers, wake PCSX2's VU thread only while that thread is in use. Where it is not (every run but a game played in a window with the setting on, since ADR 0051), a game that sends many of them paid for the wakes all the same. With it the setting must not be switched on while a game runs: PS2Native decides it once, when the game's disc is read. |
| `0002-fullscreenui-settings-includes-sstream` | 2026-11-27 | `pcsx2/ImGui/FullscreenUI_Settings.cpp` includes `<sstream>`, which it uses and, since PCSX2 v2.9.196, no longer gets through `common/StringUtil.h`. Without it PCSX2's source does not compile on Linux here (Ubuntu 22.04's libstdc++). It changes nothing a run does, and so stock PCSX2's tree is built with it too ([docs/adr/0062](../../docs/adr/0062-ps2native-moves-to-pcsx2-2-9-198-carrying-a-missing-include.md)). It goes when PCSX2's own code includes it: PCSX2 does since v2.9.201 (its commit of 2026-11-28), so it goes when PS2Native moves to that version or later. |
| `0003-the-hand-off-to-the-vu-and-gs-threads-without-shared-cache-lines` | 2026-12-05 | The VU thread's ring has its two private cursors, the VU thread's read position and the EE thread's write position, on a cache line of its own each, instead of on the one `VU_Thread` keeps them on with the work semaphore both threads signal, so that the line no longer moves between their cores at every word read and every item written; the EE thread keeps the read position it loaded last and uses it where it shows the room, as `MTGS::GenericStall` does for the GS thread's. What the rings hold, and every decision taken from them, are unchanged ([docs/adr/0078](../../docs/adr/0078-speed-pcsx2s-own-work-on-the-cpu-thread-with-patches-to-pcsx2-measured-first.md)). |
| `0004-the-ipus-colour-conversion-two-rows-at-a-time` | 2026-12-05 | The films' colour space conversion (`pcsx2/IPU/yuv2rgb.cpp`) in AVX2's two 128-bit halves, two luma rows at a time, in the build of the file for processors that have it: each half computes exactly what PCSX2's SSE2 steps compute for its row, held to them byte for byte (ADR 0078). |
| `0005-a-vu0-micro-program-starts-with-the-current-status-flags` | 2026-12-11 | `vu0DenormalizeMicroStatus` (`pcsx2/VU0micro.cpp`) shifts the status register left, as `mVUallocSFLAGd`, which it was taken from, does: a VU0 micro program starts with the current status flags, as on the console, where PCSX2 starts it without the six current flags and four of the six sticky ones. The maintainer reported the defect to PCSX2 (its issue 15185) and decided that its correction is carried here if the report had no reply in 30 days; it had none ([docs/adr/0087](../../docs/adr/0087-vu0-micro-programs-start-with-the-current-status-flags-the-correction-carried-after-30-days.md)). It alters a result of a run: the console-recorded `vu/lower/integer` prints the console's line with it. It goes when PCSX2's own code has the correction. |
| `0006-a-masked-vif-unpack-reads-its-own-mask-tables` | 2026-12-11 | `VifUnpackSSE_Simple::doMaskWrite` (`pcsx2/x86/Vif_UnpackSSE.cpp`) reaches its three mask tables from `nVifMask` itself, where it counted from `nVifMask[2]` and so took the data mask and the write-protect mask from the 128 bytes before them: a masked `UNPACK` that would run past the end of a VU's memory, which the unpack routines PCSX2 makes at its start carry out, writes what its masks say. PCSX2's own correction, made after the maintainer reported the defect (its issue 15223), in PCSX2 since v2.9.204: the same line ([docs/adr/0088](../../docs/adr/0088-a-masked-vif-unpack-reads-its-own-mask-tables-pcsx2s-correction-carried.md)). It alters a result of a run: the console-recorded `dma/vif/stcycl` prints the console's output with it, in a runtime built with link-time optimization as in any other. It goes when PS2Native moves to v2.9.204 or a later one. |
| `0007-the-gs-thread-spins-before-it-sleeps-for-vu1s-packet` | 2026-12-20 | Where the GS thread comes to VU1's packet before the VU thread has finished the program that makes it (`MTVUGSPacket`, `pcsx2/MTGS.cpp`), it tries the semaphore again every `ShortSpin`, for up to PCSX2's spin time `SPIN_TIME_NS` (50 µs), before it sleeps on it, as `WorkSema::WaitForWorkWithSpin` does where the software renderer's threads wait for their jobs; the GS thread's own wait for work does not spin. The VU thread's post after the program then mostly finds no thread asleep, and makes no call into the system to wake one. In Killzone's first fight with VU1 interpreted, the fight is 13.8% shorter uncapped, and at the console's pace the late frames of its first right turn go from seven a run to under one; the GS thread is more than twice as busy there, spinning where it slept ([docs/adr/0095](../../docs/adr/0095-less-processor-time-for-vu1s-interpreter-in-killzones-first-fight.md)). It changes nothing a game does or shows. |
| `0008-pcsx2s-own-unpack-routines-take-the-zero-from-a-register-they-clear` | 2026-12-26 | The unpack routines PCSX2 makes as it starts (`VifUnpackSSE_Init`, `pcsx2/x86/Vif_UnpackSSE.cpp`), which carry out an `UNPACK` that would run past the end of a VU's memory, take the last word of a V2-32 or V3 vector from a register each of them clears (`xmm2`), where PCSX2's take it from `xmm15`, which nothing in them sets: the word written was whatever the code that ran before had left there. PCSX2's EE recompiler seldom comes to that register; code compiled of a game leaves the game's numbers in it, and in Tony Hawk's Pro Skater 4 and Tony Hawk's Underground 2, which unpack so all the time, VU1's registers differed from stock PCSX2's at up to 1.5 million sync points of a session ([docs/adr/0105](../../docs/adr/0105-the-games-never-tried-made-and-run-and-what-they-showed-corrected.md)). It alters a result of a run: such an `UNPACK` writes zero whatever the register held. The host's self-test holds the 64 routines to it. It goes when PCSX2's own code clears the register. |

- **They are PS2Native's, not PCSX2's.** A run that is compared with stock
  PCSX2 for time is compared with PCSX2 built without them
  (`build.ps1 -Pcsx2Patches off`, `build.sh --pcsx2-patches off`), but for a
  change that only lets PCSX2's source compile here and changes nothing a run
  does. Such a change says so on a line of its own in its header, "Stock
  PCSX2's tree is built with it too.", which `cmake/ps2n-pcsx2-patches.cmake`
  reads: without it that tree would not build.
- **Changes 0005, 0006 and 0008 alter a result of a run,** with the
  maintainer's word on that too: a VU0 micro program starts with the current
  status flags, a masked unpack PCSX2's own routines carry out reads its own
  mask tables, and those routines write zero as the last word of a V2-32 or
  V3 vector. Held to the runtime without them, the four timed sessions were the
  same at every fingerprint of the whole session, and in their first 600
  frames at every sync point in place and in time; with change 0005 only Jak
  and Daxter's VU0 registers differ, and with change 0006 nothing (docs/app-log.md,
  2026-12-11). With change 0008 nothing differs in them either (docs/app-log.md,
  2026-12-26). So the timings against PCSX2 built without them still compare
  the same runs.
- **Each is decided by the maintainer** before it is here
  ([docs/adr/0050](../../docs/adr/0050-pcsx2s-vu-thread-not-woken-where-it-is-not-in-use-ps2natives-first-change-to-pcsx2s-code.md)),
  and goes when the PCSX2 pinned here no longer needs it.
- **What can be carried this way** is a change to a file PCSX2's build
  compiles (`.cpp`, `.c`). A change to a header needs PCSX2's source copied
  whole, which the build does not do: `cmake/ps2n-pcsx2-patches.cmake` says
  why, and stops at such a patch.
- **A release says so.** The folder of a release has these patches in
  `licences/PCSX2-changes`, and its `licences/README.txt` says that PCSX2's
  core in it is changed.
