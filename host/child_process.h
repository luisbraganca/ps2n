// SPDX-License-Identifier: GPL-3.0-or-later
//
// A program the runtime starts and watches while the machine is held: a game's
// folder compiling at the menu (ps2n-remake --paused; docs/adr/0082). It has no
// window and no console; what it writes on its output is read a line at a time,
// without waiting; stopped, it goes with everything it started (on Windows a job
// object, elsewhere a process group of its own). On Windows an unhandled
// exception in any of them ends that program without Windows' error box.

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ps2n::host
{
	class ChildProcess
	{
	public:
		ChildProcess();
		~ChildProcess(); // stops it, and what it started, if it still runs
		ChildProcess(const ChildProcess&) = delete;
		ChildProcess& operator=(const ChildProcess&) = delete;

		/// Starts `program` with `arguments`, in the folder `directory`. False,
		/// with why, when it could not be started.
		bool Start(const std::string& program, const std::vector<std::string>& arguments, const std::string& directory, std::string* why);

		/// The whole lines it has written on its output since the last call,
		/// without their line ends. Never waits.
		std::vector<std::string> ReadLines();

		/// Whether it still runs. Once it has ended, what it ended with
		/// (ExitCode) and the last of its lines, which ReadLines() still gives.
		bool Running();
		int ExitCode() const;

		/// Stops it at once, with everything it started, and waits for it.
		void Kill();

	private:
		struct Impl;
		std::unique_ptr<Impl> m;
	};
} // namespace ps2n::host
