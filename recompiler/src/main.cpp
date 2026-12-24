// SPDX-License-Identifier: GPL-3.0-or-later
//
// ps2n-recomp: the static recompiler's command line.

#include "analysis.h"
#include "bios.h"
#include "codegen.h"
#include "iop_codegen.h"
#include "vu_codegen.h"

#include "ps2n/assembler.h"
#include "ps2n/elf.h"
#include "ps2n/iso9660.h"
#include "ps2n/util.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

using namespace ps2n;
using namespace ps2n::recomp;

namespace {

void usage() {
    std::puts(
        "ps2n-recomp: PS2Native's static recompiler for EE executables\n"
        "\n"
        "  ps2n-recomp compile <elf> --out <file.cpp> [options]\n"
        "      Translates the executable's code into C++ against ps2n/recomp.h.\n"
        "      --id <name>        names the generated namespace, ps2n_image_<name>\n"
        "                         (default: made from the file name)\n"
        "      --capture <file>   what an earlier run reported (the host's -capture\n"
        "                         file): block entry points the analysis missed, and\n"
        "                         code found in memory in the place of a function.\n"
        "                         May be given more than once\n"
        "      --no-symbols       ignore the executable's symbol table\n"
        "      --no-comments      leave the disassembly out of the output\n"
        "      --parts <n>        for a program too large to compile as one file:\n"
        "                         spread the functions over n files beside the\n"
        "                         output, <name>_part001.cpp and so on; the output\n"
        "                         then holds the tables\n"
        "      --outside <file.cpp>  also write the image <id>_outside: the code the\n"
        "                         captures hold outside the executable's code (code it\n"
        "                         copied into kernel memory, for one), followed from\n"
        "                         where it ran, and an image of its own for each other\n"
        "                         version of code at the same addresses (<id>_outside_2\n"
        "                         and so on). It may hold nothing. And an image for the\n"
        "                         code the program loaded, over its executable's or\n"
        "                         beside it (the captures' [[overlay]] blocks), with as\n"
        "                         many as lie apart from each other in one, and others\n"
        "                         for the rest (<id>_overlay_1, <id>_overlay_2 ...)\n"
        "      --outside-apart    each of those images of 10,000 instructions or more\n"
        "                         in a file for each 64 KB of addresses in which one of\n"
        "                         its functions begins, in a folder named after <file>\n"
        "                         beside it: <stem>/<stem>_at00140000.cpp,\n"
        "                         <stem>/<stem>_2_at00140000.cpp ..., their tables in\n"
        "                         <file>, <stem>_2.cpp ...; each smaller one in a file\n"
        "                         of its own beside <file>, <stem>_2.cpp and so on.\n"
        "                         Those of the code it loaded are <stem>_overlay_1.cpp,\n"
        "                         <stem>/<stem>_overlay_1_at00140000.cpp ...\n"
        "      --outside-only     write --outside's images alone, not the executable's:\n"
        "                         what one run met of the code it loaded, compiled\n"
        "                         beside what is compiled already (docs/adr/0102). The\n"
        "                         captures' [[code]] and entries inside the executable\n"
        "                         are left out\n"
        "      --loaded-by <elf>  the executable is one that program loads itself (a\n"
        "                         game made of several executables): the image is\n"
        "                         used while memory holds its code, and takes from\n"
        "                         the captures what they hold for it, by its CRC\n"
        "      --cop2-decide on|off  decide what PCSX2's recompiler decides of a COP2\n"
        "                         instruction (whether VU0 is brought up to date first,\n"
        "                         where its flags go) where that is the same in every\n"
        "                         block compiled code can run it in, and write it into\n"
        "                         the code, for the runtime to compare (default on;\n"
        "                         docs/adr/0046). Also for bios\n"
        "      --cop2-full-sync on|off  decide it with PCSX2's FullVU0SyncHack, a gamefix\n"
        "                         its GameDB sets for a few games (default off)\n"
        "      --cop2-flag-hack on|off  decide it with PCSX2's mVU flag hack as the\n"
        "                         game is played with it: its own settings, PCSX2's\n"
        "                         GameDB over them (default on, PCSX2's default)\n"
        "      --fpu-full on|off  the FPU's instructions as PCSX2 has them in the EE\n"
        "                         FPU's clamping mode Full, which the game is played\n"
        "                         with: likewise (default off; docs/adr/0069). Also\n"
        "                         for bios\n"
        "      --vu0-clamp none|normal|extra|extra-sign  VU0's instructions made for\n"
        "                         the VU clamp mode the game is played in, likewise,\n"
        "                         where they otherwise read the mode as they run\n"
        "                         (docs/adr/0097). Also for bios\n"
        "\n"
        "  ps2n-recomp info <elf> [--capture <file>] [--no-symbols]\n"
        "      Prints what the analysis finds, without writing anything.\n"
        "\n"
        "  ps2n-recomp bios <BIOS image> --out-dir <dir> [--capture <file>]... [--no-comments]\n"
        "      Translates the BIOS's EE code: the files of the ROM the EE runs, each\n"
        "      where it runs it, as four images: bios_rom0 and bios_rom1 (the reset\n"
        "      code and the set-up of main memory, in the ROM, through its cached\n"
        "      mirror and at BFC00000), bios_kernel (the kernel) and bios_loader\n"
        "      (the idle thread and the program loader). Writes <dir>/<id>.cpp for\n"
        "      each. The code is followed from where it is entered, not swept, and\n"
        "      --capture gives the places runs entered it (the host's -bios-capture\n"
        "      files). What this writes is derived from the BIOS image: it belongs\n"
        "      in the build tree, never in the repository.\n"
        "\n"
        "  ps2n-recomp bios-info <BIOS image> [--capture <file>]...\n"
        "      Prints what the analysis finds in each of the BIOS's images, and how\n"
        "      many of the captured entries it finds without being given them.\n"
        "\n"
        "  ps2n-recomp capture --out <file> <capture>...\n"
        "      Puts what several runs reported (the host's -capture files) into one\n"
        "      file, each address and each piece of code once. The output may be one\n"
        "      of the inputs: a program that is rebuilt after every run then keeps a\n"
        "      capture that only grows.\n"
        "\n"
        "  ps2n-recomp vu <capture>... --out <file.cpp> [--id <name>] [--parts <n>] [--no-comments]\n"
        "      Translates blocks of the vector units' micro code into C++ against\n"
        "      ps2n/vu_recomp.h: the plans of the blocks runs had to interpret (the\n"
        "      host's -vu-capture files), one function for each, found at run time by\n"
        "      its plan's key. Names the generated namespace ps2n_vu_image_<name>\n"
        "      (default: vu). What this writes is derived from the programs whose\n"
        "      micro code it was: it belongs in the build tree.\n"
        "\n"
        "  ps2n-recomp vu-capture --out <file> <capture>...\n"
        "      Puts what several runs reported of micro code (the host's -vu-capture\n"
        "      files) into one file, each plan once. The output may be one of the\n"
        "      inputs.\n"
        "\n"
        "  ps2n-recomp iop <capture>... --out <file.cpp> [--id <name>] [--parts <n>] [--no-comments]\n"
        "      Translates blocks of the I/O processor's code into C++ against\n"
        "      ps2n/iop_recomp.h: the blocks runs had to interpret (the host's\n"
        "      -iop-capture files), each as PCSX2's IOP recompiler formed it, one\n"
        "      function for each, found at run time by the key of its instructions.\n"
        "      Names the generated namespace ps2n_iop_image_<name> (default: iop).\n"
        "      What this writes is derived from the programs whose code it was (a\n"
        "      BIOS's modules, a game's): it belongs in the build tree.\n"
        "\n"
        "  ps2n-recomp iop-capture --out <file> <capture>...\n"
        "      Puts what several runs reported of IOP code (the host's -iop-capture\n"
        "      files) into one file, each block once. The output may be one of the\n"
        "      inputs.\n"
        "\n"
        "  ps2n-recomp extract <disc image> [<file>]... --out-dir <dir>\n"
        "      Writes files of a disc image (ISO 9660, sectors of 2048 bytes) into\n"
        "      <dir>: those named, by their path on the disc, or with none named the\n"
        "      executable the disc boots (SYSTEM.CNF's BOOT2). Prints, for each, its\n"
        "      path on the disc and the file written. What this writes is the game's\n"
        "      own: it belongs in the build tree, or on the user's computer, never in\n"
        "      the repository.\n"
        "\n"
        "  ps2n-recomp executables <disc image>\n"
        "      Lists the EE's executables on a disc image, by their ELF headers:\n"
        "      \"boot <path>\" for the one the disc boots, then \"loads <path>\" for\n"
        "      each other, which a game made of several executables loads itself.\n"
        "\n"
        "  ps2n-recomp registry --out <file.cpp> [--vu <id>]... [--iop <id>]... <id>...\n"
        "      Writes the list of images a host is linked with; --vu names an image\n"
        "      of compiled micro code, --iop one of compiled IOP code.\n"
        "\n"
        "  ps2n-recomp assemble <file.s> --out <file.elf> [--base <address>]\n"
        "      Assembles a test program written for PS2Native's own small R5900\n"
        "      assembler (core/include/ps2n/assembler.h) into an EE executable,\n"
        "      its code at <address> (default 0x00100000).\n"
        "\n"
        "  ps2n-recomp disasm <file> --at <address> [--count <n>] [--base <address>]\n"
        "      Prints the instructions at an address: the address, the word, what\n"
        "      it is counted as costing in eighths of a cycle, the instruction.\n"
        "      The file is an executable, or with --base any image whose first\n"
        "      byte belongs at that address (a BIOS image: --base 0xBFC00000).");
}

struct Args {
    std::string command;
    std::vector<std::string> positional;
    std::filesystem::path out;
    std::filesystem::path outDir;
    std::filesystem::path outside;
    std::filesystem::path loadedBy;
    std::string id;
    std::vector<std::filesystem::path> captures;
    std::vector<std::string> vuIds;
    std::vector<std::string> iopIds;
    bool symbols = true;
    bool comments = true;
    bool cop2Decide = true;
    bool cop2FullSync = false;
    bool cop2FlagHack = true;
    bool fpuFull = false;
    std::optional<unsigned> vu0Clamp;
    unsigned parts = 1;
    bool outsideApart = false;
    bool outsideOnly = false;
    std::optional<uint32_t> at, base;
    unsigned count = 32;
};

Args parse(int argc, char** argv) {
    Args a;
    if (argc < 2) throw Error("no command given");
    a.command = argv[1];
    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto value = [&]() -> std::string {
            if (i + 1 >= argc) throw Error(arg + " needs a value");
            return argv[++i];
        };
        if (arg == "--out") a.out = value();
        else if (arg == "--out-dir") a.outDir = value();
        else if (arg == "--outside") a.outside = value();
        else if (arg == "--loaded-by") a.loadedBy = value();
        else if (arg == "--id") a.id = value();
        else if (arg == "--capture") a.captures.emplace_back(value());
        else if (arg == "--vu") a.vuIds.push_back(value());
        else if (arg == "--iop") a.iopIds.push_back(value());
        else if (arg == "--no-symbols") a.symbols = false;
        else if (arg == "--no-comments") a.comments = false;
        else if (arg == "--outside-apart") a.outsideApart = true;
        else if (arg == "--outside-only") a.outsideOnly = true;
        else if (arg == "--cop2-decide" || arg == "--cop2-full-sync" || arg == "--cop2-flag-hack" || arg == "--fpu-full") {
            const std::string text = value();
            if (text != "on" && text != "off") throw Error(arg + " takes on or off, not '" + text + "'");
            (arg == "--cop2-decide"      ? a.cop2Decide
             : arg == "--cop2-full-sync" ? a.cop2FullSync
             : arg == "--cop2-flag-hack" ? a.cop2FlagHack
                                         : a.fpuFull) = text == "on";
        }
        else if (arg == "--vu0-clamp") {
            const std::string text = value();
            static const char* const kModes[] = {"none", "normal", "extra", "extra-sign"};
            const auto mode = std::find(std::begin(kModes), std::end(kModes), text);
            if (mode == std::end(kModes)) throw Error(arg + " takes none, normal, extra or extra-sign, not '" + text + "'");
            a.vu0Clamp = static_cast<unsigned>(mode - std::begin(kModes));
        }
        else if (arg == "--parts") {
            const std::string text = value();
            const auto n = parseInt(text);
            if (!n || *n < 1 || *n > 999) throw Error(arg + " takes a number from 1 to 999, not '" + text + "'");
            a.parts = static_cast<unsigned>(*n);
        }
        else if (arg == "--at" || arg == "--base" || arg == "--count") {
            const std::string text = value();
            const auto n = parseInt(text);
            if (!n || *n < 0 || *n > 0xFFFFFFFFll) throw Error(arg + " takes a number, not '" + text + "'");
            if (arg == "--at") a.at = static_cast<uint32_t>(*n);
            else if (arg == "--base") a.base = static_cast<uint32_t>(*n);
            else a.count = static_cast<unsigned>(*n);
        }
        else if (startsWith(arg, "--")) throw Error("unknown option " + arg);
        else a.positional.push_back(arg);
    }
    return a;
}

// What the captures say for the executable's own code. The code they hold
// outside it is for the image of its own (--outside). For an executable
// another loads itself (--loaded-by), what they hold for it by its CRC.
Options analysisOptions(const Args& a, const ElfFile& elf) {
    Options o;
    o.useSymbols = a.symbols;
    Capture all;
    for (const auto& file : a.captures) all.add(loadCaptureFile(file));
    const uint32_t program = a.loadedBy.empty() ? 0 : pcsx2Crc(elf);
    if (program == 0) {
        o.capture.entries = all.entries;
    } else if (const auto it = all.programEntries.find(program); it != all.programEntries.end()) {
        o.capture.entries = it->second;
    }
    // Code found in the place of a function of the executable's is another
    // version of that function, unless it is a part of code the program loaded
    // there, which is compiled as what it is (codeOutside()).
    for (Capture::Code& c : all.codeInNoOverlay()) {
        if (c.program == program && inCodeRanges(elf, c.start)) o.capture.code.push_back(std::move(c));
    }
    return o;
}

void printAnalysis(const ElfFile& elf, const Program& prog) {
    std::printf("%s: CRC %08X, entry %08X\n", elf.name().c_str(), pcsx2Crc(elf), elf.entry);
    for (const auto& r : prog.ranges) std::printf("  code %08X-%08X %s\n", r.start, r.end, r.name.c_str());
    std::printf("  %zu functions, %zu instructions, %zu block leaders\n", prog.functions.size(), prog.instructionCount, prog.leaderCount);
    for (const auto& [source, count] : prog.sourceCounts) std::printf("    %6zu from %s\n", count, sourceName(source));
    for (const Note& n : prog.notes) std::printf("  note: %s\n", n.message.c_str());
}

// An image of the code a game ran outside its executable is put apart
// (--outside-apart) where it holds this many instructions or more: its
// functions in a file for each span of this many bytes of addresses in which
// one begins (ADR 0074).
constexpr size_t kOutsideApartFrom = 10000;
// And how many instructions a file has of those that are compiled alone
// (--outside-only).
constexpr size_t kOutsideOnlyPart = 1200;
constexpr uint32_t kOutsideSpan = 0x10000;

// Takes away the files in `dir` that `earlier` says an earlier run may have
// written and this one did not write (`written`): a game's own compile takes
// every file of its game's code it finds, and would build them into it.
template <typename Earlier>
void removeEarlier(const std::filesystem::path& dir, const std::set<std::string>& written, const Earlier& earlier) {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(dir.empty() ? std::filesystem::path(".") : dir, error)) {
        const std::string file = entry.path().filename().string();
        if (earlier(file) && !written.count(file)) std::filesystem::remove(entry.path(), error);
    }
}

int compile(const Args& a) {
    if (a.positional.size() != 1) throw Error("compile takes one executable");
    if (a.out.empty()) throw Error("compile needs --out <file.cpp>");
    if (a.outsideApart && a.outside.empty()) throw Error("--outside-apart is for the image --outside writes");
    if (a.outsideOnly && a.outside.empty()) throw Error("--outside-only is for the images --outside writes");

    const std::filesystem::path path = a.positional[0];
    const ElfFile elf = ElfFile::load(path);

    GenerateOptions go;
    go.id = a.id.empty() ? identifierFor(path.stem().string()) : a.id;
    go.comments = a.comments;
    go.cop2Decide = a.cop2Decide;
    go.cop2FullSync = a.cop2FullSync;
    go.cop2FlagHack = a.cop2FlagHack;
    go.fpuFull = a.fpuFull;
    go.vu0Clamp = a.vu0Clamp;
    go.parts = a.parts;
    if (!a.loadedBy.empty()) {
        // Tied to the executable that loads it, which the runtime knows by
        // its CRC; its own CRC names it in the captures.
        if (!a.outside.empty()) throw Error("--outside is for the executable that loads others, not with --loaded-by");
        go.kind = 3;
        go.crc = pcsx2Crc(ElfFile::load(a.loadedBy));
        go.programCrc = pcsx2Crc(elf);
    }
    if (!a.outsideOnly) {
    const Program prog = analyze(elf, analysisOptions(a, elf));
    GenerateStats stats;
    const std::vector<GeneratedFile> files = generateFiles(prog, go, &stats);

    // The main file is the output as named; the others are beside it, named
    // after it. A file that would not change is left alone, so that only the
    // parts that did change are compiled again. What an earlier PS2Native
    // wrote beside them and this one does not goes: the header of the parts
    // (each part declares what it names since ADR 0074), parts beyond those
    // there are now.
    if (a.out.has_parent_path()) std::filesystem::create_directories(a.out.parent_path());
    const std::string outStem = a.out.stem().string();
    std::set<std::string> written;
    for (const GeneratedFile& file : files) {
        const std::filesystem::path path = file.suffix == ".cpp" ? a.out : a.out.parent_path() / (outStem + file.suffix);
        writeFileIfChanged(path, file.text);
        written.insert(path.filename().string());
    }
    removeEarlier(a.out.parent_path(), written, [&](const std::string& file) {
        if (file == outStem + ".h") return true;
        const std::string part = outStem + "_part";
        if (file.size() <= part.size() + 4 || file.compare(0, part.size(), part) != 0 || !file.ends_with(".cpp")) return false;
        return std::all_of(file.begin() + static_cast<std::ptrdiff_t>(part.size()), file.end() - 4,
                           [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
    });

    std::printf("%s: %zu functions, %zu instructions, %zu block leaders; %zu delegated (%.1f%%); "
                "%zu functions run on into the next (%zu instructions); left to the interpreter: %zu places, "
                "and %zu likely branches when taken; %zu variants from captured code\n",
                elf.name().c_str(), stats.functions, stats.instructions, stats.leaders, stats.delegated,
                stats.instructions ? 100.0 * static_cast<double>(stats.delegated) / static_cast<double>(stats.instructions) : 0.0, stats.tails,
                stats.tailInstructions, stats.leaves, stats.guards, stats.variants);
    for (const Note& n : prog.notes) std::printf("  note: %s\n", n.message.c_str());
    }

    // The code the executable ran outside its own, as the captures hold it:
    // images of their own, with the executable's CRC, which the runtime uses
    // with the executable's (ImageInfo::kind). The first, and one for each
    // further version of code at the same addresses, which the first lists
    // (ImageInfo::layers; ADR 0057).
    if (!a.outside.empty()) {
        Capture captured;
        for (const auto& file : a.captures) captured.add(loadCaptureFile(file));
        captured.normalize();
        std::vector<Note> notes;
        const std::vector<OutsideImage> images = codeOutside(elf, captured, notes);
        std::vector<Program> programs(images.size());
        std::vector<std::string> ids;
        // What names each image after the first, after its id and its file's
        // name: its number, or that of the overlays it holds.
        std::vector<std::string> names;
        size_t overlays = 0;
        for (size_t k = 0; k < images.size(); ++k) {
            names.push_back(k == 0 ? "" : images[k].overlays ? strprintf("_overlay_%zu", ++overlays) : strprintf("_%zu", k + 1));
            ids.push_back(go.id + (images[k].overlays ? "" : "_outside") + names[k]);
            programs[k].elf = &images[k].image;
            if (!images[k].starts.empty()) {
                Options o;
                o.useSymbols = false;
                o.followCode = true;
                o.functionsAtEntries = images[k].overlays;
                o.capture.entries = images[k].starts;
                programs[k] = analyze(images[k].image, o);
            }
        }

        // Apart, as a game's folder asks for it (--outside-apart): an image of
        // kOutsideApartFrom instructions or more in a file for each 64 KB of
        // addresses in which a function begins, so that what a session adds
        // changes the files of its addresses and no other (ADR 0074; a game
        // that loads its code from its data has all of it here: Gran Turismo
        // 3's, 28.7 MB of C++, took 146 s to compile as one file); a smaller
        // one in one file. The first image's files are named after the
        // output, each further version's after it with its number
        // (<stem>_2.cpp, <stem>_2_at00140000.cpp). The files of spans of
        // addresses are in a folder of their own beside the files of the
        // tables, named after the output (<stem>/): an earlier PS2Native, given
        // the game's folder back, compiles the files it finds beside the
        // others and none in it. Not apart, all of them are in the one file.
        const std::filesystem::path dir = a.outside.parent_path();
        const std::string stem = a.outside.stem().string();
        const std::filesystem::path spans = dir / stem;
        if (!dir.empty()) std::filesystem::create_directories(dir);
        std::string together;
        std::set<std::string> writtenOutside = {a.outside.filename().string()};
        std::set<std::string> writtenSpans;
        size_t functions[3] = {}, instructions[3] = {};
        for (size_t k = 0; k < images.size(); ++k) {
            GenerateOptions og;
            og.id = ids[k];
            og.comments = a.comments;
            og.cop2Decide = a.cop2Decide;
            og.cop2FullSync = a.cop2FullSync;
            og.cop2FlagHack = a.cop2FlagHack;
            og.fpuFull = a.fpuFull;
            og.vu0Clamp = a.vu0Clamp;
            og.kind = 2;
            og.name = images[k].image.name();
            og.crc = pcsx2Crc(elf);
            og.together = images[k].overlays;
            if (k == 0) og.layerIds.assign(ids.begin() + 1, ids.end());
            const std::string fileStem = stem + names[k];
            // Compiled while a game waits for it as it plays: in files of a size
            // that none takes long, for the longest is what it waits for.
            if (a.outsideOnly) og.parts = static_cast<unsigned>(std::clamp<size_t>(programs[k].instructionCount / kOutsideOnlyPart, 1, 200));
            else if (a.outsideApart && programs[k].instructionCount >= kOutsideApartFrom) og.addressSpan = kOutsideSpan;
            GenerateStats stats;
            const std::vector<GeneratedFile> files = generateFiles(programs[k], og, &stats);
            const size_t kind = images[k].overlays ? 2 : k ? 1 : 0;
            functions[kind] += stats.functions;
            instructions[kind] += stats.instructions;
            if (a.outsideApart) {
                for (const GeneratedFile& file : files) {
                    const std::string name = fileStem + file.suffix;
                    const bool span = file.suffix.compare(0, 3, "_at") == 0;
                    writeFileIfChanged((span ? spans : dir) / name, file.text);
                    (span ? writtenSpans : writtenOutside).insert(name);
                }
            } else {
                together += files.front().text;
            }
        }
        if (!a.outsideApart) writeFileIfChanged(a.outside, together);

        // The files an earlier compile made that this one did not: of versions
        // and spans of addresses it no longer has, and the parts and headers of
        // an earlier PS2Native.
        removeEarlier(dir, writtenOutside, [&](const std::string& file) {
            return file == stem + ".h" ||
                   (file.compare(0, stem.size() + 1, stem + "_") == 0 && (file.ends_with(".cpp") || file.ends_with(".h")));
        });
        removeEarlier(spans, writtenSpans, [](const std::string& file) { return file.ends_with(".cpp"); });

        std::printf("%s: %zu functions, %zu instructions of the code it ran outside its executable", ids.front().c_str(), functions[0],
                    instructions[0]);
        if (images.size() > 1 + overlays)
            std::printf("; other versions of it at the same addresses: %zu images, %zu functions, %zu instructions",
                        images.size() - 1 - overlays, functions[1], instructions[1]);
        if (overlays)
            std::printf("; the code it loaded, %zu overlays: %zu images, %zu functions, %zu instructions", captured.overlays.size(), overlays,
                        functions[2], instructions[2]);
        std::printf("\n");
        for (const Note& n : notes) std::printf("  note: %s\n", n.message.c_str());
        for (const Program& p : programs)
            for (const Note& n : p.notes) std::printf("  note: %s\n", n.message.c_str());
    }
    return 0;
}

int info(const Args& a) {
    if (a.positional.size() != 1) throw Error("info takes one executable");
    const ElfFile elf = ElfFile::load(a.positional[0]);
    const Program prog = analyze(elf, analysisOptions(a, elf));
    printAnalysis(elf, prog);

    GenerateOptions go;
    go.id = "info";
    GenerateStats stats;
    generate(prog, go, &stats);
    std::printf("  %zu instructions delegated to the core's interpreter functions (%.1f%%)\n", stats.delegated,
                stats.instructions ? 100.0 * static_cast<double>(stats.delegated) / static_cast<double>(stats.instructions) : 0.0);
    std::printf("  %zu instructions work on local variables holding the registers (%.1f%%; with what is compiled twice)\n", stats.onLocals,
                stats.instructions ? 100.0 * static_cast<double>(stats.onLocals) / static_cast<double>(stats.instructions) : 0.0);
    std::printf("  %zu block leaders where the locals go on holding registers (%zu registers in all)\n", stats.labelsHolding,
                stats.registersAtLabels);
    std::vector<std::pair<size_t, r5900::Op>> byCount;
    for (const auto& [op, count] : stats.delegatedByOp) byCount.emplace_back(count, op);
    std::sort(byCount.rbegin(), byCount.rend());
    for (size_t i = 0; i < byCount.size() && i < 12; ++i)
        std::printf("    %6zu %s\n", byCount[i].first, byCount[i].second == r5900::Op::Invalid ? "(unknown)" : r5900::mnemonic(byCount[i].second));
    std::printf("  %zu functions run on into the next (%zu instructions compiled twice)\n", stats.tails, stats.tailInstructions);
    std::printf("  %zu places where the rest of a block is left to the interpreter\n", stats.leaves);
    std::printf("  %zu likely branches left to the interpreter when taken, for what is in their delay slot\n", stats.guards);
    std::printf("  %zu COP2 instructions; of them %zu VU0 instructions and %zu transfers, which compiled code carries out itself where"
                " the runtime says nothing is to be done about VU0 first, and %zu the runtime carries out whole\n",
                stats.cop2, stats.vu0, stats.cop2Moves, stats.cop2 - stats.vu0 - stats.cop2Moves);
    std::printf("  %zu DI compiled in one piece with the instruction after them\n", stats.delayedDisables);
    std::printf("  %zu branches that may close an idle loop\n", stats.idleLoops);
    std::printf("  %zu loops of one block that may reach a fixed point\n", stats.fixedLoops);
    std::printf("  %zu loops of several blocks, or that count, in which the program only waits\n", stats.waitLoops);
    return 0;
}

// What runs reported, put together.
Capture loadCaptures(const Args& a) {
    Capture all;
    for (const auto& file : a.captures) all.add(loadCaptureFile(file));
    all.normalize();
    return all;
}

// The analysis of one of the BIOS's images: its code followed from where it
// is known to be entered (and from `more`), and, with `withCapture`, from
// where runs entered it.
Program analyzeBios(const BiosImage& image, const std::vector<uint32_t>& more, const Capture& capture, bool withCapture) {
    Options o;
    o.useSymbols = false;
    o.followCode = true;
    o.entries = image.entries;
    o.entries.insert(o.entries.end(), more.begin(), more.end());
    if (withCapture) {
        for (uint32_t e : capture.entries)
            if (image.code.isMapped(e)) o.capture.entries.push_back(e);
        for (const Capture::Code& c : capture.code)
            if (image.code.isMapped(c.start)) o.capture.code.push_back(c);
    }
    return analyze(image.code, o);
}

// All of the BIOS's images. The code of one goes into another (the reset
// code into the ROM's cached mirror, and into the kernel and the loader once
// it has copied them): where it leaves one image for another, the other is
// entered, and followed from there too.
std::vector<Program> analyzeBiosImages(const Bios& b, const Capture& capture, bool withCapture) {
    std::vector<std::vector<uint32_t>> more(b.images.size());
    std::vector<Program> progs;
    for (;;) {
        progs.clear();
        for (size_t i = 0; i < b.images.size(); ++i) progs.push_back(analyzeBios(b.images[i], more[i], capture, withCapture));
        bool grew = false;
        for (size_t i = 0; i < b.images.size(); ++i) {
            for (uint32_t exit : progs[i].exits) {
                for (size_t j = 0; j < b.images.size(); ++j) {
                    if (j == i || !b.images[j].code.isMapped(exit)) continue;
                    if (std::find(more[j].begin(), more[j].end(), exit) != more[j].end()) continue;
                    more[j].push_back(exit);
                    grew = true;
                }
            }
        }
        if (!grew) return progs;
    }
}

int bios(const Args& a) {
    if (a.positional.size() != 1) throw Error("bios takes one BIOS image");
    if (a.outDir.empty()) throw Error("bios needs --out-dir <dir>");
    const Bios b = readBios(std::filesystem::path(a.positional[0]));
    const Capture capture = loadCaptures(a);

    std::filesystem::create_directories(a.outDir);
    const std::vector<Program> progs = analyzeBiosImages(b, capture, true);
    for (size_t i = 0; i < b.images.size(); ++i) {
        const BiosImage& image = b.images[i];
        const Program& prog = progs[i];
        GenerateOptions go;
        go.id = image.id;
        go.comments = a.comments;
        go.cop2Decide = a.cop2Decide;
        go.cop2FullSync = a.cop2FullSync;
        go.cop2FlagHack = a.cop2FlagHack;
        go.fpuFull = a.fpuFull;
        go.vu0Clamp = a.vu0Clamp;
        go.kind = 1;
        go.name = b.name + ", " + image.what;
        go.crc = b.crc;
        GenerateStats stats;
        const std::vector<GeneratedFile> files = generateFiles(prog, go, &stats);
        writeFileIfChanged(a.outDir / (image.id + ".cpp"), files.front().text);
        std::printf("%s: %zu functions, %zu instructions, %zu block leaders; %zu delegated; left to the interpreter: %zu places, "
                    "and %zu likely branches when taken\n",
                    image.id.c_str(), stats.functions, stats.instructions, stats.leaders, stats.delegated, stats.leaves, stats.guards);
        for (const Note& n : prog.notes) std::printf("  note: %s\n", n.message.c_str());
    }
    return 0;
}

int biosInfo(const Args& a) {
    if (a.positional.size() != 1) throw Error("bios-info takes one BIOS image");
    const Bios b = readBios(std::filesystem::path(a.positional[0]));
    const Capture capture = loadCaptures(a);

    std::printf("%s: CRC %08X (of the whole ROM)\n", b.name.c_str(), b.crc);
    const std::vector<Program> progs = analyzeBiosImages(b, capture, true);
    const std::vector<Program> alones = analyzeBiosImages(b, capture, false);
    for (size_t i = 0; i < b.images.size(); ++i) {
        const BiosImage& image = b.images[i];
        const Program& prog = progs[i];
        std::printf("  %s: %s\n", image.id.c_str(), image.what.c_str());
        for (const auto& r : prog.ranges) std::printf("    %s at %08X-%08X\n", r.name.c_str(), r.start, r.end);
        std::printf("    %zu functions, %zu instructions, %zu block leaders\n", prog.functions.size(), prog.instructionCount, prog.leaderCount);
        for (const auto& [source, count] : prog.sourceCounts) std::printf("      %6zu from %s\n", count, sourceName(source));

        // How much of what runs entered the analysis finds by itself.
        const Program& alone = alones[i];
        size_t inside = 0, found = 0;
        for (uint32_t e : capture.entries) {
            if (!image.code.isMapped(e)) continue;
            ++inside;
            const Function* f = alone.functionContaining(e);
            if (f && f->isLeader(e)) ++found;
        }
        if (inside) std::printf("    captured entries in it: %zu, of which the analysis finds %zu without being given them\n", inside, found);

        GenerateOptions go;
        go.id = "info";
        go.kind = 1;
        GenerateStats stats;
        generate(prog, go, &stats);
        std::printf("    %zu instructions delegated to the core's interpreter functions; %zu places where the rest of a block is "
                    "left to the interpreter; %zu likely branches left to it when taken\n",
                    stats.delegated, stats.leaves, stats.guards);
        std::vector<std::pair<size_t, r5900::Op>> byCount;
        for (const auto& [op, count] : stats.delegatedByOp) byCount.emplace_back(count, op);
        std::sort(byCount.rbegin(), byCount.rend());
        for (size_t i = 0; i < byCount.size() && i < 8; ++i)
            std::printf("      %6zu %s\n", byCount[i].first, byCount[i].second == r5900::Op::Invalid ? "(unknown)" : r5900::mnemonic(byCount[i].second));
        for (const Note& n : prog.notes) std::printf("    note: %s\n", n.message.c_str());
    }
    return 0;
}

int capture(const Args& a) {
    if (a.out.empty()) throw Error("capture needs --out <file>");
    if (a.positional.empty()) throw Error("capture takes one or more capture files");

    Capture all;
    for (const std::string& file : a.positional) {
        // The output may be named among the inputs before it exists.
        if (!std::filesystem::exists(file) && std::filesystem::path(file) == a.out) continue;
        all.add(loadCaptureFile(file));
    }
    all.normalize();

    if (a.out.has_parent_path()) std::filesystem::create_directories(a.out.parent_path());
    writeFileIfChanged(a.out, writeCapture(all, "What runs of a program reported for the recompiler, put together by ps2n-recomp capture."));
    std::printf("%s: %zu addresses at which a block was interpreted, %zu pieces of code found in memory, %zu blocks run outside the "
                "executable\n",
                a.out.string().c_str(), all.entries.size(), all.code.size(), all.blocks.size());
    return 0;
}

// A disc image of 2048-byte sectors (an .iso); the runtime reads every format
// PCSX2 plays (ps2n-host -disc-extract, -disc-executables).
iso::SectorReader openDiscImage(const std::string& path) {
    iso::SectorReader read = iso::openImage(path);
    if (!read) throw Error("cannot open the disc image " + path);
    return read;
}

int extract(const Args& a) {
    if (a.positional.empty()) throw Error("extract needs a disc image");
    if (a.outDir.empty()) throw Error("extract needs --out-dir <dir>");
    const iso::SectorReader read = openDiscImage(a.positional[0]);
    std::string error;
    std::vector<std::string> names(a.positional.begin() + 1, a.positional.end());
    if (names.empty()) {
        const std::optional<std::string> boot = iso::bootExecutable(read, &error);
        if (!error.empty()) throw Error(error);
        if (!boot) throw Error("the disc names no executable to boot (SYSTEM.CNF's BOOT2)");
        names.push_back(*boot);
    }
    std::filesystem::create_directories(a.outDir);
    for (const std::string& name : names) {
        const std::optional<iso::Entry> entry = iso::find(read, name, &error);
        if (!error.empty()) throw Error(error);
        if (!entry || entry->directory) throw Error("the disc image has no file " + name);
        const std::optional<std::vector<uint8_t>> data = iso::readFile(read, *entry, &error);
        if (!data) throw Error(error);
        const std::filesystem::path to = a.outDir / entry->name;
        writeFileIfChanged(to, std::string_view(reinterpret_cast<const char*>(data->data()), data->size()));
        std::printf("%s %s\n", name.c_str(), to.string().c_str());
    }
    return 0;
}

// The EE's executables on a disc image (iso::executables): "boot <path>" for the
// one SYSTEM.CNF boots, "loads <path>" for each other, which a game made of
// several executables loads itself (docs/adr/0026).
int executables(const Args& a) {
    if (a.positional.size() != 1) throw Error("executables needs a disc image");
    const iso::SectorReader read = openDiscImage(a.positional[0]);
    std::string error;
    const std::optional<std::string> boot = iso::bootExecutable(read, &error);
    if (!error.empty()) throw Error(error);
    const std::optional<std::vector<std::string>> paths = iso::executables(read, &error);
    if (!paths) throw Error(error);
    for (const std::string& path : *paths)
        std::printf("%s %s\n", boot && path == *boot ? "boot" : "loads", path.c_str());
    return 0;
}

int registry(const Args& a) {
    if (a.out.empty()) throw Error("registry needs --out <file.cpp>");
    if (a.out.has_parent_path()) std::filesystem::create_directories(a.out.parent_path());
    writeFileIfChanged(a.out, generateRegistry(a.positional, a.vuIds, a.iopIds));
    return 0;
}

// What runs reported of IOP code, put together: each block once.
IopCapture loadIopCaptures(const std::vector<std::string>& files, const std::filesystem::path& out) {
    IopCapture all;
    for (const std::string& file : files) {
        // The output may be named among the inputs before it exists.
        if (!std::filesystem::exists(file) && std::filesystem::path(file) == out) continue;
        all.add(loadIopCaptureFile(file));
    }
    all.normalize();
    return all;
}

int iopCompile(const Args& a) {
    if (a.out.empty()) throw Error("iop needs --out <file.cpp>");
    const IopCapture capture = loadIopCaptures(a.positional, {});

    IopGenerateOptions go;
    go.id = a.id.empty() ? "iop" : a.id;
    go.comments = a.comments;
    go.parts = a.parts;
    if (go.parts > 1) go.headerName = a.out.stem().string() + ".h";
    IopGenerateStats stats;
    const std::vector<GeneratedFile> files = generateIopFiles(capture, go, &stats);
    if (a.out.has_parent_path()) std::filesystem::create_directories(a.out.parent_path());
    for (const GeneratedFile& file : files) {
        const std::filesystem::path path = file.suffix == ".cpp" ? a.out : a.out.parent_path() / (a.out.stem().string() + file.suffix);
        writeFileIfChanged(path, file.text);
    }
    std::printf("%s: %zu blocks of IOP code, %zu instructions", go.id.c_str(), stats.blocks, stats.instructions);
    if (stats.skipped) std::printf("; %zu blocks left out, which PS2Native's IOP provider does not carry out", stats.skipped);
    std::printf("\n");
    return 0;
}

int iopCapture(const Args& a) {
    if (a.out.empty()) throw Error("iop-capture needs --out <file>");
    if (a.positional.empty()) throw Error("iop-capture takes one or more capture files");
    const IopCapture all = loadIopCaptures(a.positional, a.out);
    if (a.out.has_parent_path()) std::filesystem::create_directories(a.out.parent_path());
    writeFileIfChanged(a.out, writeIopCapture(all, "What runs reported of the I/O processor's code, put together by ps2n-recomp iop-capture."));
    size_t words = 0;
    for (const IopCapture::Block& b : all.blocks) words += b.words.size();
    std::printf("%s: %zu blocks of IOP code, %zu instructions\n", a.out.string().c_str(), all.blocks.size(), words);
    return 0;
}

// What runs reported of micro code, put together: each plan once.
VuCapture loadVuCaptures(const std::vector<std::string>& files, const std::filesystem::path& out) {
    VuCapture all;
    for (const std::string& file : files) {
        // The output may be named among the inputs before it exists.
        if (!std::filesystem::exists(file) && std::filesystem::path(file) == out) continue;
        all.add(loadVuCaptureFile(file));
    }
    all.normalize();
    return all;
}

int vuCompile(const Args& a) {
    if (a.out.empty()) throw Error("vu needs --out <file.cpp>");
    const VuCapture capture = loadVuCaptures(a.positional, {});

    VuGenerateOptions go;
    go.id = a.id.empty() ? "vu" : a.id;
    go.comments = a.comments;
    go.parts = a.parts;
    if (go.parts > 1) go.headerName = a.out.stem().string() + ".h";
    VuGenerateStats stats;
    const std::vector<GeneratedFile> files = generateVuFiles(capture, go, &stats);
    if (a.out.has_parent_path()) std::filesystem::create_directories(a.out.parent_path());
    for (const GeneratedFile& file : files) {
        const std::filesystem::path path = file.suffix == ".cpp" ? a.out : a.out.parent_path() / (a.out.stem().string() + file.suffix);
        writeFileIfChanged(path, file.text);
    }
    std::printf("%s: %zu blocks of VU0's micro code and %zu of VU1's, %zu steps\n", go.id.c_str(), stats.blocks[0], stats.blocks[1],
                stats.steps);
    return 0;
}

int vuCapture(const Args& a) {
    if (a.out.empty()) throw Error("vu-capture needs --out <file>");
    if (a.positional.empty()) throw Error("vu-capture takes one or more capture files");
    const VuCapture all = loadVuCaptures(a.positional, a.out);
    if (a.out.has_parent_path()) std::filesystem::create_directories(a.out.parent_path());
    writeFileIfChanged(a.out, writeVuCapture(all, "What runs reported of the vector units' micro code, put together by ps2n-recomp vu-capture."));
    size_t count[2] = {0, 0};
    for (const VuCapture::Block& b : all.blocks) ++count[b.vu ? 1 : 0];
    std::printf("%s: %zu blocks of VU0's micro code and %zu of VU1's\n", a.out.string().c_str(), count[0], count[1]);
    return 0;
}

int assemble(const Args& a) {
    if (a.positional.size() != 1) throw Error("assemble takes one source file");
    if (a.out.empty()) throw Error("assemble needs --out <file.elf>");
    const std::filesystem::path path = a.positional[0];
    AsmOptions options;
    if (a.base) options.textBase = *a.base;
    Assembler as(options);
    as.assemble(readTextFile(path), path.string());
    const std::vector<uint8_t> elf = as.buildElf();
    if (a.out.has_parent_path()) std::filesystem::create_directories(a.out.parent_path());
    writeFileIfChanged(a.out, std::string_view(reinterpret_cast<const char*>(elf.data()), elf.size()));
    return 0;
}

int disasm(const Args& a) {
    if (a.positional.size() != 1) throw Error("disasm takes one file");
    if (!a.at) throw Error("disasm needs --at <address>");

    // The word at an address, from an executable's loaded image or from a raw
    // image that begins at --base.
    std::vector<uint8_t> raw;
    std::optional<ElfFile> elf;
    if (a.base) raw = readFile(a.positional[0]);
    else elf = ElfFile::load(a.positional[0]);
    const auto word = [&](uint32_t address, uint32_t& out) {
        if (elf) return elf->read32(address, out);
        const uint32_t offset = address - *a.base;
        if (address < *a.base || static_cast<size_t>(offset) + 4 > raw.size()) return false;
        out = static_cast<uint32_t>(raw[offset]) | static_cast<uint32_t>(raw[offset + 1]) << 8 | static_cast<uint32_t>(raw[offset + 2]) << 16 |
              static_cast<uint32_t>(raw[offset + 3]) << 24;
        return true;
    };

    for (unsigned i = 0; i < a.count; ++i) {
        const uint32_t address = *a.at + i * 4;
        uint32_t w = 0;
        if (!word(address, w)) {
            std::printf("%08X  (not in the file)\n", address);
            break;
        }
        const r5900::Insn in(w, address);
        std::printf("%08X  %08X  %3u  %s\n", address, w, static_cast<unsigned>(r5900::cycles(in.op)), r5900::disassemble(in).c_str());
    }
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2 || std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h" || std::string(argv[1]) == "help") {
            usage();
            return argc < 2 ? 2 : 0;
        }
        const Args a = parse(argc, argv);
        if (a.command == "compile") return compile(a);
        if (a.command == "info") return info(a);
        if (a.command == "bios") return bios(a);
        if (a.command == "bios-info") return biosInfo(a);
        if (a.command == "capture") return capture(a);
        if (a.command == "registry") return registry(a);
        if (a.command == "extract") return extract(a);
        if (a.command == "executables") return executables(a);
        if (a.command == "vu") return vuCompile(a);
        if (a.command == "vu-capture") return vuCapture(a);
        if (a.command == "iop") return iopCompile(a);
        if (a.command == "iop-capture") return iopCapture(a);
        if (a.command == "assemble") return assemble(a);
        if (a.command == "disasm") return disasm(a);
        throw Error("unknown command '" + a.command + "'");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "ps2n-recomp: %s\n", e.what());
        return 1;
    }
}
