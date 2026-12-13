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
