// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a game is played with by default, over PCSX2's own settings, and its
// patch file: one definition for the runtime (ps2n-host) and for the wizard,
// whose settings pages show these defaults and write a game's own settings
// over them (docs/adr/0032), so that a default accepted in the wizard is the
// one the game is played with.

#pragma once

#include "common/Pcsx2Types.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class SettingsInterface;

namespace ps2n::game
{
	// PCSX2's defaults (VMManager::SetDefaultSettings), and over them the
	// window's (ADR 0025): PCSX2's Vulkan renderer, three times the console's
	// resolution, the game's widescreen patch with its films kept at 4:3; none
	// of what the core draws over the picture (ADR 0012); none of PCSX2's
	// hotkeys, which open its own interface and save states.
	void SetDefaults(SettingsInterface& si);

	// What PS2Native carries out in PCSX2's place (the EE, its FPU, the vector
	// units, the IOP, and the time they count) and what the runtime decides
	// itself (the patches it applies, the clock, save states): fixed as PCSX2
	// has them, which the game's code was checked against (docs/adr/0032,
	// decision 2). The wizard keeps them out of a game's own settings file; the
	// runtime refuses to play with a file that sets one (step P4.8). Whole
	// sections, then single keys. The EE's cycle rate is not among them: it is
	// checked at every rate (G17). Nor is PCSX2's VU thread
	// (EmuCore/Speedhacks/vuThread), the user's to switch as in PCSX2:
	// PS2Native's VU provider carries VU1 out on it as PCSX2's VU recompiler
	// does (docs/adr/0051). Nor are others of PCSX2's settings that PS2Native
	// follows and that were checked against PCSX2 at their other values
	// (docs/adr/0069): five speed hacks, INTC spin detection (IntcStat), wait
	// loop detection (WaitLoop), EE cycle skipping (EECycleSkip), Instant VU1
	// (vu1Instant) and the mVU flag hack (vuFlagHack), which a game's own
	// compile decides its code with as the game is played; and, in sections
	// fixed otherwise (kChangeableKeys), fast memory access, the game fixes that
	// PCSX2's core carries out itself, the rounding modes, the VUs' clamping
	// modes, the EE FPU's Normal and Full, and the game fixes of the VUs, the FPU
	// and the EE's translation but the Goemon TLB fix.
	inline constexpr const char* kFixedSections[] = {"EmuCore/CPU", "EmuCore/CPU/Recompiler", "EmuCore/Gamefixes"};
	inline constexpr std::pair<const char*, const char*> kFixedKeys[] = {
		{"EmuCore", "EnablePatches"}, {"EmuCore", "EnablePINE"}, {"EmuCore", "EnableGameFixes"},
		{"EmuCore", "SaveStateOnShutdown"}, {"EmuCore", "BackupSavestate"}, {"EmuCore", "ManuallySetRealTimeClock"},
		{"EmuCore", "UseSystemLocaleFormat"}, {"EmuCore", "RtcYear"}, {"EmuCore", "RtcMonth"}, {"EmuCore", "RtcDay"},
		{"EmuCore", "RtcHour"}, {"EmuCore", "RtcMinute"}, {"EmuCore", "RtcSecond"}};

	// The keys of the fixed sections that are not fixed (docs/adr/0069): PCSX2's
	// fast memory access, which PS2Native's EE follows, faults and all; the game
	// fixes that live in PCSX2's core (its events, DMA, GIF, VIF and GS), where
	// PS2Native's providers have nothing of their own; the rounding modes of the
	// EE's FPU, of its division and of the VUs, and the VUs' clamping modes,
	// which PS2Native's semantics read as they run; the game fixes of the VUs
	// and the FPU that PS2Native's semantics carry out as PCSX2's recompilers
	// do; the full VU0 sync, which a game's own compile follows from its
	// settings as from PCSX2's GameDB, and the MPEG skip, both of PCSX2's EE
	// recompiler, which PS2Native's record of blocks follows. The three keys of
	// the EE FPU's clamping mode are not among them, being fixed in part
	// (below), nor is the Goemon TLB fix, which PS2Native does not carry out.
	inline constexpr std::pair<const char*, const char*> kChangeableKeys[] = {{"EmuCore/CPU/Recompiler", "EnableFastmem"},
		{"EmuCore/Gamefixes", "EETimingHack"}, {"EmuCore/Gamefixes", "InstantDMAHack"}, {"EmuCore/Gamefixes", "DMABusyHack"},
		{"EmuCore/Gamefixes", "GIFFIFOHack"}, {"EmuCore/Gamefixes", "VIFFIFOHack"}, {"EmuCore/Gamefixes", "VIF1StallHack"},
		{"EmuCore/Gamefixes", "OPHFlagHack"}, {"EmuCore/Gamefixes", "SoftwareRendererFMVHack"},
		{"EmuCore/Gamefixes", "BlitInternalFPSHack"}, {"EmuCore/CPU", "FPU.Roundmode"}, {"EmuCore/CPU", "FPUDiv.Roundmode"},
		{"EmuCore/CPU", "VU0.Roundmode"}, {"EmuCore/CPU", "VU1.Roundmode"}, {"EmuCore/CPU/Recompiler", "vu0Overflow"},
		{"EmuCore/CPU/Recompiler", "vu0ExtraOverflow"}, {"EmuCore/CPU/Recompiler", "vu0SignOverflow"},
		{"EmuCore/CPU/Recompiler", "vu1Overflow"}, {"EmuCore/CPU/Recompiler", "vu1ExtraOverflow"},
		{"EmuCore/CPU/Recompiler", "vu1SignOverflow"}, {"EmuCore/Gamefixes", "FpuMulHack"}, {"EmuCore/Gamefixes", "VuAddSubHack"},
		{"EmuCore/Gamefixes", "IbitHack"}, {"EmuCore/Gamefixes", "VUOverflowHack"}, {"EmuCore/Gamefixes", "VUSyncHack"},
		{"EmuCore/Gamefixes", "XgKickHack"}, {"EmuCore/Gamefixes", "FullVU0SyncHack"}, {"EmuCore/Gamefixes", "SkipMPEGHack"}};
	bool IsChangeableKey(std::string_view section, std::string_view key);

	// The EE FPU's clamping mode, which is three keys of PCSX2's together. Of its
	// modes, by PCSX2's numbers, PS2Native follows Normal (1), its default, and
	// Full (3), which a game's own compile makes its code for as the game is
	// played. Not None (0) and Extra + Preserve Sign (2): what PCSX2's
	// recompiler computes there depends on which of the FPU's registers its
	// allocator holds in host registers, which PS2Native does not follow. Where
	// PCSX2's GameDB gives a game one of those it is played so all the same.
	inline constexpr const char* kFpuClampSection = "EmuCore/CPU/Recompiler";
	inline constexpr const char* kFpuClampKeys[] = {"fpuOverflow", "fpuExtraOverflow", "fpuFullMode"};
	inline constexpr u32 kFpuClampNormal = 1, kFpuClampFull = 3;
	inline constexpr bool FollowsFpuClampMode(u32 mode) { return mode == kFpuClampNormal || mode == kFpuClampFull; }
	// The mode a game's own settings file gives it, over PCSX2's defaults: the
	// highest of the three keys that is set, as PCSX2 reads them
	// (GetEEClampMode). Nothing in it makes the three agree (it calls
	// RecompilerOptions::ApplySanityCheck nowhere), and whether the mode is Full
	// its recompiler asks Full's key alone.
	u32 FpuClampMode(const SettingsInterface& si);

	// Whether a game's own settings file sets `key` to what it may: the key is
	// changeable, or one of the FPU's clamping mode, which the file has at a
	// mode PS2Native follows.
	bool MaySet(const SettingsInterface& si, std::string_view section, std::string_view key);

	// The fixed settings a game's own settings file sets, "section/key" each.
	std::vector<std::string> FixedSettingsIn(const SettingsInterface& si);

	// A game's patch file, as PCSX2's archive of them has it (ADR 0025).
	struct PatchFile
	{
		std::string name; // <serial>_<crc>.pnach, or <crc>.pnach
		std::string text;
		std::vector<std::string> groups; // the groups' names, in the file's order
		std::map<std::string, std::string> group_lines; // each group's lines, its note among them
	};

	// The game's patch file in PCSX2's archive (patches.zip). Without one,
	// nothing, and *error says why when it is not that the archive has none.
	std::optional<PatchFile> ReadPatchFile(const std::string& archive, std::string_view serial, u32 crc, std::string* error);

	// A patch file read from elsewhere (a game's folder), split into its groups.
	PatchFile ParsePatchFile(std::string name, std::string text);

	// PCSX2's own name for a game's widescreen group, which its setting
	// EnableWideScreenPatches applies.
	inline constexpr const char* kWidescreenGroup = "Widescreen 16:9";

	// The frame-rate group: the one group whose name says FPS. Where several
	// do, they are choices, not one patch ("60 FPS" beside "50 FPS", "Onscreen
	// FPS Display"), and none is; *fps_groups gets them all.
	std::optional<std::string> FrameRateGroup(const PatchFile& file, std::vector<std::string>* fps_groups = nullptr);

	// The EE overclock a group of a patch file asks for in its note, as
	// PCSX2's archive words it ("Might need EE Overclock (130%).", "Might need
	// EE overclock at 180%.", "set \"EE Cyclerate\" to 2"; ADR 0025): PCSX2's
	// EE cycle rate setting, 1 to 3 for 130%, 180% and 300%, or 0 where the
	// note asks for none. A note that names no figure asks for the mildest,
	// 130%; one that names two ("130-180%"), for the first.
	int OverclockAsked(std::string_view lines);
} // namespace ps2n::game
