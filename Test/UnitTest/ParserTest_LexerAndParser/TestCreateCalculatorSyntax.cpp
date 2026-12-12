#include "../../../Source/Syntax/SyntaxCppGen.h"
#include "../../../Source/Ast/AstSymbol.h"
#include "../../Source/Calculator/Parser/Calculator_Assembler.h"
#include "../../Source/Calculator/Parser/Calculator_Lexer.h"
#include "../../Source/LogParser.h"

using namespace vl;
using namespace vl::collections;
using namespace vl::stream;
using namespace vl::filesystem;
using namespace vl::glr::parsergen;
using namespace vl::glr::automaton;
using namespace calculator;

extern WString GetTestParserInputPath(const WString& parserName);
extern FilePath GetOutputDir(const WString& parserName);
extern void WriteFilesIfChanged(FilePath outputDir, Dictionary<WString, WString>& files);
extern void InitializeCalculatorParserSymbolManager(ParserSymbolManager& manager);
extern void GenerateCalculatorAst(AstSymbolManager& manager);
extern void GenerateCalculatorSyntax(AstSymbolManager& ast, SyntaxSymbolManager& manager);

TEST_FILE
{
	auto typeName = [](vint32_t type) { return WString::Unmanaged(CalculatorTypeName((CalculatorClasses)type)); };
	auto fieldName = [](vint32_t field) { return WString::Unmanaged(CalculatorFieldName((CalculatorFields)field)); };
	auto tokenName = [](vint32_t token)
	{
		auto n = CalculatorTokenId((CalculatorTokens)token);
		auto d = CalculatorTokenDisplayText((CalculatorTokens)token);
		return d ? L"\"" + WString::Unmanaged(d) + L"\"" : WString::Unmanaged(n);
	};

	TEST_CASE(L"State numbering for duplicate labels is independent of parent edge order")
	{
		auto getContinuationIndex = [](bool reverse)
		{
			ParserSymbolManager global;
			SyntaxSymbolManager syntaxManager(global);
			auto rule = syntaxManager.CreateRule(L"R", 0, true, true);
			auto start = syntaxManager.CreateState(rule);
			rule->startStates.Add(start);

			auto addPath = [&](const WString& label, vint32_t token)
			{
				auto parent = syntaxManager.CreateState(rule);
				parent->label = label;
				auto continuation = syntaxManager.CreateState(rule);
				continuation->label = L"Continuation[pm-dup]";
				continuation->endingState = true;
				syntaxManager.CreateEdge(start, parent)->input = { EdgeInputType::Token, token };
				syntaxManager.CreateEdge(parent, continuation)->input = { EdgeInputType::Token, 2 };
			};
			if (reverse) addPath(L"B", 1);
			addPath(L"A", 0);
			if (!reverse) addPath(L"B", 1);

			syntaxManager.BuildCompactNFA();
			TEST_ASSERT(global.Errors().Count() == 0);
			List<StateSymbol*> order;
			syntaxManager.GetStatesInStableOrder(order);
			TEST_ASSERT(order.Count() == 6);
			auto parent = From(order).Where([](StateSymbol* state) { return state->label == L"A"; }).First();
			TEST_ASSERT(parent->OutEdges().Count() == 1);
			return order.IndexOf(parent->OutEdges()[0]->To());
		};
		TEST_ASSERT(getContinuationIndex(false) == getContinuationIndex(true));
	});

	TEST_CASE(L"CreateCalculatorSyntax")
	{
		ParserSymbolManager global;
		AstSymbolManager astManager(global);
		SyntaxSymbolManager syntaxManager(global);
		Executable executable;
		Metadata metadata;

		InitializeCalculatorParserSymbolManager(global);
		GenerateCalculatorAst(astManager);
		GenerateCalculatorSyntax(astManager, syntaxManager);
		TEST_ASSERT(global.Errors().Count() == 0);
		{
			syntaxManager.BuildCompactNFA();
			TEST_ASSERT(global.Errors().Count() == 0);
			syntaxManager.BuildCrossReferencedNFA();
			TEST_ASSERT(global.Errors().Count() == 0);
			syntaxManager.BuildAutomaton(CalculatorTokenCount, executable, metadata);

			LogAutomatonWithPath(
				GetOutputDir(L"ParserGen") / L"Automaton[ParserGen_Calculator].txt",
				executable,
				metadata,
				typeName,
				fieldName,
				tokenName
				);
		}

		auto output = GenerateParserFileNames(global);
		GenerateSyntaxFileNames(syntaxManager, output);

		Dictionary<WString, WString> files;
		WriteSyntaxFiles(syntaxManager, executable, metadata, output, files);

		auto outputDir = FilePath(GetTestParserInputPath(L"Calculator")) / L"Parser";
		WriteFilesIfChanged(outputDir, files);
	});
}