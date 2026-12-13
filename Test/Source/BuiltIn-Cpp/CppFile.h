#ifndef VCZH_PARSER2_BUILTIN_CPP_FILE
#define VCZH_PARSER2_BUILTIN_CPP_FILE

#include "Generated/CppParser.h"

namespace cpp_parser
{
	inline vl::WString CommentDirectives(Parser& parser, vl::collections::List<vl::WString>& lines)
	{
		auto joinLines = [&]()
		{
			return vl::stream::GenerateToStream([&](vl::stream::StreamWriter& writer)
			{
				for (auto&& line : lines) writer.WriteLine(line);
			});
		};

		// Only a real hash token can introduce a directive. Raw strings may span rows.
		auto source = joinLines();
		auto tokens = parser.Lexer().Parse(source);
		for (auto&& token : tokens)
		{
			if (token.token != (vl::vint)CppTokens::SHARP) continue;
			auto&& line = lines[token.rowStart];
			vl::vint i = 0;
			while (i < line.Length() && (line[i] == L' ' || line[i] == L'\t')) i++;
			if (i == token.columnStart) line = L"//" + line;
		}
		return joinLines();
	}

	inline vl::WString PreprocessCppFile(Parser& parser, vl::collections::List<vl::WString>& lines)
	{
		auto spliceAt = [](const vl::WString& line) -> vl::vint
		{
			auto end = line.Length();
			while (end > 0)
			{
				auto c = line[end - 1];
				if (c != L' ' && c != L'\t' && c != L'\v' && c != L'\f') break;
				end--;
			}
			return end > 0 && line[end - 1] == L'\\' ? end - 1 : -1;
		};

		// A continuation always needs a following physical row.
		auto last = lines.Count() - 2;
		while (last >= 0 && spliceAt(lines[last]) == -1) last--;
		if (last < 0) return CommentDirectives(parser, lines);

		vl::regex::RegexProc proc;
		proc.colorizeProc = [](void*, vl::vint, vl::vint, vl::vint) {};
		auto scanner = parser.Lexer().Colorize(proc);
		vl::vint first = 0;
		for (vl::vint row = 0; row <= last + 1; row++)
		{
			auto&& line = lines[row];
			auto cut = row <= last ? spliceAt(line) : -1;
			if (cut != -1)
			{
				scanner.Colorize(line.Buffer(), cut);
				// Look one character ahead to settle an opener ending just before the slash.
				auto probe = scanner;
				probe.Pass(L'\\');
				auto search = probe.GetInternalState().delimiterSearch;
				if (!search || search.Value().tokenId != (vl::vint)CppTokens::RAWSTRING)
				{
					line = line.Left(cut);
					continue;
				}
				scanner.Colorize(line.Buffer() + cut, line.Length() - cut);
			}
			else
			{
				scanner.Colorize(line.Buffer(), line.Length());
			}
			scanner.Pass(L'\n');

			if (first < row)
			{
				lines[first] = vl::stream::GenerateToStream([&](vl::stream::StreamWriter& writer)
				{
					for (auto i = first; i <= row; i++) writer.WriteString(lines[i]);
				});
				for (auto i = first + 1; i <= row; i++) lines[i] = vl::WString();
			}
			first = row + 1;
		}
		return CommentDirectives(parser, lines);
	}

	inline vl::Ptr<CppFile> ParseCppFile(Parser& parser, const vl::WString& input)
	{
		vl::collections::List<vl::regex::RegexToken> tokens;
		bool invalid = false;
		auto handler = parser.OnError.Add([&](vl::glr::ErrorArgs&) { invalid = true; });
		parser.Tokenize(input, tokens);
		parser.OnError.Remove(handler);
		if (invalid) return nullptr;
		if (tokens.Count() == 0) return vl::Ptr(new CppFile);
		return parser.Parse_File(tokens);
	}
}

#endif
