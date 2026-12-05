#include "TestError.h"

namespace TestError_CalculatorAstAndLexer
{
	extern const wchar_t* astCode;
	extern const wchar_t* additionalAstCode;
	extern const wchar_t* lexerCode;
}
using namespace TestError_CalculatorAstAndLexer;

TEST_FILE
{
	TypeParser typeParser;
	RuleParser ruleParser;

	TEST_CASE(L"RuleNameConflictedWithToken")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
SPACE ::= NUM:value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::RuleNameConflictedWithToken,L"SPACE" }
			);
	});

	TEST_CASE(L"TypeNotUniqueInRule 1")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 : NotUnique ::= NUM:value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			additionalAstCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::TypeNotUniqueInRule,L"Exp0",L"NotUnique" }
		);
	});

	TEST_CASE(L"TypeNotUniqueInRule 2")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= NUM:value as NotUnique;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			additionalAstCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::TypeNotUniqueInRule,L"Exp0",L"NotUnique" }
		);
	});

	TEST_CASE(L"TypeNotExistsInRule 1")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 : Unknown ::= NUM:value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::TypeNotExistsInRule,L"Exp0",L"Unknown" }
		);
	});

	TEST_CASE(L"TypeNotExistsInRule 2")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= NUM:value as Unknown;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::TypeNotExistsInRule,L"Exp0",L"Unknown" }
		);
	});

	TEST_CASE(L"TypeNotClassInRule")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= NUM:value as BinaryOp;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::TypeNotClassInRule,L"Exp0",L"BinaryOp" }
		);
	});

	TEST_CASE(L"TokenOrRuleNotExistsInRule 1")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= NUM2:value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::TokenOrRuleNotExistsInRule,L"Exp0",L"NUM2" }
		);
	});

	TEST_CASE(L"TokenOrRuleNotExistsInRule 2")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= NUM:value as NumExpr;
Exp1 ::= !Exp;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::TokenOrRuleNotExistsInRule,L"Exp1",L"Exp" }
		);
	});

	TEST_CASE(L"ReferencedRuleNotPublicInRuleOfDifferentFile 1")
	{
		const wchar_t* syntaxCodes[] = {
LR"SYNTAX(
Exp0 ::= NUM:value as NumExpr;
)SYNTAX",LR"SYNTAX(
Exp1 ::= Exp0:func as CallExpr;
)SYNTAX" };
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCodes,
			{ ParserErrorType::ReferencedRuleNotPublicInRuleOfDifferentFile,L"Exp1",L"Exp0" }
		);
	});

	TEST_CASE(L"ReferencedRuleNotPublicInRuleOfDifferentFile 2")
	{
		const wchar_t* syntaxCodes[] = {
LR"SYNTAX(
Exp0 ::= NUM:value as NumExpr;
)SYNTAX",LR"SYNTAX(
Exp1 ::= !Exp0;
)SYNTAX" };
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCodes,
			{ ParserErrorType::ReferencedRuleNotPublicInRuleOfDifferentFile,L"Exp1",L"Exp0" }
		);
	});

	TEST_CASE(L"LiteralNotValidToken 1")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= "-" NUM:value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::LiteralNotValidToken,L"Exp0",L"\"-\"" }
		);
	});

	TEST_CASE(L"LiteralNotValidToken 2")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= "" NUM:value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::LiteralNotValidToken,L"Exp0",L"\"\"" }
		);
	});

	TEST_CASE(L"LiteralIsDiscardedToken")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= "--" NUM:value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::LiteralIsDiscardedToken,L"Exp0",L"\"--\"" }
		);
	});

	TEST_CASE(L"ConditionalLiteralNotValidToken 1")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= '':value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::ConditionalLiteralNotValidToken,L"Exp0",L"\'\'" }
		);
	});

	TEST_CASE(L"ConditionalLiteralNotValidToken 2")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= '+123':value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::ConditionalLiteralNotValidToken,L"Exp0",L"\'+123\'" }
		);
	});

	TEST_CASE(L"ConditionalLiteralNotValidToken 3")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= '123.':value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::ConditionalLiteralNotValidToken,L"Exp0",L"\'123.\'" }
		);
	});

	TEST_CASE(L"ConditionalLiteralNotValidToken 4")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= '-':value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::ConditionalLiteralNotValidToken,L"Exp0",L"\'-\'" }
		);
	});

	TEST_CASE(L"Conditional literals use extended lexer definitions")
	{
		ParserSymbolManager global;
		AstSymbolManager astManager(global);
		LexerSymbolManager lexerManager(global);
		auto file = astManager.CreateFileGroup(L"Types")->CreateFile(L"Ast");
		CompileAst(astManager, file, typeParser.ParseFile(L"class StringExpr { var value : token; }"));
		CompileLexer(lexerManager, LR"LEXER(ID:/w+
begin STRING:R"(?[^(]*)/(
end STRING:/)(<$0>)"
discard begin COMMENT:///*
discard end COMMENT:/*//)LEXER");
		TEST_ASSERT(global.Errors().Count() == 0);
		auto output = GenerateParserFileNames(global);
		GenerateAstFileNames(astManager, output);
		Dictionary<WString, WString> files;
		WriteAstFiles(astManager, output, files);

		SyntaxSymbolManager retained(global);
		CompileSyntax(astManager, lexerManager, retained, output, ruleParser.ParseFile(L"Exp ::= 'R\"tag(x)tag\"':value as StringExpr;"));
		TEST_ASSERT(global.Errors().Count() == 0);
		retained.BuildCompactNFA();
		auto start = retained.Rules()[L"Exp"]->startStates[0];
		TEST_ASSERT(start->OutEdges().Count() == 1);
		auto&& input = start->OutEdges()[0]->input;
		TEST_ASSERT(input.type == EdgeInputType::Token);
		TEST_ASSERT(lexerManager.TokenOrder()[input.token] == L"STRING");
		TEST_ASSERT(input.condition && input.condition.Value() == L"R\"tag(x)tag\"");

		SyntaxSymbolManager discarded(global);
		CompileSyntax(astManager, lexerManager, discarded, output, ruleParser.ParseFile(L"Exp ::= '/*skip*/':value as StringExpr;"));
		TEST_ASSERT(global.Errors().Count() == 1);
		AssertError(global, { ParserErrorType::ConditionalLiteralIsDiscardedToken,L"Exp",L"'/*skip*/'" });
		TEST_ASSERT(global.Errors()[0].location.codeRange.start.row == 0);
		TEST_ASSERT(global.Errors()[0].location.codeRange.start.column == 8);
	});

	TEST_CASE(L"ConditionalLiteralIsDiscardedToken")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= ' ':value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::ConditionalLiteralIsDiscardedToken,L"Exp0",L"\' \'" }
		);
	});

	TEST_CASE(L"ConditionalLiteralIsDisplayText")
	{
		const wchar_t* syntaxCode =
LR"SYNTAX(
Exp0 ::= '+':value as NumExpr;
)SYNTAX";
		ExpectError(
			typeParser,
			ruleParser,
			astCode,
			lexerCode,
			syntaxCode,
			{ ParserErrorType::ConditionalLiteralIsDisplayText,L"Exp0",L"\'+\'" }
		);
	});
}