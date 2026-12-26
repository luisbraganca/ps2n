// SPDX-License-Identifier: GPL-3.0-or-later
// The static recompiler: what the analysis finds and what the generator writes.
//
// Whether generated code behaves like the program it was made from is not
// tested here but on the PCSX2 core, by the lockstep tests (tests/tests.cmake).
#include "testing.h"

#include "analysis.h"
#include "bios.h"
#include "codegen.h"
#include "iop_codegen.h"
#include "vu_codegen.h"

#include "ps2n/assembler.h"
#include "ps2n/codehash.h"
#include "ps2n/elf.h"
#include "ps2n/rec_cop2.h"
#include "ps2n/util.h"
#include "ps2n/waitloop.h"

#include <cstring>
#include <string>
#include <vector>

using namespace ps2n;
using namespace ps2n::recomp;

namespace {

ElfFile assemble(const char* source) {
    Assembler as;
    as.assemble(source, "test.s");
    return ElfFile::parse(as.buildElf(), "test.elf");
}

// The tests of the code written for COP2 instructions that ask the runtime
// leave the recompiler's deciding off (ADR 0046); those of what it decides
// turn it on.
std::string generateFor(const ElfFile& elf, GenerateStats* stats = nullptr, bool decideCop2 = false) {
    const Program prog = analyze(elf);
    GenerateOptions options;
    options.id = "test";
    options.cop2Decide = decideCop2;
    return generate(prog, options, stats);
}

bool contains(const std::string& text, const std::string& what) { return text.find(what) != std::string::npos; }

#define CHECK_CONTAINS(text, what)                                                             \
    do {                                                                                       \
        if (!contains(text, what)) ::testing::fail(__FILE__, __LINE__, std::string("the generated code lacks: ") + (what)); \
    } while (0)

const char* const kCallsAndBranches = R"(
        .text
        .globl _start
        .ent _start
_start: addiu $sp, $sp, -16        # 00100000
        beq   $a0, $zero, 1f       # 00100004
        nop                        # 00100008
        jal   func                 # 0010000C
        nop                        # 00100010
1:      syscall                    # 00100014
        jr    $ra                  # 00100018
        addiu $sp, $sp, 16         # 0010001C
        .end _start
        nop                        # 00100020  padding
        nop                        # 00100024
        .ent func
func:   jr    $ra                  # 00100028
        nop                        # 0010002C
        .end func
)";

} // namespace

TEST_CASE(blocks_begin_where_the_rule_says) {
    const ElfFile elf = assemble(kCallsAndBranches);
    const Program prog = analyze(elf);

    CHECK_EQ(prog.functions.size(), size_t{2});
    const Function& start = prog.functions[0];
    CHECK_EQ(start.start, 0x00100000u);
    CHECK_EQ(start.end, 0x00100020u);
    CHECK_EQ(start.name, std::string("_start"));
    // The start; after the branch and its delay slot; the branch's target,
    // which is also where the call returns; after the system call.
    CHECK(start.leaders == (std::vector<uint32_t>{0x00100000u, 0x0010000Cu, 0x00100014u, 0x00100018u}));

    const Function& func = prog.functions[1];
    CHECK_EQ(func.start, 0x00100028u);
    CHECK_EQ(func.end, 0x00100030u);
    CHECK(func.leaders == (std::vector<uint32_t>{0x00100028u}));

    CHECK(prog.entryAt(0x00100014u) == &start);
    CHECK(prog.entryAt(0x00100010u) == nullptr);   // a delay slot nothing jumps to
    CHECK(prog.entryAt(0x00100020u) == nullptr);   // padding
}

TEST_CASE(generated_code_counts_time_in_blocks) {
    const ElfFile elf = assemble(kCallsAndBranches);
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);

    // addiu 9 + beq 11 + nop 9 eighths of a cycle; both ways the block ends
    // after the delay slot.
    CHECK_CONTAINS(code, "const bool taken = g4 == uint64_t{0};");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 29u, taken ? 0x00100014u : 0x0010000Cu);");
    // The link is written before the delay slot, the block ends before the call.
    CHECK_CONTAINS(code, "g31 = 0x00100014u;");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 18u, 0x00100028u);");
    CHECK_CONTAINS(code, "PS2N_CALL(fn_00100028, 0x00100028u, 0x00100014u);");
    // A system call ends its block, made or not: the runtime counts the
    // block's cost either way, and a new block begins right after it.
    CHECK_CONTAINS(code, "PS2N_SYSCALL(acc, 9u, 0x00100014u, 0x0000000Cu);");
    // (An empty block would still count one cycle.)
    CHECK(code.find("PS2N_SPLIT_END(acc, 0u, 0x00100018u);") == std::string::npos);
    // At every label the function reads what the runtime knows of the block
    // that begins there, from the leader's place in its file's table, and
    // asks by the leader's address.
    CHECK_CONTAINS(code, "L_00100000:\n\tPS2N_BLOCK_START(blocks[0], 0x00100000u);");
    CHECK_CONTAINS(code, "L_00100018:\n\tPS2N_BLOCK_START(blocks[3], 0x00100018u);");
    CHECK_CONTAINS(code, "L_00100028:\n\tPS2N_BLOCK_START(blocks[4], 0x00100028u);");
    // The target of a return is read before the delay slot runs.
    CHECK_CONTAINS(code, "const uint32_t target = static_cast<uint32_t>(g31);");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 18u, target);");
    CHECK_CONTAINS(code, "return target;");
    // Every block leader is an entry.
    CHECK_CONTAINS(code, "case 0x0010000Cu: goto L_0010000C;");
    CHECK_CONTAINS(code, "case 0x00100018u: goto L_00100018;");

    CHECK_EQ(stats.functions, size_t{2});
    CHECK_EQ(stats.tails, size_t{0});
    CHECK_EQ(stats.leaves, size_t{0});
    CHECK_EQ(stats.delegated, size_t{0});
}

TEST_CASE(the_tables_describe_the_code) {
    const ElfFile elf = assemble(kCallsAndBranches);
    const std::string code = generateFor(elf);

    // start, end, function; leaders 0 to 3 of the image's five; no variants;
    // the places of its leaders in the table of what the runtime says.
    CHECK_CONTAINS(code, "{0x00100000u, 0x00100020u, &fn_00100000, 0, 4, 0, 0, &blocks[0]},");
    CHECK_CONTAINS(code, "{0x00100028u, 0x00100030u, &fn_00100028, 4, 1, 0, 0, &blocks[4]},");
    CHECK_CONTAINS(code, "0x00100000u, 0x0010000Cu, 0x00100014u, 0x00100018u, 0x00100028u,");
    CHECK_CONTAINS(code, "\nstatic uint32_t blocks[5];");

    // For each leader, a fingerprint of the words from it to the next leader
    // or its function's end: here the first three instructions, and the
    // last two of the first function.
    const auto segment = [&](uint32_t from, uint32_t to) {
        CodeHash hash;
        for (uint32_t a = from; a < to; a += 4) {
            uint32_t w = 0;
            CHECK(elf.read32(a, w));
            hash.add(w);
        }
        return strprintf("0x%016llXull,", static_cast<unsigned long long>(hash.value));
    };
    CHECK_CONTAINS(code, "static const uint64_t segment_hashes[] = {\n\t" + segment(0x00100000u, 0x0010000Cu));
    CHECK_CONTAINS(code, segment(0x00100018u, 0x00100020u));
    CHECK_CONTAINS(code, strprintf("0x%08Xu,\n\t0x00100000u, 0x00100030u,", pcsx2Crc(elf)));

    // The CRC is PCSX2's: the exclusive-or of the file's 32-bit words.
    uint32_t crc = 0;
    const std::vector<uint8_t>& bytes = elf.bytes();
    for (size_t i = 0; i + 4 <= bytes.size(); i += 4)
        crc ^= static_cast<uint32_t>(bytes[i]) | static_cast<uint32_t>(bytes[i + 1]) << 8 | static_cast<uint32_t>(bytes[i + 2]) << 16 |
               static_cast<uint32_t>(bytes[i + 3]) << 24;
    CHECK_EQ(pcsx2Crc(elf), crc);
}

TEST_CASE(a_function_that_runs_on_is_followed_to_the_end_of_its_block) {
    // `second` is a function start in the middle of a block.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
        .globl second
_start: addiu $v0, $zero, 1        # 00100000
second: addiu $v0, $v0, 1          # 00100004
        jr    $ra                  # 00100008
        nop                        # 0010000C
)");
    const Program prog = analyze(elf);
    CHECK_EQ(prog.functions.size(), size_t{2});
    CHECK_EQ(prog.functions[0].end, 0x00100004u);

    GenerateStats stats;
    GenerateOptions options;
    options.id = "test";
    const std::string code = generate(prog, options, &stats);

    // The first function compiles the second's instructions again, so that
    // the block is counted whole: 4 instructions, 36 eighths. Unless the
    // runtime cut the block short where the second begins: then it ends
    // there, and the second function is entered.
    CHECK_EQ(stats.tails, size_t{1});
    CHECK_EQ(stats.tailInstructions, size_t{3});
    CHECK_CONTAINS(code, "if ((ps2n_end & kBlockEndMask) == 0x00100004u)");
    CHECK_CONTAINS(code, "PS2N_SPLIT_END(acc, 9u, 0x00100004u);");
    CHECK_CONTAINS(code, "PS2N_JUMP(fn_00100004, 0x00100004u);");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 36u, target);");
    // Entered at its own start, the second function counts 3.
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 27u, target);");
}

TEST_CASE(a_function_too_long_is_cut_into_pieces) {
    // 40,000 instructions without another start in them (as Silent Hill 3's
    // last function took in its data): a jump and its delay slot 30
    // instructions past the limit of 16,384, nothing of the kind past the
    // next. Three pieces: the second begins after the jump's delay slot, the
    // third at the limit, and both are functions of their own.
    std::string source = "        .text\n        .globl _start\n_start: addiu $sp, $sp, -16\n";
    for (int i = 1; i < 40000 - 2; ++i) {
        if (i == 16384 + 30)
            source += "        j     _start\n";
        else
            source += "        addiu $v0, $v0, 1\n";
    }
    source += "        jr    $ra\n        nop\n";
    const ElfFile elf = assemble(source.c_str());
    const Program prog = analyze(elf);
    CHECK_EQ(prog.functions.size(), size_t{3});
    if (prog.functions.size() != 3) return;
    CHECK_EQ(prog.functions[0].start, 0x00100000u);
    CHECK_EQ(prog.functions[0].end, 0x00100000u + 4 * (16384 + 32));
    CHECK_EQ(prog.functions[0].name, std::string("_start"));
    CHECK_EQ(prog.functions[1].start, prog.functions[0].end);
    CHECK_EQ(prog.functions[1].end, prog.functions[1].start + 4 * 16384);
    CHECK(prog.functions[1].source == Source::Gap);
    CHECK_EQ(prog.functions[2].start, prog.functions[1].end);
    CHECK_EQ(prog.functions[2].end, 0x00100000u + 4 * 40000);
    CHECK_EQ(prog.instructionCount, size_t{40000});

    // The second piece is entered at its start, the third runs on from the
    // second for the rest of its block, as far as a function is followed.
    GenerateStats stats;
    GenerateOptions options;
    options.id = "test";
    const std::string code = generate(prog, options, &stats);
    CHECK_CONTAINS(code, "fn_00110080");
    CHECK_EQ(stats.tails, size_t{1});
}

TEST_CASE(code_that_is_followed_is_cut_into_pieces_too) {
    // 40,000 nops that a program runs through, a return after them, entered
    // at their start and nowhere else (as Pro Evolution Soccer 2014 runs
    // through 11 MB of them in memory): followed, they are one run of reached
    // instructions, and three functions all the same, each run on into from
    // the one before.
    ElfFile::Piece piece{"sled", 0x00100000u, {}};
    const auto put = [&piece](uint32_t w) {
        for (int i = 0; i < 4; ++i) piece.bytes.push_back(static_cast<uint8_t>(w >> (8 * i)));
    };
    for (int i = 0; i < 40000 - 2; ++i) put(0);
    put(0x03E00008u);   // jr $ra
    put(0);
    const ElfFile elf = ElfFile::fromPieces("sled", 0x00100000u, {piece});
    Options o;
    o.useSymbols = false;
    o.followCode = true;
    const Program prog = analyze(elf, o);
    CHECK_EQ(prog.functions.size(), size_t{3});
    if (prog.functions.size() != 3) return;
    CHECK_EQ(prog.functions[0].start, 0x00100000u);
    CHECK_EQ(prog.functions[0].end, 0x00100000u + 4 * 16384);
    CHECK_EQ(prog.functions[1].start, prog.functions[0].end);
    CHECK_EQ(prog.functions[1].end, prog.functions[1].start + 4 * 16384);
    CHECK_EQ(prog.functions[2].start, prog.functions[1].end);
    CHECK_EQ(prog.functions[2].end, 0x00100000u + 4 * 40000);
    CHECK_EQ(prog.instructionCount, size_t{40000});

    // PCSX2's recompiler ends a block at every page of 4 KB, so each piece
    // begins a block, and a piece's last block ends where the next begins:
    // it jumps there.
    GenerateOptions options;
    options.id = "test";
    const std::string code = generate(prog, options);
    CHECK_CONTAINS(code, "PS2N_JUMP(fn_00110000, 0x00110000u);");
    CHECK_CONTAINS(code, "PS2N_JUMP(fn_00120000, 0x00120000u);");
}

TEST_CASE(a_function_that_ends_between_blocks_jumps_to_the_next) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
        .globl second
_start: syscall                    # 00100000
second: jr    $ra                  # 00100004
        nop                        # 00100008
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.tails, size_t{0});
    CHECK_CONTAINS(code, "PS2N_JUMP(fn_00100004, 0x00100004u);");
}

TEST_CASE(a_likely_branch_with_a_break_after_it_is_only_left_when_taken) {
    // What GCC makes of a division.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: div   $a0, $a1             # 00100000
        beql  $a1, $zero, 1f       # 00100004
        break 7                    # 00100008
1:      mflo  $v0                  # 0010000C
        jr    $ra                  # 00100010
        nop                        # 00100014
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.guards, size_t{1});
    CHECK_EQ(stats.leaves, size_t{0});
    CHECK_CONTAINS(code, "const bool taken = g5 == uint64_t{0};");
    CHECK_CONTAINS(code, "return leave(0x00100004u, acc + 112u, ps2n_start);");   // the division's 112, the branch not yet counted
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 123u, 0x0010000Cu);");   // not taken: the delay slot does not run
}

TEST_CASE(a_branch_in_a_delay_slot_is_dropped_as_pcsx2s_recompiler_drops_it) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: beq   $a0, $zero, 1f       # 00100000
        beq   $a1, $zero, 1f       # 00100004
        nop                        # 00100008
1:      jr    $ra                  # 0010000C
        nop                        # 00100010
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    // The first branch then has no delay slot: its block is the branch alone.
    CHECK_EQ(stats.leaves, size_t{0});
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 11u, taken ? 0x0010000Cu : 0x00100008u);");
}

TEST_CASE(what_cannot_be_compiled_in_a_delay_slot_leaves_the_branch_to_the_interpreter) {
    // An instruction that ends a block, where PCSX2's recompiler expects none.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: addiu $v0, $zero, 1        # 00100000
        jr    $ra                  # 00100004
        ei                         # 00100008
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.leaves, size_t{1});
    // From the branch, with what was counted before it, in the block that began at the label.
    CHECK_CONTAINS(code, "return leave(0x00100004u, acc + 9u, ps2n_start);");
}

TEST_CASE(di_takes_effect_after_the_instruction_that_follows_it) {
    // As under PCSX2's recompiler (recDI).
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: di                         # 00100000
        addiu $v0, $zero, 1        # 00100004
        jr    $ra                  # 00100008
        nop                        # 0010000C
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.leaves, size_t{0});
    CHECK_EQ(stats.delayedDisables, size_t{1});
    const size_t after = code.find("g2 = val::ADDIU(uint64_t{0}, 1);");
    const size_t effect = code.find("DI();");
    CHECK(after != std::string::npos && effect != std::string::npos && after < effect);
    // di 7 + addiu 9 + jr 9 + nop 9 eighths: DI is counted where it stands.
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 34u, target);");
}

TEST_CASE(di_in_a_delay_slot_takes_effect_there) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: jr    $ra                  # 00100000
        di                         # 00100004
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.leaves, size_t{0});
    CHECK_EQ(stats.delayedDisables, size_t{0});
    CHECK_CONTAINS(code, "DI();");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 16u, target);");
}

TEST_CASE(di_before_a_branch_or_a_label_is_left_to_the_interpreter) {
    // Before a branch DI never takes effect under PCSX2's recompiler; before
    // an instruction where a block can begin, that instruction still belongs
    // to DI's block. The interpreter knows both.
    const ElfFile branch = assemble(R"(
        .text
        .globl _start
_start: di                         # 00100000
        jr    $ra                  # 00100004
        nop                        # 00100008
)");
    GenerateStats stats;
    std::string code = generateFor(branch, &stats);
    CHECK_EQ(stats.leaves, size_t{1});
    CHECK_CONTAINS(code, "return leave(0x00100000u, acc + 0u, ps2n_start);");

    const ElfFile label = assemble(R"(
        .text
        .globl _start
_start: beq   $a0, $zero, 1f       # 00100000
        nop                        # 00100004
        di                         # 00100008
1:      addiu $v0, $zero, 1        # 0010000C
        jr    $ra                  # 00100010
        nop                        # 00100014
)");
    GenerateStats stats2;
    code = generateFor(label, &stats2);
    CHECK_EQ(stats2.leaves, size_t{1});
    CHECK_CONTAINS(code, "return leave(0x00100008u, acc + 0u, ps2n_start);");
}

TEST_CASE(a_jump_through_a_register_goes_through_the_entry_switch) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: jr    $t0                  # 00100000
        nop                        # 00100004
)");
    const std::string code = generateFor(elf);
    CHECK_CONTAINS(code, "const uint32_t target = static_cast<uint32_t>(g8);");
    CHECK_CONTAINS(code, "pc = target;");
    CHECK_CONTAINS(code, "goto ps2n_dispatch;");
    CHECK_CONTAINS(code, "default: PS2N_JUMP(ps2n::ee::jump, pc);");
}

TEST_CASE(padding_after_a_return_is_not_a_block) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: jr    $ra                  # 00100000
        nop                        # 00100004
        nop                        # 00100008  padding
        nop                        # 0010000C
        addiu $v0, $zero, 1        # 00100010  code nothing refers to
        jr    $ra                  # 00100014
        nop                        # 00100018
)");
    const Program prog = analyze(elf);
    CHECK_EQ(prog.functions.size(), size_t{1});
    // The padding is skipped; the code after it could be reached by a jump
    // computed at run time, so it is a block.
    CHECK(prog.functions[0].leaders == (std::vector<uint32_t>{0x00100000u, 0x00100010u}));
}

TEST_CASE(what_ps2native_has_no_semantics_for_is_delegated) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: tlbwi                      # 00100000
        jr    $ra                  # 00100004
        tlbp                       # 00100008
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.delegated, size_t{2});
    CHECK_CONTAINS(code, "PS2N_DELEGATE(0x00100000u, 0x");
    CHECK_CONTAINS(code, "PS2N_DELEGATE_IN_SLOT(0x00100008u, 0x");
}

TEST_CASE(cop0_moves_call_their_semantics_and_hints_do_nothing) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: mfc0  $v0, $12             # 00100000
        mtc0  $v0, $9              # 00100004
        sync.p                     # 00100008
        mfc0  $a1, $9              # 0010000C
        jr    $ra                  # 00100010
        sync                       # 00100014
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.delegated, size_t{0});
    // The COP0 register is a number, not the name of a general register.
    CHECK_CONTAINS(code, "MFC0(V0, 12);");
    CHECK_CONTAINS(code, "MTC0(V0, 9);");
    CHECK_CONTAINS(code, "MFC0(A1, 9);");
    // A hint is counted like any instruction and carries out nothing.
    CHECK(code.find("HINT") == std::string::npos);
    // Before a write or a read of the count register the cycles of the block
    // so far are added to the cycle count, the instruction's own included:
    // mfc0 7 + mtc0 7, then sync 9 + mfc0 7. The block's end counts the rest.
    CHECK_CONTAINS(code, "PS2N_FLUSH(acc, 14u);\n\tMTC0(V0, 9);");
    CHECK_CONTAINS(code, "PS2N_FLUSH(acc, 16u);\n\tMFC0(A1, 9);");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 18u, target);");
}

TEST_CASE(cop2_instructions_ask_the_runtime_what_their_block_does_first) {
    // Whether VU0 is brought up to date before one, and whether the cycles so
    // far are added before that, PCSX2's recompiler decides from the whole
    // block; only the runtime knows the block. The transfers compiled code
    // makes itself unless the runtime has something to do about VU0 first;
    // then the runtime does it all, with the changed registers put back first
    // and the one a transfer writes taken again after.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: cfc2  $v0, $vi16           # 00100000
        ctc2.i $t0, $vi1           # 00100004
        qmfc2 $v1, $vf1            # 00100008
        jr    $ra                  # 0010000C
        lqc2  $vf1, 16($sp)        # 00100010
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.cop2, size_t{4});
    CHECK_EQ(stats.cop2Moves, size_t{4});
    CHECK_EQ(stats.delegated, size_t{0});
    // Each is handed the eighths counted up to and including itself, and
    // gives back what is left of them. A control register gives 32 bits,
    // sign-extended; an integer register takes 16.
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 9u, 0x00100000u, (void)0, PS2N_GET(2), "
                         "g2 = static_cast<uint64_t>(static_cast<int64_t>(VU0.VI[16].SL)));");
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 9u, 0x00100004u, PS2N_PUT(2), (void)0, VU0.VI[1].US[0] = static_cast<uint16_t>(g8));");
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 9u, 0x00100008u, PS2N_PUT(2), PS2N_GET(3), "
                         "g3 = VU0.VF[1].UD[0]; PS2N_GPR_HIGH(3) = VU0.VF[1].UD[1]);");
    // The jump's 9 and the load's 14; $v0 and $v1, changed, are put back only on the runtime's way and a device's.
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 23u, 0x00100010u, PS2N_PUT(2); PS2N_PUT(3), (void)0, PS2N_LQC2(1, static_cast<uint32_t>(g29) + "
                         "static_cast<uint32_t>(16), 0x00100010u, PS2N_PUT(2); PS2N_PUT(3)));");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 0u, target);");
    CHECK(code.find("PS2N_COP2(") == std::string::npos);
}

TEST_CASE(lq_and_sq_are_made_on_the_locals) {
    // As the COP2 transfers: a general register's local holds its bits 0 to
    // 63 and the core bits 64 to 127, and the address comes from a local.
    // LQ writes the whole register to the core as well, so its local holds
    // nothing changed and nothing is put back for it; SQ takes the low bits
    // from the local only where it holds them changed, and otherwise the
    // sixteen bytes the core has. A load into $zero still reads.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: lq    $t0, 16($a0)         # 00100000
        sq    $t0, 32($a0)         # 00100004
        lq    $zero, 0($a1)        # 00100008
        daddu $t1, $t0, $t0        # 0010000C
        sq    $t1, 64($a0)         # 00100010
        jr    $ra                  # 00100014
        sq    $zero, 48($a0)       # 00100018
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.delegated, size_t{0});
    CHECK_CONTAINS(code, "PS2N_LQ(g8, 8, static_cast<uint32_t>(g4) + static_cast<uint32_t>(16), 0x00100000u, (void)0);");
    CHECK_CONTAINS(code, "PS2N_SQ_CORE(8, static_cast<uint32_t>(g4) + static_cast<uint32_t>(32), 0x00100004u, (void)0);");
    CHECK_CONTAINS(code, "PS2N_LQ(ps2n_unused, 0, static_cast<uint32_t>(g5) + static_cast<uint32_t>(0), 0x00100008u, (void)0);");
    CHECK_CONTAINS(code, "g9 = val::DADDU(g8, g8);");
    CHECK_CONTAINS(code, "PS2N_SQ(g9, 9, static_cast<uint32_t>(g4) + static_cast<uint32_t>(64), 0x00100010u, (void)0);");
    CHECK_CONTAINS(code, "PS2N_SQ_CORE(0, static_cast<uint32_t>(g4) + static_cast<uint32_t>(48), 0x00100018u, (void)0);");
    CHECK(code.find("PS2N_ACCESS") == std::string::npos);
    CHECK(code.find("PS2N_PUT(8)") == std::string::npos);
    CHECK(code.find("PS2N_PUT(9)") != std::string::npos); // before the block ends
}

TEST_CASE(cfc2_and_ctc2_are_moves_but_for_the_control_registers_whose_writing_does_more) {
    // As ops_cop2.cpp has them: R gives 23 bits and takes them under the
    // exponent of 1.0; VPU_STAT is read-only. Writing the status flag
    // register also rewrites the copies PCSX2's VU recompiler keeps, so that
    // CTC2 is the runtime's, as are those to FBRST and CMSAR1.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: cfc2  $a0, $vi1            # 00100000
        cfc2  $a1, $vi20           # 00100004
        ctc2  $a0, $vi20           # 00100008
        ctc2  $a1, $vi16           # 0010000C
        ctc2  $a1, $vi29           # 00100010
        jr    $ra                  # 00100014
        nop                        # 00100018
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.cop2, size_t{5});
    CHECK_EQ(stats.cop2Moves, size_t{4});
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 9u, 0x00100000u, (void)0, PS2N_GET(4), g4 = uint64_t{VU0.VI[1].US[0]});");
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 9u, 0x00100004u, PS2N_PUT(4), PS2N_GET(5), g5 = uint64_t{VU0.VI[20].UL & 0x7FFFFFu});");
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 9u, 0x00100008u, PS2N_PUT(4); PS2N_PUT(5), (void)0, "
                         "VU0.VI[20].UL = (static_cast<uint32_t>(g4) & 0x7FFFFFu) | 0x3F800000u);");
    CHECK_CONTAINS(code, "PS2N_COP2(acc, 9u, 0x0010000Cu);");
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 9u, 0x00100010u, (void)0, (void)0, (void)0);");
}

TEST_CASE(cop2_moves_to_vu0_read_the_locals) {
    // QMTC2 takes bits 0 to 63 from the register's local and 64 to 127 from
    // the core; to VU0's register 0, which is constant, it moves nothing.
    // SQC2 stores through the address table.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: addiu $a0, $a0, 1          # 00100000
        qmtc2 $a0, $vf2            # 00100004
        sqc2  $vf2, 32($a1)        # 00100008
        qmtc2 $a0, $vf0            # 0010000C
        jr    $ra                  # 00100010
        nop                        # 00100014
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.cop2Moves, size_t{3});
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 18u, 0x00100004u, PS2N_PUT(4), (void)0, VU0.VF[2].UD[0] = g4; VU0.VF[2].UD[1] = PS2N_GPR_HIGH(4));");
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 14u, 0x00100008u, PS2N_PUT(4), (void)0, PS2N_SQC2(2, static_cast<uint32_t>(g5) + "
                         "static_cast<uint32_t>(32), 0x00100008u, PS2N_PUT(4)));");
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE(acc, 9u, 0x0010000Cu, PS2N_PUT(4), (void)0, (void)0);");
}

TEST_CASE(vu0_instructions_are_carried_out_by_compiled_code_where_the_runtime_lets_it) {
    // A VU0 instruction asks the runtime what its block does about VU0 first;
    // where nothing is to be done, compiled code carries it out itself
    // (PS2N_VU0). It touches no register of the EE's, so the locals are not
    // put back for it, nor for VCALLMS, PCSX2's function, called after the
    // cycles so far are added (PS2N_VCALLMS).
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: addiu $v0, $v0, 1            # 00100000
        vmul.xyz $vf1, $vf2, $vf3    # 00100004
        vaddx.xyzw $vf3, $vf1, $vf2x # 00100008
        vdiv  $Q, $vf1x, $vf2y       # 0010000C
        vcallms 0                    # 00100010
        jr    $ra                    # 00100014
        nop                          # 00100018
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.cop2, size_t{4});
    CHECK_EQ(stats.vu0, size_t{3});
    // The fields as constants, and the flags where the block lets them go.
    CHECK_CONTAINS(code, "PS2N_VU0(acc, 18u, 0x00100004u, VMUL(PS2N_VU0_FLAGS, 14, 1, 2, 3));");   // the addition's 9 and its own 9
    CHECK_CONTAINS(code, "PS2N_VU0(acc, 9u, 0x00100008u, VADDbc(PS2N_VU0_FLAGS, 15, 3, 1, 2, 0));");
    CHECK_CONTAINS(code, "PS2N_VU0(acc, 9u, 0x0010000Cu, VDIV(PS2N_VU0_FLAGS, 1, 0, 2, 1));");
    CHECK_CONTAINS(code, "PS2N_VCALLMS(acc, 9u, 0x00100010u, 0x4A000038u);");
    // $v0 stays in its local past the three VU0 instructions and VCALLMS.
    const size_t vcallms = code.find("PS2N_VCALLMS(");
    const size_t put = code.find("PS2N_PUT(2);");
    CHECK(vcallms != std::string::npos && put != std::string::npos && put > vcallms);
}

TEST_CASE(cop2_instructions_have_what_their_one_block_decides_written_in) {
    // One block, from _start to the jump's delay slot: what PCSX2's recompiler
    // decides of each COP2 instruction is the same wherever compiled code runs
    // it, so the recompiler writes it in (ps2n/rec_cop2.h). CFC2: the VU0
    // instruction after it has VU0's micro program finished first
    // (COP2MicroFinishPass). VMUL: nothing, its flags overwritten before the
    // block ends. VADDx: its flags reach the registers (COP2FlagHackPass).
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: cfc2  $v0, $vi16             # 00100000
        vmul.xyz $vf1, $vf2, $vf3    # 00100004
        vaddx.xyzw $vf3, $vf1, $vf2x # 00100008
        jr    $ra                    # 0010000C
        nop                          # 00100010
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats, true);
    CHECK_CONTAINS(code, "PS2N_COP2_MOVE_DECIDED(acc, 9u, 0x00100000u, 0x0100u, (void)0, PS2N_GET(2), "
                         "g2 = static_cast<uint64_t>(static_cast<int64_t>(VU0.VI[16].SL)));");
    CHECK_CONTAINS(code, "PS2N_VU0_DECIDED(acc, 9u, 0x00100004u, 0x0000u, VMUL(PS2N_VU0_FLAGS, 14, 1, 2, 3));");
    CHECK_CONTAINS(code, "PS2N_VU0_DECIDED(acc, 9u, 0x00100008u, 0x6000u, VADDbc(PS2N_VU0_FLAGS, 15, 3, 1, 2, 0));");
    // The image's table, which the runtime compares with its record.
    CHECK_CONTAINS(code, "static const Cop2Decided cop2_decided[] = {\n\t{0x00100000u, 0x0100u}, {0x00100004u, 0x0000u}, {0x00100008u, 0x6000u},\n};");
    CHECK_CONTAINS(code, "\tcop2_decided, 3, 1,\n");
    CHECK_EQ(stats.cop2Decided.size(), size_t{3});
}

TEST_CASE(cop2_instructions_are_decided_for_the_flag_hack_the_game_is_played_with) {
    // The block above for a game played with PCSX2's mVU flag hack off
    // (--cop2-flag-hack off; docs/adr/0069): every VU0 instruction's flags
    // reach the registers, VMUL's too, and the image's table says what its
    // decisions were made with.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: cfc2  $v0, $vi16             # 00100000
        vmul.xyz $vf1, $vf2, $vf3    # 00100004
        vaddx.xyzw $vf3, $vf1, $vf2x # 00100008
        jr    $ra                    # 0010000C
        nop                          # 00100010
)");
    GenerateOptions options;
    options.id = "test";
    options.cop2Decide = true;
    options.cop2FlagHack = false;
    GenerateStats stats;
    const std::string code = generate(analyze(elf), options, &stats);
    CHECK_CONTAINS(code, "PS2N_VU0_DECIDED(acc, 9u, 0x00100004u, 0x6000u, VMUL(PS2N_VU0_FLAGS, 14, 1, 2, 3));");
    CHECK_CONTAINS(code, "PS2N_VU0_DECIDED(acc, 9u, 0x00100008u, 0x6000u, VADDbc(PS2N_VU0_FLAGS, 15, 3, 1, 2, 0));");
    CHECK_CONTAINS(code, "\tcop2_decided, 3, 0,\n");
}

TEST_CASE(fpu_instructions_are_those_of_the_clamping_mode_full_where_the_game_is_played_in_it) {
    // For a game played in the EE FPU's clamping mode Full (--fpu-full on;
    // docs/adr/0069) the instructions it changes are ps2n::ee::val::full's
    // (ops_fpu_full.h), with one of their own for each into the accumulator;
    // the others stay what they are, and the image's table says what its code
    // was made for.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: add.s $f0, $f1, $f2        # 00100000
        mula.s $f3, $f4            # 00100004
        madda.s $f5, $f6           # 00100008
        suba.s $f5, $f6            # 0010000C
        adda.s $f5, $f6            # 00100010
        msuba.s $f5, $f6           # 00100014
        msub.s $f7, $f5, $f6       # 00100018
        sqrt.s $f8, $f7            # 0010001C
        neg.s $f9, $f8             # 00100020
        c.lt.s $f8, $f9            # 00100024
        c.f.s $f8, $f9             # 00100028
        cvt.w.s $f10, $f9          # 0010002C
        mov.s $f11, $f10           # 00100030
        mfc1  $v0, $f11            # 00100034
        jr    $ra                  # 00100038
        nop                        # 0010003C
)");
    GenerateOptions options;
    options.id = "test";
    options.cop2Decide = false;
    options.fpuFull = true;
    const std::string code = generate(analyze(elf), options);
    CHECK_CONTAINS(code, "f0 = val::full::ADD_S(f1, f2);");
    CHECK_CONTAINS(code, "facc = val::full::MULA_S(f3, f4);");
    CHECK_CONTAINS(code, "facc = val::full::MADDA_S(facc, f5, f6);");
    CHECK_CONTAINS(code, "facc = val::full::SUBA_S(f5, f6);");
    CHECK_CONTAINS(code, "facc = val::full::ADDA_S(f5, f6);");
    CHECK_CONTAINS(code, "facc = val::full::MSUBA_S(facc, f5, f6);");
    CHECK_CONTAINS(code, "f7 = val::full::MSUB_S(facc, f5, f6);");
    CHECK_CONTAINS(code, "f8 = val::full::SQRT_S(f7);");
    CHECK_CONTAINS(code, "f9 = val::full::NEG_S(f8);");
    CHECK_CONTAINS(code, "fpu::setCondition(val::full::C_LT_S(f8, f9));");
    CHECK_CONTAINS(code, "fpu::setCondition(false);");
    CHECK_CONTAINS(code, "f10 = val::CVT_W_S(f9);");
    CHECK_CONTAINS(code, "f11 = f10;");
    CHECK_CONTAINS(code, "val::MFC1(f11)");
    CHECK_CONTAINS(code, "\tcop2_decided, 0, 5,\n");   // the flag hack, and Full
    // Without it, the other modes' everywhere.
    CHECK(generateFor(elf).find("val::full") == std::string::npos);
    CHECK_CONTAINS(generateFor(elf), "facc = val::MUL_S(f3, f4);");
    CHECK_CONTAINS(generateFor(elf), "\tcop2_decided, 0, 1,\n");
}

TEST_CASE(vu0_instructions_are_made_for_the_clamp_mode_the_game_is_played_in) {
    // For a game played in one of VU0's clamp modes (--vu0-clamp; docs/adr/0097)
    // every file of the image defines it before ps2n/recomp.h, which has it as
    // a constant then, and the image's table says so: kVu0ClampFixed (16), and
    // the mode in the two bits from 5.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: vadd.xyzw $vf1, $vf2, $vf3   # 00100000
        jr    $ra                    # 00100004
        nop                          # 00100008
)");
    GenerateOptions options;
    options.id = "test";
    options.cop2Decide = false;
    options.vu0Clamp = 0;
    std::string code = generate(analyze(elf), options);
    CHECK_CONTAINS(code, "#define PS2N_VU0_CLAMP 0\n#include \"ps2n/recomp.h\"\n");
    CHECK_CONTAINS(code, "\tcop2_decided, 0, 17,\n");    // the flag hack, and None
    options.vu0Clamp = 3;
    code = generate(analyze(elf), options);
    CHECK_CONTAINS(code, "#define PS2N_VU0_CLAMP 3\n#include \"ps2n/recomp.h\"\n");
    CHECK_CONTAINS(code, "\tcop2_decided, 0, 113,\n");   // and Extra + Preserve Sign
    // Without it they read the mode as they run.
    CHECK(generateFor(elf).find("PS2N_VU0_CLAMP") == std::string::npos);
    CHECK_CONTAINS(generateFor(elf), "\tcop2_decided, 0, 1,\n");
}

TEST_CASE(the_clamp_mode_matters_to_every_vu0_macro_instruction) {
    // What the runtime looks for in a block of code made for another mode than
    // the machine is in (CompiledCodeCanRun): a COP2 instruction with its CO
    // bit, whatever it computes.
    using ps2n::r5900::cop2::clampMatters;
    CHECK(clampMatters(0x4BE31068u));    // vadd.xyzw $vf1, $vf2, $vf3
    CHECK(clampMatters(0x4A0003BFu));    // vwaitq
    CHECK(!clampMatters(0x484E8000u));   // cfc2 $t6, $vi16
    CHECK(!clampMatters(0x49000000u));   // bc2f
    CHECK(!clampMatters(0xD8000000u));   // lqc2 $vf0, 0($zero)
    CHECK(!clampMatters(0x46000000u));   // add.s $f0, $f0, $f0
}

TEST_CASE(cop2_instructions_ask_where_their_blocks_decide_differently) {
    // `mid` is a leader (the branch at `other` goes there). From _start the
    // block may end before it, where a block exists there already, or run on
    // to the jump's delay slot: VMUL's flags reach the registers in the first
    // and not in the second. VADDx is in the second, and in the block that
    // begins at `mid`, where it is the first VU0 instruction. So both ask.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: vmul.xyz $vf1, $vf2, $vf3    # 00100000
mid:    vaddx.xyzw $vf3, $vf1, $vf2x # 00100004
        jr    $ra                    # 00100008
        nop                          # 0010000C
other:  beq   $zero, $zero, mid      # 00100010
        nop                          # 00100014
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats, true);
    CHECK_CONTAINS(code, "PS2N_VU0(acc, 9u, 0x00100000u, VMUL(PS2N_VU0_FLAGS, 14, 1, 2, 3));");
    CHECK_CONTAINS(code, "PS2N_VU0(acc, 9u, 0x00100004u, VADDbc(PS2N_VU0_FLAGS, 15, 3, 1, 2, 0));");
    CHECK(code.find("_DECIDED") == std::string::npos);
    CHECK_CONTAINS(code, "\tcop2_decided, 0, 1,\n");
}

TEST_CASE(loads_and_stores_tell_the_runtime_when_memory_is_not_plain) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: lui   $v0, 0x1000          # 00100000
        lw    $v1, 0($v0)          # 00100004  an EE timer: PCSX2's recompiler ends the block after it
        sw    $v1, 16($sp)         # 00100008
        jr    $ra                  # 0010000C
        lw    $a0, 0($a1)          # 00100010
)");
    const Program prog = analyze(elf);
    // The instruction after the timer read is where the next block begins.
    CHECK(prog.functions[0].leaders == (std::vector<uint32_t>{0x00100000u, 0x00100008u}));

    GenerateOptions go;
    go.id = "test";
    const std::string code = generate(prog, go);
    CHECK_CONTAINS(code, "PS2N_LOAD_ENDS(ends, g3, int32_t, mem32_t, static_cast<uint32_t>(g2) + static_cast<uint32_t>(0), 0x00100004u, (void)0);");
    CHECK_CONTAINS(code, "if (ends) [[unlikely]]");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 23u, 0x00100008u);");
    CHECK_CONTAINS(code, "PS2N_STORE(mem32_t, static_cast<uint32_t>(g29) + static_cast<uint32_t>(16), g3, 0x00100008u, (void)0);");
    CHECK_CONTAINS(code, "PS2N_LOAD(g4, int32_t, mem32_t, static_cast<uint32_t>(g5) + static_cast<uint32_t>(0), 0x00100010u, (void)0);");
}

TEST_CASE(a_block_is_never_carried_across_a_page_boundary_unasked) {
    // PCSX2's recompiler ends a block at a 4 KB page boundary, so the
    // boundary is a leader, and the code that reaches it asks whether its
    // block ends there.
    std::string source = "        .text\n        .globl _start\n_start:\n";
    for (int i = 0; i < 1026; i++) source += "        addiu $v0, $v0, 1\n";
    source += "        jr $ra\n        nop\n";
    const ElfFile elf = assemble(source.c_str());
    const Program prog = analyze(elf);
    CHECK(prog.functions[0].leaders == (std::vector<uint32_t>{0x00100000u, 0x00101000u}));

    GenerateOptions go;
    go.id = "test";
    go.comments = false;
    const std::string code = generate(prog, go);
    CHECK_CONTAINS(code, "if ((ps2n_end & kBlockEndMask) != 0x00101000u)");
    CHECK_CONTAINS(code, "acc += 9216u;");                      // 1024 instructions of 9
    CHECK_CONTAINS(code, "goto M_00101000;");
    CHECK_CONTAINS(code, "PS2N_SPLIT_END(acc, 9216u, 0x00101000u);");
    CHECK_CONTAINS(code, "L_00101000:\n\tPS2N_BLOCK_START(blocks[1], 0x00101000u);\nM_00101000:\n");
}

TEST_CASE(fpu_instructions_call_the_fpu_semantics) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: add.s $f0, $f1, $f2        # 00100000
        lwc1  $f3, 16($sp)         # 00100004
        c.lt.s $f1, $f2            # 00100008
        bc1t  1f                   # 0010000C
        mfc1  $v0, $f0             # 00100010
        sqrt.s $f4, $f5            # 00100014
1:      jr    $ra                  # 00100018
        madd.s $f6, $f7, $f8       # 0010001C
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.delegated, size_t{0});
    CHECK_CONTAINS(code, "f0 = val::ADD_S(f1, f2);");
    CHECK_CONTAINS(code, "PS2N_LOAD_F(f3, static_cast<uint32_t>(g29) + static_cast<uint32_t>(16), 0x00100004u, (void)0);");
    CHECK_CONTAINS(code, "fpu::setCondition(val::C_LT_S(f1, f2));");
    CHECK_CONTAINS(code, "const bool taken = fpuCondition();");
    CHECK_CONTAINS(code, "g2 = val::MFC1(f0);");
    CHECK_CONTAINS(code, "f4 = val::SQRT_S(f5);");
    CHECK_CONTAINS(code, "f6 = val::MADD_S(facc, f7, f8);");
    // The FPU's registers are held in locals as the general ones are, and put
    // back with them at the end of the block.
    CHECK_CONTAINS(code, "PS2N_GET_F(1);");
    CHECK_CONTAINS(code, "PS2N_GET_ACC();");
    CHECK_CONTAINS(code, "PS2N_PUT(2); PS2N_PUT_F(0); PS2N_PUT_F(3);");
    CHECK_CONTAINS(code, "val::Fpr f0 = {}, f1 = {}, f2 = {}, f3 = {}, f4 = {}, f5 = {}, f6 = {}, f7 = {}, f8 = {}, facc = {};");
    // The square root is carried into the code after the label, unless the
    // block was cut short there; the block ends with the return and the
    // multiply-add in its delay slot.
    CHECK_CONTAINS(code, strprintf("acc += %uu;", static_cast<unsigned>(r5900::cycles(r5900::Op::SQRT_S))));
    CHECK_CONTAINS(code, strprintf("PS2N_SPLIT_END(acc, %uu, 0x00100018u);", static_cast<unsigned>(r5900::cycles(r5900::Op::SQRT_S))));
    CHECK_CONTAINS(code, strprintf("PS2N_BLOCK_END(acc, %uu, target);",
                                   static_cast<unsigned>(r5900::cycles(r5900::Op::JR) + r5900::cycles(r5900::Op::MADD_S))));
}

TEST_CASE(fpu_registers_stay_in_their_locals_to_the_store) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: mtc1  $a0, $f1             # 00100000
        mov.s $f2, $f1             # 00100004
        swc1  $f2, 8($sp)          # 00100008
        jr    $ra                  # 0010000C
        nop                        # 00100010
)");
    const std::string code = generateFor(elf);
    CHECK_CONTAINS(code, "f1 = val::MTC1(g4);");
    CHECK_CONTAINS(code, "f2 = f1;");
    // The store takes the register's 32 bits from its local (recomp.h).
    CHECK_CONTAINS(code, "PS2N_STORE_F(static_cast<uint32_t>(g29) + static_cast<uint32_t>(8), f2, 0x00100008u, (void)0);");
    CHECK_CONTAINS(code, "val::Fpr f1 = {}, f2 = {};");
}

TEST_CASE(captured_entries_become_block_leaders) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: addiu $v0, $zero, 1        # 00100000
        addiu $v0, $v0, 1          # 00100004
        jr    $ra                  # 00100008
        nop                        # 0010000C
)");
    Options options;
    options.capture.entries = {0x00100004u, 0x00200000u};
    const Program prog = analyze(elf, options);
    CHECK(prog.functions[0].leaders == (std::vector<uint32_t>{0x00100000u, 0x00100004u}));
    CHECK_EQ(prog.notes.size(), size_t{1});   // the address outside the code is reported, not used

    GenerateOptions go;
    go.id = "test";
    const std::string code = generate(prog, go);
    // Reaching the new leader from the instruction before it, the block goes
    // on with 9 carried over, unless it was cut short there.
    CHECK_CONTAINS(code, "if ((ps2n_end & kBlockEndMask) != 0x00100004u)");
    CHECK_CONTAINS(code, "acc += 9u;");
    CHECK_CONTAINS(code, "PS2N_SPLIT_END(acc, 9u, 0x00100004u);");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 27u, target);");
}

TEST_CASE(idle_loops_are_marked) {
    // A loop that only loads and tests does the same thing every time round:
    // its time is skipped, if the block that runs it began at its start and
    // was not cut short, which the runtime knows. One that counts is never one.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: lw    $v0, 0($a0)          # 00100000
        beqz  $v0, _start          # 00100004
        nop                        # 00100008
1:      addiu $v1, $v1, 1          # 0010000C
        bne   $v1, $a1, 1b         # 00100010
        nop                        # 00100014
2:      b     2b                   # 00100018
        nop                        # 0010001C
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.idleLoops, size_t{2});
    // lw 14 + beq 11 + nop 9; the last argument says when the branch goes back.
    CHECK_CONTAINS(code, "PS2N_BLOCK_END_LOOP(acc, 34u, taken ? 0x00100000u : 0x0010000Cu, taken);");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END(acc, 29u, taken ? 0x0010000Cu : 0x00100018u);");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END_LOOP(acc, 20u, 0x00100018u, true);");

    // The test itself, as PCSX2's recompiler has it.
    r5900::WaitLoopScan scan;
    scan.add(0x8C820000u);   // lw $v0, 0($a0): reads $a0, which the loop never writes
    CHECK(scan.idle);
    scan.add(0x24840004u);   // addiu $a0, $a0, 4: writes a register the loop has read
    CHECK(!scan.idle);

    r5900::WaitLoopScan constant;
    constant.add(0x3C021000u);   // lui $v0, 0x1000: a constant
    constant.add(0x8C430000u);   // lw $v1, 0($v0): loaded through it
    constant.add(0x30630001u);   // andi $v1, $v1, 1: still nothing but loaded values
    CHECK(constant.idle);
    constant.add(0xAC430000u);   // sw: a store changes the machine
    CHECK(!constant.idle);
}

TEST_CASE(loops_that_may_reach_a_fixed_point_are_marked) {
    // A loop of one block that loads, computes and stores, and writes no
    // register it reads before writing it: once a time round has stored only
    // what memory held, the times round after it up to the next event test
    // are not run. One that counts writes a register it reads first, and
    // never reaches one. One that only loads may be an idle loop of PCSX2's
    // recompiler, and keeps that treatment.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: lw    $v0, 0($a0)          # 00100000
        sw    $v0, 4($a0)          # 00100004
        beq   $v0, $a1, _start     # 00100008
        sw    $zero, 8($a0)        # 0010000C
1:      addiu $v1, $v1, 1          # 00100010
        sw    $v1, 0($a0)          # 00100014
        bne   $v1, $a1, 1b         # 00100018
        nop                        # 0010001C
2:      lw    $v0, 0($a0)          # 00100020
        beqz  $v0, 2b              # 00100024
        nop                        # 00100028
        jr    $ra                  # 0010002C
        nop                        # 00100030
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.fixedLoops, size_t{1});
    CHECK_EQ(stats.idleLoops, size_t{1});
    CHECK_EQ(stats.waitLoops, size_t{0});
    CHECK_CONTAINS(code, "bool ps2n_same = false;");
    CHECK_CONTAINS(code, "ps2n_same = true;");
    // lw 14 + sw 14 + beq 11 + sw 14 in the delay slot; the loop's start, and its leader.
    CHECK_CONTAINS(code, "PS2N_BLOCK_END_FIXED(acc, 53u, taken ? 0x00100000u : 0x00100010u, 0x00100000u, blocks[0]);");
    // Its stores compare, the delay slot's too; its load is kept from being
    // one that changed nothing when it is not of plain memory, unless what it
    // reads there is a register a read does not change.
    CHECK_CONTAINS(code, "PS2N_STORE_SAME(mem32_t, static_cast<uint32_t>(g4) + static_cast<uint32_t>(4), g2,");
    CHECK_CONTAINS(code, "PS2N_STORE_SAME(mem32_t, static_cast<uint32_t>(g4) + static_cast<uint32_t>(8), uint64_t{0},");
    CHECK_CONTAINS(code, ", 0x00100000u, ps2n_same &= ::ps2n::ee::readChangesNothing(ps2n_a));");
    // The other loops end their blocks as before.
    CHECK_CONTAINS(code, "PS2N_STORE(mem32_t, static_cast<uint32_t>(g4) + static_cast<uint32_t>(0), g3,");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END_LOOP(acc, 34u, taken ? 0x00100020u : 0x0010002Cu, taken);");
}

TEST_CASE(loops_a_program_only_waits_in_are_marked) {
    // A loop of several blocks, or one that counts, in which nothing changes
    // from one time round to the next but the count: the times round after
    // one that went by without an event are not run, up to the one in which
    // an event comes due or the count runs out (ADR 0075). The first is what
    // a game's library waits with for an interrupt handler to clear a word,
    // giving up after a while; the second tests the count after taking it
    // down; the third only counts up, in one block.
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: beqz  $v1, 1f              # 00100000
        nop                        # 00100004
        lw    $v0, 0($a0)          # 00100008
        bnezl $v0, _start          # 0010000C
        addiu $v1, $v1, -1         # 00100010
1:      lw    $v0, 0($a0)          # 00100014
        addiu $v1, $v1, -1         # 00100018
        beqz  $v1, 2f              # 0010001C
        nop                        # 00100020
        bnez  $v0, 1b              # 00100024
        nop                        # 00100028
2:      lw    $v0, 0($a0)          # 0010002C
        bnez  $v0, 2b              # 00100030
        addiu $v1, $v1, 1          # 00100034
        jr    $ra                  # 00100038
        nop                        # 0010003C
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    CHECK_EQ(stats.waitLoops, size_t{3});
    CHECK_EQ(stats.fixedLoops, size_t{0});
    CHECK_EQ(stats.idleLoops, size_t{0});
    CHECK_CONTAINS(code, "bool ps2n_same = false;");

    // The first: beqz 11 + nop 9 in one block, lw 14 + bnezl 11 + addiu 9 in
    // the other. The branch out says whether the loop goes on, and names its
    // block; the branch back has a time round's cycles, the times round the
    // count allows (it is tested before it is taken down: as many as it holds)
    // and what takes the count on. Out of the loop the other way, no time
    // round is one any more.
    CHECK_CONTAINS(code, "PS2N_BLOCK_END_WAIT(acc, 20u, taken ? 0x00100014u : 0x00100008u, !taken, 0x00100000u, blocks[0]);");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END_WAIT_BACK(acc, 34u, 0x00100000u, true, 0x00100008u, blocks[1], "
                         "::ps2n::ee::blockCycles(20u) + ::ps2n::ee::blockCycles(34u), static_cast<uint32_t>(g3), "
                         "g3 = ::ps2n::ee::countedOn(g3, ps2n_rounds, -1); PS2N_PUT(3));");
    CHECK_CONTAINS(code, "ps2n_same = false;");
    CHECK_CONTAINS(code, ", 0x00100008u, ps2n_same &= ::ps2n::ee::readChangesNothing(ps2n_a));");

    // The second: lw 14 + addiu 9 + beqz 11 + nop 9, then bnez 11 + nop 9. The
    // count is tested after it is taken down: one time round fewer.
    CHECK_CONTAINS(code, "PS2N_BLOCK_END_WAIT(acc, 43u, taken ? 0x0010002Cu : 0x00100024u, !taken, 0x00100014u, blocks[2]);");
    CHECK_CONTAINS(code, "PS2N_BLOCK_END_WAIT_BACK(acc, 20u, taken ? 0x00100014u : 0x0010002Cu, taken, 0x00100024u, blocks[3], "
                         "::ps2n::ee::blockCycles(43u) + ::ps2n::ee::blockCycles(20u), static_cast<uint32_t>(g3) - 1u, "
                         "g3 = ::ps2n::ee::countedOn(g3, ps2n_rounds, -1); PS2N_PUT(3));");

    // The third: one block, a count nothing tests.
    CHECK_CONTAINS(code, "PS2N_BLOCK_END_WAIT_BACK(acc, 34u, taken ? 0x0010002Cu : 0x00100038u, taken, 0x0010002Cu, blocks[4], "
                         "::ps2n::ee::blockCycles(34u), ~uint64_t{0}, g3 = ::ps2n::ee::countedOn(g3, ps2n_rounds, 1); PS2N_PUT(3));");

    // Not such loops: a count something else reads, a count compared with
    // another register, a count in steps of two, two counts, a likely branch
    // out on the way, and a branch out that stays inside.
    const auto none = [](const char* loop) {
        const std::string source = std::string("        .text\n        .globl _start\n_start:\n") + loop + "        jr    $ra\n        nop\n";
        const ElfFile other = assemble(source.c_str());
        GenerateStats s;
        generateFor(other, &s);
        return s.waitLoops == 0;
    };
    CHECK(none("1:      lw    $v0, 0($a0)\n        addu  $a1, $v1, $v0\n        bnez  $v0, 1b\n        addiu $v1, $v1, -1\n"));
    CHECK(none("1:      lw    $v0, 0($a0)\n        addiu $v1, $v1, -1\n        bne   $v1, $a1, 1b\n        nop\n"));
    CHECK(none("1:      lw    $v0, 0($a0)\n        bnez  $v0, 1b\n        addiu $v1, $v1, -2\n"));
    CHECK(none("1:      lw    $v0, 0($a0)\n        addiu $a1, $a1, 1\n        bnez  $v0, 1b\n        addiu $v1, $v1, -1\n"));
    CHECK(none("1:      beqzl $v1, 2f\n        nop\n        lw    $v0, 0($a0)\n        bnez  $v0, 1b\n        addiu $v1, $v1, -1\n2:\n"));
    CHECK(none("1:      beqz  $a1, 2f\n        nop\n        lw    $v0, 0($a0)\n2:      bnez  $v0, 1b\n        addiu $v1, $v1, -1\n"));
    // And a count the loop goes on with while it is zero is no count to wait on.
    CHECK(none("1:      bnez  $v1, 2f\n        nop\n        lw    $v0, 0($a0)\n        bnez  $v0, 1b\n        addiu $v1, $v1, -1\n2:\n"));
}

TEST_CASE(a_large_program_is_spread_over_several_files) {
    const ElfFile elf = assemble(kCallsAndBranches);
    const Program prog = analyze(elf);

    GenerateOptions go;
    go.id = "test";
    go.parts = 2;
    const std::vector<GeneratedFile> files = generateFiles(prog, go);
    CHECK_EQ(files.size(), size_t{3});
    CHECK(files[0].suffix == ".cpp" && files[1].suffix == "_part001.cpp" && files[2].suffix == "_part002.cpp");

    // The main file holds the tables and no function: it declares every
    // function, and the table of each part. Nothing is local to a file.
    CHECK(!contains(files[0].text, "#include \"test"));
    CHECK_CONTAINS(files[0].text, "\nextern const ImageInfo image;");
    CHECK_CONTAINS(files[0].text, "\nextern uint32_t blocks_part001[];");
    CHECK_CONTAINS(files[0].text, "\nextern uint32_t blocks_part002[];");
    CHECK_CONTAINS(files[0].text, "\nuint32_t PS2N_CC fn_00100000(uint32_t pc);");
    CHECK_CONTAINS(files[0].text, "\nuint32_t PS2N_CC fn_00100028(uint32_t pc);");
    CHECK_CONTAINS(files[0].text, "static const FunctionInfo functions[] = {");
    CHECK_CONTAINS(files[0].text, "{0x00100000u, 0x00100020u, &fn_00100000, 0, 4, 0, 0, &blocks_part001[0]},");
    CHECK_CONTAINS(files[0].text, "{0x00100028u, 0x00100030u, &fn_00100028, 4, 1, 0, 0, &blocks_part002[0]},");
    CHECK_CONTAINS(files[0].text, "const ImageInfo image = {");
    CHECK(!contains(files[0].text, "PS2N_BLOCK_START"));

    // The functions follow each other in address order: eight instructions in
    // the first part, two in the second. Each part holds its own functions'
    // table, and declares what its code names: a call across parts is the
    // same call.
    CHECK_CONTAINS(files[1].text, "\nuint32_t blocks_part001[4];");
    CHECK_CONTAINS(files[1].text, "\nuint32_t PS2N_CC fn_00100000(uint32_t pc);");
    CHECK_CONTAINS(files[1].text, "\nuint32_t PS2N_CC fn_00100028(uint32_t pc);");
    CHECK_CONTAINS(files[1].text, "\nuint32_t PS2N_CC fn_00100000(uint32_t pc)\n{");
    CHECK_CONTAINS(files[1].text, "PS2N_BLOCK_START(blocks_part001[3], 0x00100018u);");
    CHECK_CONTAINS(files[1].text, "PS2N_CALL(fn_00100028, 0x00100028u, 0x00100014u);");
    CHECK(!contains(files[1].text, "fn_00100028(uint32_t pc)\n{"));
    CHECK_CONTAINS(files[2].text, "\nuint32_t blocks_part002[1];");
    CHECK_CONTAINS(files[2].text, "\nuint32_t PS2N_CC fn_00100028(uint32_t pc)\n{");
    CHECK_CONTAINS(files[2].text, "PS2N_BLOCK_START(blocks_part002[0], 0x00100028u);");
    CHECK(!contains(files[2].text, "fn_00100000"));

    // One part is one file, with everything local to it, as before. (Micro
    // code and IOP code in parts have a header as well.)
    CHECK(generatedSuffixes(1) == std::vector<std::string>{".cpp"});
    CHECK(generatedSuffixes(2) == (std::vector<std::string>{".cpp", ".h", "_part001.cpp", "_part002.cpp"}));
    const std::string single = generateFor(elf);
    CHECK_CONTAINS(single, "static uint32_t PS2N_CC fn_00100000(uint32_t pc)\n{");
    CHECK_THROWS(generate(prog, go));   // generate() is for one part
}

TEST_CASE(a_file_is_what_it_is_whatever_the_others_hold) {
    // By spans of addresses, as the code a game ran outside its executable is
    // put: a function added goes into the file of its span, and the other
    // files come out as they were, byte for byte (ADR 0074).
    const auto piece = [](uint32_t at, std::vector<uint32_t> words) {
        ElfFile::Piece p{hex32(at), at, {}};
        for (uint32_t w : words)
            for (int i = 0; i < 4; ++i) p.bytes.push_back(static_cast<uint8_t>(w >> (8 * i)));
        return p;
    };
    std::vector<ElfFile::Piece> pieces = {
        piece(0x00100000u, {0x0C040040u, 0, 0x03E00008u, 0}),            // jal 0x00100100; nop; jr $ra; nop
        piece(0x00100100u, {0x24020001u, 0x03E00008u, 0}),               // li $v0, 1; jr $ra; nop
        piece(0x00110000u, {0x24020002u, 0x0C044040u, 0, 0x03E00008u, 0}),   // li $v0, 2; jal 0x00110100; nop; jr $ra; nop
        piece(0x00110100u, {0x03E00008u, 0}),                            // jr $ra; nop
    };
    const ElfFile before = ElfFile::fromPieces("before", 0x00100000u, pieces);
    // The same, and a function more in the first span, between the others.
    pieces.push_back(piece(0x00100200u, {0x24020003u, 0x03E00008u, 0}));   // li $v0, 3; jr $ra; nop
    const ElfFile after = ElfFile::fromPieces("after", 0x00100000u, pieces);
    const auto filesOf = [&](const ElfFile& elf, std::vector<uint32_t> starts) {
        Options o;
        o.useSymbols = false;
        o.followCode = true;
        o.capture.entries = std::move(starts);
        GenerateOptions go;
        go.id = "test_outside";
        go.kind = 2;
        go.name = "test.elf, the code it ran outside its executable";
        go.crc = 0x12345678u;
        go.addressSpan = 0x10000;
        return generateFiles(analyze(elf, o), go);
    };
    const std::vector<GeneratedFile> one = filesOf(before, {0x00110000u});
    const std::vector<GeneratedFile> two = filesOf(after, {0x00110000u, 0x00100200u});
    CHECK_EQ(one.size(), size_t{3});
    CHECK_EQ(two.size(), size_t{3});
    if (one.size() == 3 && two.size() == 3) {
        CHECK(one[1].suffix == "_at00100000.cpp" && one[2].suffix == "_at00110000.cpp");
        CHECK(two[1].suffix == one[1].suffix && two[2].suffix == one[2].suffix);
        CHECK_CONTAINS(one[1].text, "\nuint32_t blocks_at00100000[");
        CHECK_CONTAINS(one[2].text, "PS2N_CALL(fn_00110100, 0x00110100u,");
        // The first span's file has the function more; the second's is the same.
        CHECK(two[1].text != one[1].text);
        CHECK_CONTAINS(two[1].text, "fn_00100200(uint32_t pc)\n{");
        CHECK(two[2].text == one[2].text);
        // The tables are another.
        CHECK(two[0].text != one[0].text);
    }
    Options o;
    o.followCode = true;
    GenerateOptions go;
    go.id = "test";
    go.addressSpan = 0x18000;   // not a power of two
    CHECK_THROWS(generateFiles(analyze(before, o), go));
}

// A branch may go to the instruction in another's delay slot: the code is
// followed on from there as well, past where that other branch leaves.
TEST_CASE(code_is_followed_on_from_a_delay_slot_that_a_branch_goes_to) {
    std::vector<uint32_t> words = {
        0x10800004u,   // 00100000  beqz $a0, 0x00100014
        0x00000000u,   // 00100004
        0x24020001u,   // 00100008  li $v0, 1
        0x00000000u,   // 0010000C
        0x10000005u,   // 00100010  b 0x00100028
        0x24030002u,   // 00100014  li $v1, 2
        0x27BDFFF0u,   // 00100018  addiu $sp, $sp, -0x10: as a function may begin
        0x24630001u,   // 0010001C  addiu $v1, $v1, 1
        0x27BD0010u,   // 00100020  addiu $sp, $sp, 0x10
        0x00000000u,   // 00100024
        0x03E00008u,   // 00100028  jr $ra
        0x00000000u,   // 0010002C
    };
    const auto followed = [&] {
        ElfFile::Piece piece{"slot", 0x00100000u, {}};
        for (uint32_t w : words)
            for (int i = 0; i < 4; ++i) piece.bytes.push_back(static_cast<uint8_t>(w >> (8 * i)));
        const ElfFile elf = ElfFile::fromPieces("slot", 0x00100000u, {piece});
        Options o;
        o.followCode = true;
        o.functionsAtEntries = true;
        o.capture.entries = {0x00100018u};
        std::vector<std::pair<uint32_t, uint32_t>> found;
        for (const Function& f : analyze(elf, o).functions) found.push_back({f.start, f.end});
        return found;
    };
    using Found = std::vector<std::pair<uint32_t, uint32_t>>;
    CHECK(followed() == (Found{{0x00100000u, 0x00100030u}}));
    // Where no branch goes there, nothing goes on to what comes after it.
    words[0] = 0;
    CHECK(followed() == (Found{{0x00100000u, 0x00100018u}, {0x00100018u, 0x00100030u}}));
}

TEST_CASE(timeout_loops_are_not_run) {
    // PCSX2's recompiler does not run a loop of nops that counts a register
    // down; it lets eight cycles a count pass instead. The test for such a
    // loop is its own (ps2n/waitloop.h).
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: lui   $v0, 0x10            # 00100000
1:      nop                        # 00100004  ps2sdk's delay loop
        nop                        # 00100008
        addiu $v0, $v0, -1         # 0010000C
        bne   $v0, $zero, 1b       # 00100010
        nop                        # 00100014
2:      nop                        # 00100018  the decrement in the delay slot: an ordinary loop
        bne   $v1, $zero, 2b       # 0010001C
        addiu $v1, $v1, -1         # 00100020
        jr    $ra                  # 00100024
        nop                        # 00100028
)");
    const Program prog = analyze(elf);
    const auto read = [&](uint32_t a) { return prog.inCode(a) ? prog.word(a) : 0xFFFFFFFFu; };

    const r5900::TimeoutLoop loop = r5900::findTimeoutLoop(0x00100004u, read);
    CHECK(loop.found);
    CHECK_EQ(loop.reg, 2u);                 // $v0
    CHECK_EQ(loop.end, 0x00100018u);        // after the delay slot
    CHECK(!r5900::findTimeoutLoop(0x00100000u, read).found);   // the block must begin where the branch goes
    CHECK(!r5900::findTimeoutLoop(0x00100008u, read).found);
    CHECK(!r5900::findTimeoutLoop(0x00100018u, read).found);   // the decrement comes after the branch

    // The scan the runtime feeds as it forms a block: every instruction up to
    // and including the branch, each with the word after it.
    r5900::TimeoutLoopScan scan;
    for (uint32_t a = 0x00100004u; a <= 0x00100010u; a += 4) scan.add(read(a), read(a + 4));
    CHECK(scan.possible);
    CHECK_EQ(scan.reg, 2);

    // Generated code has nothing for it: the runtime finds such a block when
    // it forms it and lets its time pass itself. The loop is compiled all the
    // same, for when PCSX2's setting switches the skip off.
    const std::string code = generateFor(elf);
    CHECK_CONTAINS(code, "L_00100004:\n\tPS2N_BLOCK_START(blocks[1], 0x00100004u);");
    CHECK_CONTAINS(code, "g2 = val::ADDIU(g2, -1);");
}

TEST_CASE(what_is_not_a_timeout_loop) {
    // One instruction word per case, in the place of the decrement or of the
    // branch of the loop: nop; <decrement>; <branch back to the nop>; nop.
    const auto found = [](uint32_t decrement, uint32_t branch, uint32_t slot = 0, uint32_t start = 0x00100000u) {
        const uint32_t words[] = {0, decrement, branch, slot};
        return r5900::findTimeoutLoop(start, [&](uint32_t a) {
            const uint32_t i = (a - start) / 4;
            return i < 4 ? words[i] : 0xFFFFFFFFu;
        }).found;
    };
    const uint32_t kDecrement = 0x2442FFFFu;   // addiu $v0, $v0, -1
    const uint32_t kBranch = 0x1440FFFDu;      // bne $v0, $zero, back by three instructions

    CHECK(found(kDecrement, kBranch));
    CHECK(found(0x2042FFFFu, kBranch));        // addi counts as well
    CHECK(found(0x2442FFF0u, kBranch));        // any negative step
    CHECK(!found(0x24420001u, kBranch));       // counting up
    CHECK(!found(0x2462FFFFu, kBranch));       // addiu $v0, $v1, -1: not in place
    CHECK(!found(kDecrement, 0x1443FFFDu));    // bne $v0, $v1: not against $zero
    CHECK(!found(kDecrement, 0x1460FFFDu));    // bne $v1, $zero: another register
    CHECK(!found(kDecrement, 0x1040FFFDu));    // beq
    CHECK(!found(kDecrement, 0x1440FFFEu));    // not back to the block's first instruction
    CHECK(!found(kDecrement, kBranch, 0x24630001u));   // something in the delay slot
    CHECK(!found(0x00021040u, kBranch));       // sll $v0, $v0, 1: something else in the loop
    CHECK(!found(0, kBranch));                 // no decrement at all
    // Cut by a 4 KB page boundary, as the recompiler cuts the block there:
    // the nop is the last instruction of a page.
    CHECK(!found(kDecrement, kBranch, 0, 0x00100FFCu));
    CHECK(found(kDecrement, kBranch, 0, 0x00100FF0u));   // ends with the page: whole
}

TEST_CASE(capture_files_are_read) {
    const Capture capture = parseCapture(R"(
# what a run reported
entries = [
  0x00100080,
  0x00100090, 0x001000a0,   # two on a line
]

[[code]]
start = 0x00100080
words = [
  0x03e00008, 0x24020002,
]

[[code]]
start = 0x00100100
words = [ 0x00000000 ]
)", "capture.toml");
    CHECK(capture.entries == (std::vector<uint32_t>{0x00100080u, 0x00100090u, 0x001000A0u}));
    CHECK_EQ(capture.code.size(), size_t{2});
    CHECK_EQ(capture.code[0].start, 0x00100080u);
    CHECK(capture.code[0].words == (std::vector<uint32_t>{0x03E00008u, 0x24020002u}));
    CHECK_EQ(capture.code[1].start, 0x00100100u);
    CHECK(capture.code[1].words == (std::vector<uint32_t>{0u}));

    CHECK(parseCapture("entries = []\n", "empty.toml").entries.empty());

    // Several runs' reports become one: every address and every piece of code
    // once, in order, and what is written reads back as the same.
    Capture all = capture;
    all.add(parseCapture("entries = [ 0x00100090, 0x00100010 ]\n[[code]]\nstart = 0x00100080\nwords = [ 0x03e00008, 0x24020002 ]\n"
                         "[[code]]\nstart = 0x00100080\nwords = [ 0x03e00008, 0x24020003 ]\n", "second.toml"));
    all.normalize();
    CHECK(all.entries == (std::vector<uint32_t>{0x00100010u, 0x00100080u, 0x00100090u, 0x001000A0u}));
    CHECK_EQ(all.code.size(), size_t{3});   // the same code twice counts once; other code in the same place stays
    const Capture again = parseCapture(writeCapture(all, "a comment"), "written.toml");
    CHECK(again.entries == all.entries);
    CHECK_EQ(again.code.size(), size_t{3});
    CHECK(again.code[1].words == (std::vector<uint32_t>{0x03E00008u, 0x24020003u}));

    CHECK_THROWS(parseCapture("entries = [ 0x10\n", "x"));                          // not closed
    CHECK_THROWS(parseCapture("entries = [ banana ]\n", "x"));                      // not a number
    CHECK_THROWS(parseCapture("words = [ 1 ]\n", "x"));                             // outside a block
    CHECK_THROWS(parseCapture("[[code]]\nwords = [ 1 ]\n", "x"));                   // no start
    CHECK_THROWS(parseCapture("[[code]]\nstart = 0x00100002\nwords = [ 1 ]\n", "x"));   // not an instruction's address
    CHECK_THROWS(parseCapture("something = 1\n", "x"));
}

// What a run reports of an executable the program loaded itself goes under
// that executable's CRC, kept apart from the program's own, through merging
// and writing.
TEST_CASE(capture_files_name_the_executables_a_program_loads) {
    const Capture capture = parseCapture(R"(
entries = [ 0x01F00010 ]

[[program]]
crc = 0x7F9AA984
entries = [ 0x00120400, 0x00120200 ]

[[program]]
crc = 0x6A4B8FCC
entries = []

[[code]]
program = 0x7F9AA984
start = 0x00120100
words = [ 0x03e00008, 0x00000000 ]

[[code]]
start = 0x00200000
words = [ 0x03e00008 ]
)", "capture.toml");
    CHECK(capture.entries == (std::vector<uint32_t>{0x01F00010u}));
    CHECK_EQ(capture.programEntries.size(), size_t{2});
    CHECK(capture.programEntries.at(0x7F9AA984u) == (std::vector<uint32_t>{0x00120400u, 0x00120200u}));
    CHECK(capture.programEntries.at(0x6A4B8FCCu).empty());
    CHECK_EQ(capture.code.size(), size_t{2});
    CHECK_EQ(capture.code[0].program, 0x7F9AA984u);
    CHECK_EQ(capture.code[1].program, 0u);

    Capture all = capture;
    all.add(parseCapture("[[program]]\ncrc = 0x7F9AA984\nentries = [ 0x00120400, 0x00120000 ]\n"
                         "[[code]]\nprogram = 0x6A4B8FCC\nstart = 0x00120100\nwords = [ 0x03e00008, 0x00000000 ]\n",
        "second.toml"));
    all.normalize();
    CHECK(all.programEntries.at(0x7F9AA984u) == (std::vector<uint32_t>{0x00120000u, 0x00120200u, 0x00120400u}));
    CHECK_EQ(all.code.size(), size_t{3});   // the same words in another executable's place are that executable's
    const Capture again = parseCapture(writeCapture(all, "a comment"), "written.toml");
    CHECK(again.entries == all.entries);
    CHECK(again.programEntries == all.programEntries);
    CHECK_EQ(again.code.size(), size_t{3});
    for (size_t i = 0; i < again.code.size(); i++) {
        CHECK_EQ(again.code[i].program, all.code[i].program);
        CHECK_EQ(again.code[i].start, all.code[i].start);
    }

    CHECK_THROWS(parseCapture("[[program]]\nentries = [ 0x10 ]\n", "x"));              // no crc before them
    CHECK_THROWS(parseCapture("[[program]]\n", "x"));                                  // no crc at all
    CHECK_THROWS(parseCapture("crc = 0x10\n", "x"));                                   // outside a block
    CHECK_THROWS(parseCapture("program = 0x10\n", "x"));                               // outside a [[code]] block
    CHECK_THROWS(parseCapture("[[code]]\nstart = 0x10\nentries = [ 0x10 ]\nwords = [ 1 ]\n", "x"));   // entries in code
}

TEST_CASE(captured_code_becomes_a_variant) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
        .ent _start
_start: jal   answer               # 00100000
        nop                        # 00100004
1:      b     1b                   # 00100008
        nop                        # 0010000C
        .end _start
        .ent answer
answer: jr    $ra                  # 00100010
        addiu $v0, $zero, 1        # 00100014
        .end answer
)");
    Options options;
    options.capture.code.push_back({0x00100010u, {0x03E00008u, 0x24020002u}});   // jr $ra; addiu $v0, $zero, 2
    options.capture.code.push_back({0x00100010u, {0x03E00008u, 0x24020002u}});   // reported twice: one variant
    options.capture.code.push_back({0x00100010u, {0x03E00008u, 0x24020001u}});   // what the executable has: no variant
    options.capture.code.push_back({0x00100010u, {0x03E00008u}});                // not the function's size
    options.capture.code.push_back({0x00100004u, {0u, 0u}});                     // not a function's start
    const Program prog = analyze(elf, options);

    const Function* answer = prog.functionAt(0x00100010u);
    CHECK(answer != nullptr);
    CHECK_EQ(answer->variants.size(), size_t{1});
    CHECK_EQ(prog.notes.size(), size_t{2});

    GenerateStats stats;
    GenerateOptions go;
    go.id = "test";
    const std::string code = generate(prog, go, &stats);
    CHECK_EQ(stats.variants, size_t{1});
    CHECK_EQ(stats.functions, size_t{2});

    // The function and its variant. The variant always asks the runtime
    // whether the block that begins is its code.
    CHECK_CONTAINS(code, "PS2N_BLOCK_START(blocks[2], 0x00100010u);");
    CHECK_CONTAINS(code, "static uint32_t PS2N_CC fn_00100010_v0(uint32_t pc)");
    CHECK_CONTAINS(code, "PS2N_BLOCK_START_VARIANT(0x00100010u, 0);");
    CHECK_CONTAINS(code, "g2 = val::ADDIU(uint64_t{0}, 1);");
    CHECK_CONTAINS(code, "g2 = val::ADDIU(uint64_t{0}, 2);");
    // Callers are compiled against the function; the runtime passes them on.
    CHECK_CONTAINS(code, "PS2N_CALL(fn_00100010, 0x00100010u, 0x00100008u);");

    // The variant is told from the function by the fingerprints of its own
    // words, one for each of the function's leaders.
    CodeHash hash;
    hash.add(0x03E00008u);
    hash.add(0x24020002u);
    CHECK_CONTAINS(code, strprintf("static const uint64_t variant_hashes_0[] = {\n\t0x%016llXull,", static_cast<unsigned long long>(hash.value)));
    CHECK_CONTAINS(code, "{&fn_00100010_v0, variant_hashes_0},");
    CHECK_CONTAINS(code, "&fn_00100010, 2, 1, 0, 1, &blocks[2]},");   // its one leader is the image's third; one variant, the first
}

TEST_CASE(registers_are_kept_in_locals_within_straight_line_code) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: addiu $v0, $zero, 5        # 00100000
        addu  $v1, $v0, $a0        # 00100004
        mult  $v1, $a1             # 00100008
        sw    $v1, 0($sp)          # 0010000C
        jr    $ra                  # 00100010
        nop                        # 00100014
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    // The function has a local for each register it works on.
    CHECK_CONTAINS(code, "uint64_t g2 = 0, g3 = 0, g4 = 0, g29 = 0, g31 = 0;");
    // Computed on the locals: $zero is a literal, and a register is taken
    // from the core the first time it is read.
    CHECK_CONTAINS(code, "g2 = val::ADDIU(uint64_t{0}, 5);");
    CHECK_CONTAINS(code, "PS2N_GET(4);\n\tg3 = val::ADDU(g2, g4);");
    // An instruction carried out through register numbers works on the
    // core's copy: what it may read is put back first, and nothing else.
    CHECK_CONTAINS(code, "PS2N_PUT(3);\n\tMULT(ZERO, V1, A1);");
    // The local still holds what was put back. A store puts nothing back,
    // not even should its address not be plain memory: nothing on that way
    // reads the EE's registers.
    CHECK_CONTAINS(code, "PS2N_STORE(mem32_t, static_cast<uint32_t>(g29) + static_cast<uint32_t>(0), g3, 0x0010000Cu, (void)0);");
    // A function with loads or stores keeps the address table in a local.
    CHECK_CONTAINS(code, "\tconst vtlb_private::VTLBVirtual* const ps2n_vmap = addressTable();\n");
    // The block's end puts back what is still changed, before the event test.
    CHECK_CONTAINS(code, "PS2N_PUT(2);\n\t\tPS2N_BLOCK_END(acc,");
    CHECK_EQ(stats.onLocals, size_t{3});
}

TEST_CASE(a_likely_branch_puts_the_registers_back_on_both_sides) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: addiu $v0, $zero, 1        # 00100000
        beql  $a0, $zero, 1f       # 00100004
        addiu $v1, $zero, 2        # 00100008
        nop                        # 0010000C
1:      jr    $ra                  # 00100010
        nop                        # 00100014
)");
    const std::string code = generateFor(elf);
    // Taken: after the delay slot, with what it changed.
    CHECK_CONTAINS(code, "PS2N_PUT(2); PS2N_PUT(3);\n\t\t\tPS2N_BLOCK_END(acc,");
    // Not taken: the delay slot did not run.
    CHECK_CONTAINS(code, "else\n\t\t{\n\t\t\tPS2N_PUT(2);\n\t\t\tPS2N_BLOCK_END(acc,");
}

TEST_CASE(a_label_holds_only_what_every_way_into_it_holds) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: bne   $a0, $zero, 1f       # 00100000
        nop                        # 00100004
        addiu $v0, $v0, 1          # 00100008
1:      addiu $v0, $v0, 2          # 0010000C
        jr    $ra                  # 00100010
        nop                        # 00100014
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    // The code after the label reads $v0, but the branch, which can reach the
    // label as well, does not hold it: the label holds nothing. What the code
    // before it changed is put back, and the code after it takes the
    // register again.
    CHECK_CONTAINS(code, "g2 = val::ADDIU(g2, 1);");
    CHECK_CONTAINS(code, "PS2N_PUT(2);\n\tif ((ps2n_end & kBlockEndMask) != 0x0010000Cu)");
    CHECK_CONTAINS(code, "M_0010000C:\n\tPS2N_GET(2);\n\tg2 = val::ADDIU(g2, 2);");
    CHECK_EQ(stats.labelsHolding, size_t{0});
}

TEST_CASE(a_loop_keeps_what_it_reads_in_locals_across_its_label) {
    const ElfFile elf = assemble(R"(
        .text
        .globl _start
_start: lw    $a1, 0($a0)          # 00100000
1:      lw    $v0, 4($a1)          # 00100004
        addiu $a1, $a1, 8          # 00100008
        bne   $v0, $zero, 1b       # 0010000C
        nop                        # 00100010
        jr    $ra                  # 00100014
        nop                        # 00100018
)");
    GenerateStats stats;
    const std::string code = generateFor(elf, &stats);
    // Both ways into the loop's label hold $a1, and the loop reads it: the
    // label holds it. What was changed is put back at the block's end, as
    // ever, but the loop does not take it from the core again.
    CHECK_CONTAINS(code, "M_00100004:\n\tPS2N_LOAD(g2, int32_t, mem32_t, static_cast<uint32_t>(g5) + static_cast<uint32_t>(4),");
    CHECK_CONTAINS(code, "PS2N_PUT(2); PS2N_PUT(5);\n\t\tPS2N_BLOCK_END(acc, 43u, taken ? 0x00100004u : 0x00100014u);");
    // An entry from outside the function takes it from the core first.
    CHECK_CONTAINS(code, "case 0x00100004u: goto E_00100004;");
    CHECK_CONTAINS(code, "E_00100004:\n\tPS2N_GET(5);\n\tgoto L_00100004;");
    // A call enters at the start, where nothing is held.
    CHECK_CONTAINS(code, "if (pc == 0x00100000u) [[likely]]\n\t\tgoto L_00100000;");
    CHECK_EQ(stats.labelsHolding, size_t{1});
    CHECK_EQ(stats.registersAtLabels, size_t{1});
}

TEST_CASE(registry_lists_the_images) {
    const std::string code = generateRegistry({"a", "b_c"});
    CHECK_CONTAINS(code, "&ps2n_image_a::image,");
    CHECK_CONTAINS(code, "&ps2n_image_b_c::image,");
    CHECK_CONTAINS(code, "const size_t ps2n_image_count = 2;");
    CHECK_CONTAINS(code, "const size_t ps2n_vu_image_count = 0;");
    CHECK_THROWS(generateRegistry({"not an identifier"}));

    // The images of compiled micro code are listed apart.
    const std::string both = generateRegistry({"a"}, {"game", "selftest"});
    CHECK_CONTAINS(both, "&ps2n_vu_image_game::image,");
    CHECK_CONTAINS(both, "&ps2n_vu_image_selftest::image,");
    CHECK_CONTAINS(both, "const size_t ps2n_vu_image_count = 2;");
    CHECK_THROWS(generateRegistry({"a"}, {"not an identifier"}));

    // And the images of compiled IOP code.
    CHECK_CONTAINS(code, "const size_t ps2n_iop_image_count = 0;");
    const std::string three = generateRegistry({"a"}, {"game"}, {"game", "selftest"});
    CHECK_CONTAINS(three, "&ps2n_iop_image_game::image,");
    CHECK_CONTAINS(three, "&ps2n_iop_image_selftest::image,");
    CHECK_CONTAINS(three, "const size_t ps2n_iop_image_count = 2;");
    CHECK_THROWS(generateRegistry({"a"}, {}, {"not an identifier"}));
}

// ---- the vector units' micro code (docs/game-log.md, "G11") ---------------------

TEST_CASE(captures_of_micro_code_are_read) {
    const VuCapture capture = parseVuCapture(R"(
# what a run reported
[[block]]
vu = 1
at = 0x1fd8
key = "whatever a run wrote: it is made again"
words = [
  0x8000033c, 0x000002ff, 0x01234567, 0x400002ff,
]
steps = [
  "ViLoad 5 3",
  "FMACa 0x1e3082c 0x123 0x45",   # a comment
  "T0Backup",
]

[[block]]
vu = 0
at = 8
words = []
steps = [ "ViZero 2", "TBit 0 0" ]
)", "vu-capture.toml");
    CHECK_EQ(capture.blocks.size(), size_t{2});
    const VuCapture::Block& b = capture.blocks[0];
    CHECK_EQ(b.vu, 1);
    CHECK_EQ(b.at, 0x1fd8u);
    CHECK(b.words == (std::vector<uint64_t>{0x000002ff8000033cull, 0x400002ff01234567ull}));
    CHECK_EQ(b.steps.size(), size_t{3});
    CHECK(b.steps[0].op == vu::StepOp::ViLoad);
    CHECK_EQ(b.steps[0].o[0], 5u);
    CHECK_EQ(b.steps[0].o[1], 3u);
    CHECK(b.steps[1].op == vu::StepOp::FMACa);
    CHECK_EQ(b.steps[1].o[0], 0x1e3082cu);
    CHECK(b.steps[2].op == vu::StepOp::T0Backup);
    CHECK(b.key == vu::planKey(1, b.steps.data(), b.steps.size()));
    CHECK_EQ(capture.blocks[1].vu, 0);
    CHECK_EQ(capture.blocks[1].steps.size(), size_t{2});

    // The key is of the VU and the steps with their operands: the same steps
    // for the other VU, or with another operand, are another plan.
    CHECK(!(vu::planKey(0, b.steps.data(), b.steps.size()) == b.key));
    std::vector<vu::Step> other = b.steps;
    other[0].o[1] = 4;
    CHECK(!(vu::planKey(1, other.data(), other.size()) == b.key));

    // Several runs' reports become one: every plan once, in the order of
    // their keys, and what is written reads back as the same.
    VuCapture all = capture;
    all.add(capture);
    all.add(parseVuCapture("[[block]]\nvu = 1\nsteps = [ \"ViZero 5\" ]\n", "second.toml"));
    all.normalize();
    CHECK_EQ(all.blocks.size(), size_t{3});
    CHECK_EQ(all.blocks[0].vu, 0);
    const VuCapture again = parseVuCapture(writeVuCapture(all, "a comment"), "written.toml");
    CHECK_EQ(again.blocks.size(), size_t{3});
    for (size_t i = 0; i < 3 && i < again.blocks.size(); ++i) {
        CHECK(again.blocks[i].key == all.blocks[i].key);
        CHECK(again.blocks[i].steps == all.blocks[i].steps);
        CHECK(again.blocks[i].words == all.blocks[i].words);
        CHECK_EQ(again.blocks[i].at, all.blocks[i].at);
    }

    CHECK(parseVuCapture("# nothing\n", "empty.toml").blocks.empty());
    CHECK_THROWS(parseVuCapture("vu = 1\n", "x"));                                              // outside a block
    CHECK_THROWS(parseVuCapture("[[block]]\nsteps = [ \"ViZero 5\" ]\n", "x"));                 // no VU
    CHECK_THROWS(parseVuCapture("[[block]]\nvu = 2\nsteps = []\n", "x"));                       // no such VU
    CHECK_THROWS(parseVuCapture("[[block]]\nvu = 1\nsteps = [ \"Banana 5\" ]\n", "x"));         // no such step
    CHECK_THROWS(parseVuCapture("[[block]]\nvu = 1\nsteps = [ \"ViZero\" ]\n", "x"));           // an operand missing
    CHECK_THROWS(parseVuCapture("[[block]]\nvu = 1\nsteps = [ \"ViZero 5 6\" ]\n", "x"));       // one too many
    CHECK_THROWS(parseVuCapture("[[block]]\nvu = 1\nsteps = [ \"ViZero 5\"\n", "x"));           // not closed
    CHECK_THROWS(parseVuCapture("[[block]]\nvu = 1\nwords = [ 1 ]\nsteps = []\n", "x"));        // half a pair
    CHECK_THROWS(parseVuCapture("[[block]]\nvu = 1\nsomething = 1\n", "x"));
}

TEST_CASE(a_plan_becomes_a_function_of_its_steps) {
    VuCapture capture = parseVuCapture(R"(
[[block]]
vu = 1
at = 0x1fd8
words = [ 0x8000033c, 0x000002ff ]
steps = [
  "ViLoad 5 3",
  "FMACa 0x1e3082c 0x123 0x45",
  "TBit 0 1",
  "T0Backup",
  "Leave 2 0x29 0x1b09",
]
[[block]]
vu = 0
steps = []
)", "vu-capture.toml");
    capture.normalize();

    VuGenerateOptions options;
    options.id = "test";
    VuGenerateStats stats;
    const std::vector<GeneratedFile> files = generateVuFiles(capture, options, &stats);
    CHECK_EQ(files.size(), size_t{1});
    CHECK_EQ(stats.blocks[0], size_t{1});
    CHECK_EQ(stats.blocks[1], size_t{1});
    CHECK_EQ(stats.steps, size_t{5});
    const std::string& code = files[0].text;
    const std::string name = "b1_" + vu::planKeyText(capture.blocks[1].key);
    const std::string none = "b0_" + vu::planKeyText(capture.blocks[0].key);

    // Each step is a call of the step's function with its operands as
    // constants, on the accessor the block was given.
    CHECK_CONTAINS(code, "namespace ps2n_vu_image_test");
    CHECK_CONTAINS(code, "static const Link* PS2N_VU_CC " + name + "(Ctx& c, const Link* b)\n{\n\tPS2N_VU_ACCESS a(c, b->base);\n");
    CHECK_CONTAINS(code, "\tstep::ViLoad(a, 5u, 3u);\n\tstep::FMACa(a, 0x1e3082cu, 0x123u, 0x45u);\n");
    // A T bit may end the program where it stands: what the steps wrote goes
    // back first, and the block says which of its T bits it was. The last
    // step is how the program goes on: the block's link, what the steps wrote
    // put back, and the block goes on to the next by itself.
    CHECK_CONTAINS(code, "\tif (step::TBit(a, 0u, 1u))\n\t{\n\t\ta.finish();\n\t\treturn Stop(c, b, kStopTBit + 0u);\n\t}\n"
                         "\tstep::T0Backup(a);\n\tPS2N_VU_LEAVE(2u, 0x29u, 0x1b09u);\n}");
    // A plan without that step stops the program at its end, for the provider.
    CHECK_CONTAINS(code, "static const Link* PS2N_VU_CC " + none + "(Ctx& c, const Link* b)\n{\n\tPS2N_VU_ACCESS a(c, b->base);\n"
                         "\ta.finish();\n\treturn Stop(c, b, kStopEnd);\n}");
    // The table the runtime finds them by: the plan's key, the function, the VU.
    CHECK_CONTAINS(code, strprintf("\t{0x%016llXull, 0x%016llXull, &%s, 1},\n", static_cast<unsigned long long>(capture.blocks[1].key.a),
                                   static_cast<unsigned long long>(capture.blocks[1].key.b), name.c_str()));
    CHECK_CONTAINS(code, "const ImageInfo image = {\n\t\"test\",\n\tblocks,\n\t2,");
    // Where the block was met and its pairs, for whoever reads the file.
    CHECK_CONTAINS(code, "// VU1, first met at 1fd8: 1 pairs, 5 steps\n//   000002ff:8000033c\n");

    // Spread over several files: the functions declared in a header, the
    // tables in the main file.
    options.parts = 2;
    options.headerName = "vu_test.h";
    const std::vector<GeneratedFile> parts = generateVuFiles(capture, options);
    CHECK_EQ(parts.size(), size_t{4});
    if (parts.size() == 4) {
        CHECK_EQ(parts[0].suffix, std::string(".cpp"));
        CHECK_EQ(parts[1].suffix, std::string(".h"));
        CHECK_EQ(parts[2].suffix, std::string("_part001.cpp"));
        CHECK_CONTAINS(parts[0].text, "#include \"vu_test.h\"");
        CHECK_CONTAINS(parts[0].text, "static const BlockInfo blocks[] = {");
        CHECK_CONTAINS(parts[1].text, "\nconst Link* PS2N_VU_CC " + name + "(Ctx& c, const Link* b);\n");
        CHECK(contains(parts[2].text + parts[3].text, "\nconst Link* PS2N_VU_CC " + name + "(Ctx& c, const Link* b)\n{"));
    }

    // A plan's last step is its last.
    VuCapture wrong = parseVuCapture("[[block]]\nvu = 1\nsteps = [ \"Leave 1 0 0\", \"T0Backup\" ]\n", "x");
    CHECK_THROWS(generateVuFiles(wrong, options));

    // No blocks at all is still an image: a host built before any run.
    VuGenerateOptions empty;
    empty.id = "none";
    const std::vector<GeneratedFile> nothing = generateVuFiles(VuCapture{}, empty);
    CHECK_CONTAINS(nothing[0].text, "const ImageInfo image = {\n\t\"none\",\n\tblocks,\n\t0,");

    VuGenerateOptions bad;
    bad.id = "not an identifier";
    CHECK_THROWS(generateVuFiles(capture, bad));
}

// ---- the BIOS's code (docs/game-log.md, "G8") ------------------------------------

namespace {

// An assembled program's code as one raw piece where it was assembled to
// run: no sections and no symbols, as the BIOS's files are read.
ElfFile asPieces(const char* source) {
    const ElfFile elf = assemble(source);
    const AddrRange text = elf.codeRanges().front();
    ElfFile::Piece p;
    p.name = "code";
    p.address = text.start;
    for (uint32_t a = text.start; a < text.end; a += 4) {
        uint32_t w = 0;
        elf.read32(a, w);
        for (int i = 0; i < 4; ++i) p.bytes.push_back(static_cast<uint8_t>(w >> (8 * i)));
    }
    return ElfFile::fromPieces("pieces", elf.entry, {p});
}

// Code with data among it, as the BIOS's files have it.
const char* const kCodeAndData = R"(
        .text
        .globl _start
_start: jal   sub              # 00100000
        nop                    # 00100004
        lui   $t0, 0x0010      # 00100008
        ori   $t0, $t0, 0x0030 # 0010000C  other
        jr    $t0              # 00100010
        nop                    # 00100014
        .word 0x00000000       # 00100018  data
        .word 0x2402FFFF       # 0010001C  data that reads as an instruction
sub:    jr    $ra              # 00100020
        addiu $v0, $zero, 1    # 00100024
        .word 0x12345678       # 00100028  data
        .word 0x00100020       # 0010002C  data: the address of sub
other:  j     0x00200000       # 00100030  out of the image
        nop                    # 00100034
        .word 0xFFFFFFFF       # 00100038  data
far:    addiu $v0, $zero, 2    # 0010003C  only a captured entry leads here
        jr    $ra              # 00100040
        nop                    # 00100044
)";

// A BIOS image of our own making: the directory and the files the EE runs,
// each holding "jr $ra; nop" and nothing else.
std::vector<uint8_t> makeBiosRom(bool withLoader = true) {
    struct File {
        const char* name;
        uint32_t size;
    };
    std::vector<File> files = {{"RESET", 0x40}, {"ROMDIR", 0x70}, {"RDRAM", 0x10}, {"KERNEL", 0x10}, {"EENULL", 0x10}};
    if (withLoader) files.push_back({"EELOAD", 0x10});
    std::vector<uint8_t> rom(0x100, 0);
    const auto put32 = [&](size_t at, uint32_t v) { std::memcpy(rom.data() + at, &v, 4); };
    uint32_t offset = 0;
    for (size_t i = 0; i < files.size(); ++i) {
        const size_t entry = 0x40 + 16 * i;
        std::memcpy(rom.data() + entry, files[i].name, std::strlen(files[i].name));
        put32(entry + 12, files[i].size);
        if (std::strcmp(files[i].name, "ROMDIR") != 0) {
            put32(offset, 0x03E00008u);  // jr $ra; then nop
        }
        offset += (files[i].size + 15) & ~15u;
    }
    return rom;
}

} // namespace

TEST_CASE(pieces_are_code_where_they_are_placed) {
    const ElfFile image = ElfFile::fromPieces("two", 0x2000u, {{"b", 0x2000u, {8, 0, 0xE0, 3, 0, 0, 0, 0}}, {"a", 0x1000u, {0, 0, 0, 0}}});
    CHECK_EQ(image.codeRanges().size(), size_t{2});
    CHECK_EQ(image.codeRanges()[0].name, std::string("a"));   // in address order
    CHECK_EQ(image.codeRanges()[1].end, 0x2008u);
    uint32_t w = 0;
    CHECK(image.read32(0x2000u, w) && w == 0x03E00008u);
    CHECK(!image.isMapped(0x1004u));
    CHECK_THROWS(ElfFile::fromPieces("overlap", 0, {{"a", 0x1000u, std::vector<uint8_t>(8)}, {"b", 0x1004u, std::vector<uint8_t>(8)}}));
}

TEST_CASE(code_that_is_followed_leaves_the_data_out) {
    const ElfFile image = asPieces(kCodeAndData);
    Options o;
    o.followCode = true;
    const Program prog = analyze(image, o);

    // _start; sub, which it calls; other, where it jumps through a register it
    // has just made a constant.
    CHECK_EQ(prog.functions.size(), size_t{3});
    if (prog.functions.size() != 3) return;
    CHECK_EQ(prog.functions[0].start, 0x00100000u);
    CHECK_EQ(prog.functions[0].end, 0x00100018u);
    CHECK_EQ(prog.functions[1].start, 0x00100020u);
    CHECK_EQ(prog.functions[1].end, 0x00100028u);
    CHECK_EQ(prog.functions[1].source, Source::Jal);
    CHECK_EQ(prog.functions[2].start, 0x00100030u);
    CHECK_EQ(prog.functions[2].end, 0x00100038u);
    CHECK(prog.exits == std::vector<uint32_t>{0x00200000u});
    // The data is in no function, not even what reads as an instruction or as
    // the address of code.
    for (uint32_t a : {0x00100018u, 0x0010001Cu, 0x00100028u, 0x0010002Cu, 0x00100038u, 0x0010003Cu})
        CHECK(prog.functionContaining(a) == nullptr);
}

TEST_CASE(code_that_is_followed_takes_captured_entries) {
    const ElfFile image = asPieces(kCodeAndData);
    Options o;
    o.followCode = true;
    o.capture.entries = {0x0010003Cu, 0x00100024u};
    const Program prog = analyze(image, o);
    const Function* far = prog.functionAt(0x0010003Cu);
    CHECK(far != nullptr);
    if (far) {
        CHECK_EQ(far->end, 0x00100048u);
        CHECK_EQ(far->source, Source::Captured);
    }
    // Inside code that was reached, a captured entry is a leader.
    const Function* sub = prog.functionAt(0x00100020u);
    CHECK(sub && sub->isLeader(0x00100024u));
    CHECK(prog.functionContaining(0x00100038u) == nullptr);
}

TEST_CASE(a_bios_image_is_read_as_the_pieces_the_ee_runs) {
    const std::vector<uint8_t> rom = makeBiosRom();
    const Bios b = readBios(rom, "test.bin");
    uint32_t crc = 0;
    for (size_t i = 0; i < rom.size(); i += 4) crc ^= static_cast<uint32_t>(rom[i]) | static_cast<uint32_t>(rom[i + 1]) << 8 |
                                                     static_cast<uint32_t>(rom[i + 2]) << 16 | static_cast<uint32_t>(rom[i + 3]) << 24;
    CHECK_EQ(b.crc, crc);
    CHECK_EQ(b.images.size(), size_t{4});
    if (b.images.size() != 4) return;

    // RESET at 0, RDRAM at B0 in the ROM: through each mirror.
    CHECK_EQ(b.images[0].id, std::string("bios_rom0"));
    CHECK_EQ(b.images[0].code.codeRanges()[0].start, 0x9FC00000u);
    CHECK_EQ(b.images[0].code.codeRanges()[1].start, 0x9FC000B0u);
    CHECK_EQ(b.images[1].id, std::string("bios_rom1"));
    CHECK_EQ(b.images[1].code.codeRanges()[0].start, 0xBFC00000u);
    CHECK(b.images[1].entries == std::vector<uint32_t>{0xBFC00000u});
    CHECK_EQ(b.images[2].id, std::string("bios_kernel"));
    CHECK_EQ(b.images[2].code.codeRanges()[0].start, 0x80000000u);
    CHECK_EQ(b.images[2].code.codeRanges()[0].end, 0x80000010u);
    CHECK_EQ(b.images[2].entries.size(), size_t{5});
    CHECK_EQ(b.images[3].id, std::string("bios_loader"));
    CHECK_EQ(b.images[3].code.codeRanges()[0].start, 0x00081FC0u);
    CHECK_EQ(b.images[3].code.codeRanges()[1].start, 0x00082000u);
    CHECK(b.images[3].entries == (std::vector<uint32_t>{0x00081FC0u, 0x00082000u}));
    uint32_t w = 0;
    CHECK(b.images[2].code.read32(0x80000000u, w) && w == 0x03E00008u);

    CHECK_THROWS(readBios(makeBiosRom(false), "no loader.bin"));
    CHECK_THROWS(readBios(std::vector<uint8_t>(0x100, 0), "no directory.bin"));
}

TEST_CASE(a_bios_image_with_nothing_found_in_it_is_still_generated) {
    const Bios b = readBios(makeBiosRom(), "test.bin");
    Options o;
    o.followCode = true;   // bios_rom0 has no entry of its own
    const Program prog = analyze(b.images[0].code, o);
    CHECK(prog.functions.empty());
    GenerateOptions go;
    go.id = "bios_rom0";
    go.kind = 1;
    go.name = "test.bin";
    go.crc = 0x12345678u;
    const std::string code = generate(prog, go);
    CHECK_CONTAINS(code, "kImageBios,");
    CHECK_CONTAINS(code, "0x12345678u,");
    CHECK_CONTAINS(code, "{0, 0, nullptr, 0, 0, 0, 0, nullptr},   // (none)");
    CHECK_CONTAINS(code, "derived from the BIOS image");

    // An executable without code is still a mistake.
    go.kind = 0;
    CHECK_THROWS(generate(prog, go));
}

TEST_CASE(code_run_outside_the_executable_makes_an_image_of_its_own) {
    const ElfFile elf = assemble(kCallsAndBranches);
    Capture capture;
    // Blocks the program ran in kernel memory, the second starting inside the
    // first; and one inside the executable, which is a variant's business.
    capture.code.push_back({0x80075000u, {0x24020055u, 0x03E00008u, 0x00000000u}});   // li $v0, 0x55; jr $ra; nop
    capture.code.push_back({0x80075008u, {0x00000000u, 0x24020001u}});
    capture.code.push_back({0x80076000u, {0x03E00008u, 0x00000000u}});
    capture.code.push_back({0x00100000u, {0x27BDFFF0u}});
    std::vector<Note> notes;
    const std::vector<OutsideImage> images = codeOutside(elf, capture, notes);
    CHECK_EQ(images.size(), size_t{1});
    const ElfFile& pieces = images.front().image;
    const std::vector<uint32_t>& starts = images.front().starts;
    CHECK(starts == (std::vector<uint32_t>{0x80075000u, 0x80075008u, 0x80076000u}));
    CHECK_EQ(pieces.codeRanges().size(), size_t{2});
    if (pieces.codeRanges().size() == 2) {
        CHECK_EQ(pieces.codeRanges()[0].start, 0x80075000u);
        CHECK_EQ(pieces.codeRanges()[0].end, 0x80075010u);
        CHECK_EQ(pieces.codeRanges()[1].start, 0x80076000u);
    }
    CHECK(notes.empty());

    Options o;
    o.followCode = true;
    o.capture.entries = starts;
    const Program prog = analyze(pieces, o);
    CHECK(prog.functionAt(0x80075000u) != nullptr);
    GenerateOptions go;
    go.id = "test_outside";
    go.kind = 2;
    go.crc = pcsx2Crc(elf);
    const std::string code = generate(prog, go);
    CHECK_CONTAINS(code, "kImageOutside,");
    CHECK_CONTAINS(code, strprintf("0x%08Xu,", pcsx2Crc(elf)));

    // Apart (compile --outside-apart): the main file holds the tables, and a
    // file for each 64 KB of addresses in which a function begins holds the
    // functions that begin there.
    go.addressSpan = 0x10000;
    const std::vector<GeneratedFile> files = generateFiles(prog, go);
    CHECK_EQ(files.size(), size_t{2});
    if (files.size() == 2) {
        CHECK_CONTAINS(files[0].text, "kImageOutside,");
        CHECK(!contains(files[0].text, "PS2N_BLOCK_START"));
        CHECK(files[1].suffix == "_at80070000.cpp");
        CHECK_CONTAINS(files[1].text, "namespace ps2n_image_test_outside");
        CHECK_CONTAINS(files[1].text, "\nuint32_t PS2N_CC fn_80075000(uint32_t pc)\n{");
        CHECK_CONTAINS(files[1].text, "\nuint32_t PS2N_CC fn_80076000(uint32_t pc)\n{");
    }

    // An executable that ran nothing outside its own makes the image all the
    // same, its tables holding nothing, and no other file.
    Program none;
    none.elf = &pieces;
    const std::vector<GeneratedFile> empty = generateFiles(none, go);
    CHECK_EQ(empty.size(), size_t{1});
    if (!empty.empty()) CHECK_CONTAINS(empty[0].text, "{0, 0, nullptr, 0, 0, 0, 0, nullptr},   // (none)");

    // Two different words captured at one address: the first is kept, and said
    // (once, for every piece that disagrees).
    capture.code.push_back({0x80076004u, {0x24020002u}});
    notes.clear();
    CHECK_EQ(codeOutside(elf, capture, notes).size(), size_t{1});
    CHECK_EQ(notes.size(), size_t{1});
}

// ADR 0057: blocks a program ran outside its executable where memory held
// other code at the same addresses at other times. Each version is compiled,
// in an image of its own where it disagrees with the first, which lists them.
TEST_CASE(other_versions_of_code_run_outside_the_executable_make_images_of_their_own) {
    const ElfFile elf = assemble(kCallsAndBranches);
    Capture capture;
    capture.blocks.push_back({0x80080000u, {0x24020041u, 0x03E00008u, 0x00000000u}});               // li $v0, 0x41; jr $ra; nop
    capture.blocks.push_back({0x80080000u, {0x24020042u, 0x03E00008u, 0x00000000u}});               // li $v0, 0x42; ...
    capture.blocks.push_back({0x80080000u, {0x24020043u, 0x24420001u, 0x03E00008u, 0x00000000u}});  // li $v0, 0x43; addiu ...
    capture.blocks.push_back({0x80080004u, {0x03E00008u, 0x00000000u}});    // agrees with the first version
    capture.blocks.push_back({0x8008000Cu, {0x24030001u, 0x03E00008u, 0x00000000u}});   // where no version has words
    capture.blocks.push_back({0x00100000u, {0x27BDFFF0u}});                 // inside the executable: not this image's
    capture.normalize();
    std::vector<Note> notes;
    const std::vector<OutsideImage> images = codeOutside(elf, capture, notes);
    CHECK_EQ(images.size(), size_t{3});
    CHECK_EQ(notes.size(), size_t{1});
    if (images.size() != 3) return;
    CHECK(images[0].starts == (std::vector<uint32_t>{0x80080000u, 0x80080004u, 0x8008000Cu}));
    CHECK(images[1].starts == (std::vector<uint32_t>{0x80080000u}));
    CHECK(images[2].starts == (std::vector<uint32_t>{0x80080000u}));
    CHECK_EQ(images[0].image.codeRanges().size(), size_t{1});
    if (!images[0].image.codeRanges().empty()) CHECK_EQ(images[0].image.codeRanges()[0].end, 0x80080018u);
    CHECK_EQ(images[2].image.codeRanges().size(), size_t{1});
    if (!images[2].image.codeRanges().empty()) CHECK_EQ(images[2].image.codeRanges()[0].end, 0x80080010u);

    // Each analysed and generated as an image of code run outside the
    // executable; the first lists the others.
    std::vector<Program> programs;
    for (const OutsideImage& image : images) {
        Options o;
        o.useSymbols = false;
        o.followCode = true;
        o.capture.entries = image.starts;
        programs.push_back(analyze(image.image, o));
    }
    for (const Program& p : programs) CHECK(p.functionAt(0x80080000u) != nullptr);
    CHECK_EQ(programs[1].word(0x80080000u), 0x24020042u);
    CHECK_EQ(programs[2].word(0x80080004u), 0x24420001u);
    GenerateOptions go;
    go.id = "t_outside";
    go.kind = 2;
    go.crc = pcsx2Crc(elf);
    go.layerIds = {"t_outside_2", "t_outside_3"};
    const std::string first = generate(programs[0], go);
    CHECK_CONTAINS(first, "namespace ps2n_image_t_outside_2 { extern const ps2n::ee::ImageInfo image; }\n");
    CHECK_CONTAINS(first, "\t&::ps2n_image_t_outside_3::image,\n");
    CHECK_CONTAINS(first, "\tlayers, 2,\n");
    go.id = "t_outside_2";
    go.layerIds.clear();
    const std::string second = generate(programs[1], go);
    CHECK_CONTAINS(second, "\tnullptr,   // (none)\n};\n\nconst ImageInfo image = {");
    CHECK_CONTAINS(second, "\tlayers, 0,\n");
    go.layerIds = {"not an identifier"};
    CHECK_THROWS(generate(programs[0], go));

    // Blocks that all agree make one image, as before.
    Capture agreeing;
    agreeing.blocks.push_back({0x80080000u, {0x24020041u, 0x03E00008u, 0x00000000u}});
    agreeing.blocks.push_back({0x80080004u, {0x03E00008u, 0x00000000u}});
    notes.clear();
    CHECK_EQ(codeOutside(elf, agreeing, notes).size(), size_t{1});
    CHECK(notes.empty());
}

TEST_CASE(a_capture_holds_every_version_of_a_block_run_outside_the_executable) {
    const Capture capture = parseCapture("[[block]]\nstart = 0x00180000\nwords = [ 0x24020042, 0x03e00008, 0 ]\n"
                                         "[[block]]\nstart = 0x00180000\nwords = [ 0x24020041, 0x03e00008, 0 ]\n"
                                         "[[code]]\nstart = 0x00100080\nwords = [ 0x03e00008, 0x24020002 ]\n",
                                         "blocks.toml");
    CHECK_EQ(capture.blocks.size(), size_t{2});
    CHECK_EQ(capture.code.size(), size_t{1});
    Capture all = capture;
    all.add(capture);
    all.normalize();
    CHECK_EQ(all.blocks.size(), size_t{2});
    if (all.blocks.size() == 2) CHECK_EQ(all.blocks[0].words[0], 0x24020041u);
    const Capture again = parseCapture(writeCapture(all, "a comment"), "written.toml");
    CHECK_EQ(again.blocks.size(), size_t{2});
    CHECK_EQ(again.code.size(), size_t{1});
    if (again.blocks.size() == 2) CHECK(again.blocks[1].words == (std::vector<uint32_t>{0x24020042u, 0x03E00008u, 0u}));
    CHECK_THROWS(parseCapture("[[block]]\nprogram = 0x10\nstart = 0x10\nwords = [ 1 ]\n", "x"));   // a block is no executable's
    CHECK_THROWS(parseCapture("[[block]]\nwords = [ 1 ]\n", "x"));                                 // no start
    CHECK_THROWS(parseCapture("[[block]]\nstart = 0x10\n", "x"));                                  // no words
}

// Code a program loads, what was in memory together, followed from where it
// ran (runtime/overlays.h): read, written, and put together where a piece met
// later has the same words as one met before.
TEST_CASE(a_capture_holds_the_code_a_program_loads_as_what_was_in_memory_together) {
    const Capture capture = parseCapture(R"(
[[overlay]]
entries = [ 0x00180000 ]
start = 0x00180010            # the runs in any order
words = [ 0x24020001, 0x03e00008, 0x00000000 ]
start = 0x00180000
words = [ 0x0c060004, 0x00000000 ]

[[overlay]]
entries = [ 0x00180000, 0x00180020 ]
start = 0x00180000
words = [ 0x0c060008, 0x00000000 ]
start = 0x00180020
words = [ 0x24020002, 0x03e00008, 0x00000000 ]
)", "overlays.toml");
    CHECK_EQ(capture.overlays.size(), size_t{2});
    if (capture.overlays.size() != 2) return;
    CHECK(capture.overlays[0].entries == (std::vector<uint32_t>{0x00180000u}));
    CHECK_EQ(capture.overlays[0].runs.size(), size_t{2});
    if (capture.overlays[0].runs.size() == 2) CHECK_EQ(capture.overlays[0].runs[0].start, 0x00180000u);

    // Met later: more of the first, its words the same where both have some;
    // two that the second leads to both, which makes the three one; and code
    // that agrees with neither, at addresses of both.
    Capture all = capture;
    all.add(parseCapture("[[overlay]]\nentries = [ 0x00180014 ]\nstart = 0x00180014\nwords = [ 0x03e00008, 0, 0x24030007 ]\n", "a.toml"));
    all.add(parseCapture("[[overlay]]\nentries = [ 0x00180040 ]\nstart = 0x00180040\nwords = [ 0x03e00008, 0 ]\n", "b.toml"));
    all.add(parseCapture("[[overlay]]\nentries = [ 0x00180000 ]\nstart = 0x00180000\nwords = [ 0x0c060010, 0 ]\n", "c.toml"));
    all.add(parseCapture("[[overlay]]\nentries = [ 0x00180024 ]\nstart = 0x00180024\nwords = [ 0x03e00008, 0 ]\nstart = 0x00180040\nwords = [ 0x03e00008 ]\n",
                         "d.toml"));
    all.normalize();
    CHECK_EQ(all.overlays.size(), size_t{3});
    if (all.overlays.size() != 3) return;
    CHECK(all.overlays[0].entries == (std::vector<uint32_t>{0x00180000u, 0x00180014u}));
    CHECK_EQ(all.overlays[0].runs.size(), size_t{2});
    if (all.overlays[0].runs.size() == 2) CHECK_EQ(all.overlays[0].runs[1].words.size(), size_t{4});
    CHECK(all.overlays[1].entries == (std::vector<uint32_t>{0x00180000u, 0x00180020u, 0x00180024u, 0x00180040u}));
    CHECK_EQ(all.overlays[1].runs.size(), size_t{3});
    CHECK(all.overlays[2].entries == (std::vector<uint32_t>{0x00180000u}));

    // Written and read again, and put together once more, it is what it was.
    const std::string written = writeCapture(all, "a comment");
    Capture again = parseCapture(written, "written.toml");
    again.normalize();
    CHECK(writeCapture(again, "a comment") == written);


    CHECK_THROWS(parseCapture("[[overlay]]\nentries = [ 0x10 ]\n", "x"));                                  // no words
    CHECK_THROWS(parseCapture("[[overlay]]\nstart = 0x10\n", "x"));                                        // none after a start
    CHECK_THROWS(parseCapture("[[overlay]]\nstart = 0x10\nstart = 0x20\nwords = [ 1 ]\n", "x"));           // nor here
    CHECK_THROWS(parseCapture("[[overlay]]\nwords = [ 1 ]\n", "x"));                                       // no start before them
    CHECK_THROWS(parseCapture("[[overlay]]\nstart = 0x10\nwords = [ 1 ]\nwords = [ 2 ]\n", "x"));          // twice
    CHECK_THROWS(parseCapture("[[overlay]]\nstart = 0x12\nwords = [ 1 ]\n", "x"));                         // not an instruction's address
    CHECK_THROWS(parseCapture("[[overlay]]\nprogram = 0x10\nstart = 0x10\nwords = [ 1 ]\n", "x"));         // no executable's
}

// What was captured before overlays were kept, in the place of functions of
// the executable's and as single blocks, goes with the overlay that has it:
// not before every block known to have run in it would still be compiled.
TEST_CASE(what_was_captured_before_goes_with_the_overlay_that_has_it) {
    const auto merged = [](const std::string& text) {
        Capture capture = parseCapture(text, "merged.toml");
        capture.normalize();
        return capture;
    };
    const std::string overlay = "[[overlay]]\nentries = [ 0x00180010 ]\nstart = 0x00180010\nwords = [ 0x24020001, 0x03e00008, 0 ]\n"
                                "start = 0x00181000\nwords = [ 0x24020003, 0x24020004, 0x03e00008, 0 ]\n";
    // Other code at the same addresses, a block of which begins at 0018001C.
    const std::string other = "[[overlay]]\nentries = [ 0x0018001c ]\nstart = 0x00180010\n"
                              "words = [ 0x24020009, 0x2402000a, 0x2402000b, 0x2402000c, 0x03e00008, 0 ]\n";
    const std::string piece = "start = 0x0018000c\nwords = [ 0x11111111, 0x24020001, 0x03e00008, 0, 0x24020002, 0x03e00008, 0 ]\n";
    const std::string one = "entries = [ 0x00180010 ]\n[[code]]\n", two = "entries = [ 0x0018001c, 0x00180010 ]\n[[code]]\n";

    // The only block that ran of it is the overlay's.
    CHECK_EQ(merged(one + piece + overlay).code.size(), size_t{0});
    // One began where the overlay holds nothing, so it may be the piece's...
    CHECK_EQ(merged(two + piece + overlay).code.size(), size_t{1});
    // ...unless other code is known to have one there.
    CHECK_EQ(merged(two + piece + overlay + other).code.size(), size_t{0});
    // Where the overlay holds another word, or none, the piece is other code.
    CHECK_EQ(merged(one + "start = 0x00180010\nwords = [ 0x24020001, 0x03e00009 ]\n" + overlay).code.size(), size_t{1});
    CHECK_EQ(merged(one + "start = 0x00182000\nwords = [ 0x24020001, 0x03e00008 ]\n" + overlay).code.size(), size_t{1});
    // That of an executable the program loaded itself is that executable's.
    CHECK_EQ(merged(one + "program = 0x10\n" + piece + overlay).code.size(), size_t{1});

    // Blocks: one the overlay holds, another version of it, and one that goes
    // on past what the overlay holds.
    const Capture all = merged("[[block]]\nstart = 0x00181004\nwords = [ 0x24020004, 0x03e00008, 0 ]\n"
                               "[[block]]\nstart = 0x00181004\nwords = [ 0x24020005, 0x03e00008, 0 ]\n"
                               "[[block]]\nstart = 0x00181008\nwords = [ 0x03e00008, 0, 0x24020006 ]\n" +
                               overlay);
    CHECK_EQ(all.blocks.size(), size_t{2});
    if (all.blocks.size() == 2) CHECK(all.blocks[0].words[0] == 0x24020005u && all.blocks[1].start == 0x00181008u);
    CHECK_EQ(all.overlays.size(), size_t{1});
    if (all.overlays.size() == 1) CHECK(all.overlays[0].entries == (std::vector<uint32_t>{0x00180010u, 0x00181004u}));
    const std::string written = writeCapture(all, "");
    CHECK(writeCapture(merged(written), "") == written);
}

// A program that writes into its code has other words in a few places of it
// at another time; so has code beside which data was taken for code. It is the
// same code all the same: what is another there is kept, and not all of it
// twice.
TEST_CASE(code_changed_in_places_is_not_kept_twice) {
    // A function that the program writes a word of, and one that it calls.
    Capture::Overlay level;
    level.entries = {0x00180000u, 0x00180200u};
    level.runs.push_back({0x00180000u, {0x27BDFFF0u, 0xFFBF0000u, 0x24020001u, 0x0C060080u, 0x00000000u, 0xDFBF0000u, 0x03E00008u, 0x27BD0010u}});
    std::vector<uint32_t> second(64, 0x24420001u);
    second.push_back(0x03E00008u);
    second.push_back(0x00000000u);
    level.runs.push_back({0x00180200u, second});
    // Another time: another word, and more of it met.
    Capture::Overlay later = level;
    later.runs[0].words[2] = 0x24020002u;
    later.runs.push_back({0x00180400u, {0x0C060080u, 0x00000000u, 0x03E00008u, 0x00000000u}});
    later.entries.push_back(0x00180400u);

    for (const bool first : {true, false}) {
        Capture capture;
        capture.overlays = {first ? level : later, first ? later : level};
        capture.normalize();
        CHECK_EQ(capture.overlays.size(), size_t{2});
        if (capture.overlays.size() != 2) return;
        const size_t whole = capture.overlays[0].runs.size() == 3 ? 0 : 1;
        const Capture::Overlay& all = capture.overlays[whole];
        const Capture::Overlay& changed = capture.overlays[1 - whole];
        CHECK(all.entries == (std::vector<uint32_t>{0x00180000u, 0x00180200u, 0x00180400u}));
        CHECK_EQ(all.runs.size(), size_t{3});
        CHECK(changed.entries == (std::vector<uint32_t>{0x00180000u}));
        CHECK_EQ(changed.runs.size(), size_t{1});
        if (all.runs.empty() || changed.runs.empty()) return;
        CHECK_EQ(changed.runs[0].words.size(), size_t{8});
        CHECK(all.runs[0].words[2] != changed.runs[0].words[2]);
        // As it is, it stays, also with both met once more.
        const std::string written = writeCapture(capture, "");
        Capture again = parseCapture(written, "written.toml");
        again.normalize();
        CHECK(writeCapture(again, "") == written);
        again.overlays.push_back(later);
        again.overlays.push_back(level);
        again.normalize();
        CHECK(writeCapture(again, "") == written);
    }

    // Where more than a few are another, it is other code: both are whole.
    Capture::Overlay other = level;
    for (size_t i = 0; i < 8; ++i) other.runs[1].words[4 * i] = 0x24420002u;
    Capture both;
    both.overlays = {level, other};
    both.normalize();
    CHECK_EQ(both.overlays.size(), size_t{2});
    if (both.overlays.size() == 2) CHECK(both.overlays[0].runs.size() == 2 && both.overlays[1].runs.size() == 2);
}

// Each is compiled as code of its own, over the executable's functions or
// beside them, where those begin and end notwithstanding: in an image with
// others that lie elsewhere, after the images of single blocks.
TEST_CASE(code_a_program_loads_makes_images_of_its_own) {
    const ElfFile elf = assemble(kCallsAndBranches);
    Capture capture;
    // A level over the executable's functions: a function that begins where
    // none of the executable's does, across two of them, and one it calls.
    Capture::Overlay level;
    level.entries = {0x00100010u};
    level.runs.push_back({0x00100010u, {0x27BDFFF0u, 0xAFBF0000u, 0x0C040018u, 0x00000000u, 0x8FBF0000u, 0x03E00008u, 0x27BD0010u}});
    level.runs.push_back({0x00100060u, {0x03E00008u, 0x24020005u}});
    // Another one's, at the same addresses; and one that lies elsewhere.
    Capture::Overlay other = level;
    other.runs[1].words[1] = 0x24020006u;
    Capture::Overlay elsewhere;
    elsewhere.entries = {0x00200000u};
    elsewhere.runs.push_back({0x00200000u, {0x03E00008u, 0x24020007u}});
    capture.overlays = {level, other, elsewhere};
    // Single blocks of earlier captures: one that the second level holds,
    // which then enters there, and one that nothing does.
    capture.blocks.push_back({0x00100064u, {0x24020006u}});
    capture.blocks.push_back({0x80080000u, {0x24020041u, 0x03E00008u, 0x00000000u}});
    std::vector<Note> notes;
    const std::vector<OutsideImage> images = codeOutside(elf, capture, notes);
    CHECK(notes.empty());
    CHECK_EQ(images.size(), size_t{3});
    if (images.size() != 3) return;
    CHECK(!images[0].overlays);
    CHECK(images[0].starts == (std::vector<uint32_t>{0x80080000u}));
    CHECK(images[1].overlays && images[2].overlays);
    CHECK(images[1].starts == (std::vector<uint32_t>{0x00100010u, 0x00200000u}));
    CHECK(images[2].starts == (std::vector<uint32_t>{0x00100010u, 0x00100064u}));
    CHECK_EQ(images[1].image.codeRanges().size(), size_t{3});

    Options o;
    o.useSymbols = false;
    o.followCode = true;
    o.functionsAtEntries = true;
    o.capture.entries = images[1].starts;
    const Program prog = analyze(images[1].image, o);
    const Function* const f = prog.functionAt(0x00100010u);
    CHECK(f != nullptr);
    if (f) {
        CHECK_EQ(f->start, 0x00100010u);
        CHECK_EQ(f->end, 0x0010002Cu);
    }
    const Function* const called = prog.functionAt(0x00100060u);
    CHECK(called != nullptr && called->start == 0x00100060u);

    // A jump out of it goes to the function there, if one is compiled, on top
    // of this one's caller.
    Capture::Overlay leaves;
    leaves.entries = {0x00180000u};
    leaves.runs.push_back({0x00180000u, {0x0804000Au, 0x00000000u}});   // j func; nop
    Capture one;
    one.overlays = {leaves};
    const std::vector<OutsideImage> leaving = codeOutside(elf, one, notes);
    CHECK_EQ(leaving.size(), size_t{2});
    if (leaving.size() != 2) return;
    o.capture.entries = leaving[1].starts;
    const Program jumps = analyze(leaving[1].image, o);
    GenerateOptions go;
    go.id = "t_overlay_1";
    go.kind = 2;
    go.crc = pcsx2Crc(elf);
    CHECK_CONTAINS(generate(jumps, go), "PS2N_JUMP(ps2n::ee::jump, 0x00100028u);");
    go.kind = 0;
    CHECK_CONTAINS(generate(jumps, go), "return 0x00100028u;");
}

// ---- the I/O processor's code (docs/game-log.md, "G12") --------------------------
// The blocks below are written here: an entry sequence, a load, a system
// call, an import stub, a loop that waits.
TEST_CASE(a_block_of_iop_code_becomes_a_function_on_locals) {
    IopCapture capture = parseIopCapture(R"(
# addiu $sp, $sp, -24; sw $ra, 16($sp); jal 0x10040; addiu $a0, $zero, 1
[[block]]
pc = 0x00010000
words = [0x27BDFFE8, 0xAFBF0010,
	0x0C004010, 0x24040001]

# lw $v0, 0($a0); nop: no branch, so a block that was cut short
[[block]]
pc = 0x00012000
words = [0x8C820000, 0x00000000]
)", "iop-capture.toml");
    CHECK_EQ(capture.blocks.size(), size_t{2});
    capture.normalize();
    const auto find = [&](uint32_t pc) -> const IopCapture::Block& {
        for (const IopCapture::Block& b : capture.blocks)
            if (b.pc == pc) return b;
        return capture.blocks[0];
    };
    const IopCapture::Block& entry = find(0x00010000);
    const IopCapture::Block& load = find(0x00012000);
    CHECK_EQ(entry.words.size(), size_t{4});
    CHECK(entry.key == r3000a::key(entry.words.data(), 4));

    IopGenerateOptions options;
    options.id = "test";
    IopGenerateStats stats;
    const std::vector<GeneratedFile> files = generateIopFiles(capture, options, &stats);
    CHECK_EQ(files.size(), size_t{1});
    CHECK_EQ(stats.blocks, size_t{2});
    CHECK_EQ(stats.instructions, size_t{6});
    const std::string& code = files[0].text;
    const auto name = [](const IopCapture::Block& b) {
        return strprintf("iopb_%016llX%016llX", static_cast<unsigned long long>(b.key.a), static_cast<unsigned long long>(b.key.b));
    };

    // A register is taken from the core the first time the block reads it,
    // and what the block wrote is put back where it ends. Where the block is
    // (`pc`) is the record's to say: the address a call returns to and the
    // region a jump stays in are reckoned from it. The block ends as PCSX2's
    // recompiler ends it: its four cycles added and tested.
    CHECK_CONTAINS(code, "namespace ps2n_iop_image_test");
    CHECK_CONTAINS(code, "static bool PS2N_IOP_CC " + name(entry) + "(Block* b)\n{\n\tPS2N_IOP_ENTER();\n"
                         "\tuint32_t g29 = r[29];\n\tg29 = val::ADDIU(g29, -24);\n"
                         "\tuint32_t g31 = r[31];\n\tStore32(g29 + 0x10u, g31);\n"
                         "\tg31 = pc + 0x10u;\n"
                         "\tuint32_t g4 = val::ADDIU(0u, 1);\n"
                         "\tr[4] = g4;\n\tr[29] = g29;\n\tr[31] = g31;\n"
                         "\tPS2N_IOP_LEAVE(1u, ((pc + 0xCu) & 0xF0000000u) | 0x10040u, 4u);\n}");
    // A block that was cut short runs on into the next: no test. The NOP is
    // nothing.
    CHECK_CONTAINS(code, "static bool PS2N_IOP_CC " + name(load) + "(Block* b)\n{\n\tPS2N_IOP_ENTER();\n"
                         "\tuint32_t g4 = r[4];\n\tuint32_t g2 = Load32(g4);\n\tr[2] = g2;\n"
                         "\tPS2N_IOP_RUN_ON(pc + 0x8u, 2u);\n}");
    // The table the runtime finds them by: the key of the instructions.
    CHECK_CONTAINS(code, strprintf("\t{0x%016llXull, 0x%016llXull, &%s},\n", static_cast<unsigned long long>(entry.key.a),
                                   static_cast<unsigned long long>(entry.key.b), name(entry).c_str()));
    CHECK_CONTAINS(code, "const ImageInfo image = {\n\t\"test\",\n\tblocks,\n\t2,");
    CHECK_CONTAINS(code, "// first met at 00010000: 4 instructions, 4 cycles\n//   27BDFFE8 AFBF0010 0C004010 24040001\n");
    CHECK_CONTAINS(code, "// first met at 00012000: 2 instructions, 2 cycles; cut short, it runs on into the next block\n");

    // Spread over several files: the functions declared in a header, the
    // tables in the main file.
    options.parts = 2;
    options.headerName = "iop_test.h";
    const std::vector<GeneratedFile> parts = generateIopFiles(capture, options);
    CHECK_EQ(parts.size(), size_t{4});
    if (parts.size() == 4) {
        CHECK_CONTAINS(parts[0].text, "#include \"iop_test.h\"");
        CHECK_CONTAINS(parts[0].text, "static const BlockInfo blocks[] = {");
        CHECK_CONTAINS(parts[1].text, "\nbool PS2N_IOP_CC " + name(entry) + "(Block* b);\n");
        CHECK(contains(parts[2].text + parts[3].text, "\nbool PS2N_IOP_CC " + name(load) + "(Block* b)\n{"));
    }

    // The same instructions at another address are the same block: one
    // function for both, the one first met kept for the reader. Other
    // instructions are another.
    IopCapture twice = capture;
    twice.blocks.push_back(entry);
    twice.blocks.back().pc = 0x00020000;
    twice.blocks.push_back(entry);
    twice.blocks.back().words[3] = 0x24040002;
    twice.blocks.back().key = r3000a::key(twice.blocks.back().words.data(), 4);
    twice.normalize();
    CHECK_EQ(twice.blocks.size(), size_t{3});

    // What the host writes is what is read.
    const IopCapture again = parseIopCapture(writeIopCapture(capture, "a comment"), "again.toml");
    CHECK_EQ(again.blocks.size(), size_t{2});
    if (again.blocks.size() == 2) {
        CHECK(again.blocks[0].key == capture.blocks[0].key);
        CHECK_EQ(again.blocks[1].pc, capture.blocks[1].pc);
    }
    CHECK_THROWS(parseIopCapture("[[block]]\npc = 0x100\n", "x"));
    CHECK_THROWS(parseIopCapture("pc = 0x100\n", "x"));
    CHECK_THROWS(parseIopCapture("[[block]]\nwords = [1, 2\n", "x"));
}

TEST_CASE(what_leaves_an_iop_block_puts_its_registers_back_first) {
    IopCapture capture = parseIopCapture(R"(
# addiu $v0, $zero, 1; syscall; jr $ra; nop
[[block]]
pc = 0x00010000
words = [0x24020001, 0x0000000C, 0x03E00008, 0x00000000]

# an import stub: jr $ra; addiu $zero, $zero, 14
[[block]]
pc = 0x00010100
words = [0x03E00008, 0x2400000E]

# a loop that waits: beq $zero, $zero, itself; nop
[[block]]
pc = 0x00010200
words = [0x1000FFFF, 0x00000000]

# a branch in a delay slot: PS2Native's IOP provider refuses it, so nothing is compiled for it
[[block]]
pc = 0x00010300
words = [0x10000001, 0x10000001]
)", "iop-capture.toml");
    capture.normalize();

    IopGenerateOptions options;
    options.id = "test";
    options.comments = false;
    IopGenerateStats stats;
    const std::string code = generateIopFiles(capture, options, &stats)[0].text;
    CHECK_EQ(stats.blocks, size_t{3});
    CHECK_EQ(stats.skipped, size_t{1});

    // SYSCALL: what the block wrote goes back before the exception is raised,
    // and the block is left with the cycles of its two instructions so far.
    // The jump through a register comes after its delay slot, a NOP, and
    // looks its block up.
    CHECK_CONTAINS(code, "\tuint32_t g2 = val::ADDIU(0u, 1);\n\tr[2] = g2;\n"
                         "\tif (Exception(0xCu, pc + 0x4u, 0x20u, 2u)) [[unlikely]]\n\t\treturn true;\n"
                         "\tuint32_t g31 = r[31];\n\tconst uint32_t target = g31;\n"
                         "\tPS2N_IOP_LEAVE_ANYWHERE(target, 4u);\n}");
    // An import: whether the core has a function for it, the record says
    // when the block runs.
    CHECK_CONTAINS(code, "\tif (b->imports[0]) [[unlikely]]\n\t{\n\t\tif (Import(b, 0u, 0x2400000Eu, pc + 0x4u))\n\t\t\treturn true;\n\t}\n"
                         "\tuint32_t g31 = r[31];\n\tconst uint32_t target = g31;\n\tPS2N_IOP_LEAVE_ANYWHERE(target, 2u);\n}");
    // A block that may be a wait loop: where its branch is taken, the record
    // says whether time passes.
    CHECK_CONTAINS(code, "\tconst bool taken = true;\n\tif (taken)\n\t\tPS2N_IOP_LEAVE_LOOP(1u, pc, 2u);\n\tPS2N_IOP_LEAVE(0u, pc + 0x8u, 2u);\n}");
}

TEST_CASE(a_jump_and_its_delay_slot_keep_the_order_of_pcsx2s_recompiler) {
    IopCapture capture = parseIopCapture(R"(
# jalr $ra, $t2; addu $ra, $a0, $a1: the delay slot first, and the return address wins
[[block]]
pc = 0x00010000
words = [0x0140F809, 0x0085F821]

# jalr $ra, $t2; addiu $ra, $ra, 4: the link first, and the delay slot adds to it
[[block]]
pc = 0x00010100
words = [0x0140F809, 0x27FF0004]
)", "iop-capture.toml");
    capture.normalize();
    IopGenerateOptions options;
    options.id = "test";
    options.comments = false;
    const std::string code = generateIopFiles(capture, options)[0].text;
    CHECK_CONTAINS(code, "\tuint32_t g4 = r[4];\n\tuint32_t g5 = r[5];\n\tuint32_t g31 = val::ADDU(g4, g5);\n\tg31 = pc + 0x8u;\n"
                         "\tuint32_t g10 = r[10];\n\tconst uint32_t target = g10;\n\tr[31] = g31;\n\tPS2N_IOP_LEAVE_ANYWHERE(target, 2u);\n}");
    CHECK_CONTAINS(code, "\tuint32_t g10 = r[10];\n\tconst uint32_t target = g10;\n\tuint32_t g31 = pc + 0x8u;\n\tg31 = val::ADDIU(g31, 4);\n"
                         "\tr[31] = g31;\n\tPS2N_IOP_LEAVE_ANYWHERE(target, 2u);\n}");
}

int main(int argc, char** argv) { return ::testing::runAll(argc, argv); }
