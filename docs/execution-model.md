# Execution model

How statically compiled EE code, the fallback interpreter and the PCSX2 core
run a program together. The definitions are in code:
[runtime/include/ps2n/recomp.h](../runtime/include/ps2n/recomp.h) (the
contract generated code is written against),
[runtime/rec_blocks.h](../runtime/rec_blocks.h) (the blocks PCSX2's
recompiler would have formed),
[runtime/ee_provider.cpp](../runtime/ee_provider.cpp) (dispatcher,
interpreter, what compiled code calls) and
[recompiler/src/codegen.cpp](../recompiler/src/codegen.cpp) (what is
generated). This file is the explanation; if it and the code disagree, the
code is right and this file needs fixing.

## The parts

- **The core** is PCSX2 as it was released, but for PS2Native's changes to
  its code (`patches/pcsx2`, ADR 0050: five, of which one changes a result of
  a run, ADR 0087's: a VU0 micro program starts with the current status
  flags, as on the console): memory, the scheduler, every device, the
  BIOS. It asks its EE provider to `Execute()` and expects it to keep
  `cpuRegs.cycle` moving and to call `_cpuEventTest_Shared()` when
  `cpuRegs.cycle` reaches `cpuRegs.nextEventCycle`.
- **The provider** (`ps2n::ee::Provider()`) is PS2Native's `R5900cpu`. Its
  `Execute()` is a dispatcher loop: look up the PC; run the compiled function
  that has an entry there, or interpret one block.
- **Compiled code** is one C++ function per guest function, generated ahead of
  time by `ps2n-recomp`, in *images* (`ImageInfo::kind` in `recomp.h`), whose
  code ranges do not overlap:
  - an executable's: used from its entry point on, when its CRC (PCSX2's,
    the exclusive-or of the ELF's words) is that of the executable the
    machine boots;
  - the BIOS's: four images of the EE code of the user's BIOS dump
    (`ps2n-recomp bios`, [ADR 0017](adr/0017-bios-ee-code-compiled-as-step-g8.md)),
    used from the first instruction on while the CRC of the whole ROM is
    the one they were made from;
  - the code an executable ran outside its own (code it copied into kernel
    memory, for one), as runs captured it (`ps2n-recomp compile --outside`):
    used with the executable's.
- **The interpreter** runs everything else: code that is in no image, code
  that changed in memory, the few blocks compiled code does not carry out
  (below). It is also the reference: a run with compiled code must be the
  same run as without (`ps2n-host -static off`).
- **The record of blocks** (`ps2n::ee::blocks`) is what both count time by:
  for every address at which PCSX2's EE recompiler would hold a compiled
  block, the block as it would have compiled it. Nothing in it generates
  code.
- **The vector units' micro programs** have a provider of their own, made
  the same way in small: code compiled ahead of time for the blocks of
  micro code a build has seen, an interpreter for the rest, and a record
  that follows PCSX2's VU recompiler as the record of blocks follows its EE
  recompiler ("The vector units' micro programs" at the end).
- **The I/O processor's code** has a provider of its own as well: code
  compiled ahead of time for the blocks of IOP code a build has seen, an
  interpreter for the rest, and a record that follows PCSX2's IOP
  recompiler ("The I/O processor's code" at the end).
- **Where compiled code is.** All of it, the EE code's images, the micro
  code's and the IOP code's, is built into `ps2n-host`, or, with
  `build.ps1 -Module on`, into modules of its own beside the host, one for
  each kind of code (`ps2n-game.dll`, the programs' EE code;
  `ps2n-bios.dll`, the BIOS's; `ps2n-vu.dll`, the micro code;
  `ps2n-iop.dll`, the IOP's code), which the host loads when it starts
  (`runtime/game_module.h`; [phase4-proposal.md](phase4-proposal.md), steps
  P4.1 and P4.2). A module reaches the core's state and the runtime through
  what the host exports (`runtime/include/ps2n/module.h`), and is compiled
  with PS2Native's own headers and nothing else: what it reaches of the
  core is PS2Native's description of PCSX2's structures
  (`ps2n/pcsx2_layout.h`, under PCSX2's names through `ps2n/pcsx2.h`), which
  the runtime compares with PCSX2's own when it is built and when it
  starts (`runtime/pcsx2_check.cpp`). The semantics and the generated code
  are the same text either way, but that in a module each of the core's
  variables is reached through its address in the import table. A run is
  the same run either way.

There is no guest state outside the core, but for the length of a stretch
of straight-line compiled code. Registers are `cpuRegs` and `fpuRegs`,
memory is the core's, reached through its address table (vtlb). A compiled
function keeps general registers in local variables while it computes with
them, and puts them back before anything else can look ("Registers in local
variables" below). So whenever compiled code calls out, and whenever it
returns, its host frame holds nothing that matters, which is what makes
every unwinding below safe.

## Time is counted as PCSX2's recompiler counts it

The core schedules everything (the IOP, the timers, DMA, the vertical blank)
against the EE's cycle count. Games are tested against stock PCSX2 with its
recompilers, and a few cycles decide which side of a race between the EE and
the IOP a program falls on, or how far a loop that watches the clock gets in
a frame. So PS2Native counts cycles **exactly** as PCSX2's EE recompiler
does ([ADR 0011](adr/0011-time-is-counted-as-pcsx2s-recompiler-counts-it.md)).

That recompiler counts time by the blocks it compiles: it adds a block's
cycles, and tests for events, where the block ends. What a block is was
fixed when the recompiler first compiled it, from what the machine looked
like at that moment: which other blocks existed already, what COP0's
`Config` held, which registers the block itself had made constants. No rule
about the code alone gives the same count. PS2Native therefore keeps the
record the recompiler keeps, without the code: `blocks::Form(pc)` is its
`recRecompile()` carried out on paper, `blocks::Clear()` its `recClear()`,
`blocks::Reset()` its `recResetRaw()`.

### What a block is

The rules, each transcribed from PCSX2 v2.9.170 and the same in v2.9.189 and
v2.9.198, the version PS2Native is built on since ADR 0062 (`pcsx2/x86/ix86-32/iR5900.cpp`
unless another file is named):

1. **Where it ends.** From the block's first instruction the recompiler
   looks ahead and stops after a branch or jump and its delay slot; after
   `SYSCALL`, `BREAK` or `ERET`; at a 4 KB page boundary; where a block
   exists already; and, if a conditional branch goes back to a place inside
   the block, at that place (so that a loop's body becomes a block of its
   own). While compiling, three more things end a block after
   the instruction: `EI` and the trap instructions; and a load of 32 bits or
   fewer from an EE timer register (`10000000`-`10001FFF`) through an
   address the block has made a constant.
2. **What ends it decides whether events are tested for.** A block that ends
   at a branch, a jump or an instruction that ends one adds its cycles and
   tests for events. One that was cut short (a page boundary, another block,
   its own branch target, a `FlushCache` call that is not made) adds its
   cycles and tests only if it holds more than six instructions; a shorter
   one runs straight on into the next block. After `ERET`, `EI` and the
   traps an event test happens whatever the time.
3. **What it costs.** The sum of its instructions' counts (PCSX2's opcode
   table, in eighths of a cycle; a `nop` counts 9), doubled if bit 18 of
   COP0's `Config` was clear when the block was formed, divided by eight and
   rounded down, never less than one. PCSX2's EE cycle rate setting (its
   overclock, `EECycleRate`) changes that for a block of more than five
   cycles (40 eighths): 130% divides the cycles by 1.3 in single precision
   and rounds down, 180% and 300% divide the eighths by 16 and 32, 75%
   multiplies them by 5 or 7 32nds, 60% and 50% by 7 and 9 32nds
   (`scaleblockcycles` in `iR5900.cpp`; `ps2n::ee::blockCycles`). The
   recompiler reads the setting when it forms a block, and a change of it
   throws every block away first, so the runtime reads it whenever it throws
   its record away (step G17, ADR 0025). The recompiler works a block's cost
   out once, when it forms it; compiled code reads it at the end of every
   block from a table the runtime makes when it reads the setting
   (`ps2n::ee::cycleTable`, blocks of fewer than 4,096 eighths).
4. **Cycles added in the middle of a block.** Before some instructions the
   count so far, the instruction's own included, is added to the cycle count
   (rounded the same way, the remainder kept: the eighths below a cycle, and
   at 180% and 300%, in a block of more than five cycles so far, the eighths
   below 2 and 4 cycles; `ps2n::ee::blockRemainder`): `MFC0` from the count
   register; `MTC0` to the status or the count register; the performance
   counter instructions, except the read of their control register
   (`ps2n::r5900::flushesCycles`); and the COP2 instructions before which
   VU0 is brought up to date with the EE, which
   the recompiler decides from a pass over the whole block
   (`COP2MicroFinishPass`, `x86/iR5900Analysis.cpp`; `x86/microVU_Macro.inl`).
5. **Idle loops.** A block whose branch goes back to its own first
   instruction, and which holds nothing but `nop`s, loads, and arithmetic on
   constants and loaded values (`ps2n::r5900::WaitLoopScan`, PCSX2's own
   test), moves the cycle count on to the next event when that branch is
   taken, and an event test follows whatever the time. This is what keeps
   the BIOS's idle thread from eating host time.
6. **Timeout loops.** A block that is a loop of `nop`s counting a register
   down to zero (ps2sdk's `nopdelay`; `ps2n::r5900::TimeoutLoopScan`) is not
   run. Eight cycles pass for each count left in the register, but time goes
   no further than the next event; the count comes down by the cycles that
   passed, divided by eight; unless it has reached zero an event test
   follows, after which the same happens again. The eight is PCSX2's,
   whatever the loop's instructions cost. PCSX2's `WaitLoop` setting
   switches this and the idle loops off. With PCSX2's MPEG skip game fix,
   a block that is ps2sdk's `sceMpegIsEnd` (`lw reg, 0x40(a0)`; `jr ra`;
   `lw v0, 0(reg)`) is not run either (`skipMPEG_By_Pattern`): `v0`
   becomes 1, the PC is `ra`'s, the block counts one cycle (its none, made
   one), and its end tests for events, so that a game waiting for a film to
   end goes on (`blocks::kMpegSkip`; ADR 0069).
7. **`FlushCache` is not called.** A `SYSCALL` whose number (`$v1`) the
   block has made a constant, 100 or 104, is not made: 706 cycles are
   counted instead (5,650 eighths) and the block is cut short after it.
8. **`DI` takes effect one instruction late**, and not at all if that
   instruction is a branch. The instruction after it belongs to `DI`'s
   block even where the block was to end between the two. In a delay slot
   `DI` takes effect at once.
9. **A branch or jump in a delay slot is dropped**, cost and all.
10. **`SYNC`, `PREF` and `CACHE` do nothing.**
11. **Constants.** Rules 1 and 7 depend on what the recompiler knows to be
    constant in a block: `ps2n::r5900::RecConsts`
    ([rec_rules.h](../core/include/ps2n/rec_rules.h)), which the recompiler
    (the analysis) shares with the runtime.
12. **Code that is written to.** A block's page is write-protected through
    the core when the block is formed. A write there makes the core call the
    provider's `Clear`, and the blocks over the range are thrown away. A page
    that keeps being written is left unprotected by the core; a block formed
    in such a page compares its words with memory every time it runs, and is
    thrown away when they differ; after enough such runs the page is given
    another chance under protection (`memory_protect_recompiled_code`,
    `dyna_block_discard`, `dyna_page_reset`).
13. **Loads and stores that turn out not to hit plain memory.** The
    recompiler compiles a load or store whose address it does not know as a
    direct access to host memory. The first time it hits a device's
    registers the access faults, the instruction is patched and its block is
    thrown away (`vtlb_BackpatchLoadStore`, `pcsx2/vtlb.cpp`). The record
    does the same, once for each such instruction.
14. **The BIOS's program loader** is hooked at three blocks, and the
    executable's entry point is noticed when its block is formed. That is
    also where PS2Native chooses the image of the executable. The hooks run
    at the start of the block, at every execution, whether the interpreter
    or compiled code carries it out (`blockStart()` runs them, and keeps no
    answer in the image's table for such a block, so that it is asked
    every time).
15. **Blocks are filed under physical addresses**, so one formed through one
    mirror of memory is the block at the others.
16. **VU0's flags reach their registers only where something may read
    them.** With PCSX2's "mVU flag hack" setting, which is on unless
    switched off, the code for a VU0 instruction that writes the status or
    the MAC flags brings the register up to date only before a transfer of
    that register, before a micro program is called, before a store that
    may start one, and at the block's end (`COP2FlagHackPass`,
    `x86/iR5900Analysis.cpp`). Of a run of such instructions only the last
    counts, and the sticky flags collect from those alone. And the
    recompiler's VU0 code never sets the overflow and underflow flags
    (`mVUupdateFlags`, `x86/microVU_Upper.inl`). PS2Native's VU0
    instructions ([ops_vu0.h](../runtime/include/ps2n/ops_vu0.h)) compute
    their flags as that code does and are told by the runtime, from the
    block, which registers they reach (`vu0::kStatus`, `vu0::kMac`). Between
    two instructions of a block microVU may leave the status register in a
    layout of its own; PS2Native keeps the console's layout throughout
    (where that can show: "What is not reproduced"). With the hack off,
    every such instruction brings both registers up to date. What compiled
    code has of this was decided for the setting the game is played with
    (`ps2n-recomp --cop2-flag-hack`: a game's folder has it in `make.txt`,
    from the game's own settings and PCSX2's GameDB over them; ADR 0069);
    where the runtime's record says otherwise, the block runs interpreted.

### The interpreter

`RunRecBlock()` carries out one block of the record, formed first if there
is none at the PC: its steps one by one, each as the recompiler decided
(`blocks::Step`), then the end of the block as rule 2 has it. So the
interpreter is not PCSX2's interpreter; in time it is PCSX2's recompiler.

It does that by a form of the block's steps of its own (ADR 0080), made when it
first carries the block out:
- **For each step, a function of the runtime's** that goes on to the next
  step's itself: for a plain instruction, one made for that instruction from
  the same semantics as compiled code's; for a step that only takes its time
  (`NOP`, and a `DI` whose effect a later step carries out), one that only
  goes on; for every other step, one that does what the loop over the steps
  does with it. For transfers between the EE and VU0, `TransferStep` chooses
  the move when the block's form is made. It counts through the transfer,
  adds cycles where required, synchronizes VU0 and then uses the move's
  ordinary handler. Memory transfers still check the address on every
  execution. Instructions that force an event test go through the general
  path.
- **A branch that ends the block** has a function made for its instruction
  (`BranchStep`, [ADR 0094](adr/0094-first-visits-smoother-and-compiled-play-lighter-in-five-games.md)):
  it does what `RunRecBranch` does before the delay slot (the time counted
  through the branch, the link written, the condition read; a likely branch
  not taken passes over its delay slot uncounted), the delay slot's step is
  carried out by its own function, as anywhere else in a block, and
  `BranchEnd` ends the block as `RunRecBranch` does: the PC the branch
  decided, the idle loop where PCSX2's recompiler takes one. The loop over
  the steps still carries out a branch with `RunRecBranch`.
- **Each step's place in the block's time is counted when the form is made**
  (`blocks::FormStep::cum`). The time is then added up where the loop would
  hand it on (a step that is not plain, the block's end), and the
  interpreter's count of what it interpreted where anything can look at it.
- **A block keeps the block it went on to.** It is taken without the
  dispatcher's lookups while nothing has been formed or thrown away
  (`blocks::epoch`) and compiled code is as it was.

The loop over the steps stays, as the reference those ways are held to
(`ps2n-host -interpreters reference`; the `interpreters` tests compare the two
at every event test).

### Compiled code

Where a block begins is decided by execution, and where it ends by history,
so generated code cannot have either built in. It can know this much: a
block only begins at a *leader* (a label of a generated function), and only
ends at a leader or after an instruction that ends one. Each generated
function keeps four locals:

- `acc`: the eighths counted since the block began or since cycles were last
  added, apart from those the recompiler has folded into the next macro's
  argument;
- `ps2n_start`: the address the current block began at;
- `ps2n_end`: the address at which the record says the block ends, with two
  flags in its low bits (a test for events if it is cut short there; an idle
  loop);
- `ps2n_cycle`: the core's cycle count. The core's own is always right:
  whenever the function adds a block's cycles to its copy it writes the sum
  to `cpuRegs.cycle`, and after every call out of the function that comes
  back into it (an event test, another function, the runtime, the core's
  function for an instruction) it takes the core's count again
  (`PS2N_TIME`). The copy only spares reading the count back from memory
  at the end of every block.

What the generated code does with them:

- **At a label where a block begins** (`PS2N_BLOCK_START(place, address)`),
  it reads the leader's place in its function's table
  (`FunctionInfo::blocks`), which is in the file the function's code is in:
  a file of generated code names nothing of another file's but its functions,
  so that what a session adds to one function changes one file
  ([ADR 0074](adr/0074-after-a-session-only-what-it-met-is-compiled.md)).
  Zero means nothing is known:
  the runtime (`blockStart()`) finds or forms the block, compares its code
  with what was compiled (below), and answers. From then on the table has
  the answer, until the block is thrown away. That way is taken seldom and
  written at every label, so it is one call with the leader's address and
  what the table holds (`askAbout<image>()`, `blockAsk()`), whose answer
  comes back in a register (game log, "G10"). A block of a page that is not
  write-protected compares its words with memory at every execution (rule
  12). For one in a function's own code the table holds, in place of the
  answer, the number of the runtime's record of it, below `kCheckedLimit`
  (no block ends that low), and the label's call passes it on to
  `checkedAnswer()`, which does what PCSX2's code
  for the block does at every execution and nothing more: compares the
  words, from where they are in the host's memory, with what the block was
  formed from, counts the execution towards protecting the page again, and
  gives the answer the record holds. Where the words have changed, or the
  page is protected again, the block is thrown away as PCSX2's code throws
  it away (`DiscardManual()`, `ResetManualPage()`), and the label asks as
  above. A block of a function's variant has no place in the table, so its
  label asks every time. What the runtime told it is kept with the block
  (`Block::told`), for as long as the block is there and the images in use
  are the same; and so is, where other compiled code runs the block in the
  label's place, which code that is (`Block::passed`), looked at again every
  4,096th time. Until 2026-11-16 the runtime looked such blocks up and
  decided about them again at every execution, which, at a small wait loop,
  made Agent Under Fire's fourth mission take six to ten times stock PCSX2's
  time (game log, "G18", "The maintainer's second session"). From then until
  [ADR 0091](adr/0091-code-a-program-loads-is-compiled-as-what-was-in-memory-together.md)
  one table of 1,024 places held the last answers, each good only until any
  block was formed or thrown away. Other compiled code that runs a block in
  the label's place is called from a function that does nothing else
  (`PassOn()`), and what looks a block up for the first time is apart from
  what answers from the record: until ADR 0091 both were one function with a
  frame of 4,400 bytes, left on the stack below all that the other code ran.
- **Reaching a label from the instruction before it**, the function compares
  the label's address with `ps2n_end`. If they differ, the block goes on
  through the label. If they are equal the block was cut short there
  (`PS2N_SPLIT_END`), and a new one begins at the label.
- **At a branch, jump or other end** it adds the block's cycles and tests
  for events (`PS2N_BLOCK_END`; `PS2N_BLOCK_END_LOOP` where the branch may
  close an idle loop, which the flag in `ps2n_end` decides).
- **At the branch that closes a loop that may reach a fixed point**
  (`PS2N_BLOCK_END_FIXED`) it may let many times round pass at once. This is
  PS2Native's, not PCSX2's: PCSX2's recompiler runs every time round. The
  generator marks a loop of one block whose code runs straight from a leader
  to a branch back to it (neither likely nor a call, on general registers),
  with nothing in it but arithmetic on general registers and their loads and
  stores, and which writes no register it reads before writing it; not one
  that may be an idle loop (rule 5), which keeps PCSX2's treatment. Each time
  round notes whether it stored anything other than what memory held, or
  touched memory that is not plain (`ps2n_same`, `PS2N_STORE_SAME`). When
  one did neither, began at the loop's start, is still the block the image's
  table knows, and goes back, it has left the machine as it found it: the
  next time round depends on nothing else, so it and every one after it
  until the end at which an event is due do exactly the same, and nothing
  else runs on the machine before that event test (the IOP, the DMA, the
  other processors and the interrupts all wait for one). Those times round
  are not run. Their cycles pass at once (`skipFixedLoop()`), and the event
  test is made at the cycle count it would have been made at, on the same
  registers and memory, so the run is still the stock run at every event
  test and sync point. A block whose page is not write-protected is checked
  against memory each time it runs, its place in the table holding the
  number of its record and not the answer, and is never skipped. The host
  reports how many times round were not run. A load that is not of plain
  memory still leaves a time round one that changed nothing where what it
  reads is one of the GS's own registers (`readChangesNothing()`: 12000000
  to 12001FFF). PCSX2's functions for those reads return what memory holds
  there and do nothing else, and only its CPU thread writes there: when the
  program stores to a register, and when an event is handled (the blanks, a
  path's FINISH or SIGNAL, what the VU thread reported, taken at an event
  test). A loop that waits for the vertical blank by reading the GS's CSR is
  such a loop (ADR 0075). ADR 0106 added the registers of the DMA controller,
  the GIF and the VIFs and the SIF's words, of which the same is true; which
  of them, and which not, is under "Waits an event test lets pass", below.
- **At the branches of a loop the program only waits in**
  (`PS2N_BLOCK_END_WAIT`, `PS2N_BLOCK_END_WAIT_BACK`; ADR 0075) the same is
  done for loops the rule above leaves out: of several blocks, and with a
  count. A game's library waits for an interrupt handler to clear a word in
  a loop that also counts down and gives up at zero: a branch out when the
  count is zero, a load of the word, a branch back while it is set, the
  count taken down in its delay slot. That is two blocks a time round, and a
  register read before it is written. The generator marks a loop that runs
  from a leader through branches out of it (each the end of a block, the next
  block beginning after its delay slot) to a branch back to the leader, with
  nothing else entering it, holding only what the rule above allows; in which
  at most one register is a count (one `ADDIU` of 1 or -1 to itself writes
  it, and nothing else reads it but at most one branch that goes by whether
  it is zero, the loop going on while it is not) and no other register is
  read before it is written; and which is not one of PCSX2's idle loops. A
  time round of it depends on the registers it does not write, the memory it
  loads and the count, and changes only the count, registers it works the
  same values out for every time, and memory it stores to. So once one has
  gone by in which every load was of plain memory or one of the reads above,
  every store put back what memory held, no event was handled, and each
  block began where compiled code took it to begin and is the block the
  image's table knows, every one after it does the same with the count one
  step on: until an event is due at the end of one of its blocks, or the
  count comes to zero where the branch looks at it. Those times round are
  not run (`waitLoopRounds()`): for each, the cycles of its blocks pass, each
  block counted as a block is, and the count goes to where they leave it.
  They stop short of the time round in which an event comes due or the count
  runs out, which is run as any other, so every event test is made at the
  block end and the cycle count at which PCSX2's recompiler makes it, with
  the count it has there. Out of the loop, by any of its branches,
  `ps2n_same` is false again, so that no block of it entered some other way
  takes a time round for one that was looked at whole. Neither rule lets time
  pass where the program may be waiting for PCSX2's VU thread, nor where a
  network adapter or a hard disk is switched on: "Waits an event test lets
  pass", below, says when and why.
- **Before an instruction of rule 4** that is in COP0, `PS2N_FLUSH` adds the
  cycles so far.
- **What depends on the block** is asked of the runtime, which looks up the
  step in the record: `PS2N_SYSCALL` (made or not), `PS2N_COP2` (what
  happens to VU0 first, and whether cycles are added), and the loads and
  stores, `PS2N_LOAD`, `PS2N_STORE` and `PS2N_ACCESS` (only when one hits
  memory that is not plain: rule 13, and for a timer read rule 1). A VU0
  instruction (`PS2N_VU0`) reads the same answer where the runtime keeps
  the last few thousand it gave (`cop2Sites`, `cop2Info()` in
  `ps2n/recomp.h`, good for as long as no block is formed or thrown away),
  adds the cycles so far where the answer says, and carries itself out
  ([ops_vu0.h](../runtime/include/ps2n/ops_vu0.h)). Only where the block
  has VU0 brought up to date first and VU0 is running a micro program
  (`PS2N_COP2_ASKS`), which is when there is something to do about VU0
  first, does the runtime carry it out, as `PS2N_COP2` would. The
  transfers between VU0's registers and the general registers or memory
  (`QMFC2`, `QMTC2`, `LQC2`, `SQC2`, `CFC2`, `CTC2`) read the same answer
  and, unless the runtime has something to do first, make the move
  themselves (`PS2N_COP2_MOVE`): a general register's local holds its bits
  0 to 63 and the core bits 64 to 127, and `LQC2` and `SQC2` go through the
  address table as the other loads and stores do. A `CTC2` to the status
  flag register, `FBRST` or `CMSAR1`, whose writing does more than store,
  is the runtime's (`PS2N_COP2`). `VCALLMS` and `VCALLMSR` are PCSX2's
  function, which PCSX2's recompiler calls after adding the cycles so far,
  in every block: compiled code does the same (`PS2N_VCALLMS`), with no
  register put back, since the function touches none of the EE's. The host
  reports how many COP2 instructions compiled code handed to the runtime, by
  instruction, and at how many of them VU0 was running.
  For a synchronized `QMFC2`, `QMTC2` or write to VI1 through VI15 without
  its own interlock, the runtime can keep the register addresses with the
  step. The PC, block start and block epoch must all match. It adds the
  cycles and runs VU0 as usual, including the effect of an earlier interlock,
  before reading the source register. A write to a control register, a
  memory access or a transfer that has to finish VU0 takes the general path.
- **`DI`** is compiled in one piece with the instruction after it, which
  runs first (rule 8), when that is a plain instruction at which no block
  can begin; in a delay slot it takes effect at once.
- **What the recompiler does not translate** is left to the interpreter,
  which finishes the same block: `leave(pc, eighths, ps2n_start)`. That is
  an unknown encoding; a branch whose delay slot holds a system instruction,
  a coprocessor branch or an unknown encoding; `DI` before a branch or
  before an instruction at which a block can begin. The host reports where
  it happened and how often ("compiled code handed over to the
  interpreter").

### Waits an event test lets pass

A program with nothing to do until the next interrupt goes round in a loop,
looking at a word the interrupt's handler writes. The two rules for such loops
in compiled code, above, hold for the straight ones, which the generator can
read off the executable. Many are not straight: they call a function that
returns the word, or a callback through its pointer, hold a loop of their own,
or carry a register over the branch back. PCSX2's recompiler runs every time
round, and so did PS2Native until ADR 0106: in the first two and a half minutes
of Pro Evolution Soccer 2014 that was 82% of the EE's cycles, of Black 73%.

The runtime finds them itself, at the end of an event test, before the program
goes on, whatever carries the code out (`PassWait()` in
`runtime/ee_provider.cpp`). It carries one time round out ahead, from the PC
the program is at, through the blocks of the record, with the interpreter's own
functions for the instructions, and keeps nothing of it: what would be stored
is compared with memory, and the general registers, HI and LO are put back. If
the program comes back to that PC with

- every general register, HI and LO as they were,
- nothing stored but what memory held, and not in a page protected for the code
  in it (that store would change the record of the blocks),
- nothing read but plain memory, and registers of the machine whose reading
  changes nothing and which only events and the program's own stores write
  (`readChangesNothing()`: the GS's, the DMA controller's, the GIF's and the
  VIFs' but for the VIFs' rows and columns, the SIF's words; not the GIF's
  status under the game fix that has its reads change it, and none of them by a
  load of 16 bytes),

then the next time round depends on nothing that is not as it was: it does the
same in the same time, and so does every one after it, since nothing else runs
on the machine before the next event test (nothing but VU1, where it has a
thread of its own: below). All those that end short of the next event pass at
once: the cycle count goes on by as many times the cycles of one
(each of its blocks counted as a block is), and nothing else changes. The time
round in which the event comes due is run as any other, so every event test is
made at the block end, at the cycle count and on the registers and memory it
would have been. The place may come by with other registers first, in a loop
inside the loop: what counts is when all is as it was, and two times round that
undo each other are one.

Anything else ends the look and the program goes on as before: another
instruction than general arithmetic, loads, stores and branches (a system call,
COP0, the FPU, VU0, `DI`), other memory, a block not in the record yet or one
with something to do at every execution (its page checked against memory, rule
12), one of PCSX2's idle loops (rule 5 has them), 512 instructions gone by, an
event due before the program is back.

**Where VU1 is on PCSX2's VU thread** (ADR 0051), as games are played, that
thread runs meanwhile, in the computer's time and not in the EE's. What it has
to tell the program, a SIGNAL, FINISH or LABEL in a packet for the GS or the T
bit of a micro program, reaches it at the first event test after the thread has
got there, or as VIF1 starts the next micro program. A program that waits for
one gives the thread that time by going round its loop. Let pass at once, the
wait would take the console to the next frame, or some frames on where nothing
holds the game to a pace, and the computer next to nothing: the thread would be
late by as much, and the game would draw fewer pictures. Two of the games ADR
0105 tried did.

So where that thread has told the program anything in the last five seconds of
the console's time, waits are left alone for as long as the thread has work
(`HeldBack()`), these and those of the two rules for loops in compiled code,
above, which did not ask until ADR 0106 either. With no work left it has
nothing more to tell. PS2Native's VU1 notes what it tells after each of its
packets (`ps2n::vu::TakeTold()`), and the EE's thread looks for the core's own
mark of it before each event test. The mark alone would miss what comes while
that thread sleeps at the end of a frame, within an event test, by the end of
which the core has taken it; the note alone, a SIGNAL in a packet that goes on
for long after it. The first wait after a longer silence is let pass like any
other, which can cost one picture. Most games' packets hold none of these: there
the rule changes nothing. PCSX2's own idle loops (rule 5) let time pass whatever
the VU thread does, as they do in PCSX2.

Little else in the core reaches a program so. A read from the disc is waited for
where it is needed. A network adapter and a hard disk have threads of their own,
and where a player has switched one on no wait is let pass by any of these rules
but PCSX2's. And where a game has PCSX2's "Instant VU1" off, or its EE cycle
skipping on, how long VU1 counts as busy, or how many cycles the EE is made to
skip, follows the mean of the last four programs that thread has finished
(`Get_vuCycles()`): with waits let pass they can be slightly older ones, in a run
that did not repeat before either.

**A wait is looked at once, and then known again.** To carry a time round out so
takes several times what compiled code takes for it, and the next event is seldom
more than 3,000 cycles away: a wait of a hundred instructions a time round would be
looked at for longer than it takes to run. So what the time round goes by is kept
with the PC it was found at (`KnownWait`):

- the general registers its instructions name, and HI and LO where one works on
  them, as they were;
- each eight bytes of plain memory it loads from or stores to: what they held,
  which of them count, and where they are in the computer's memory, since the
  program can map its address to others;
- what each register of the machine it reads held, and which way the conditions of
  COP0's and the FPU's branches in it went;
- the number of the record of the blocks, which is another one whenever a block has
  been formed or thrown away. (What page is protected for the code in it, which a
  store in the time round has to do with, changes with it.)

Where an event test leaves the program at that PC with all of it as it was, a time
round from there does at every step what the one looked at did, and those short of
the next event pass without another look. Where only the number is another, one look
settles it, unless an event is due before the time round ends. A wait that goes by
more than is kept (48 times eight bytes, 6 registers of the machine, 128 loads and
stores) is let pass where a look finds it, and looked at less and less often, as if it
were none.

All of this costs time where there is nothing to find, which is most games most of
the time. So a look is made only from a PC event tests keep leaving the program at
(within 64 of them), and with the registers it had there the time before: a program
at work comes by with others. It is made less and less often from one where it found
nothing (1,023 of 1,024 pass it by in the end; 31 of 32 where the registers were
others), and after each look as many pass it by as it took sixteens of instructions.
Nothing is done where the next event is no more than 256 cycles away or where compiled
code has just let time pass by one of the two rules above, and a block once found to
hold an instruction that ends a look ends it before any of it is carried out (but for
the delay slot of a likely branch: a loop left by one goes round without it). And each
wait let pass pays for the PCs of the 32 event tests after it to be looked up, up to
65,536 beforehand; where nothing is left that rests for 1,024 event tests, goes on for
64, and rests twice as long each time nothing was found, up to 65,536. None of this
changes what a run does, only how long it takes.

The host reports the times round not run, the EE cycles that passed, how many of the
waits let pass were known again, what ended the looks that found nothing, and how
often a wait was left alone for the VU thread's work. `-look-ahead places`
(`game.ps1 -LookAhead`) never rests, says where, and looks at each wait it knows
again all the same: one that is none ends the run as failed. With `-look-ahead off`
no event test looks, and none of the waits compiled code lets pass is held back, as
before ADR 0106: with VU1 on the EE's thread that is the same run. The tests that
compare two runs have the one that is checked look ahead with `places`: at every
event test there is, in every test program.

### Registers in local variables

The core's registers are in memory, where everything can reach them. Code
that reads and writes them there for every instruction is slow, and the C++
compiler cannot help: after a store into the console's memory it has to
assume the registers changed. So a generated function keeps the registers
it works on in local variables, which nothing else can reach and the
compiler keeps in host registers
([ADR 0015](adr/0015-a-speed-step-before-phase-3-ends.md)): the general
registers in `g1` to `g31`, bits 0 to 63 of each, and the FPU's in `f0` to
`f31` and `facc` (its accumulator), each a register's 32 bits in the lowest
lane of a host SSE register (`val::Fpr`), as PCSX2's recompiler holds them.

The generator knows, at every point of the code it writes, which locals
hold their register's value and which of those hold a value the core does
not have yet. From that:

- **A register is taken from the core** (`PS2N_GET`, `PS2N_GET_F`,
  `PS2N_GET_ACC`) the first time straight-line code reads it. `$zero` is a
  literal.
- **The instructions that only compute a general register from others**
  (the arithmetic, the logic, the comparisons, the shifts, the conditional
  moves) work on the locals: `g2 = val::ADDU(g4, g5)`. Their arithmetic is
  in `ps2n::ee::val` ([ops_int.h](../runtime/include/ps2n/ops_int.h)); the
  functions the interpreter uses are made of the same, so each instruction
  is still defined once.
- **The FPU's instructions** work on its registers' locals in the same way:
  `f0 = val::ADD_S(f1, f2)`, `facc = val::MADDA_S(facc, f1, f2)`
  ([ops_fpu.h](../runtime/include/ps2n/ops_fpu.h)), taking and leaving SSE
  registers, so that a chain of them never passes through a general
  register: an addition takes its operands' exponents into general
  registers to look up the bits it keeps past its guard bit, and `MFC1` and
  `MTC1` move between a general register's local and an FPU register's.
  Nothing a function of ops_fpu.h gives depends on the other three lanes,
  which hold whatever the host left there; the self-test checks that. A
  comparison writes its condition to FCR31 in the core, where the branch
  that follows reads it, and so do the flags of a division or a square
  root: those stay in the core. For a game played in the EE FPU's clamping
  mode Full the instructions it changes are others' (`val::full::ADD_S`,
  [ops_fpu_full.h](../runtime/include/ps2n/ops_fpu_full.h)), with the flags
  every one of them has there; `ps2n-recomp --fpu-full` decides which ("What
  PS2Native carries out" below).
- **The loads and stores of a general register or an FPU register** take
  the address from a local and look at the core's address table once
  (`PS2N_LOAD`, `PS2N_LOAD_F`, `PS2N_STORE`, `PS2N_STORE_F`, the last two
  between memory and the SSE register directly; `PS2N_LQ`, `PS2N_SQ` and
  `PS2N_SQ_CORE` for the 128 bits of `lq` and `sq`: the local holds bits 0
  to 63 and the core bits 64 to 127, and `lq` writes all sixteen bytes to
  the core at once, its local a copy, so that an instruction reading the
  register whole from the core finds it in one store). Only when the
  address is not plain memory is the runtime called, once (`slowRead`,
  `slowWrite`, `slowRead128`, `slowWrite128`): it is told, and the core's
  own function makes the access. Only the first such access of an
  instruction has anything to do (rule 13); the runtime keeps the last few
  thousand instructions that have had theirs, and for one of those goes
  straight to the core's function (ADR 0075). The locals keep the
  registers they hold on that way, changed or not, because nothing on it
  reads the EE's registers: the runtime looks at its record of blocks, the
  core's function at the device, and no exception is raised there. PCSX2's
  recompiler does the same: before such a call it writes back only the
  registers it holds in host registers the call may overwrite. Putting them
  back made that seldom-taken way most of every load and store's code (the
  game log, "G10").
- **Every other instruction is carried out through register numbers**, on
  the core's copy, as before. The changed registers its fields name are put
  back first (`PS2N_PUT`), and the locals no longer hold the ones it may
  write. For one of the FPU's that is every FPU register (two are left:
  the moves to and from its control registers).
- **Everything changed is put back** before the end of a block, where an
  event test may follow; before a label, which other code can reach; before
  a call; before the runtime carries out a COP2 instruction (a VU0
  instruction does not count: it touches no register of the EE's, wherever
  it is carried out), a system instruction or what the recompiler does not
  translate; and before the interpreter takes over. After a call, a system
  instruction or a delegated one the locals hold nothing; after a COP2
  instruction, nothing of what it may write.
- **After the end of a block the locals go on holding what they held.** An
  event test after which the code goes on where it was going has changed
  no register: one that takes an interrupt changes where the code goes on
  instead, and then the function returns. The registers are in the core
  for the event test all the same, which is where the comparisons with
  stock PCSX2 and with the interpreter read them (the IOP runs, and a sync
  point is recorded, only inside it).
- **A label holds what the code after it reads**, of what the ways into
  it hold. Every way in brings the locals to the label's state first: it
  puts back what it changed, and takes from the core what the label holds
  and it does not. An entry from outside the function, through the
  `switch` at its top, does the same through a way in of its own, after
  the function's code (`E_` and the label's address). The generator works
  the states out by generating each function a few times: what each
  label's code reads, and what each way in held, the time before.
- Bits 64 to 127 of a register never leave the core.

What this buys is measured in the game log, step G6.

Blocks compiled code cannot carry out are interpreted where compiled code
asks about them: one that counts double (rule 3; the BIOS's reset code
forms three such, 48 instructions, before it sets `Config`), one cut short
at an address that is not a leader, one that ends after a timer read where
no leader follows; one with a COP2 instruction decided otherwise than the
record has it (rule 16); and one that holds an FPU instruction the clamping
mode Full changes (`fpuFullChanges` in
[rec_rules.h](../core/include/ps2n/rec_rules.h)), where the image was
compiled for that mode and the machine is in another, or the reverse
(`ImageInfo::settings`, `kFpuFull`); and one that holds a VU0 instruction
(`clampMatters` in [rec_cop2.h](../core/include/ps2n/rec_cop2.h)), where
the image was compiled for one of VU0's clamp modes and the machine is in
another (`kVu0ClampFixed`). A block without one runs compiled in
every mode. The analysis makes leaders of page boundaries and
of the instruction after a load that may be a timer read so that the last
two are rare; the host reports how often and where it happened ("times the
interpreter carried one out at a label instead", "compiled code handed over
to the interpreter"). A timeout loop (rule 6) is not run by anything; the
runtime lets its time pass when compiled code asks about its block, and the
host counts those turns apart.

A block that is thrown away may be the one that is running (it wrote to its
own page). PCSX2's code for it would run on to the block's end, so the
record keeps such a block usable until the next event test
(`blocks::Collect()`).

### What is not reproduced

- The recompiler throws every block away when its code cache is full.
  PS2Native has no code cache, so it cannot know when that would be. After
  such a reset the blocks are formed anew and may be cut differently.
- What the recompiler knows to be constant (rule 11) is tied to its register
  allocator in a few cases (after a call of a C function from compiled
  code). `RecConsts` follows the common cases.
- A system instruction or a coprocessor branch in a delay slot. The host
  counts them ("other things in delay slots that are not reproduced").
- `GoemonTlbHack`, a fix for one game.
- What microVU's register allocator carries from one VU0 instruction to the
  next inside a block. It can leave an operand clamped in a host register
  that the next instruction reads, in the Extra clamp modes; and what a
  `VOPMULA` with a single component computes depends on what it holds
  ([ops_vu0.h](../runtime/include/ps2n/ops_vu0.h)). In the Normal mode a
  `VMADDw` clamps the accumulator in the host register that holds it
  (`mVU_FMACc` with `cACC`, which only COP2's `VMADDw` is given,
  `x86/microVU_Upper.inl`): where an instruction
  before it in the block has written the accumulator, that write is still
  pending in the register, and the accumulator is left clamped, which no
  `MADD` writes on the console. PS2Native's VU0 instructions are the
  recompiler's for a block of that instruction alone, and leave it as it
  was written. Seen in SmackDown vs. Raw 2007's session (ADR 0108): after
  `VMADDAz` and `VMADDw` in one block, of a vector whose words are no
  numbers on a PC, the accumulator is 7F7FFFFF under stock PCSX2 and
  FFFFFFFF here. VU0's registers differ at 604 of its 163,703,336 sync
  points, each of them an event test in that block's wake, in its function
  or in the one it calls next (which register it is was looked at at the
  first two), place and time the same at all.
- The same of the recompiler's FPU instructions in PCSX2's other clamp
  modes for the FPU (`x86/iFPU.cpp`). With None, which of two NaNs an
  addition or multiplication gives depends on whether the host register it
  computes in held `ft` before (`recCommutativeOp`, `FPU_MUL_REV`); with
  Extra + Preserve Sign, it clamps both operands where they are held, and a
  register it holds stays clamped for the instructions after
  (`fpuFloat2`). Both come from which FPU registers its allocator holds in
  host registers at that instruction. PS2Native computes each instruction
  on its own, as the recompiler does in its default mode, Normal, where the
  result is clamped and neither shows. Seen in `cpu/ee_fpu/muldiv` (ADR
  0069): its run is not the stock run with either, on Windows and inside
  WSL. The wizard lets neither be chosen; PCSX2's database gives
  a game None (8 entries) or Extra + Preserve Sign (100), none of the
  maintainer's. (In the fourth mode, Full, its other FPU recompiler copies
  its operands first, and nothing depends on that.)
- Where PCSX2's VUSyncHack or FullVU0SyncHack game fix is on: how far the EE
  is ahead of VU0 before a COP2 instruction, which decides whether VU0 runs on
  first.
  - microVU's macro mode subtracts 64 bits read at `VU0.nextBlockCycles` and
    compares the whole with 4 (`x86/microVU_Macro.inl`). Since v2.9.174 that
    field is 32 bits, followed by the low half of `VU0.Mem`. Unless that half
    is zero, the comparison comes out the same whatever the cycles: one way or
    the other, depending on where the system put PCSX2's memory.
  - PS2Native subtracts the field alone (`Cop2Prologue`,
    [ADR 0056](adr/0056-jak-and-daxter-at-a-130-ee-cycle-rate-its-interpreted-code-looked-for-next-nextblockcycles-kept-alone.md)).
  - Seen with VUSyncHack on console-recorded VU programs (ADR 0069): on
    Windows four parted from the stock run, inside WSL two others. On
    Windows VU0's memory lay below that bound in each stock run, so stock
    PCSX2 never ran VU0 on there; both runs printed the same lines, and VU0
    ran on at other times. Those programs are not compared with stock PCSX2
    at that fix: the run they would be held to depends on where the system
    puts its memory.
- The status register in microVU's own layout between two VU0 instructions
  of a block (rule 16). Should VU0 run its micro program in between, when
  the block brings VU0 up to date, microVU writes the register in the
  console's layout where VU0 stops (`mVUendProgram`,
  `x86/microVU_Branch.inl`), and its code for the second instruction reads
  that as its own layout, where PS2Native reads it as what it is. And where
  the block's last VU0 instruction that writes the status flags, the one
  that brings the register back to the console's layout, is in the delay
  slot of a branch-likely that is not taken, the block ends with the
  register in microVU's layout; the next block's first such instruction
  converts it again as though it were in the console's (`setupMacroOp`,
  `x86/microVU_Macro.inl`), and the sticky flags come out wrong, some lost,
  some gained. PS2Native keeps them, as the console does. Seen in Jak and
  Daxter's session (ADR 0069): VU0's registers differ from the stock run's
  at 8,766,857 of its 156,469,326 sync points, from sync point 1,428,398 on,
  where the block at `00884200` ends so, place and time the same at all.
  With PCSX2's mVU flag hack off on both sides they differ at 181, the first
  of them a swap of two NaNs (the vector units' "What is not reproduced").
- Where PS2Native's instruction semantics deliberately follow the console
  and not the recompiler
  ([ADR 0005](adr/0005-never-further-from-the-console-than-pcsx2.md)), a run
  differs from stock PCSX2 in what is computed, and from there possibly in
  time.

Those above that say where they were seen have made a run differ; the
others have not been seen to: see "Comparing two runs" for how that is
tested. The last has: in a game, `MIN.S` of -0 and +0 leaves -0 in the
register here and on the console, and +0 under stock PCSX2 (the game log,
step G4); in Jak and Daxter's session a `MAX.S` of +0 and -0 leaves +0
here and -0 under stock PCSX2, which reaches a general register and VF02
(ADR 0069; the host counted 442 such instructions in the session, place
and time the same); in Dog's Life an `ABS.S` of a word that is no number on
a PC keeps its bits here and is clamped under stock PCSX2; and in Need for
Speed – Underground 2 a `DIV` of two values PCSX2's recompiler knows, whose
quotient is negative, leaves the remainder in HI here and -1 under stock
PCSX2 (`recDIVconst`), until the next instruction that writes HI (ADR 0105).
The host counts how often the four FPU instructions of that kind are given
operands for which stock PCSX2 may leave something else, and says so after a
run. It does not count such a `DIV`: a difference in the general registers
is traced to its instruction, not put down to that count.

## Entering and leaving compiled code

A generated function is `uint32_t fn(uint32_t pc)`:

- `pc` is where to enter: the function's start or any other block leader. The
  function begins with a `switch (pc)` over all of them. Every block leader
  is an entry, because any block can be where an interrupt returns to. A
  call enters at the start, so that is tested first, before the switch.
- The return value is the PC at which execution continues.
- Under clang the functions have a calling convention of their own
  (`PS2N_CC`, clang's `preserve_none`): they keep no host registers for
  their caller. Nothing a compiled function holds in host registers lives
  across a call of another one (it is in the core or taken from there
  again), so the eight registers every function saved on entry and restored
  on leaving were wasted work. The runtime's functions, which compiled code
  calls, keep the platform's convention. With another compiler `PS2N_CC` is
  empty.

Calls and returns:

- `jal` to a compiled function is a C++ call: `PS2N_CALL(fn, target, ret)`.
  When the callee returns, the caller compares the returned PC with `ret`. If
  they are equal it carries on. If not, it returns that PC in turn; so does
  its caller; the dispatcher ends up with a PC and continues there.
- `jr $ra` is `return target`.
- A branch or jump into another function is a tail call (`PS2N_JUMP`,
  `[[clang::musttail]]`).
- `jalr` and `jal` to an address without compiled code go through
  `ps2n::ee::dispatch(pc)`, which runs compiled code if there is some and
  otherwise interprets until compiled code is reached again. Where it finds
  compiled code it remembers the function by the target (`callSites` in
  `recomp.h`), and the next call there is made by compiled code itself,
  without the runtime (`PS2N_CALL_DYNAMIC`). The runtime empties those
  places whenever the images in use, whether compiled code runs, or the
  core's settings may change.
- `jr` through another register sets `pc` and goes back to the function's own
  entry switch (a switch table lands on one of its blocks); the default case
  is `ps2n::ee::jump(pc)`: a tail call if `pc` is the start of a compiled
  function, else `return pc`.

So every way out of the usual call/return shape (an interrupt, a system call
the kernel does not come straight back from, a thread switch by the kernel,
`longjmp`, a return to an address nobody is waiting for) is the same
mechanism: a PC travels up the host stack until a
frame recognizes it, or reaches the dispatcher. `kUnwind` (1) is returned
instead of a PC when every frame must give up; the dispatcher then continues
at `cpuRegs.pc`.

For a likely branch whose delay slot cannot be compiled (GCC's division
check, `beql divisor, $zero, 1f; break 7`) only the taken path leaves.

A function whose last instruction is in the middle of a block continues
through the instructions that follow it, compiled a second time, to the end
of that block ("tail"). At each leader on the way it tests whether the
block ends there, and if so jumps to that leader's own function. A tail
longer than 64 instructions is left to the interpreter from there.

## Events, system calls, threads

- `PS2N_BLOCK_END` calls `ps2n::ee::eventTest(next)` when an event is due. If
  the core took an interrupt, `cpuRegs.pc` is the exception vector; the value
  returned differs from `next`; every compiled frame returns; the dispatcher
  enters the BIOS's handler, compiled in the BIOS's image (or interprets it,
  without one). When the kernel returns with `ERET`, the dispatcher finds
  the entry for that PC (a block leader of the interrupted function, or of
  another thread's function) and enters it.
- `SYSCALL` and the other system instructions are carried out by PCSX2's own
  function for them (`PS2N_SYSCALL`, `PS2N_SYSTEM`): for `SYSCALL`, `ERET`
  and `EI`, which are nearly all of them, that function is called directly,
  as PCSX2's recompiler calls it.
- **The kernel's handler of a system call is run where the call was made**
  (`RunKernelHere` in `runtime/ee_provider.cpp`, ADR 0109). The exception
  raised, the kernel's code is entered from there as the dispatcher would
  enter it, for as long as the PC it comes back with is in the kernel's
  segment (`80000000` to `9FFFFFFF`). Where that PC is the instruction after
  the call, compiled code goes on in place, its callers' frames still
  there. Any other PC, the kernel having gone on in another thread or to a
  handler of the program's, is one nobody there waits for, and travels up
  the host stack as before.
  - Nothing of the run changes by it: the same blocks at the same times, the
    same event tests.
  - The kernel's `ERET` may come back at that instruction in another thread,
    one that had waited in the same function. That is no difference: no
    frame holds a register of the program's across the call, and every
    frame above judges the PC it is given, as after any call
    (`tests/programs/syscalls.s` has two threads hand over so).
  - Before, every system call made every compiled frame return, and the
    dispatcher entered the program again at the instruction after the call
    and at each place one of those frames would have gone on at, each entry
    taking its registers from the core anew. Dog's Life makes 19,000 system
    calls a frame and had 94,000 dispatcher entries a frame; with this it
    has 1.2% of them.
  - `ps2n-host -syscalls-in-place off` leaves compiled code at every system
    call as before: for checks and timings, the run being the same.
  - The few calls the core answers itself, and the `FlushCache` calls that
    are not made, continue in place as they did. An interrupt taken at an
    event test still leaves compiled code.
- Nothing is high-level emulated. Threads, semaphores, alarms, handlers are
  the BIOS kernel's, compiled ahead of time from the user's dump, which the
  build is given (`build.ps1 -Bios`; interpreted without one).

The host stack: a guest call is a host call, so the thread that runs the core
needs a large stack (64 MB in `ps2n-host`). Guest code can make the host stack
grow without its own growing (a callee that jumps back into its caller). At
each event test reached from compiled code the provider checks the depth
against the budget the host gave it (`SetHostStackBudget`) and returns
`kUnwind` past it. `ps2n-host -stack-budget 0` does that at every event test;
the `ps2autotests/lockstep-no-stack/*` tests run that way.

## Is the code in memory the code that was compiled?

Asked block by block, when a block is formed and compiled code first asks
about it (`IdentifyBody`):

- The image holds a 64-bit hash for every *leader segment*: the words from
  one leader to the next, or to the end of the function. A generated
  program thus carries fingerprints of the game's code, not the code.
- The words in memory over the segments the block lies in are hashed and
  compared. Equal: compiled code runs the block. Different: the block is
  interpreted, and both its start and the words found in memory in the
  function's place are recorded for the recompiler (see "Variants").
- The answer is kept with the block. It stays true because of rule 12: the
  block's page is write-protected, a write there throws the block away, and
  the next time execution reaches the label a new block is formed and
  compared. A block in a page the core has given up protecting compares its
  own words every time it runs, and compiled code asks about such a block at
  every start of it.

So changed code is noticed at the next block start, as under PCSX2's
recompiler, and not before: a block that is running runs to its end.

When a compiled label finds no image for the block, `Block::told` can
remember that answer too. A repeat at the same address, image and compiled
function body in the same image epoch goes straight to `RunRecBlock`. Where
the dispatcher would enter that function at that label, it carries the
block out itself, counted as the label counts it, without the function
entered and left again (ADR 0094): a hint beside its table says where a
label last handed its block to the interpreter, and the block's `told`
decides, as at the label.
The interpreter still checks manually protected pages and counts every
execution. Replacing the modules changes the epoch. Replacing the block
discards its answer altogether. The `revisit` test calls a changed function
repeatedly, rewrites its delay slot again and restores the original words.

### Variants

A program that rewrites a function, or a patch applied to memory, puts other
code where a function was compiled. The first build of a program cannot know
it. Its runtime notices, interprets, and writes what it found to the capture
file (`ps2n-host -capture`). Given that file, the recompiler compiles that
code too.

What is written depends on whose function it was:

- **One of the BIOS's, or of an executable the program loaded itself**
  (below): the words over the function's own range (`[[code]]`). They are
  compiled (`ps2n-recomp compile --capture`) as a *variant* of the function:
  same range, same block leaders, its own hashes. At run time a block is run
  by whichever of them matches memory. Other compiled code always calls the
  function itself; when its label finds that a variant's code is in memory,
  the runtime runs the variant in its place.
- **One of the executable's own:** the code that is there now, as code the
  program loaded (next section). A game that loads a level over a part of its
  executable has other functions there, which begin and end elsewhere: cut at
  the executable's, its code came to variants that begin in the middle of a
  function, whose labels all ask the runtime, and to blocks that no one
  variant holds (docs/app-log.md, "Why known code still ran in the
  interpreter"). Captures written before ADR 0091 hold `[[code]]` for these
  functions too, and are compiled as they were, but for what an overlay of
  another capture holds.

`tests/programs/selfmod.s` is a program that rewrites its own function.
`programs/first-build/selfmod` checks that a build from the executable alone
reports exactly what `selfmod.capture.toml` holds; `programs/rebuilt/selfmod`
checks that the build with it interprets nothing of the program; and
`programs/earlier-capture/selfmod` checks the same of a build with a capture
as it was written before, and that its runtime reports the code as it is
written now.

### Code an executable runs outside its own

Code where no image has a function at all, or where memory holds other code
than the executable's:

- an overlay loaded into memory the executable does not fill, or over the
  executable's own code (Ratchet & Clank 2 loads each level's there);
- code a game loads from its data (Gran Turismo 3's and Jak and Daxter's are
  mostly so);
- code a program's libraries copy into kernel memory and install as system
  calls (the game and the test programs built with ps2sdk do, at `80075000`
  and `80076000`).

A run interprets it, and the capture file holds it as what it is: code that
was in memory together (`[[overlay]]`;
[ADR 0091](adr/0091-code-a-program-loads-is-compiled-as-what-was-in-memory-together.md)).

- From a block the interpreter carries out there, the runtime follows the
  code (`runtime/overlays.cpp`; by `core/include/ps2n/follow.h`, as the
  recompiler follows it after): through the instructions that come next,
  branches, jumps and calls, as memory holds it at that moment. It keeps the
  words of all of it, and where blocks of it ran. (An instruction in a delay
  slot may be where another branch goes. Then the code goes on from there, past
  where the branch it belongs to leaves; until ADR 0091 that was not followed,
  and a block that began there was interpreted each time.)
- What is followed ends at code another image holds and memory still has: the
  BIOS's files, an executable the program loaded itself, a function of the
  executable's whose every word is there. So nothing of the BIOS's, nor of
  the executable's as it was, ends up with it.
- A block met later goes with the overlay it was followed from for as long as
  memory holds that one's words there. Where memory holds others, it begins
  an overlay of its own, with what it leads to.

The recompiler puts together what several runs captured (`putTogether()`,
`recompiler/src/analysis.cpp`):

- Overlays with words at the same addresses, all of them the same, are one.
- Where at most one in 64 of the words two hold at the same addresses
  differs (`kChangedInPlaces`), they are the same code changed in places, by
  a game that writes into its code or as data beside it that was taken for
  code. The larger keeps its words; of the smaller, what is left is the code
  of the blocks that ran whose words are others.
- Any others are other code loaded at the same addresses, and each stays
  whole.
- What captures written before ADR 0091 hold of the same code goes with the
  overlay that has it: a `[[block]]` every word of which it holds, and a
  `[[code]]` it holds words of and none against (`codeInNoOverlay()`). That
  one stays, compiled as it was, for as long as a block began in it that no
  overlay is known to have: a level played again only in part is captured again
  only in part.

Given the captures, `ps2n-recomp compile --outside` makes images of their own,
with the executable's CRC, which the runtime uses with the executable's
([ADR 0057](adr/0057-code-run-outside-an-executable-every-version-compiled-picked-by-what-memory-holds.md)):

- **One for each overlay** (`<id>_overlay_1` and on), with several in one
  where they lie apart from each other. Its functions are its own: they begin
  where its code is called, and where a block of it ran that looks like a
  function's beginning and that nothing else of it goes on to.
- **What captures written before ADR 0091 hold,** each block as it ran
  (`[[block]]`), but for what an overlay holds:
  - The first (`<id>_outside`) holds a word at every address the blocks
    hold, put together where they adjoin, followed from where they ran as a
    BIOS image is. (Captures written before ADR 0057 held, where a function
    of it was in memory's place, the words over that function's whole range,
    `[[code]]`: they go into it as they always did, the first word captured
    at an address kept where two disagree.)
  - Each further one (`<id>_outside_2` and on) holds blocks that disagree
    with the first: other versions of code at the same addresses. Each block
    goes into the first of them it agrees with.

The first lists all the others (`ImageInfo::layers`). With `--outside-apart`,
as a game's folder has it, each image of 10,000 instructions or more is in a
file for each 64 KB of addresses in which one of its functions begins, in a
folder of their own (`<stem>/<stem>_at00140000.cpp`,
`<stem>/<stem>_overlay_1_at00140000.cpp`), its tables beside the folder
(`<stem>.cpp`, `<stem>_overlay_1.cpp`), and each smaller one in a file of its
own (`<stem>_2.cpp`, `<stem>_overlay_5.cpp`): what a session adds changes the
files of its addresses and the tables, and no other
([ADR 0074](adr/0074-after-a-session-only-what-it-met-is-compiled.md)). An
earlier PS2Native given the game's folder back takes nothing from that
folder. Without, all are in the one file.

The runtime puts all of them in use. When a label asks about a block, the
compiled code that holds its words is looked for (`Identify()`): in the
asker's own, where that is the BIOS's or an executable the program loaded
itself; among the images of such code that have a function on the block's
page; then in the executable's own code; then in an executable the program
loaded itself. The executable comes first of those two because both may have
the same words in a place, where memory holds either: the start of their C
runtime, in Jak II and the movie player it loads, which the runtime puts in
use there (below). Run by the other's code, the block went on to a label of
the other's, which found its own code not in memory, and the program's next
block was interpreted (`tests/programs/samestart.s`).

- Of several images of such code that hold the same block, as two levels do
  what is the same in both, the one that was found to be in memory last runs
  it: the one that last held a block of which another held other code
  (`Outside::standing`). So what runs stays in one image, whose calls and
  jumps to its own functions are direct ones.
- The block's record keeps which image that is. A label of another image
  passes the block on to it, as to a variant, and the dispatcher enters it
  there from then on.
- Where none holds it, the block is interpreted and captured.

So a game that loads other code into memory it ran code from before runs
compiled any it met before, and a session that meets nothing new captures
nothing.

**What was captured as single blocks is captured again.** A block that two
levels have in common went into the first image alone, and the blocks around
it, where they differ, into another. A loop of such blocks is passed on from
one image to the other at every turn, from inside the turn before: in Ratchet &
Clank 2's second level, 236 million times in 57,000 frames. Nothing but what
was in memory with a block says which image it belongs in, and a capture of
blocks does not hold that. So a block that only an image of blocks holds, or
only a version of the executable's function, runs compiled and is captured all
the same, as if nothing held it (`ImageInfo::settings`, `kTogether`, tells the
images of overlays apart). It is not counted as new code: the menu over the
game offers nothing for it, and a compile there leaves out an overlay of which
nothing is new (`Overlay::is_new`), so that no one waits for it. After the next
compile outside the game an overlay holds it, and the block is gone: one session
and one compile bring a game's folder over, but for the code the next paragraph
is about.

**Code that begins as other code at its address did.** A game may load code
into a place where it ran other code before that begins with the same words,
as Jak II and Jak 3 do with the code each file they load runs once, in one
place in memory, and with versions of a function at one address that differ in
the symbols they name. Blocks there are cut short where blocks of the code before
began (`kCutShort`), often to a word or two, and a block whose words are the
same as before keeps its record, as PCSX2's does, or runs in the other version's
compiled code. A run notes such code from the first block whose words differ,
and what it shares with the other version at its start is not captured with it.
Compiled so, the next session runs most of it compiled; some of it is noted
again, from further up, and the compile after holds it. In Jak II and
Jak 3, 26 to 28 pieces were noted so in each session after the first compile,
none of Jak II's and one or two of Jak 3's after the second, none after the
third, each time for 0.00% of the EE's cycles (docs/app-log.md, "What a folder
made before goes through").

The build does this for a program built with a capture (the game, and a
test program with a capture file beside it; `ps2n_add_image ... CAPTURE`).
`tests/programs/overlay.s` copies two routines in turns to the same address
outside its executable, and `tests/programs/levels.s` loads two levels' code
in turns over functions of its own (`programs/first-build/overlay`,
`programs/rebuilt/overlay`, and the same for `levels`;
`programs/earlier-capture/overlay`, the build with a capture that holds
`[[block]]`s, which interprets nothing and reports the code as a first
build's run does).

### Executables a program loads itself

A game can be several executables: the one the console boots, and others it
loads and starts itself, without the BIOS's loader (Agent Under Fire loads
its films, its missions and its driving missions so, through the IOP's
`SifLoadElf`, over the same addresses; ADR 0026). The core sees only the
first: its CRC stays the boot executable's, so the runtime cannot choose the
others' code by it, and captured blocks would hold only what a run met of
them.

Each is compiled as an image of its own instead (`ps2n-recomp compile
--loaded-by <boot executable>`, `ImageInfo::kImageLoaded`, tied to the boot
executable by its CRC; `build.ps1 -GameMore`), and the runtime tells from
memory which of them is loaded. When the executable reaches its entry point
it takes note of them; whenever a block is formed (`AdoptLoaded`, from
`FormRecBlock`, and from `dispatch()` before a block it has not formed yet),
if none of them in use has its code in memory there and one of the others
has (the words of the segment the address is in, by the fingerprints
compiled code is checked by), that one is put in use and any other over the
same addresses taken out, its compiled frames left. A block is still
compared with memory before compiled code runs it; choosing the image only
decides whose code is compared. What a run interprets in such an executable,
and code found in place of one of its functions, goes into the capture file
under that executable's CRC (`[[program]]`, `program =`), and the next build
compiles it into that executable's image. `tests/programs/loader.s` loads two
programs of its own over the same addresses, as the game does
(`programs/loaded/loader`).

### Images compiled again while the machine runs

A game's folder may compile, at the menu over the game, what the session has
met, and load the modules while the game waits (ADR 0082). The new modules
hold the same images compiled again with more code in them. Nothing of the
machine changes, so nothing of the record changes either: the blocks PCSX2
would have formed stay as they were formed, whatever runs them from then on.
What changes is only which code carries a block out.

- **The EE** (`ee::ReplaceImagesInUse`, after `SetImages` with the new list): in
  the place of each image in use, the image of the new list chosen as before:
  the BIOS's by the ROM's CRC, the executable's, the code it ran outside it and
  its layers by the CRC of those in use, an executable it loaded itself that was
  in use by its own CRC. The caches of what compiled code may enter are emptied
  (`FlushCache`), the records of blocks whose words compiled code of the images
  replaced compared itself are freed, and the frames of that code are left at
  the event test that follows (`s_unwind_requested`), as when another executable
  starts. A block's `body`, decided against an image no longer in use, is decided
  again when compiled code next asks about it. The block starts interpreted in
  the images replaced, and the functions of theirs that ran, are carried to the
  new images, so that the session's capture and its order of functions are what
  they would have been.
- **The vector units** (`vu::SetImages`): every plan met takes the compiled
  function there is now for its key, and every block of every program the
  record holds its plan's, VU1's thread having first done what it was given.
  Only the interpreter counts a plan's runs, so the capture still has every plan
  that ran interpreted.
- **The IOP** (`iop::SetImages`): every shape met takes its compiled function,
  and so does every block the record holds. A shape that ran interpreted before
  is marked so (`ShapeRecord::interpreted`), for the capture.

The modules in use before stay loaded until the program ends: a compiled frame
of theirs may be on the stack below the event test, and blocks may still point
into their tables. `-swap-modules <frame> <folder>` does it at a frame, for
checks: a session run so is the session at every fingerprint.

### Images added while the machine runs

What a game meets for the first time is compiled while it is played, by the
game's folder, into modules of that code alone (ADR 0102, ADR 0103). Their
images are put in use beside those there are. Nothing in use is replaced, no
frame of compiled code is left, and nothing of the machine or of the record
changes: the blocks PCSX2 would have formed stay as they were formed, and from
then on compiled code carries out those it was made from.

- **What the runtime gives first: what the EE's interpreter spends its time
  in** (`ee::TakeHot`; ADR 0103). Nine tenths of what it carries out of a
  level's code is a twentieth of that code, known a second after the code
  begins to run, and compiled in a second or two where all of it takes half a
  minute or minutes.
  - **The count:** each block has the instructions of it the interpreter
    carried out since the counts last began anew (`Block::hot_ran`, counted in
    `CountRecSteps`; `MarkHot` begins them anew by a number the blocks are held
    to, `hot_epoch`, so that no block is looked at for it). One that comes to
    its own instructions `kHotRuns` times over is listed, if no compiled code
    was made from it (`blocks::kNewCode`, told where `overlays::Met` and
    `MetAlone` are) and it was not given before (`kGivenHot`). So a taking
    looks at the hundreds of blocks listed, and not at the tens of thousands a
    level's code is.
  - **The choice** (`ps2n/hot_blocks.h`): the blocks listed are filed under the
    power of two each one's count is below, and the highest powers taken until
    they hold the part asked for of all the interpreter carried out since, as
    far as so many instructions go. No order among them is made. Nothing is
    given where they come to less than a part of the EE's cycles since.
  - **What is given** is an overlay of those blocks alone, each from its start
    to its end, with their words as memory holds them at that moment
    (`overlays::OfBlocks`). The recompiler compiles it as any overlay of which
    only some words are known; where its code leaves those words, compiled
    code leaves for the dispatcher. Its image is one of blocks compiled by
    themselves (`ee::AddImages`' `partial`). All of the code such blocks are
    of is compiled after them, and its image takes them over (below), but for
    the few blocks a level goes on to meet once its code is compiled, taken
    by a lesser measure while no compile of all the code runs or is owed
    (docs/development.md; ADR 0104): those stay in their image of blocks,
    each entered through the dispatcher.
  - **With each block, the one compiled code needs right after it.** A block
    that was cut short where another began, or that ends with a load compiled
    code does not expect to end one, runs compiled only where its image has a
    place to go on at (`CompiledCodeCanRun`): given alone it would be asked
    about at every run and interpreted all the same, and never given again.
    So the block that begins there is given with it, and so on for as many as
    follow one another so (`WithWhatFollows`, `PlacesAfter`); one whose next
    is not formed yet is left for the compile of all its code.
  - A block is given once. Where one begins at its address again and again
    (a program that writes its code anew), eight times, counted in a place
    its address comes to (`s_hot_times`); those counts are halved for every
    eight minutes of play that passed (2^37 of the EE's cycles,
    `AgeHotTimes`), so that a session of hours whose levels load at the same
    addresses goes on having its hot code compiled first, and begin anew
    where the machine does. So code written anew and run hot without end is
    given eight times and then four times in every eight minutes, each a
    compile of a few blocks and a module that stays (ADR 0104). One that
    would not be given takes no part in the choice: where it begins given
    eight times, one cut short whose next is not formed (`FollowersFormed`),
    or one that cannot be compiled by itself at all (`blocks::kNotAlone`):
    memory gave no plain word of it when the overlay was made, or a block it
    needs a place in after it is such a one. The overlay is made of the
    others.
    Where its compile fails or is stopped it is for the next taking again
    (`GiveBackHot`). The blocks' own counts begin anew at every taking, so
    what is left shows from there; and where the machine was begun anew
    since.
- **And what it gives for the compile of all of it,** between two frames, and
  only what it did not give before:
  - **The code the program loaded that nothing was compiled from**
    (`ee::overlays::TakeNew`), kept as for the session's capture (`[[overlay]]`):
    the words met since, and whole every block that began there since, so that
    what is compiled of this alone can run each. Only the pages with words
    since are looked at: a session of hours asks as little as its first minute.
    They are given as pages, each with which of its words are wanted
    (`overlays::Taken`), and made into runs of words on the thread that writes
    them down (`ToOverlay`): the CPU thread copies and marks, and no more.
  - **The blocks of the executable's own code that begin where its compiled
    code cannot be entered** (`overlays::MetAlone`, told by `RecordMissing` the
    first time each is noted): each by itself, and nothing it leads to, which is
    compiled.
  - **The plans of micro code that ran interpreted** (`vu::TakeNew`), with the
    compile that comes first. VU1's records are the thread's that carries VU1
    out, PCSX2's VU thread where the game has one, which is at work for most
    of a frame, and for all of it on a computer that is behind. So nothing
    waits for it: each thread lists a plan's record as it makes it (`s_made`,
    `NoteMade`, under a lock taken once to a plan), and the CPU thread asks
    that list, of whose records it reads what never changes once made (the
    steps, where the plan was first met and its pairs then) and whether the
    plan has run at all (`PlanRecord::runs`, which the other thread alone
    counts).
  - **The shapes of the IOP's blocks formed since that have no compiled
    function** (`iop::TakeNew`): a shape is formed with a block that is about
    to run. Only those formed since are looked at (`NoteShape`).

  What was given for a compile that then failed or was stopped is given back
  (`overlays::GiveBack`, and the `back` of the other two): its words count as
  not given, its blocks as begun anew, its plans and shapes as not taken, so
  that the next asking gives them again with what was met since. A compile at
  the menu compiles all the run met: once its modules are in place, all of it
  counts as given (`PutModulesInPlace`).

  The session's own capture is not touched by it: it has all the session met,
  for the compile after the session, the same words, plans and blocks as
  without. One thing differs: a block that first runs when its code is already
  in use compiled is not met as new, and where it begins is then not listed
  among its overlay's block starts. The recompiler finds that place from the
  others, as the compile beside the game did, or the block could not have run
  compiled; what the folder generates from the capture is the same code
  (Gran Turismo 3's first session: 18 block starts fewer, and the same C++ in
  every file; Ratchet & Clank 2's recorded session at the console's pace:
  3,241 of 22,043 fewer, and the same C++ but for the comment over five
  functions that says where each was found).
- **The EE** (`ee::AddImages`): images of code the program ran outside its
  executable (`kImageOutside`) and their layers. One made for the executable in
  memory (its CRC) is put in use at once beside the others; one made for another
  when that one reaches its entry point (`SelectImage`). The caches of what
  compiled code may enter are emptied (`FlushCache`). A block that was nobody's
  (`kBodyNone`) is looked at again when compiled code next asks about it: each
  block keeps how many additions there had been when its `body` was decided
  (`Block::looked`). Of two images that hold a block, the one whose code memory
  holds is chosen as before (`Identify`). An image so added is no part of the
  order of functions a session writes (`MarkRan`): it is in none of the modules
  that order is for. **An image of all the code met takes the place of those of
  blocks compiled by themselves:** it is put ahead of the others on its pages
  (`AddOutside`: the first of the images added that is looked at where the
  function to enter is looked for, after the block's own image and those the
  host gave at first; and the code last found in memory where `Identify`
  chooses), and every block that was given by itself and is run by an image of
  such blocks is decided anew where it is next asked about (`s_hot_given`; a
  block leaves that list once an image that is not one of blocks compiled by
  themselves has it; one that a label asked about before its image of blocks
  came, and that was nobody's then, stays listed), so that what runs of that
  code is in one image, as it was in memory together. The image is chosen by
  the words it holds, not by whether it can carry the block out
  (`CompiledCodeCanRun`): a block cut short where code given at an earlier
  taking begins is taken by the image of all the code that has its words and
  no place after them, and is interpreted from then on. Left so: in the 45 s
  after Ratchet & Clank 2's first level is compiled that is 26 blocks and
  20,048 instructions of 26.7 million interpreted (ADR 0104).
  Nor has it a record of the block starts it lacks
  (`InUse::added`): where a block had to be interpreted is noted of the other
  images (`RecordMissing`), as before it came, so that what the run counts as
  new code (`Stats::new_code`) does not depend on what was added; of that
  count, `Stats::new_code_left` is what such a compile is never given.
  A session may be given hundreds of such images, one to three a compile,
  and what the provider asks often of the images in use is kept from growing
  with them: the function to enter at an address not in the cache is looked
  for, among
  the added ones, by the page (`s_outside_on_page`, as `Identify` finds
  them), in those with a function there alone; whether an image is in use
  is remembered by where it was found the last time (`InUseImage`), which
  compiled code asks whenever it asks about a block; and what is asked of
  executables' images alone (`HeldByLoaded`, `LoadedAt`) passes them over.
  What does grow with them: an image of blocks compiled by themselves has a
  few blocks on many pages, is on each of those pages' lists and never
  leaves them; every module put in use empties the cache of what may be
  entered; and an address that no image has a function at walks its page's
  list, as `Identify` does. In an hour of Jak 3 nothing of it showed; in
  Ratchet & Clank 2's session of 67 minutes the takings and the puttings in
  use stayed as short as at its start (ADR 0103, "Measured", has what the
  CPU thread did in its last level, which is not settled).
- **The vector units** (`vu::AddImages`): each plan met that had no compiled
  function takes the one given for its key, and the blocks of those plans, in
  every program the record holds, theirs: each plan lists the blocks that have
  it (`PlanRecord::blocks`, `ListWithPlan`), so that only those are touched.
  Only the interpreter counts a plan's runs, so the capture still has every
  plan that ran interpreted. VU0's take theirs at once, on the CPU thread.
  VU1's are left for the thread that carries VU1 out (`s_brought`), which takes
  them where a run of VU1 next begins (`TakeBrought`, from `Provider::Execute`,
  which asks one flag for it, `s_any_brought`, and nothing of VU0's runs):
  VU1's records, its blocks and the compiled functions it knows are that
  thread's while the machine runs, and the CPU thread waits for nothing.
- **The IOP** (`iop::AddImages`): the same for the shapes and their blocks, the
  runs interpreted until then kept (`ShapeRecord::interpreted`), for the capture.

A compile at the menu afterwards (`ee::ReplaceImagesInUse`) leaves the images
added out of use: the modules that take the place of those in use were compiled
from all the session met. The modules added stay loaded until the program ends,
as those replaced do.

`-add-images-event <n>` does it for checks without a compile: the images of
those three kinds are withheld when the machine is set up, their code
interpreted, and put in use while the program runs; the IOP's at the run's
event test `n`, the others each at the first event test after code of its kind
ran interpreted, so that a short program's is put in use while the program uses
it. The `images-added` tests hold such a run to the run with all of it from the
start, at every event test.

## What is not compiled, and how it shows

Nothing is interpreted or delegated silently. `ps2n-host` prints after a run:

- how many instructions the interpreter ran, and how many of them inside the
  executable's code range (should be zero once the image is complete);
- how many were *delegated*: carried out by PCSX2's interpreter function for
  the instruction because PS2Native has no semantics of its own for it yet.
  Compiled code delegates the same instructions; the recompiler reports how
  many it emitted;
- the block starts inside the code range that had to be interpreted
  ("missing entries"), written to a file with `-capture <file>`. Giving that
  file to `ps2n-recomp compile --capture` makes them block leaders in the
  next build. The same file holds the program's code that ran outside its
  executable ("Code an executable runs outside its own");
- what of the BIOS was interpreted, by where its blocks begin (the ROM, the
  kernel's file, the rest of kernel memory, the idle thread's file, the
  program loader's file, the rest of low memory), at boot and after the
  executable's entry point; the BIOS's images in use; the instructions in
  blocks counted double; and the BIOS's files the EE runs from RAM compared
  with the ROM's, word for word, at the entry point and at the end.
  `-bios-capture <file>` writes the BIOS's block starts the interpreter
  carried out, for `ps2n-recomp bios --capture` (the test driver writes one
  for every run with compiled code);
- what became of the record of blocks: how many were formed, thrown away,
  found changed; the `FlushCache` calls not made; and the things listed
  under "What is not reproduced" that the run met.

PS2Native's own semantics so far: integer arithmetic and logic, shifts,
multiply and divide, HI/LO, the shift-amount register, loads and stores of
general registers ([ops_int.h](../runtime/include/ps2n/ops_int.h)); the FPU
([ops_fpu.h](../runtime/include/ps2n/ops_fpu.h), and for PCSX2's clamping
mode Full [ops_fpu_full.h](../runtime/include/ps2n/ops_fpu_full.h)); the
multimedia instructions
([ops_mmi.h](../runtime/include/ps2n/ops_mmi.h)); of COP0, the transfers of
its registers and of the performance counters, `DI`, and `SYNC`, `PREF` and
`CACHE` ([ops_cop0.h](../runtime/include/ps2n/ops_cop0.h)); of COP2, the
transfers between VU0's registers and the EE's registers or memory
([ops_cop2.h](../runtime/include/ps2n/ops_cop2.h)) and the VU0 instructions
([ops_vu0.h](../runtime/include/ps2n/ops_vu0.h)). Delegated: the rest of
COP0 (the TLB instructions, `ERET`, `EI`), and `VCALLMS` and `VCALLMSR`,
which start a micro program on VU0 and for which PCSX2's recompiler calls
the same function of the core.

Which behavior a function reproduces is stated at the top of its header. The
rule ([ADR 0005](adr/0005-never-further-from-the-console-than-pcsx2.md)):
PCSX2's recompiler, which games are tested against; the console where a
recording shows the recompiler wrong and PCSX2's interpreter right, or where
the recompiler has no single behavior; never a behavior that neither has.
`ps2n-host -selftest` compares every function with both PCSX2
implementations on random and boundary operands (and the FPU's additions
with the recompiler on every difference of their operands' exponents, which
random operands seldom reach), and lists what it deliberately does not
compare, with the reason in `host/selftest.cpp`. The
`ps2autotests/never-further/*` tests hold the outputs of whole programs to
the same rule, line by line against stock PCSX2 and the console.

A corrected instruction can cost a program its match with the console, when
the old behavior was hiding a mistake elsewhere. That happened with `CTC2`
(proof-of-concept log, increment 5). Find out which before choosing: the
rule decides the instruction, not the number of programs that match.

To add a family: write `ops_<family>.h`; put its rows in a table of their
own (`core/include/ps2n/r5900_sem_*.inc`) and include that in `ExecuteOwn()`
(`runtime/ee_provider.cpp`), in `semanticCall()`
(`recompiler/src/codegen.cpp`) and in `kOwnOps` (`host/selftest.cpp`); give
the self-test the state the family touches (`State` in `host/selftest.cpp`);
run the self-test and explain every difference before excluding it; then
plant bugs to see that it reports them. A deep run:
`cmake -DSELFTEST=1 -DSELFTEST_TRIALS=20000 -DSECONDS=900 ... -P tests/guest_test.cmake`.

The FPU functions compute under the host's FP control register as PCSX2 sets
it for the EE (rounding toward zero, denormals as zero). The C++ compiler
knows nothing about that, so every operand passes through `fpu::opaque()`,
which hides the value and fixes the point of computation. Do not remove it.

**PCSX2's clamping mode Full** (ADR 0069) has a second FPU recompiler
(`x86/iFPUd.cpp`), whose operands are copies, converted to doubles that hold
the EE's whole range, and whose results set FCR31's overflow and underflow
flags and the accumulator's own (`fpuRegs.ACCflag`).
[ops_fpu_full.h](../runtime/include/ps2n/ops_fpu_full.h) follows it, the
functions that end in `Exact` operation for operation. Each instruction that
computes (but RSQRT.S, whose root stays a double) does so in single
precision first and keeps that where it is what the doubles would give,
which its result's exponent shows (2 to 253): the doubles hold sums and
products of floats exactly, and rounding a quotient or a root twice comes to
rounding it once. Of what is left, handed over out of line, zero from a
factor of zero or from equal numbers is answered at once (the functions that
end in `Elsewhere`), and the rest by the `Exact` ones. The header says why
each is the same; the self-test holds each to PCSX2's recompiler, in every
rounding mode and at the borders of the range, and to the `Exact` function
on many more operands. A game's compile makes its code for the mode it is
played in (`ps2n-recomp --fpu-full`: a game's folder has it in `make.txt`,
from the game's own settings and PCSX2's GameDB over them); what is not
changed by it (the conversions, the moves, the transfers, the loads and
stores) is the other modes'.

**VU0's clamp mode** is what microVU reads when it compiles a VU0
instruction, and builds into its code; PS2Native's
([ops_vu0.h](../runtime/include/ps2n/ops_vu0.h)) read it as they run, at each
addition, multiplication, division and square root. A game's compile makes its code for the
mode the game is played in (ADR 0097; `ps2n-recomp --vu0-clamp`: a game's
folder has it in `make.txt`, from the game's own settings and PCSX2's GameDB
over them), which has the mode as a constant (`PS2N_VU0_CLAMP`). The header's functions are then in a
namespace of the mode's own, inline, so that one program can hold code made
for several modes beside the runtime's own, which reads the mode, without any
of them being taken for another; the seven functions of the runtime's it
calls are declared outside it. A block of such code that holds a VU0
instruction runs compiled only where the machine is in that mode
(`ImageInfo::settings`, `kVu0ClampFixed`); elsewhere the interpreter carries
it out, and the host says how often.

## Comparing two runs

**The same machine.** Two runs can only be the same run if they start from
the same machine. The console's clock is read by the IOP's modules, so the
host sets it itself when the machine starts: every run that is not played
in a window at one fixed time (`ps2n-host -clock fixed`, the default:
2020-03-04, midnight, the time PCSX2 gives its input recordings), and
someone playing at this computer's time of day (`-clock host`, the default
with `-window`), which the session writes down. The memory cards and the
console's NVRAM are part of the machine too: a run without a window has no
memory card unless it is given copies (`-memcards`), and a fresh NVRAM
unless the test driver is given one to copy (`NVRAM_FROM`). Given copies,
it has a card in both slots, as a window always has: where a session began
without one, the core made a new one when the machine started, and a run of
it again gets a new one the same way.

**With stock PCSX2: sync points.** The core lets the IOP catch up with the
EE from its event test, and that moment exists whatever runs the EE.
`ps2n-host -sync <file>` writes one line for each (a *sync point*): the EE's
PC and cycle count, how far the IOP is let run, the IOP's cycle count and
its PC, and hashes of the EE's general, FPU, COP0 and VU0 registers, of
VU1's (since G11, ADR 0022; VU1 runs on the CPU thread between the EE's
blocks, so it is never in the middle of an instruction there) and of the
IOP's general registers and its COP0's (since G12, ADR 0023; the IOP is
between two of its blocks there, whatever runs it). (Registers of the machine only: not
the variables PCSX2's interpreter functions keep beside them, such as the
VU interpreter's pending result of a division, which a run that goes
through those functions has and a run on PCSX2's recompilers has not.) It
works under every configuration,
stock PCSX2's recompiler included (the host wraps the core's IOP provider;
PCSX2 is not touched). `-sync-against <file>` compares a run with an earlier
run's file as it goes and reports the first sync point where place or time
differ and the first where registers differ; `-sync-detail <n>` writes the
registers from sync point `n` on.

Two runs with the same record took the same path through the program at the
same cycle counts, and let every device see the same times. That is the
test of the section above: the `*/same-as-stock/*` tests run every test
program under stock PCSX2 and then compiled, and require the records to be
equal. The programs whose records differ are listed, each with its cause, in
`tests/same-as-stock-known-differences.cmake`.

A game runs long enough to meet an instruction where the console is
followed on purpose, and from there a register differs for good. So for a
game (`game.ps1 -Config same-as-stock`) place and time must be the same at
every sync point, and so must the pictures and the state of the sound
hardware at the frames looked at; the registers are reported kind
by kind (general, FPU, COP0, VU0, VU1, the IOP's): at how many sync points each differed and
where first, so that one kind that differs for a known reason does not hide
the others.

**Compiled against interpreted: event tests.** Both carry out the same
blocks, so event tests happen at the same instructions and cycle counts.
The provider folds the registers at every event test into a fingerprint of
the run (the EE's, the FPU's, COP0's and VU0's, and since G12 the IOP's
PC, cycle count, general registers and COP0 registers):

- `ps2n-host -trace <file>` writes one line per event test: number, PC,
  cycle count, fingerprint so far. `-trace-detail <n>` adds the registers
  from event test `n` on.
- `ps2n-host -trace-against <file>` compares a run with an earlier run's
  file as it goes, and stops at the first event test that differs.

The `*/lockstep/*` tests run every test program interpreted and then compiled
this way. When one fails, the event test number it reports is where to look:
rerun both with `-trace-detail` a little before it and compare the registers.

**What a program prints and shows.** `ps2n-host -times <file>` (the test
driver's `TIMES=1`) writes every line the program prints with the number of
frames shown and the EE's cycle count at that moment. For a program that
draws, `-frame-every <n>` fingerprints the frame on display every `n` frames
(and with `-frame` saves each), and `-pad <file>` gives the controller in
port 1 scripted input that changes only at frame boundaries, so that two
runs get it at the same moments. Two runs that show the same fingerprints at
the same frame numbers drew the same pictures at the same times.

**What a program sounds like.** At the same frames, and always at the last
one, the host fingerprints the sound hardware: the SPU2's registers and its
memory. That memory holds the samples the program gave it, the working
memory of its reverberation, and the last 512 samples of everything it
mixed, which its mixer writes there as the console's does. The SPU2 runs on
the CPU thread in the IOP's time, whether a sound device is open or not, so
two runs that are at the same place at the same time and made the same
sound print the same fingerprints. The `*/same-as-stock/*` tests and
`game.ps1 -Config same-as-stock` hold the compiled run to the stock run in
this too.

**A session played in a window, run again.** What someone plays cannot be
compared as it is played: its input and its time are live. So a session
writes down what it takes to run it again (`ps2n-host -record`,
`host/session_record.h`): the controller in port 1 frame by frame, as
PCSX2's input recording keeps it (eighteen bytes: the buttons, both sticks,
the pressure of each button that has one), the clock it started at, the
game's patches it was played with and the EE cycle rate it was given, if
any, and every 50 frames a fingerprint of the EE's and the IOP's registers;
`game.ps1 -Play` puts the memory cards and the NVRAM it began with beside
that. (The overclock a patch's note asks for is not written down as a rate:
the note set it when the game's executable started, and the patches,
applied again, set it again then; a rate given to a run is set from the
machine's start.) The core takes input in at a frame boundary and the game reads it
during the frame that follows, so a run given the same bytes at the same
boundaries (`ps2n-host -input`, by PCSX2's own `PadData`) is the same
machine with the same input: `game.ps1 -Replay <session>` runs it in any
configuration, a comparison with the stock run included, and each run says
whether it is the session at every fingerprint. It need not be the session
as it was seen, where a renderer's picture can reach the program (a game
that reads the GS's memory back): the replay draws with the software
renderer, the session with a hardware one. Its two sides are the same run
all the same.

## A program too large for one file, and more code than its executable shows

A game's executable is a million instructions. `ps2n-recomp compile --parts
<n>` spreads its functions over `n` files of about equal size, in address
order, with a header that declares them; the main file then holds only the
tables. In one file the functions are local to it; over several they are
not, and a call from one part into another is the same call.

The analysis does not find every place a block can begin: a function reached
only through a pointer it cannot see is not known to be one. The run
reports each such address the first time it has to interpret from it
(`-capture`), `ps2n-recomp capture` puts the reports of several runs into
one file, and the next build makes those addresses entries. The game log has
the numbers.

## The recompiler's analysis

`recompiler/src/analysis.cpp`. Function starts come from symbols, the entry
point, `jal` targets, code addresses found in data or built by `lui`/`addiu`
pairs, and a prologue heuristic; code no function claims becomes functions of
its own. **Function boundaries only affect speed**: a wrong one turns a jump
into a call between two C++ functions, or makes a function run on into the
next.

What has to be right is the set of block leaders: a function's start; every
branch or jump target; the instruction after a branch's or jump's delay slot;
the instruction after a system instruction; code addresses found in data
(switch tables); every 4 KB page boundary inside a function; the instruction
after a load that may read an EE timer register through a constant address;
and entries captured from an earlier run. Padding after a jump or return is
skipped. An address that is none of these and is still jumped to at run time
is interpreted and reported; a block that the record cuts short at an
address that is none of these is interpreted too.

The BIOS's files, and code captured outside an executable, have no sections
or symbols, and data lies among their code: the kernel's variables at
`800010C0` come right after one of its functions. Swept as an executable's
code is, that data
would end up inside functions, under the fingerprints the runtime compares
with memory, and every block there would be interpreted once the kernel had
written to it. Their code is followed instead (`Options::followCode`): from
where execution is known to enter it (the reset vector, the kernel's
exception vectors, the entries of the idle thread and the program loader,
where a run's block began) through every branch, jump and call, and every
jump through a register the instructions just before make a constant.
Functions are the runs of instructions reached, cut where one is entered.
Nothing is taken for code on a guess, so what is reached only through a
table (most of the kernel's handlers) is found by runs, as a pointer a game
calls through is.

`ps2n-recomp info <elf>` reports what the analysis makes of a program,
`ps2n-recomp bios-info <BIOS image>` what it makes of a BIOS, and
`ps2n-recomp disasm <file> --at <address> [--count n] [--base address]`
disassembles any part of an executable or of a raw image such as a BIOS,
with each instruction's count.

## The vector units' micro programs

The micro programs VU0 and VU1 run are run by a provider of the core's
(`CpuVU0`, `CpuVU1`): PCSX2's VU recompiler (microVU) as it ships, or
PS2Native's VU provider (`runtime/vu_interp.h`), which the host puts in its
place in PS2Native's configurations (`ps2n-host -vu-ps2n`; step G11,
ADR 0022). PS2Native's provider carries a block of micro code out by code
compiled ahead of time where the host has it, and by its interpreter
elsewhere; what it had to interpret it reports and writes down for the next
build, as the EE's provider does. The definitions are in code:
[core/include/ps2n/vu_mvu.h](../core/include/ps2n/vu_mvu.h) (microVU's
analysis of a block), [core/include/ps2n/vu_plan.h](../core/include/ps2n/vu_plan.h)
and [vu_steps.inc](../core/include/ps2n/vu_steps.inc) (what a block does, as
a list of steps), [runtime/include/ps2n/vu_ops.h](../runtime/include/ps2n/vu_ops.h)
(the steps' semantics), [runtime/include/ps2n/vu_recomp.h](../runtime/include/ps2n/vu_recomp.h)
(the contract compiled micro code is written against),
[runtime/vu_interp.cpp](../runtime/vu_interp.cpp) (the record of programs and
blocks, the planner, the interpreter) and
[recompiler/src/vu_codegen.cpp](../recompiler/src/vu_codegen.cpp) (what is
generated).

**It follows microVU, not the console** (ADR 0005), in its results and in
its time (ADR 0011): VU1's progress and its writes into its memory reach
the EE through the GIF, the VIF and the VU's registers, so a different
count of cycles would part the run from the stock run. microVU decides
everything but the values in a first pass over each block, from the state
of the pipeline the block is entered with (`vu_mvu.h`, its port, without
PCSX2); the block is carried out with that and with microVU's host
instructions in the same order on the same operands, under the VU's
floating-point control register.

**What microVU compiled before matters.** A block microVU has compiled is
used again for an entry state that matches eight bytes of the 96 of its
own, without the stalls still pending on VF and VI registers, unless the
state asks for an exact match: the stalls a block runs with are those of
the state it was first compiled for. microVU knows a program by where it
starts and by what micro memory held where it compiled from, compares
those ranges again after each write into micro memory, and compiles a new
program when none matches. The provider keeps the same record, in the
same order (both sides of a conditional branch when the branch is
compiled, an indirect jump's target when it is taken, through a cache of
jumps like microVU's), so that it runs each block with the stalls microVU
runs it with. Over the game's first 4,200 frames it records the same
programs as microVU, line for line with what microVU writes to the core's
log. The record is made as the game runs, from what micro memory holds: it
is which block comes after which, and how many cycles each takes. It holds
no code.

**A block's plan.** What microVU's second pass decides when it compiles a
block (which host instructions, on which operands, in which order, with
which registers of its allocation) the provider works out once, when the
block enters the record, and keeps as a list of *steps* (`vu_plan.h`; the
steps are listed in `vu_steps.inc`). A step is one small operation with up
to five numbers for operands: a VI register taken into a host register, a
multiply-and-add of given registers with a given clamp and flag update, an
address worked out, a store. The last step, `Leave`, says how the block
ends: the program's end, a branch, a conditional branch, an indirect jump,
and what microVU's code does there to the flags' instances and to P and Q
for the next block. A plan says nothing of where the block is: an address
in it (the link of a `BAL`, the target of a branch) is a distance
from the block's first pair, and an immediate is in the step, but for the
ones microVU reads from micro memory as its code runs (the I-bit game fix),
which a step reads there by the pair's place in the block. What is not in
the plan is the record's: the blocks after it, and its cycles. So the same
code has the same plan wherever it is written and whatever program it is
part of: over the level run, the 42,173 blocks of VU1's 6,088 programs
have 589 plans between them.

**Steps on an accessor.** Each step is a function (`vu_ops.h`), written
once, on an *accessor* that says where the VU's registers are. The
interpreter runs a plan step by step on the machine's own registers
(`step::Mem`). Compiled code calls the same functions on locals
(`step::Locals`, `vu_recomp.h`), so the two cannot differ in what a step
does, only in where it keeps the registers meanwhile.

The interpreter has a form of each plan of its own (ADR 0080; `IStep` in
`runtime/vu_interp.cpp`), made with the plan and never written down or
compared:
- for each step, a function that carries the step's own function out with the
  step's operands and goes on to the next step's itself;
- for an upper instruction's step in the clamp modes None and Normal, such a
  function made for its kind, its second operand and whether it writes ACC,
  sets flags and writes all four components; and for one of VU1's that writes
  x, y and z and updates no flag, the commonest kind of VU1's steps in
  Killzone's first fight, one made for that, the components it writes
  constant (ADR 0095);
- for two steps that always come one after the other (VI registers loaded
  where a block begins, an address and the quadword loaded or stored there, a
  branch's comparison), one function for both.

The same step functions run in the same order on the same data either way.
The loop over the steps stays as the reference (`ps2n-host -interpreters
reference`).

**Compiled blocks.** `ps2n-recomp vu` writes one C++ function for each plan
of a capture (below): the plan's steps in order, each a call of the step's
function with its operands as constants. The function takes the VU's
registers into locals when it begins and puts back the ones a step wrote
when it ends; which those are is in the code, so the compiler drops the
loads of registers the block never reads and nothing is counted as it
runs. That is sound because nothing else looks at a VU's registers while
one of its blocks runs: a block runs from its first pair to its last on
the CPU thread, and what it calls out to (the GIF transfer of an XGKICK)
reads data memory, which the steps write at once. A function is named by
its plan's *key*, a 128-bit fingerprint of the VU and the steps
(`planKey`). The host's registry lists the images of compiled micro code
it was linked with (`ps2n_vu_images`), and the provider gives every block
whose plan's key one of them has that function. Compiled micro code is so
found by what a block does, not by where it is or what it was compiled
from: the plan is made from what micro memory holds when the block enters
the record, so there is no question here whether memory still holds the
code that was compiled.

**Blocks go on to each other**, as microVU's blocks jump to each other. A
block's function is given the block's entry in the record (`Link`: its
cycles, its address, the blocks after it). At its end it reorders the
flags' instances and swaps P and Q as its plan says, puts its registers
back, takes the next block (the branch's target, the block after a branch
not taken, or for an indirect jump the block `JumpTo` finds as microVU's
`mVUcompileJIT` finds it), tests that block's cycles as microVU's code
does where a block begins (`Enter`, microVU's `mVUtestCycles`), and calls
it in the place of returning (a jump: `[[clang::musttail]]`, under a
calling convention with which a block saves no registers for its caller).
It returns to the provider only when the program stops: at its end, with
its cycles used, at a T bit, or at something that is not carried out. An
interpreted block is entered and left the same way, so compiled and
interpreted blocks follow each other in any order.

**Code no build has compiled** is interpreted, counted and reported: after
a run the host says how many different plans each VU ran, how many of
them were compiled and how often those ran, how many were interpreted and
how often. `ps2n-host -vu-capture <file>` (`game.ps1 -VuCapture`) writes
the interpreted ones down, each with its steps; `ps2n-recomp vu-capture`
puts several runs' files together, and `build.ps1 -VuCapture <file>`
compiles them into the host. `ps2n-host -vu-static off` has every block
interpreted, the compiled ones too: the reference for them.

**Finding the program, at less cost.** microVU's rule is kept and part of
its cost is not. After each write into micro memory microVU forgets which
program each start address has, and at the next start or indirect jump
there compares the programs recorded for it with micro memory, the one
found last first. The provider also keeps, for each 128 bytes of micro
memory, the number of the last write into them. Where the program found
last at an address is still the first of its list and nothing was written
since into the memory it was compiled from, the comparison could only
find it equal: it is not made, and what it would have done is done. And an
indirect jump keeps the program and the block it found last: in the same
program the search for the block gives that block again, and is not made.
Over the level run 2,895,390 of 6,790,138 searches are spared so.

**A program stopped for its cycles goes on at the block it stopped
before** (`Vu::paused`; ADR 0091). The EE's code brings VU0 up to its own
time before each transfer between the two (microVU's `mVUSyncVU0`): VU0
runs for the cycles that have passed, or for 16 where fewer have. A micro
program that exchanges data with the EE while both run is so stopped and
gone on with at every few of its blocks. For each of these runs microVU
finds the program and the block again, by the start address and by the
state of the pipeline. As long as nothing was written into micro memory,
that is the block the last run stopped before, and the provider begins
with it.

**A wait passes at once** (`WaitLoop`; ADR 0091). Most of those runs go
round a loop of one block or two that only tests a VI register the EE is
to write. Its blocks change nothing but the count of cycles, and nothing
else runs between them, so where the test says once that the program
stays, it stays for the whole run. How many times the run's cycles take it
round, and before which block they are used up, follows from the blocks'
cycles with one division. The provider leaves what the blocks would have
left: the cycles used, the place the program stopped at, the flag
registers as a stop at that block sets them. It counts the blocks as
carried out. `tests/programs/vuwait.s` has such waits of each kind, and
is compared with stock PCSX2 at every event test.

**What its register allocation does.** Some of microVU's results depend on
which host registers its allocator gave an operand. The planner goes
through microVU's allocation of both kinds of register, in the order
microVU's second pass makes it (one count of allocations for both), once,
when it makes the plan, and the steps say what follows from it:

- *VI registers* live in 32-bit host registers within a block (eight of
  them, the least recently used given up first, some loaded at the block's
  start, the ones a call may change emptied before an XGKICK), and only
  their low half is written back. FMEQ compares the whole register, ISW and
  ISWR store the whole of one that MFIR sign-extended in place, MTIR leaves
  a whole float in one, and the integer instructions carry the high half
  on. The steps name the host register each VI register is in, and load,
  copy and give them up where microVU's code does.
- *XMM registers*: a register microVU does not hold is loaded as an
  instruction's field asks (one component alone, VF00 without w as zeros),
  one it holds is copied whole. OPMULA and the EFU's sums (ESADD, ERSADD,
  ELENG, ERLENG, ESUM) load their operand so and read its other lanes too,
  so with one component in their field (which assemblers do not write)
  their result depends on what microVU held: the provider refuses them.
  And with AVX, PCSX2's emitter swaps the two sources of a commutative
  instruction (ADDPS, MULPS) when that makes its encoding shorter (the
  first in xmm0 to xmm7, the second in xmm8 to xmm15): where both are NaN,
  x86 gives the first source's, so which NaN a packed addition or
  multiplication gives depends on the registers. A step says whether the
  emitter swaps them, and they are swapped on a processor with AVX, as
  PCSX2 decides from the processor.
- *Operands clamped where they are held.* In the clamp modes Extra and
  Extra + Preserve Sign, microVU clamps the operands of an addition,
  subtraction, multiplication or division in the host registers that hold
  them (`clampOp`, `mVUclamp3`). Most are copies; two are the registers it
  caches a register in: ACC's, the second operand of MADD's addition, and
  the divisor's, where a DIV divides by its x component (only where it
  divides: not where the divisor compares equal to zero, as a denormal
  does). The instructions after read the register clamped from there, and
  it goes back to the machine's register where microVU writes it back. The
  steps clamp the machine's register so: for good where the host register
  is to be written back (`ClampVf`), and otherwise with what it held kept
  beside (`HoldVf`), which goes back where microVU lets the host register
  go without writing it (`UnholdVf`: given up for another, at the block's
  end, before a T bit that may end the program). A register loaded from
  VF00 microVU never clamps (`checkVFClamp`): the reciprocals ERCPR, ERSQRT,
  ERSADD and ERLENG compute in the register they took for VF[fs], so where
  that is VF00 their result is not clamped either (ADR 0069).

**PCSX2's XGKICK game fix** (VU XGKick sync). Without it an XGKICK's GIF
transfer is made whole at once, where the analysis says (`Xgkick`). With
it microVU makes the transfer a stretch at a time as the program's cycles
pass: the XGKICK begins it in VU1's registers (`xgkickaddr`,
`xgkickcyclecount` and the rest), and before each pair that ends a
stretch of cycles (the analysis's `kickcycles`: a store, the block's last
pair) the cycles since are given to it, and as much is sent as they allow
(`mVU_XGKICK_SYNC`, `_vuXGKICKTransfermVU`); the next XGKICK, and the end
of the program, send what is left. The steps `XgkickSync` and
`XgkickStart` do the same at the same places, the host registers a call
may change emptied first as microVU empties them; the runtime does it
where a program ends. The transfer is PCSX2's own function, and the GIF's
(ADR 0069). At a T bit that may end the program microVU compiles the end
with the pair after the T bit as its current one, and its flush of the
transfer there does two things to the program where it goes on: that pair
gives the transfer 99 cycles first, and the host registers a call may
change are emptied for the code after the T bit too, though what they held
is written back only where the program ends, so a register they held
unwritten keeps its value from before. The planner follows both: the pair
after gets its 99 cycles, and in a block with such a T bit the value a
register had is kept at its first write not yet written back (`SaveVf`,
`SaveVi`) and put back after the T bit where microVU loses it
(`RestoreVf`, `RestoreVi`).

**What is not carried out.** The T and M bits on a branch, the T bit with
an XGKICK still to come at its block's end, and
the forms above whose result depends on what microVU's allocator held: a
block that holds one of them has no plan, and a program that reaches it
stops the run with an error that names it. An encoding microVU knows
nothing of is carried out as microVU carries it out, which is not at all
(it generates no code for one, and ends the block, and with it the
program, after one in the upper slot that is not in a delay slot, but for
the lower NOP's word there, which it lets pass); the host says after a run
how many the blocks it analysed held.

**What is not reproduced.** microVU throws its record away when its 64 MB
of host code are full (`mVUreset`), which the provider cannot know; a
run long enough to fill it could part from the stock run there (the level
run fills 43.5 MB). The same swap of two NaNs in VU0's macro mode (COP2
instructions in EE code): there the registers are the EE recompiler's,
which compiled EE code does not have, so an addition or multiplication of
two NaNs there can give the other NaN than stock PCSX2's. Jak and Daxter's
session shows it (ADR 0069): a VMADDz whose accumulator and product are
both NaN, the game's data taken for floats, leaves VF05 the accumulator's
NaN under stock PCSX2 and the product's here. And with the XGKICK game fix,
on Linux, the TPC microVU stores where a branch in a branch's delay slot
ends the program at an E bit while a
transfer is on its way: `normJumpCompile` stores a register (`arg1regd`,
`edi` there) after `mVUendProgram`, whose flush of the transfer calls
PCSX2's function with its argument in that register and lets the function
leave in it what it will (the last function it calls, as the build compiles
them; 0 in the two programs of the self-test that showed it, ADR 0069). On
Windows that register is the one the clip flag goes through after the call,
fix or not, which the provider follows. The self-test's mode of the fix
leaves branches in delay slots out.

**How it is held to microVU.** The self-test (`host/selftest_vu.cpp`) runs
random micro programs on microVU and on the provider and compares
everything the VU holds afterwards, its cycle count included: on 2,000 of
them for each VU in each of its settings (sixteen for VU0, eighteen for
VU1, among them as on PCSX2's VU thread, below, with the XGKICK game fix,
with the mVU flag hack off, and with the full VU0 sync), nothing differs. `selftest/vu-compiled` runs the
first 150 programs of each VU and setting with every block compiled ahead
of time, and fails if one had to be interpreted; without that capture in
the build it is skipped, not passed
(`scripts\windows\vu-selftest.ps1` captures and builds them, on Linux
`scripts/linux/vu-selftest.sh`; the capture is in the build tree). The test
programs and the game are held to the stock
run with the VUs on the provider (`same-as-stock`, VU0's and VU1's
registers at every sync point), and to the run with everything
interpreted, the micro code too (`lockstep`).

**VU1 on PCSX2's VU thread** (ADR 0051). PCSX2 can carry VU1 out on a
thread of its own (its "MTVU" setting, on by default where the computer has
three processor cores or more). The thread, the queue the main thread
fills for it (`VU_Thread`, `pcsx2/MTVU.cpp`: a program to run with the
VIF's TOP and ITOP and FBRST as they are then, what is written into VU1's
memories, an unpack) and the places where the main thread waits for VU1 are
PCSX2's core; the thread calls whichever VU1 provider is installed. So
PS2Native's provider runs there as microVU does, and what it does
differently there is what microVU's code does differently where it has
`THREAD_VU1` (`OnVuThread` in `runtime/vu_interp.cpp`):

- a run is carried out when it is asked for, whatever VU0's status
  register says of VU1;
- where a program ends, pauses or stops at a T bit, VU0's status register
  is left alone and VU1's interrupt is not raised: the main thread is told
  (`VU_Thread::mtvuInterrupts`) and does both;
- XTOP, XITOP and a pair with the T bit read the thread's own copies of
  TOP, ITOP and FBRST: compiled micro code reads all three through pointers
  that whoever runs the program sets (`vu::Ctx`), so that one compiled
  block serves both ways, and a block's plan is the same;
- the floating-point control register is set at every run's start and put
  back at its end;
- the EE's cycles are left alone at a run's end;
- VU0, where it reaches VU1's registers, waits for the thread first.

Where the thread is on is decided as in PCSX2: by the settings where a game
is played in a window (PCSX2's default for the computer, a game's own
setting over it, PCSX2's game database over both). Every other run has VU1
on the CPU thread unless `ps2n-host -pcsx2-vu-thread on` asks otherwise: a
run with the thread on need not repeat (a game can depend on when VU1's
work is done: Agent Under Fire's run does, and the same input gives it
another machine each time), VU1's registers are not the main thread's to
read while the thread works, and so nothing is compared with such a run
sync point by sync point. What the host decides so holds over a game's own
settings file, which the core reads over the host's settings, and again
when the game's executable starts: each time the core has read its
settings, the host puts its decision into the configuration and into the
settings as the core holds them in memory (`OnSettingsLoaded` in
`host/main.cpp`). The setting is decided once for a run, when the game's
disc is read: PCSX2 hears its game database only from the start of a game's
executable, and not while the next is loaded, which would switch the thread
off and on within a run, and PS2Native's change to PCSX2's code
(`patches/pcsx2`) keeps the thread's copy of the VIF's row and column up to
date only while the thread is in use; so a game the database switches the
thread off for has it off from the start, and nothing switches it on while a
game runs. A session written down says when it was played with the
thread on, since a run of it again need not be it then. The provider on the
thread is held to microVU by the self-test's sixth mode for VU1
("as on PCSX2's VU thread": both sides run as the thread would run them,
and what a program's end tells the main thread is compared with the rest),
by the console-recorded VU programs and the picture a test program's VU1
draws (`ps2n-static-vu-thread`), and by sessions run again with it.

## The I/O processor's code

The IOP's code, the BIOS's modules and a game's, is run by a provider of
the core's (`psxCpu`): PCSX2's IOP recompiler as it ships, or PS2Native's
IOP provider (`runtime/iop_provider.h`), which the host puts in its place
in PS2Native's configurations (`ps2n-host -iop-ps2n`; step G12, ADR 0023).
PS2Native's provider carries a block of IOP code out by code compiled
ahead of time where the host has it, and by its interpreter elsewhere;
what it had to interpret it reports and writes down for the next build.
The definitions are in code:
[core/include/ps2n/r3000a.h](../core/include/ps2n/r3000a.h) (the IOP's
instructions as PCSX2's IOP recompiler treats them, and what a block is by
its instructions), [runtime/include/ps2n/iop_ops.h](../runtime/include/ps2n/iop_ops.h)
(the instructions carried out, and how a block ends),
[runtime/include/ps2n/iop_recomp.h](../runtime/include/ps2n/iop_recomp.h)
(the contract compiled IOP code is written against),
[runtime/iop_provider.cpp](../runtime/iop_provider.cpp) (the record of
blocks, the interpreter, the dispatcher) and
[recompiler/src/iop_codegen.cpp](../recompiler/src/iop_codegen.cpp) (what is
generated).

**It follows PCSX2's IOP recompiler, not the console** (ADR 0005), in its
results and in its time (ADR 0011). The core gives the IOP its time in
stretches, from the EE's event test, and takes back what the IOP did not
use; the IOP's interrupts, its answers to the EE and its sound all come at
the IOP's cycle counts. That recompiler counts time by the blocks it
compiles, as PCSX2's EE recompiler does, and what a block is was fixed
when it first compiled it. So the provider keeps the record that
recompiler keeps, without the code: `Form()` is its `iopRecRecompile()`
carried out on paper, `Clear()` its `recClearIOP()`, `Reset()` its
`recResetIOP()`.

### What a block of the IOP's is

The rules, each transcribed from PCSX2 v2.9.170 and the same in v2.9.189 and
v2.9.198 (`pcsx2/x86/iR3000A.cpp`, `iR3000Atables.cpp`, `BaseblockEx.h`):

1. **Where it ends.** From the block's first instruction the recompiler
   looks ahead and stops after a branch or jump and its delay slot; at an
   address where a block exists already; and, if a conditional branch goes
   back to a place inside the block, at that place. Nothing else ends one:
   not `SYSCALL`, not a page boundary, not its length.
2. **What it costs.** A cycle for each instruction, seven more for a
   multiplication and forty more for a division. The EE's clock is charged
   eight for each of the IOP's.
3. **A block that ends at a branch or jump** adds its cycles and charges
   the EE's clock. If that leaves the stretch nothing, the IOP stops there
   until it is given time again. Otherwise an event test follows if the
   cycle count has reached the next event, and an interrupt taken there
   sends the IOP elsewhere.
4. **A block that was cut short** (at another block, or at its own
   branch's target) adds its cycles, charges them and runs on into the
   next block: nothing is tested, though the stretch be used up.
5. **Wait loops.** A block whose branch goes back to its own first
   instruction and which holds nothing else but NOPs lets time pass when
   that branch is taken: to the next event, or as far as the EE's clock
   lets it; and unless that ends the stretch an event test follows whatever
   the time. The kernel's idle thread is such a loop. PCSX2's `WaitLoop`
   setting switches this off; it is read when the block is formed. The
   provider carries the commonest of them out itself, without calling the
   block's function: a jump to itself, or a branch that is always taken, with
   a NOP in its delay slot (most of the IOP's stretches of time begin and end
   in it; ADR 0075). What it does is what the block's function does there: the
   block is counted, and time passes as above.
6. **`SYSCALL` and `BREAK`** raise their exception and leave the block with
   the cycles of its instructions so far, their own included; nothing is
   tested. (Over the level run the IOP carries out five million of them.)
7. **Time stands still inside a block.** The cycle count, the EE's clock
   and the PC the core has are those of the block's start until the block
   ends: a device a block reads or writes is told the time it began.
8. **A block is what memory held when it was formed.** Its instructions are
   kept, as the recompiler's host code keeps them. A store into the middle
   of a block changes memory and not the block. A write to the address a
   block begins at throws that block away, and with it every block that
   overlaps what is thrown away; a transfer into memory does the same word
   by word. Only below the highest address a block has ended at is anything
   looked at.
9. **Blocks are filed under physical addresses**, RAM and the ROMs being
   mapped at three places each. A block is entered through any of them,
   and what in it depends on its address (where a branch goes, what a call
   returns to) keeps the address it was formed at.
10. **A module's imports.** `addiu $zero, $zero, n` is the instruction by
    which an import stub names its function. When a block with one is
    formed, the table of imports the stub belongs to is looked for before
    it in memory, and if the core has a function of its own for that
    library's import (the kernel's `Kprintf`; file access on `host:`; the
    registering of a library, which the core's debugger listens to), that
    function is called when the instruction runs. Where it did the import's
    work itself the IOP goes on where it says, and nothing of the block's
    time is counted.
11. **The order of a jump and its delay slot.** The recompiler carries the
    delay slot's instruction out before the jump where it finds the two
    cannot get in each other's way (`psxTrySwapDelaySlot`), and it
    overlooks two cases, which show: after `JALR`, an instruction of the
    arithmetic kind in the delay slot that writes the link register loses
    to the return address, and a move to a coprocessor there reads the link
    register as it was before (`r3000a::swapsDelaySlot`).
12. **The rest of what it does not do as the console**: no exception on
    overflow, none on an address that is not aligned, no delay of a load's
    result; a division by zero gives the dividend as the remainder and 1 or
    -1; a load reads RAM wherever bit 28 of its address is clear; an
    encoding it has no instruction for does nothing and costs a cycle.
13. **Three addresses** at which forming a block does something more: the
    kernel's start (the core's debugger forgets its modules), the place
    where a module the user asked for is put in the kernel's list, and the
    boot code, which is told there how much RAM there is.
14. **The whole record is thrown away** when the core resets its providers
    (a game is started, a setting changes).

### Blocks compiled ahead of time

A run writes down the blocks its interpreter had to carry out, each as it
was formed: its instructions, and for the reader where it was first met
(`ps2n-host -iop-capture`, `game.ps1 -IopCapture`; `ps2n-recomp
iop-capture` puts several runs' files together). `ps2n-recomp iop` writes
one C++ function for each (`build.ps1 -IopCapture`), and the host's
registry lists the images of them it was linked with (`ps2n_iop_images`).

- **A compiled block is found by its instructions**, by a 128-bit
  fingerprint of them (`r3000a::key`), not by its address: when the
  provider forms a block and a build has a function for those
  instructions, the block runs by it. Nothing in the function says where
  the block is: a branch's target and the address a call returns to are
  reckoned from the address the record has for the block (`Block::pc`). So
  the same instructions are carried out by the same function wherever the
  IOP's kernel loaded them, in whichever of its three starts. Instructions
  that hold an address (a call's target, a pointer to a module's data) are
  other instructions at another address; a block with them that a build
  compiled for one place is interpreted at another, and captured.
- **There is no question whether memory still holds the code that was
  compiled**: the record forms a block from what memory holds, and only
  then is a function looked for.
- **The registers are locals.** A block's function takes the general
  registers, HI and LO it reads from the core the first time it reads
  each, works on locals, and puts back what it wrote before anything else
  can look: where the block ends, before `SYSCALL` or `BREAK` (the
  exception's handler reads them), before an import's function of the
  core's and before an instruction of the GTE's (the core's functions read
  and write them; the locals are taken again after). What the core does
  for a load or a store that is not RAM reads none of them, so the locals
  stay across it.
- **Loads and stores of RAM are in the block's code**: a load as the
  recompiler compiles it, a store as the core's function for it makes it,
  with the test whether a block begins at the word written (rule 8) in the
  place of the call that would announce it.
- **Blocks go on to each other**, as the recompiler's blocks jump to each
  other. Each of a block's two ways out remembers the block it led to; it
  is good for as long as no block has been thrown away since
  (`g_generation`). A block calls the next in the place of returning (a
  jump: `[[clang::musttail]]`, under a calling convention with which a
  block saves no registers for its caller), and returns to the provider
  when the stretch is over or the record has no block yet where it goes.
  An interpreted block is entered and left the same way.

**Code no build has compiled** is interpreted, counted and reported: after
a run the host says how many different blocks the IOP ran, how many of
them were compiled and how often those ran, how many were interpreted and
how often. `ps2n-host -iop-static off` has every block interpreted, the
compiled ones too: the reference for them.

**What is not carried out.** The IOP's PlayStation mode (a PlayStation
game on the console); a branch or jump, a `SYSCALL` or a `BREAK` in a delay
slot; an import the core has a function for, in a block longer than its
stub (the recompiler writes the registers back before that call, but not
one whose value the rest of the block never reads, which only its
allocation of host registers says); a block of more than 16,384 instructions;
a jump to an address that is not a multiple of four or where the IOP has
no memory, at which PCSX2 stops the machine too; code run through a mirror
of RAM above its size and then written. A run that reaches one stops with
an error that names it. The game and the test programs reach none. Until
PS2Native moved to PCSX2 v2.9.189 (ADR 0054), a jump through a register
whose delay slot is an unaligned load or store (`LWL`, `LWR`, `SWL`, `SWR`)
or an instruction of the GTE's that the recompiler does not carry out
before the jump (rule 11) was refused too: PCSX2's recompiler lost the
jump's target there until v2.9.183 (it wrote it to the EE's registers and
read it back from the IOP's), and the IOP went on at address 0. Corrected
there, the target is the one taken before the delay slot, as everywhere
else.

**What is not reproduced.** PCSX2's IOP recompiler throws its record away
when its 32 MB of host code are full, which the provider cannot know (the
level run fills 1.85 MB). Its breakpoints and its trace of the kernel's
calls, which a run here never switches on.

**How it is held to PCSX2's IOP recompiler.** The self-test
(`host/selftest_iop.cpp`) runs random IOP programs on that recompiler and
on the provider, in the same stretches of time, and compares after every
stretch where the IOP is, its cycle count, what is left of the EE's clock
and every register, and at the end the memory the program could reach,
its own code included, and the addresses at which each holds a block: on
4,000 programs nothing differs. `selftest/iop-compiled` runs the first
1,500 of them with every block compiled ahead of time,
and fails if one had to be interpreted; without that capture in the build
it is skipped, not passed (`scripts\windows\iop-selftest.ps1` captures and
builds them, on Linux `scripts/linux/iop-selftest.sh`). The test programs
and the game are held to the stock run
with the IOP on the provider (`same-as-stock`: the IOP's PC and cycle
count with the place and time, and its registers, at every sync point),
and to the run with everything interpreted, the IOP's code too
(`lockstep`).
