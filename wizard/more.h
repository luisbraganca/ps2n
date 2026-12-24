// SPDX-License-Identifier: GPL-3.0-or-later
//
// ps2n-remake --more: what a game met for the first time while it was played,
// compiled alone and out of its way (docs/adr/0102; host/compile_beside.h).

#pragma once

namespace ps2n::wizard
{
	/// ps2n-remake --more <the game's folder> <a folder of its own> [--processors
	/// <n>,<n>...]: compiles what is written down in <a folder of its own>/record
	/// (capture.toml, vu-capture.toml, iop-capture.toml, those that are there)
	/// with the game's folder's toolchain, as its code is compiled, into modules
	/// of their own in that folder: first the micro code and the IOP's code
	/// (ps2n-more-first), little of it and soon there, then the EE's
	/// (ps2n-more-ee). At the lowest priority, on the processors named, as many
	/// files at once. Nothing else of the game's folder is written: neither its
	/// captures nor its modules know of it. On its output, a line for each module
	/// as soon as it is linked, or one where it fails:
	///   ready <module>
	///   failed <why>
	/// It ends with 0, every module it said being there, or 1.
	int RunMore(int argc, char* argv[]);
} // namespace ps2n::wizard
