// SPDX-License-Identifier: GPL-3.0-or-later
//
// Code followed from where it is known to begin: through the instructions
// that come next, branches, jumps, calls, and jumps and calls through a
// register just made a constant. Nothing is taken for code on a guess.
//
// The recompiler finds the code of an image so whose ranges hold data as well
// (Options::followCode), and the runtime the code a program loaded, from a
// block of it that ran (runtime/overlays.h). Both by this, so that what the
// runtime kept the words of is what the recompiler finds in them.
#pragma once

#include "ps2n/r5900.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace ps2n::r5900 {

// Of two pieces of code with words at the same addresses, one in how many of
// those may be another for the two to be one, changed in places: by a game
// that writes into its code, or where data beside it was taken for code. In
// more of them, it is other code that is loaded there.
inline constexpr size_t kChangedInPlaces = 64;

// The value register `reg` holds at `at`, where the straight-line code just
// before makes it a constant: lui, and then perhaps addiu or ori.
// `read(a, &word)` gives the word at `a`, or false where there is none.
template <typename Read>
std::optional<uint32_t> constantBefore(uint32_t at, uint32_t reg, const Read& read) {
    // The last instruction before `from` (at most eight back) that writes `r`,
    // if no branch or jump comes between.
    const auto writer = [&](uint32_t from, uint32_t r) -> std::optional<Insn> {
        for (uint32_t b = from; b >= 4 && from - b < 4 * 8;) {
            b -= 4;
            uint32_t word = 0;
            if (!read(b, &word)) break;
            const Insn in(word, b);
            if (!in.valid() || in.isControlFlow()) break;
            if (in.writesGpr(r)) return in;
        }
        return std::nullopt;
    };
    if (reg == 0) return std::nullopt;
    const std::optional<Insn> last = writer(at, reg);
    if (!last) return std::nullopt;
    if (last->op == Op::LUI) return last->uimm() << 16;
    if (last->op != Op::ADDIU && last->op != Op::ORI) return std::nullopt;
    const std::optional<Insn> high = writer(last->addr, last->rs());
    if (!high || high->op != Op::LUI || last->rs() == 0) return std::nullopt;
    const uint32_t hi = high->uimm() << 16;
    return last->op == Op::ADDIU ? hi + static_cast<uint32_t>(last->simm()) : (hi | last->uimm());
}

// Follows the code from `a` until it leaves for good: a return, a jump, an
// exception return, an encoding the decoder does not know, the end of what can
// be read, or what was reached before. `code` has:
//
//   bool read(uint32_t a, uint32_t* word)   the word at `a`, or false where there is none
//   bool reached(uint32_t a)                whether `a` was reached before
//   void reach(uint32_t a, uint32_t word)   an instruction of the code
//   void slot(uint32_t a, uint32_t word)    one in a delay slot: of the code as well, but not yet reached by that,
//                                           for a branch may go to it, and on to what comes after it
//   void goesTo(uint32_t target, bool branch)
//                                           where a branch, or else a jump, may go
//   void calls(uint32_t target, bool constant)
//                                           where a call goes; `constant`: through a register made a constant
//
// Where the code may also go elsewhere it only says so: `code` follows that in
// turn, or does not.
template <typename Code>
void follow(uint32_t a, Code& code) {
    const auto read = [&](uint32_t at, uint32_t* word) { return (at & 3) == 0 && code.read(at, word); };
    uint32_t word = 0;
    while (read(a, &word) && !code.reached(a)) {
        const Insn in(word, a);
        if (!in.valid()) return;
        code.reach(a, word);
        if (!in.hasDelaySlot()) {
            if (in.op == Op::ERET) return;
            a += 4;
            continue;
        }
        const uint32_t slot = a + 4;
        if (read(slot, &word) && Insn(word, slot).valid()) code.slot(slot, word);
        if (in.is(F_BRANCH)) {
            code.goesTo(in.branchTarget(), true);
            if (in.endsBlock()) return;
            a += 8;
            continue;
        }
        if (in.is(F_JUMP)) {
            if (in.isCall()) {
                code.calls(in.jumpTarget(), false);
                a += 8;
                continue;
            }
            code.goesTo(in.jumpTarget(), false);
            return;
        }
        // JR and JALR go where a register says. Where the instructions just
        // before make it a constant, that is followed.
        if (const std::optional<uint32_t> target = constantBefore(a, in.rs(), read)) {
            if (in.isCall()) code.calls(*target, true);
            else code.goesTo(*target, false);
        }
        if (!in.isCall()) return;
        a += 8;
    }
}

} // namespace ps2n::r5900
