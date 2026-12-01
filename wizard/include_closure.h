// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a file of C++ includes, itself or through what it includes: for a game's
// folder to tell which of its objects a header is part of, and so compile only
// those again when that header is another (docs/adr/0072; wizard/toolchain.cpp).
//
// It reads the #include lines and nothing else of the language. Every branch of
// an #if counts as taken, and so does a line inside a comment: what a file may
// include is what counts, and one file too many means one compile too many,
// where one too few would leave an object of another header. An #include whose
// name is not written there (a macro) cannot be followed, nor is an #embed or
// an #import, which no header here has: Closure says so, and the caller takes
// every header for included.
//
// The rule alone, without Qt and without the toolchain, for a unit test to hold
// it (tests/unit/wizard_tests.cpp).

#pragma once

#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ps2n::wizard
{
	/// The names `text`'s #include lines give, "a/b.h" and <a/b.h> alike, in the
	/// order they come; an empty name for one that gives none (a macro), and for
	/// an #embed or an #import, which read a file too. `head`:
	/// only those before the first line of code, which is where ps2n-recomp
	/// writes all of them, in files of many megabytes.
	inline std::vector<std::string> IncludesIn(std::string_view text, bool head)
	{
		std::vector<std::string> names;
		size_t at = 0;
		while (at < text.size())
		{
			const size_t end = text.find('\n', at);
			std::string_view line = text.substr(at, end == std::string_view::npos ? std::string_view::npos : end - at);
			at = end == std::string_view::npos ? text.size() : end + 1;
			constexpr const char* kBlanks = " \t\r\f\v";
			size_t first = line.find_first_not_of(kBlanks);
			if (first == std::string_view::npos)
				continue;
			// (A directive may come after a comment that ends on its line.)
			if (line[first] != '#')
			{
				if (const size_t ends = line.rfind("*/"); ends != std::string_view::npos)
				{
					if (const size_t after = line.find_first_not_of(kBlanks, ends + 2); after != std::string_view::npos && line[after] == '#')
						first = after;
				}
			}
			line.remove_prefix(first);
			if (line.front() != '#')
			{
				// A comment, or the first line of code.
				if (head && line.substr(0, 2) != "//")
					break;
				continue;
			}
			line.remove_prefix(1);
			const size_t word = line.find_first_not_of(" \t");
			if (word == std::string_view::npos)
				continue;
			line.remove_prefix(word);
			if (line.substr(0, 5) == "embed" || line.substr(0, 6) == "import")
			{
				names.emplace_back();
				continue;
			}
			if (line.substr(0, 7) != "include")
				continue;
			line.remove_prefix(7);
			const size_t open = line.find_first_not_of(" \t");
			if (open == std::string_view::npos)
				continue;
			// (#include_next would be a name "_next": a macro, for this.)
			const char opens = line[open];
			const char closes = opens == '"' ? '"' : opens == '<' ? '>' : '\0';
			const size_t close = closes ? line.find(closes, open + 1) : std::string_view::npos;
			if (close == std::string_view::npos)
				names.emplace_back();
			else
				names.emplace_back(line.substr(open + 1, close - open - 1));
		}
		return names;
	}

	/// What files include, each by the name it is found by.
	struct Included
	{
		/// Every file of those, and whether there is such a file: one that is not
		/// there is a file of the compiler's own, or of a branch not taken here.
		std::map<std::string, bool> files;
		/// An #include that names no file (a macro) was among them: what is
		/// included is more than `files` says.
		bool unknown = false;
	};

	/// What the files `names` name, and everything they include, are. `find`
	/// gives the name a file that includes `name` finds (a file beside it, or
	/// one of the include folder's), and `text` its text: nothing where there is
	/// no such file.
	inline Included Closure(const std::vector<std::string>& names,
		const std::function<std::optional<std::string>(const std::string& from, const std::string& name)>& find,
		const std::function<std::optional<std::string>(const std::string& name)>& text)
	{
		Included result;
		std::deque<std::string> todo;
		const auto add = [&](const std::string& from, const std::string& name) {
			if (name.empty())
			{
				result.unknown = true;
				return;
			}
			const std::optional<std::string> found = find(from, name);
			const std::string& file = found ? *found : name;
			if (result.files.emplace(file, found.has_value()).second && found)
				todo.push_back(file);
		};
		for (const std::string& name : names)
			add(std::string(), name);
		while (!todo.empty())
		{
			const std::string file = std::move(todo.front());
			todo.pop_front();
			const std::optional<std::string> body = text(file);
			if (!body)
			{
				// Found, and then not read: nothing is known of it.
				result.unknown = true;
				continue;
			}
			for (const std::string& name : IncludesIn(*body, false))
				add(file, name);
		}
		return result;
	}
} // namespace ps2n::wizard
