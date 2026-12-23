#include "../../Source/BuiltIn-Workflow/Generated/WorkflowParser.h"
#include "../../Source/BuiltIn-Workflow/Generated/WorkflowAst_Json.h"
#include "../../Source/BuiltIn-Workflow/Generated/WorkflowAst_Traverse.h"
#include "../../Source/LogTrace.h"

using namespace vl::regex;
using namespace vl::glr::workflow;

extern WString GetSourcePath();
extern FilePath GetOutputDir(const WString& parserName);

class WorkflowUnescapeVisitor : public traverse_visitor::AstVisitor
{
protected:
	void Decode(ParsingToken& value, const ParsingToken& raw, vint prefix)
	{
		value = raw;
		value.value = GenerateToStream([&](StreamWriter& writer)
		{
			for (vint i = prefix; i < raw.value.Length() - 1; i++)
			{
				auto c = raw.value[i];
				if (c == L'\\')
				{
					c = raw.value[++i];
					switch (c)
					{
					case L'r': c = L'\r'; break;
					case L'n': c = L'\n'; break;
					case L't': c = L'\t'; break;
					}
				}
				writer.WriteChar(c);
			}
		});
	}

	void Traverse(WfStringExpression* node) override
	{
		Decode(node->value, node->valueRaw, 1);
	}

	void Traverse(WfFormatExpression* node) override
	{
		Decode(node->value, node->valueRaw, 2);
	}
};

TEST_FILE
{
	FilePath dirWorkflow = FilePath(GetSourcePath()) / L"../../Workflow/Test/Resources";
	FilePath dirOutput = GetOutputDir(L"BuiltIn-Workflow");

	List<File> indexFiles;
	Folder(dirWorkflow).GetFiles(indexFiles);

	workflow::Parser parser;

	TEST_CASE(L"Workflow string tokens preserve quotes and escapes")
	{
		auto literal = parser.Parse_Expression(L"'a\\nb'", 17).Cast<WfStringExpression>();
		auto format = parser.Parse_Expression(L"$\"x\\ty\"", 17).Cast<WfFormatExpression>();
		TEST_ASSERT(literal && !literal->value && format && !format->value);
		WorkflowUnescapeVisitor visitor;
		visitor.InspectInto(literal.Obj());
		visitor.InspectInto(format.Obj());
		AssertEscapingToken(literal->valueRaw, literal->value, L"'a\\nb'", L"a\nb", 0, 5, 0, WorkflowTokens::STRING, 17);
		AssertEscapingToken(format->valueRaw, format->value, L"$\"x\\ty\"", L"x\ty", 0, 6, 0, WorkflowTokens::FORMATSTRING, 17);
	});

	json::Parser jsonParser;
	Regex regexCaseName(L"^(-)?(<name>/w+)(@/d+)?(/=/.*)?$");
	vint NAME = regexCaseName.CaptureNames().IndexOf(L"name");

	WString indexName;
	WString caseName;

#if !defined _DEBUG || defined NDEBUG
	parser.OnTraceProcessing.Add(
		[&](TraceProcessingArgs& args)
		{
			TEST_PRINT(L"Printing Trace-" + itow((vint)args.phase + 1) + L"[" + caseName + L"].txt ...");
			auto& traceManager = *dynamic_cast<TraceManager*>(args.executor);
			LogTraceManager(
				L"BuiltIn-Workflow",
				indexName + L"_" + caseName,
				args.executable,
				traceManager,
				args.phase,
				args.tokens,
				[=](vint32_t type) { return WString::Unmanaged(WorkflowTypeName((WorkflowClasses)type)); },
				[=](vint32_t field) { return WString::Unmanaged(WorkflowFieldName((WorkflowFields)field)); },
				[=](vint32_t token) { return WString::Unmanaged(WorkflowTokenId((WorkflowTokens)token)); },
				[=](vint32_t rule) { return WString::Unmanaged(ParserRuleName(rule)); },
				[=](vint32_t state) { return WString::Unmanaged(ParserStateLabel(state)); }
			);
			TEST_PRINT(L"Finished");
		});
	parser.OnReadyToExecute.Add(
		[&](ReadyToExecuteArgs& args)
		{
			TEST_PRINT(L"Printing Instructions[" + caseName + L"].txt ...");
			auto& traceManager = *dynamic_cast<TraceManager*>(args.executor);
			LogTraceExecution(
				L"BuiltIn-Workflow",
				indexName + L"_" + caseName,
				[=](vint32_t type) { return WString::Unmanaged(WorkflowTypeName((WorkflowClasses)type)); },
				[=](vint32_t field) { return WString::Unmanaged(WorkflowFieldName((WorkflowFields)field)); },
				[=](vint32_t token) { return WString::Unmanaged(WorkflowTokenId((WorkflowTokens)token)); },
				[&](IAstInsReceiver& receiver)
				{
					traceManager.ExecuteTrace(receiver, args.tokens);
				});
			TEST_PRINT(L"Finished");
		});
#endif

	auto saveAst = [&](auto ast)
	{
		WorkflowUnescapeVisitor().InspectInto(ast.Obj());
		auto astJson = PrintAstJson<json_visitor::AstVisitor>(ast);
		AssertAstJsonRoundtrip<json_visitor::AstVisitor, json_reader::AstVisitor>(ast, astJson, jsonParser);
		File(dirOutput / (L"Output[" + indexName + L"_" + caseName + L"].json")).WriteAllText(astJson, true, BomEncoder::Utf8);
	};

	for (auto indexFile : indexFiles)
	{
		indexName = indexFile.GetFilePath().GetName();
		indexName = indexName.Sub(5, indexName.Length() - 9);

		TEST_CATEGORY(L"Test Workflow on Index: " + indexName)
		{
			List<WString> caseDescs;
			indexFile.ReadAllLinesByBom(caseDescs);
			for (auto caseDesc : caseDescs)
			{
				if (caseDesc == L"")
				{
					continue;
				}
				auto match = regexCaseName.MatchHead(caseDesc);
				caseName = match->Groups()[NAME][0].Value();

				TEST_CASE(caseName)
				{
					File workflowFile = dirWorkflow / indexName / (caseName + L".txt");
					WString inputCode =stream::GenerateToStream([&](TextWriter& writer)
					{
						List<WString> lines;
						workflowFile.ReadAllLinesByBom(lines);
						for (auto&& line : lines)
						{
							writer.WriteLine(line);
						}
					});
					if (indexName == L"InvalidType")
					{
						List<ParsingError> errors;
						auto handler = InstallDefaultErrorMessageGenerator(parser, errors);
						parser.Parse_Type(inputCode);
						parser.OnError.Remove(handler);
						TEST_ASSERT(errors.Count() > 0);
					}
					else if (indexName == L"Declaration")
					{
						saveAst(parser.Parse_Declaration(inputCode));
					}
					else if (indexName == L"Expression")
					{
						saveAst(parser.Parse_Expression(inputCode));
					}
					else if (indexName == L"Statement")
					{
						saveAst(parser.Parse_Statement(inputCode));
					}
					else
					{
						saveAst(parser.Parse_Module(inputCode));
					}
				});
			}
		});
	}
}
