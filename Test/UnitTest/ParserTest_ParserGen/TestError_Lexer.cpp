#include "TestError.h"

namespace TestError_Lexer_TestObjects
{
	struct ExpectedLexerError
	{
		ParserErrorType		type;
		const wchar_t*		name;
		vint				row;
		vint				column;
	};

	void ExpectLexerErrors(const WString& code, std::initializer_list<ExpectedLexerError> expected)
	{
		ParserSymbolManager global;
		LexerSymbolManager lexerManager(global);
		CompileLexer(lexerManager, code);
		TEST_ASSERT(global.Errors().Count() == (vint)expected.size());
		vint index = 0;
		for (auto item : expected)
		{
			auto&& error = global.Errors()[index++];
			TEST_ASSERT(error.type == item.type);
			TEST_ASSERT(error.arg1 == item.name);
			TEST_ASSERT(error.location.type == ParserDefFileType::Lexer);
			TEST_ASSERT(error.location.codeRange.start.row == item.row);
			TEST_ASSERT(error.location.codeRange.start.column == item.column);
			TEST_ASSERT(error.location.codeRange.end == error.location.codeRange.start);
		}
	}

	void ExpectError(const WString& lexerCode , ParserErrorWithoutLocation expectedError)
	{
		ParserSymbolManager global;
		LexerSymbolManager lexerManager(global);
		CompileLexer(lexerManager, lexerCode);
		AssertError(global, expectedError);
	}
}
using namespace TestError_Lexer_TestObjects;

TEST_FILE
{
	TEST_CASE(L"Extended token order follows the opener")
	{
		ParserSymbolManager global;
		LexerSymbolManager lexerManager(global);
		CompileLexer(lexerManager, L"end LAST:x\n$HEAD:a\nbegin FIRST:{$HEAD}\nMIDDLE:/w\nbegin LAST:b\nend FIRST:y");
		TEST_ASSERT(global.Errors().Count() == 0);
		TEST_ASSERT(lexerManager.TokenOrder().Count() == 3);
		TEST_ASSERT(lexerManager.TokenOrder()[0] == L"FIRST");
		TEST_ASSERT(lexerManager.TokenOrder()[1] == L"MIDDLE");
		TEST_ASSERT(lexerManager.TokenOrder()[2] == L"LAST");
		TEST_ASSERT(lexerManager.TokensByDisplayText().Count() == 0);
		TEST_ASSERT(lexerManager.Tokens()[L"FIRST"]->regex == L"a");
		regex::RegexLexer lexer(lexerManager.TokenDefinitions());
		List<regex::RegexToken> tokens;
		lexer.Parse(WString::Unmanaged(L"azyb")).ReadToEnd(tokens);
		TEST_ASSERT(tokens.Count() == 2);
		TEST_ASSERT(tokens[0].token == 0 && tokens[0].length == 3);
		TEST_ASSERT(tokens[1].token == 1 && tokens[1].length == 1);
	});

	TEST_CASE(L"Required begin and end declarations")
	{
		using E = ParserErrorType;
		ExpectLexerErrors(L"\nbegin T:a", { { E::MissingTokenEnd,L"T",1,0 } });
		ExpectLexerErrors(L"\ndiscard end T:z", { { E::MissingTokenBegin,L"T",1,0 } });
		ExpectLexerErrors(L"begin T:a\ndiscard end T:z", { { E::MissingTokenEnd,L"T",0,0 }, { E::MissingTokenBegin,L"T",1,0 } });
		ExpectLexerErrors(L"end T:z\ndiscard begin T:a", { { E::MissingTokenBegin,L"T",0,0 }, { E::MissingTokenEnd,L"T",1,0 } });
	});

	TEST_CASE(L"Duplicate extended token declarations")
	{
		using E = ParserErrorType;
		for (auto modifier : { L"", L"discard " })
		{
			WString prefix = WString::Unmanaged(modifier);
			auto begin = prefix + L"begin T:a\n";
			auto end = prefix + L"end T:z\n";
			ExpectLexerErrors(begin + begin + end, { { E::DuplicatedToken,L"T",1,0 } });
			ExpectLexerErrors(end + end + begin, { { E::DuplicatedToken,L"T",1,0 } });
			for (auto ordinary : { L"T:t\n", L"discard T:t\n" })
			{
				auto token = WString::Unmanaged(ordinary);
				ExpectLexerErrors(token + begin + end, { { E::DuplicatedToken,L"T",1,0 } });
				ExpectLexerErrors(token + end + begin, { { E::DuplicatedToken,L"T",1,0 } });
				ExpectLexerErrors(begin + end + token, { { E::DuplicatedToken,L"T",2,0 } });
				ExpectLexerErrors(end + token + begin, { { E::DuplicatedToken,L"T",1,0 } });
			}
		}
		ExpectLexerErrors(L"begin T:a\nend T:z\ndiscard end T:x\ndiscard begin T:b", { { E::DuplicatedToken,L"T",2,0 } });
	});

	TEST_CASE(L"Extended token expression diagnostics point to the failing declaration")
	{
		using E = ParserErrorType;
		ExpectLexerErrors(L"end STRING:x\n\nbegin STRING:/q", { { E::InvalidTokenRegex,L"STRING",2,14 } });
		ExpectLexerErrors(L"$HEAD:a\nbegin STRING:{$HEAD}/q\nend STRING:x", { { E::InvalidTokenRegex,L"STRING",1,21 } });
		ExpectLexerErrors(L"$BAD:/q\nend STRING:x\nbegin STRING:a{$BAD}", { { E::InvalidTokenRegex,L"STRING",2,14 } });
		ExpectLexerErrors(L"begin STRING:a\n\nend STRING:/q", { { E::InvalidTokenReplacer,L"STRING",2,12 } });
		ExpectLexerErrors(L"end STRING:/)(<$*>)\"\n\nbegin STRING:a", { { E::InvalidTokenReplacer,L"STRING",0,11 } });
		ExpectLexerErrors(L"begin STRING:^a\nend STRING:x", { { E::TokenRegexNotPure,L"STRING",0,13 } });
		ExpectLexerErrors(L"begin STRING:a\nend STRING:", { { E::InvalidTokenReplacer,L"STRING",1,11 } });
	});

	TEST_CASE(L"Ending source retains spaces and may format to empty")
	{
		ParserSymbolManager global;
		LexerSymbolManager lexerManager(global);
		CompileLexer(lexerManager, L"begin:b\nend:e\nbegin SPACED:x\nend SPACED: z \nbegin EMPTY:y\nend EMPTY:(<$0>)");
		TEST_ASSERT(global.Errors().Count() == 0);
		TEST_ASSERT(lexerManager.Tokens()[L"begin"]->displayText == L"b");
		TEST_ASSERT(lexerManager.Tokens()[L"end"]->displayText == L"e");
		TEST_ASSERT(lexerManager.Tokens()[L"SPACED"]->replacer == L" z ");
		regex::RegexLexer lexer(lexerManager.TokenDefinitions());
		List<regex::RegexToken> tokens;
		lexer.Parse(WString::Unmanaged(L"xz z y")).ReadToEnd(tokens);
		TEST_ASSERT(tokens.Count() == 2);
		TEST_ASSERT(tokens[0].token == 2 && tokens[0].length == 5);
		TEST_ASSERT(tokens[1].token == 3 && tokens[1].length == 1);
	});

	TEST_CASE(L"InvalidTokenDefinition 1")
	{
		const wchar_t* input =
LR"LEXER(
discard
)LEXER";
		ExpectError(input, { ParserErrorType::InvalidTokenDefinition,L"discard" });
	});

	TEST_CASE(L"InvalidTokenDefinition 2")
	{
		const wchar_t* input =
LR"LEXER(
ID
)LEXER";
		ExpectError(input, { ParserErrorType::InvalidTokenDefinition,L"ID" });
	});

	TEST_CASE(L"InvalidTokenDefinition 3")
	{
		const wchar_t* input =
LR"LEXER(
ID/w+
)LEXER";
		ExpectError(input, { ParserErrorType::InvalidTokenDefinition,L"ID/w+" });
	});

	TEST_CASE(L"DuplicatedToken")
	{
		const wchar_t* input =
LR"LEXER(
ID:/w+
ID:/w+
)LEXER";
		ExpectError(input, { ParserErrorType::DuplicatedToken,L"ID" });
	});

	TEST_CASE(L"DuplicatedTokenByDisplayText")
	{
		const wchar_t* input =
LR"LEXER(
ID1:I[D]
ID2:[I]D
)LEXER";
		ExpectError(input, { ParserErrorType::DuplicatedTokenByDisplayText,L"ID2" });
	});

	TEST_CASE(L"InvalidTokenRegex")
	{
		const wchar_t* input =
LR"LEXER(
ID:/
)LEXER";
		ExpectError(input, { ParserErrorType::InvalidTokenRegex,L"ID",L"Regular expression syntax error: Illegal character escaping. : 1 : /" });
	});

	TEST_CASE(L"TokenRegexNotPure")
	{
		const wchar_t* input =
LR"LEXER(
ID:(<capture>something)
)LEXER";
		ExpectError(input, { ParserErrorType::TokenRegexNotPure,L"ID" });
	});

	TEST_CASE(L"DuplicatedTokenFragment")
	{
		const wchar_t* input =
LR"LEXER(
$ID:/w+
$ID:/w+
)LEXER";
		ExpectError(input, { ParserErrorType::DuplicatedTokenFragment,L"$ID" });
	});

	TEST_CASE(L"TokenFragmentNotExists")
	{
		const wchar_t* input =
LR"LEXER(
ID:\d{$Unexisting}\d
)LEXER";
		ExpectError(input, { ParserErrorType::TokenFragmentNotExists,L"$Unexisting" });
	});
}
