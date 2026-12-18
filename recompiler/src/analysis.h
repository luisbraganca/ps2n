// SPDX-License-Identifier: GPL-3.0-or-later
//
// Analysis of an EE executable for static recompilation: which addresses hold
// code, how that code divides into functions, and where its blocks begin.
//
// Function boundaries here are a matter of speed, never of correctness. A
// boundary in the wrong place only turns a jump inside one C++ function into a
// call between two. What must be right is the set of block leaders, and that
// is derived from the instructions themselves.
#pragma once

#include "ps2n/elf.h"
#include "ps2n/r5900.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ps2n::recomp {

// Where a function start came from, strongest first.
enum class Source : uint8_t { Symbol, Entry, Jal, DataRef, CodePointer, Prologue, Captured, Gap };
const char* sourceName(Source s);

struct Function {
    uint32_t start = 0;
    uint32_t end = 0;                 // exclusive: the instructions this function owns
    std::string name;                 // its symbol, or empty
    Source source = Source::Gap;

    // The addresses in [start, end) at which a block can begin, sorted, `start`
    // among them. Each is a label in the generated function and an address at
    // which it can be entered.
    std::vector<uint32_t> leaders;

    // Other code an earlier run found in this function's place in memory:
    // each is the words for [start, end). Compiled as well, with the same
    // leaders, and chosen at run time by what memory holds.
    std::vector<std::vector<uint32_t>> variants;

    bool isLeader(uint32_t addr) const;
    std::string displayName() const;  // the symbol, or sub_XXXXXXXX
};

struct Note {
    uint32_t address;
    std::string message;
};

// What the runtime reported from an earlier run (ps2n-host -capture).
struct Capture {
    // Addresses at which it had to start interpreting a block: block leaders
    // the analysis could not see.
    std::vector<uint32_t> entries;

    // The same for each executable the program loaded itself (a game made of
    // several; compile --loaded-by), by that executable's CRC.
    std::map<uint32_t, std::vector<uint32_t>> programEntries;

    // Code it found in memory in the place of a function, or that ran where
    // no image had code.
    struct Code {
        uint32_t start = 0;
        std::vector<uint32_t> words;
        // Zero: in the place of the executable's function, or outside it.
        // Otherwise the CRC of the executable the program loaded itself in
        // whose function's place it was found.
        uint32_t program = 0;
    };
    std::vector<Code> code;

    // Blocks it ran outside the executable, the BIOS's files and the
    // executables the program loaded itself, where no compiled code ran them:
    // each as the interpreter carried it out, every version of it where
    // memory held other code at the same address at another time (ADR 0057).
    // `program` is zero. What runs wrote before they kept overlays.
    std::vector<Code> blocks;

    // Code the program loaded, over its executable's or beside it, that no
    // compiled code was made from: followed whole from where it ran, through
    // what it goes on to, branches, jumps and calls, as memory held it then
    // (runtime/overlays.h). Each is code that was in memory together.
    struct Overlay {
        std::vector<uint32_t> entries;   // where blocks of it ran
        std::vector<Code> runs;          // its words, each run's one after another
    };
    std::vector<Overlay> overlays;

    void add(const Capture& other);
    // Sorts the lists and drops what is there twice. Overlays keep their
    // order; each is put together with the first before it that it has words
    // in common with and nothing against. What was captured before overlays
    // were kept and one of them has now goes with it: a block it holds, where
    // it begins to its entries; of `code`, all but codeInNoOverlay().
    void normalize();

    // The pieces of `code` to compile as they were captured: all but those an
    // overlay has. It has one where it holds words at its addresses, none of
    // them another, and where each block that was interpreted in its range
    // (`entries`) begins: there, or the block is one of other code's, another
    // overlay's, in the same place (`entries` does not tell whose it was). So
    // what an overlay was not followed to yet stays compiled as it was.
    std::vector<Code> codeInNoOverlay() const;
};

struct Options {
    // Take function starts and sizes from the ELF's symbol table when it has one.
    bool useSymbols = true;
    Capture capture;

    // For an image whose code ranges hold data as well, without sections or
    // symbols to tell the two apart (the BIOS's files, ElfFile::fromPieces).
    // Its ranges are not swept: its code is what is reached by following the
    // instructions from the entry point, from `entries` and from the entries
    // `capture` holds, through branches, jumps, calls, and jumps through a
    // register just made a constant. Nothing is taken for code on a guess,
    // so no data ends up inside a function, where the fingerprints the
    // runtime compares with memory would cover it.
    bool followCode = false;
    std::vector<uint32_t> entries;
    // With followCode: an entry of `capture` that looks like the start of a
    // function begins one, as a call's target does (what a program reaches
    // only through pointers, else a part of the function before it).
    bool functionsAtEntries = false;
};

struct Program {
    const ElfFile* elf = nullptr;
    std::vector<AddrRange> ranges;        // executable address ranges, sorted
    // Whether no range overlaps the next, so that an address is looked up by
    // halves (the analysis sets it): the code a game ran outside its
    // executable is thousands of ranges.
    bool rangesApart = false;
    std::vector<Function> functions;      // sorted by start, not overlapping
    std::vector<Note> notes;
    std::map<Source, size_t> sourceCounts;
    size_t instructionCount = 0;
    size_t leaderCount = 0;
    size_t variantCount = 0;
    // With Options::followCode: where the code followed leaves the image's
    // ranges (a branch, jump or call to an address outside them), sorted.
    std::vector<uint32_t> exits;

    // Whether `addr` is the address of an instruction.
    bool inCode(uint32_t addr) const;
    // The range that holds `addr`, or null.
    const AddrRange* rangeOf(uint32_t addr) const;
    // The instruction word at `addr`; zero outside the loaded image.
    uint32_t word(uint32_t addr) const;
    r5900::Insn insn(uint32_t addr) const { return r5900::Insn(word(addr), addr); }
    // The same as variant `variant` of `f` has them (-1: the function itself).
    uint32_t word(const Function& f, int variant, uint32_t addr) const;
    r5900::Insn insn(const Function& f, int variant, uint32_t addr) const { return r5900::Insn(word(f, variant, addr), addr); }

    const Function* functionAt(uint32_t start) const;
    const Function* functionContaining(uint32_t addr) const;
    // The function that can be entered at `addr`, or null.
    const Function* entryAt(uint32_t addr) const;
    uint32_t indexOf(const Function& f) const { return static_cast<uint32_t>(&f - functions.data()); }
};

Program analyze(const ElfFile& elf, const Options& options = {});

// Whether `addr` lies in the executable's code.
bool inCodeRanges(const ElfFile& elf, uint32_t addr);

// The code a capture holds outside the executable's code (code it copied or
// loaded elsewhere and ran there, into kernel memory for one), as images of
// their own (ADR 0057):
//
//  - the first holds a word at every address any of it holds, put together
//    where pieces adjoin or overlap, the first piece's word where two
//    disagree: every [[code]] piece, and every block that agrees with them;
//  - each further one holds blocks that disagree with the first, other
//    versions of code at the same addresses (a game that loads other code
//    into memory it ran code from before), each block put into the first of
//    them it agrees with.
//
//  - after those, the overlays, code the program loaded over the executable's
//    or beside it: each into the first of theirs that holds nothing at its
//    addresses, so that code that was in memory together is in one image. A
//    block an overlay holds is only a place where its code is entered.
//
// `starts` is where the blocks of each begin, what the analysis follows its
// code from; `notes` gets what could not be kept.
struct OutsideImage {
    ElfFile image;
    std::vector<uint32_t> starts;
    bool overlays = false;   // of overlays
};
std::vector<OutsideImage> codeOutside(const ElfFile& elf, const Capture& capture, std::vector<Note>& notes);

// Reads a capture file written by ps2n-host:
//
//   entries = [ 0x00100040, ... ]
//
//   [[program]]                   an executable the program loaded itself
//   crc = 0x7F9AA984
//   entries = [ 0x00120400, ... ]
//
//   [[code]]
//   program = 0x7F9AA984          only for that executable's code
//   start = 0x00100098
//   words = [ 0x03e00008, 0x24020002, ... ]
//
//   [[block]]                     a block run outside the executable
//   start = 0x00180000
//   words = [ 0x24020041, 0x03e00008, 0x00000000 ]
//
//   [[overlay]]                   code that was in memory together
//   entries = [ 0x00180000 ]
//   start = 0x00180000            a run of its words; any number of them
//   words = [ 0x24020041, 0x03e00008, 0x00000000 ]
//
// '#' starts a comment. Throws ps2n::Error on anything else.
Capture loadCaptureFile(const std::filesystem::path& file);
Capture parseCapture(const std::string& text, const std::string& fileName);

// A capture as a file, in the form the host writes and parseCapture() reads.
// `comment` is its first line.
std::string writeCapture(const Capture& capture, const std::string& comment);

} // namespace ps2n::recomp
