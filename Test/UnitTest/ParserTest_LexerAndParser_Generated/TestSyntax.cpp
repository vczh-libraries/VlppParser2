#include "../../Source/Calculator/Parser/CalculatorExprAst_Builder.h"
#include "../../Source/Calculator/Parser/CalculatorExprAst_Copy.h"
#include "../../Source/Calculator/Parser/CalculatorExprAst_Json.h"
#include "../../Source/Calculator/Parser/CalculatorExprAst_Traverse.h"
#include "../../Source/Calculator/Parser/Calculator_Assembler.h"
#include "../../Source/Calculator/Parser/Calculator_Lexer.h"
#include "../../Source/LogParser.h"
#include "../../Source/LogTrace.h"
#include "../../../Source/Ast/AstSymbol.h"

using namespace calculator;
using namespace calculator::builder;

extern WString GetTestParserInputPath(const WString& parserName);
extern FilePath GetOutputDir(const WString& parserName);
extern void GenerateCalculatorAst(AstSymbolManager& manager);
extern void GenerateCalculatorSyntax(AstSymbolManager& ast, SyntaxSymbolManager& manager);

namespace TestSyntax_TestObjects
{
	FilePath LogCalculatorSyntax(SyntaxSymbolManager& syntaxManager, const WString& phase)
	{
		return LogSyntax(
			syntaxManager,
			L"Calculator",
			phase,
			[](vint32_t type) { return WString::Unmanaged(CalculatorTypeName((CalculatorClasses)type)); },
			[](vint32_t field) { return WString::Unmanaged(CalculatorFieldName((CalculatorFields)field)); },
			[](vint32_t token)
			{
				auto n = CalculatorTokenId((CalculatorTokens)token);
				auto d = CalculatorTokenDisplayText((CalculatorTokens)token);
				return d ? L"\"" + WString::Unmanaged(d) + L"\"" : WString::Unmanaged(n);
			}
			);
	}

	FilePath LogCalculatorAutomaton(Executable& executable, Metadata& metadata)
	{
		return LogAutomaton(
			L"Calculator",
			executable,
			metadata,
			[](vint32_t type) { return WString::Unmanaged(CalculatorTypeName((CalculatorClasses)type)); },
			[](vint32_t field) { return WString::Unmanaged(CalculatorFieldName((CalculatorFields)field)); },
			[](vint32_t token)
			{
				auto n = CalculatorTokenId((CalculatorTokens)token);
				auto d = CalculatorTokenDisplayText((CalculatorTokens)token);
				return d ? L"\"" + WString::Unmanaged(d) + L"\"" : WString::Unmanaged(n);
			}
			);
	}

	Ptr<Module> ParseCalculator(const WString& input, RegexLexer& lexer, Executable& executable, Metadata& metadata, const WString& caseName)
	{
		List<RegexToken> tokens;
		lexer.Parse(input).ReadToEnd(tokens, CalculatorTokenDeleter);

		TraceManager tm(executable, nullptr, 16);
		tm.Initialize(executable.ruleStartStates[metadata.ruleNames.IndexOf(L"Module")]);
		for (vint32_t i = 0; i < tokens.Count(); i++)
		{
			auto token = &tokens[i];
			auto lookAhead = i == tokens.Count() - 1 ? nullptr : &tokens[i + 1];
			tm.Input(i, token, lookAhead);
			TEST_ASSERT(tm.concurrentCount > 0);
		}

		bool ambiguityInvolved = false;
		auto rootTrace = tm.EndOfInput(ambiguityInvolved);

		LogTraceManager(
			L"Calculator",
			caseName,
			executable,
			tm,
			TraceProcessingPhase::EndOfInput,
			tokens,
			[](vint32_t type) { return WString::Unmanaged(CalculatorTypeName((CalculatorClasses)type)); },
			[](vint32_t field) { return WString::Unmanaged(CalculatorFieldName((CalculatorFields)field)); },
			[](vint32_t token) { return WString::Unmanaged(CalculatorTokenId((CalculatorTokens)token)); },
			[&](vint32_t rule) { return metadata.ruleNames[rule]; },
			[&](vint32_t state) { return metadata.stateLabels[state]; }
			);

		TEST_ASSERT(!ambiguityInvolved);
		TEST_ASSERT(tm.concurrentCount == 1);
		TEST_ASSERT(executable.states[tm.concurrentTraces->Get(0)->state].endingState);

		LogTraceExecution(
			L"Calculator",
			caseName,
			tm,
			tokens,
			[](vint32_t type) { return WString::Unmanaged(CalculatorTypeName((CalculatorClasses)type)); },
			[](vint32_t field) { return WString::Unmanaged(CalculatorFieldName((CalculatorFields)field)); },
			[](vint32_t token) { return WString::Unmanaged(CalculatorTokenId((CalculatorTokens)token)); }
			);
		CalculatorAstInsReceiver receiver;
		auto ast = tm.ExecuteTrace(receiver, tokens);
		auto astModule = ast.Cast<Module>();
		TEST_ASSERT(astModule);

		return astModule;
	}

	Ptr<ParsingAstBase> ReadCalculatorAstJson(const WString& input, const json::Parser& parser)
	{
		auto jsonObject = json::JsonParse(input, parser).Cast<json::JsonObject>();
		return json_reader::ExprAstVisitor().ReadJson(jsonObject.Obj());
	}

	class CalculatorInspectTokenVisitor : public traverse_visitor::ExprAstVisitor
	{
	public:
		WString			visitedTokens;

	protected:
		void Traverse(vl::glr::ParsingToken& token) override
		{
			visitedTokens += L"[" + token.value + L"]";
		}
	};

	class CalculatorInspectExprVisitor : public traverse_visitor::ExprAstVisitor
	{
	public:
		WString			input;
		List<WString>	visitorExprs;

		CalculatorInspectExprVisitor(const WString& _input)
			: input(_input)
		{
		}

	protected:
		void Finishing(Expr* node) override
		{
			visitorExprs.Add(input.Sub(
				node->codeRange.start.index,
				node->codeRange.end.index - node->codeRange.start.index + 1
				));
		}
	};
}
using namespace TestSyntax_TestObjects;

TEST_FILE
{
	json::Parser jsonParser;
	ParserSymbolManager global;
	AstSymbolManager astManager(global);
	SyntaxSymbolManager syntaxManager(global);
	GenerateCalculatorAst(astManager);
	GenerateCalculatorSyntax(astManager, syntaxManager);
	TEST_CASE_ASSERT(global.Errors().Count() == 0);
	LogCalculatorSyntax(syntaxManager, L"NFA[1]");

	syntaxManager.BuildCompactNFA();
	TEST_CASE_ASSERT(global.Errors().Count() == 0);
	LogCalculatorSyntax(syntaxManager, L"NFA[2]");

	syntaxManager.BuildCrossReferencedNFA();
	TEST_CASE_ASSERT(global.Errors().Count() == 0);
	auto fileCompact = LogCalculatorSyntax(syntaxManager, L"NFA[3]");

	Executable executable;
	Metadata metadata;
	syntaxManager.BuildAutomaton(CalculatorTokenCount, executable, metadata);
	auto fileAutomaton = LogCalculatorAutomaton(executable, metadata);

	auto contentCompact = File(fileCompact).ReadAllTextByBom();
	auto contectAutomaton = File(fileAutomaton).ReadAllTextByBom();
	TEST_CASE_ASSERT(contentCompact == contectAutomaton);

	MemoryStream lexerData;
	CalculatorLexerData(lexerData);
	lexerData.SeekFromBegin(0);
	RegexLexer lexer(lexerData);

	TEST_CASE(L"Ambiguity boundaries compare the instructions on both paths")
	{
		struct TestTraceManager : TraceManager
		{
			using TraceManager::TraceManager;
			using TraceManager::ComparePrefix;
			using TraceManager::ComparePostfix;
		};

		Executable input;
		input.astInstructions.Resize(3);
		input.astInstructions[0] = { AstInsType::StackBegin };
		input.astInstructions[1] = { AstInsType::Token, 0 };
		input.astInstructions[2] = { AstInsType::StackEnd };
		TestTraceManager manager(input, nullptr, 16);

		// The shorter path skips the token. Both paths end with the same return instruction.
		TraceExec longer, shorter;
		longer.insLists = { { 0, 2 }, { 2, 1 }, 2, 3 };
		shorter.insLists = { { 0, 1 }, { 2, 1 }, 1, 2 };
		TEST_ASSERT(manager.ComparePrefix(&longer, &shorter, 1));
		TEST_ASSERT(manager.ComparePostfix(&longer, &shorter, 1));
		TEST_ASSERT(!manager.ComparePrefix(&longer, &shorter, 2));
		TEST_ASSERT(!manager.ComparePostfix(&longer, &shorter, 2));
	});

	TEST_CASE(L"Extended token metadata")
	{
		using T = CalculatorTokens;
		TEST_ASSERT(WString(CalculatorTokenRegex(T::STRING)) == L"R\"(?[^(]*)/(");
		TEST_ASSERT(WString(CalculatorTokenEnding(T::STRING)) == L"/)(<$0>)\"");
		TEST_ASSERT(WString(CalculatorTokenRegex(T::COMMENT)) == L"///*");
		TEST_ASSERT(WString(CalculatorTokenEnding(T::COMMENT)) == L"/*//");
		TEST_ASSERT(CalculatorTokenDisplayText(T::STRING) == nullptr);
		TEST_ASSERT(CalculatorTokenDisplayText(T::COMMENT) == nullptr);
		TEST_ASSERT(!CalculatorTokenDeleter((vint)T::STRING));
		TEST_ASSERT(CalculatorTokenDeleter((vint)T::COMMENT));
		TEST_ASSERT(WString(CalculatorTokenDisplayText(T::MUL)) == L"*");
		for (vint i = 0; i <= (vint)T::SPACE; i++)
		{
			TEST_ASSERT(CalculatorTokenEnding((T)i) == nullptr);
		}
		TEST_ASSERT(CalculatorTokenEnding((T)-1) == nullptr);
		TEST_ASSERT(CalculatorTokenEnding((T)CalculatorTokenCount) == nullptr);
	});

	TEST_CASE(L"Unterminated extended tokens start with an unrecognized token")
	{
		for (auto input : { L"R\"tag(unfinished)other\"", L"/*unfinished" })
		{
			List<RegexToken> tokens;
			lexer.Parse(WString::Unmanaged(input)).ReadToEnd(tokens);
			TEST_ASSERT(tokens.Count() > 0);
			TEST_ASSERT(tokens[0].start == 0);
			TEST_ASSERT(tokens[0].token == -1);
		}
	});

	TEST_CASE(L"Launch Calculator Syntax")
	{
		WString input = LR"(
export 1
)";
		auto ast = ParseCalculator(input, lexer, executable, metadata, L"Calculator");
		AssertAst<json_visitor::ExprAstVisitor>(ast, LR"({
    "$ast": "Module",
    "exported": {
        "$ast": "NumExpr",
        "value": "1"
    },
    "imports": []
})");
	});

	TEST_CATEGORY(L"Test Generated Utilities")
	{
		WString input = LR"(
import sin
import cos
import abs
export abs((sin(x) + cos(y))) * R"tag(value)tag"
)";
		const wchar_t* output = LR"({
    "$ast": "Module",
    "exported": {
        "$ast": "Binary",
        "expanded": null,
        "left": {
            "$ast": "Call",
            "args": [{
                "$ast": "Binary",
                "expanded": null,
                "left": {
                    "$ast": "Call",
                    "args": [{
                        "$ast": "Ref",
                        "name": "x"
                    }],
                    "func": {
                        "$ast": "Ref",
                        "name": "sin"
                    }
                },
                "op": "Add",
                "right": {
                    "$ast": "Call",
                    "args": [{
                        "$ast": "Ref",
                        "name": "y"
                    }],
                    "func": {
                        "$ast": "Ref",
                        "name": "cos"
                    }
                }
            }],
            "func": {
                "$ast": "Ref",
                "name": "abs"
            }
        },
        "op": "Multiply",
        "right": {
            "$ast": "StringExpr",
            "value": "R\"tag(value)tag\""
        }
    },
    "imports": [{
        "$ast": "Import",
        "name": "sin"
    }, {
        "$ast": "Import",
        "name": "cos"
    }, {
        "$ast": "Import",
        "name": "abs"
    }]
})";
		Ptr<Module> ast;

		TEST_CASE(L"Test json_visitor::ExprAstVisitor")
		{
			ast = ParseCalculator(input, lexer, executable, metadata, L"Calculator2");
			AssertAst<json_visitor::ExprAstVisitor>(ast, output);
		});

		TEST_CASE(L"Test json_reader::ExprAstVisitor")
		{
			auto astJson = PrintAstJson<json_visitor::ExprAstVisitor>(ast);
			AssertAstJsonRoundtrip<json_visitor::ExprAstVisitor, json_reader::ExprAstVisitor>(ast, astJson, jsonParser);
		});

		TEST_CASE(L"Test copy_visitor::ExprAstVisitor")
		{
			auto copiedAst = copy_visitor::ExprAstVisitor().CopyNode(ast.Obj());
			AssertAst<json_visitor::ExprAstVisitor>(copiedAst, output);
		});

		TEST_CASE(L"Test traverse_visitor::ExprAstVisitor")
		{
			CalculatorInspectTokenVisitor visitor;
			visitor.InspectInto(ast.Obj());
			TEST_ASSERT(visitor.visitedTokens == L"[x][sin][y][cos][abs][R\"tag(value)tag\"][sin][cos][abs]");
		});

		TEST_CASE(L"Test Builder")
		{
			Ptr<Module> makedAst = MakeModule()
				.imports(MakeImport().name(L"sin"))
				.imports(MakeImport().name(L"cos"))
				.imports(MakeImport().name(L"abs"))
				.exported(MakeBinary()
					.op(BinaryOp::Multiply)
					.left(MakeCall()
						.func(MakeRef().name(L"abs"))
						.args(MakeBinary()
							.op(BinaryOp::Add)
							.left(MakeCall()
								.func(MakeRef().name(L"sin"))
								.args(MakeRef().name(L"x"))
								)
							.right(MakeCall()
								.func(MakeRef().name(L"cos"))
								.args(MakeRef().name(L"y"))
								)
							)
						)
					.right(MakeStringExpr().value(L"R\"tag(value)tag\""))
					);
			AssertAst<json_visitor::ExprAstVisitor>(makedAst, output);
		});

		TEST_CASE(L"Test CodeRange")
		{
			CalculatorInspectExprVisitor visitor(input);
			visitor.InspectInto(ast.Obj());

			List<WString> expected;
			expected.Add(L"x");
			expected.Add(L"sin");
			expected.Add(L"sin(x)");
			expected.Add(L"y");
			expected.Add(L"cos");
			expected.Add(L"cos(y)");
			expected.Add(L"(sin(x) + cos(y))");
			expected.Add(L"abs");
			expected.Add(L"abs((sin(x) + cos(y)))");
			expected.Add(L"R\"tag(value)tag\"");
			expected.Add(L"abs((sin(x) + cos(y))) * R\"tag(value)tag\"");

			TEST_ASSERT(CompareEnumerable(expected, visitor.visitorExprs) == 0);
		});
	});

	TEST_CATEGORY(L"Test Generated JSON Reader")
	{
		TEST_CASE(L"Read all field kinds and defaults")
		{
			auto module = ReadCalculatorAstJson(LR"({
  "$ast": "Module",
  "imports": [{
    "$ast": "Import",
    "name": "system"
  }, null],
  "exported": {
    "$ast": "Unary",
    "expanded": null,
    "op": "Negative",
    "operand": {
      "$ast": "NumExpr",
      "value": "42"
    }
  }
})", jsonParser).Cast<Module>();
			TEST_ASSERT(module);
			TEST_ASSERT(module->imports.Count() == 2);
			TEST_ASSERT(module->imports[0]->name.value == L"system");
			TEST_ASSERT(!module->imports[1]);
			auto unary = module->exported.Cast<Unary>();
			TEST_ASSERT(unary);
			TEST_ASSERT(!unary->expanded);
			TEST_ASSERT(unary->op == UnaryOp::Negative);
			TEST_ASSERT(unary->operand.Cast<NumExpr>()->value.value == L"42");

			auto defaultUnary = ReadCalculatorAstJson(LR"({"$ast":"Unary"})", jsonParser).Cast<Unary>();
			TEST_ASSERT(defaultUnary);
			TEST_ASSERT(defaultUnary->op == UnaryOp::Positive);
			TEST_ASSERT(!defaultUnary->expanded);
			TEST_ASSERT(!defaultUnary->operand);

			auto defaultNumber = ReadCalculatorAstJson(LR"({"$ast":"NumExpr"})", jsonParser).Cast<NumExpr>();
			TEST_ASSERT(defaultNumber);
			TEST_ASSERT(defaultNumber->value.value == L"");

			auto defaultModule = ReadCalculatorAstJson(LR"({"$ast":"Module"})", jsonParser).Cast<Module>();
			TEST_ASSERT(defaultModule);
			TEST_ASSERT(defaultModule->imports.Count() == 0);
			TEST_ASSERT(!defaultModule->exported);

			auto arg = ReadCalculatorAstJson(LR"({"$ast":"Arg","name":"x"})", jsonParser).Cast<Arg>();
			TEST_ASSERT(arg);
			TEST_ASSERT(arg->name.value == L"x");
		});

		TEST_CASE(L"Reject malformed AST JSON")
		{
			TEST_EXCEPTION(json_reader::ExprAstVisitor().ReadJson(nullptr), Exception, [](const Exception&) {});

			const wchar_t* invalidInputs[] =
			{
				LR"([])",
				LR"({})",
				LR"({"$ast":"NumExpr","$ast":"NumExpr"})",
				LR"({"$ast":1})",
				LR"({"$ast":"Unknown"})",
				LR"({"$ast":"Expr"})",
				LR"({"$ast":"NumExpr","unknown":1})",
				LR"({"$ast":"NumExpr","value":"1","name":"x"})",
				LR"({"$ast":"NumExpr","value":"1","value":"2"})",
				LR"({"$ast":"NumExpr","value":1})",
				LR"({"$ast":"Unary","op":1})",
				LR"({"$ast":"Unary","op":"Unknown"})",
				LR"({"$ast":"Unary","operand":"1"})",
				LR"({"$ast":"Unary","operand":{"$ast":"Module"}})",
				LR"({"$ast":"Module","imports":{}})",
				LR"({"$ast":"Module","imports":[1]})",
				LR"({"$ast":"Module","imports":[{"$ast":"NumExpr"}]})",
			};
			for (auto input : invalidInputs)
			{
				TEST_EXCEPTION(ReadCalculatorAstJson(WString::Unmanaged(input), jsonParser), Exception, [](const Exception&) {});
			}
		});
	});

	MemoryStream executableStream;
	executable.Serialize(executableStream);
	executableStream.SeekFromBegin(0);
	Executable executable2(executableStream);

	TEST_CATEGORY(L"Test Calculator Syntax")
	{
		Folder dirInput = FilePath(GetTestParserInputPath(L"Calculator")) / L"Input";
		FilePath dirBaseline = FilePath(GetTestParserInputPath(L"Calculator")) / L"Output";
		FilePath dirOutput = GetOutputDir(L"Calculator");

		List<File> inputFiles;
		dirInput.GetFiles(inputFiles);
		for (auto&& inputFile : inputFiles)
		{
			auto caseName = inputFile.GetFilePath().GetName();
			caseName = caseName.Left(caseName.Length() - 4);

			TEST_CASE(caseName)
			{
				auto input = inputFile.ReadAllTextByBom();
				auto ast = ParseCalculator(input, lexer, executable2, metadata, caseName);
				auto actualJson = PrintAstJson<json_visitor::ExprAstVisitor>(ast);
				File(dirOutput / (L"Output[" + caseName + L"].json")).WriteAllText(actualJson, true, BomEncoder::Utf8);
				auto expectedJson = File(dirBaseline / (caseName + L".json")).ReadAllTextByBom();
				AssertLines(expectedJson, actualJson);
			});
		}
	});
}
