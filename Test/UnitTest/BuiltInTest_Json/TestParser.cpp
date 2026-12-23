#include "../../../Source/Json/GlrJson.h"
#include "../../../Source/Json/Generated/JsonAst_Copy.h"
#include "../../../Source/Json/Generated/JsonAst_Json.h"
#include "../../Source/LogTrace.h"

using namespace vl::glr::json;

extern WString GetTestParserInputPath(const WString& parserName);
extern FilePath GetOutputDir(const WString& parserName);

TEST_FILE
{
	json::Parser parser;
	WString parserName;
	WString caseName;

	TEST_CASE(L"The generated parser captures original JSON strings only")
	{
		TEST_ASSERT(WString::Unmanaged(JsonFieldName(JsonFields::String_content)) == L"String::content");
		TEST_ASSERT(WString::Unmanaged(JsonCppFieldName(JsonFields::String_content)) == L"vl::glr::json::JsonString::contentRaw");
		auto object = parser.ParseJRoot(LR"({"\u006b":"A\nB","n":12})", 7).Cast<JsonObject>();
		auto field = object->fields[0];
		auto value = field->value.Cast<JsonString>();
		TEST_ASSERT(field->nameRaw.value == LR"("\u006b")" && !field->name);
		TEST_ASSERT(value->contentRaw.value == LR"("A\nB")" && !value->content);
		TEST_ASSERT(value->contentRaw.codeRange.codeIndex == 7 && value->content.index == -1);
		TEST_ASSERT(object->fields[1]->value.Cast<JsonNumber>()->content.value == L"12");
	});

	TEST_CASE(L"JSON strings retain source positions after decoding and editing")
	{
		auto object = JsonParse(LR"({"\u006b":"A\nB","":""})", parser).Cast<JsonObject>();
		TEST_ASSERT(object && object->fields.Count() == 2);
		auto first = object->fields[0];
		auto value = first->value.Cast<JsonString>();
		auto second = object->fields[1];
		auto empty = second->value.Cast<JsonString>();
		AssertEscapingToken(first->nameRaw, first->name, LR"("\u006b")", L"k", 1, 8, 1, JsonTokens::STRING);
		AssertEscapingToken(value->contentRaw, value->content, LR"("A\nB")", L"A\nB", 10, 15, 3, JsonTokens::STRING);
		AssertEscapingToken(second->nameRaw, second->name, L"\"\"", L"", 17, 18, 5, JsonTokens::STRING);
		AssertEscapingToken(empty->contentRaw, empty->content, L"\"\"", L"", 20, 21, 7, JsonTokens::STRING);
		auto saved = copy_visitor::AstVisitor().CopyNode(object.Obj());
		TEST_ASSERT(JsonToString(object) == LR"({"k":"A\nB","":""})");
		AssertEscapingToken(first->nameRaw, first->name, L"\"k\"", L"k", 1, 8, 1, JsonTokens::STRING);
		auto compact = PrintAstJson<json_visitor::AstVisitor>(object);
		AssertAstJsonRoundtrip<json_visitor::AstVisitor, json_reader::AstVisitor>(object, compact, parser);

		value->content.value = L"";
		TEST_ASSERT(JsonToString(object) == LR"({"k":"","":""})");
		AssertEscapingToken(value->contentRaw, value->content, L"\"\"", L"", 10, 15, 3, JsonTokens::STRING);

		auto savedField = saved->fields[0];
		auto savedValue = savedField->value.Cast<JsonString>();
		AssertEscapingToken(savedField->nameRaw, savedField->name, LR"("\u006b")", L"k", 1, 8, 1, JsonTokens::STRING);
		AssertEscapingToken(savedValue->contentRaw, savedValue->content, LR"("A\nB")", L"A\nB", 10, 15, 3, JsonTokens::STRING);
	});

#if !defined _DEBUG || defined NDEBUG
	parser.OnTraceProcessing.Add(
		[&](TraceProcessingArgs& args)
		{
			TEST_PRINT(L"Printing Trace-" + itow((vint)args.phase + 1) + L"[" + caseName + L"].txt ...");
			auto& traceManager = *dynamic_cast<TraceManager*>(args.executor);
			LogTraceManager(
				L"BuiltIn-Json",
				parserName + L"_" + caseName,
				args.executable,
				traceManager,
				args.phase,
				args.tokens,
				[=](vint32_t type) { return WString::Unmanaged(JsonTypeName((JsonClasses)type)); },
				[=](vint32_t field) { return WString::Unmanaged(JsonFieldName((JsonFields)field)); },
				[=](vint32_t token) { return WString::Unmanaged(JsonTokenId((JsonTokens)token)); },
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
				L"BuiltIn-Json",
				parserName + L"_" + caseName,
				[=](vint32_t type) { return WString::Unmanaged(JsonTypeName((JsonClasses)type)); },
				[=](vint32_t field) { return WString::Unmanaged(JsonFieldName((JsonFields)field)); },
				[=](vint32_t token) { return WString::Unmanaged(JsonTokenId((JsonTokens)token)); },
				[&](IAstInsReceiver& receiver)
				{
					traceManager.ExecuteTrace(receiver, args.tokens);
				});
			TEST_PRINT(L"Finished");
		});
#endif

	List<Folder> parserFolders;
	Folder(GetTestParserInputPath(parserName)).GetFolders(parserFolders);

	for (auto parserFolder : parserFolders)
	{
		Folder dirBaseline = parserFolder.GetFilePath() / L"Output";
		if (!dirBaseline.Exists()) continue;

		parserName = parserFolder.GetFilePath().GetName();
		TEST_CATEGORY(L"Test JSON on Outputs: " + parserName)
		{
			FilePath dirOutput = GetOutputDir(L"BuiltIn-Json");

			List<File> jsonFiles;
			dirBaseline.GetFiles(jsonFiles);
			for (auto&& jsonFile : jsonFiles)
			{
				caseName = jsonFile.GetFilePath().GetName();
				if (caseName.Length() < 5 || caseName.Right(5) != L".json") continue;
				caseName = caseName.Left(caseName.Length() - 5);

				TEST_CASE(caseName)
				{
					auto baselineJson = stream::GenerateToStream([&](TextWriter& writer)
					{
						List<WString> lines;
						jsonFile.ReadAllLinesByBom(lines);
						for (auto&& line : lines)
						{
							writer.WriteLine(line);
						}
					});
					auto ast = JsonParse(baselineJson, parser);
					auto object = ast.Cast<JsonObject>();
					TEST_ASSERT(object && object->fields.Count() > 0);
					auto tag = object->fields[0];
					TEST_ASSERT(tag->name.value == L"$ast");
					TEST_ASSERT(tag->value.Cast<JsonString>()->content.value.Length() > 0);
					auto astJson = PrintAstJson<json_visitor::AstVisitor>(ast);
					AssertAstJsonRoundtrip<json_visitor::AstVisitor, json_reader::AstVisitor>(ast, astJson, parser);
					File(dirOutput / (L"Output[" + parserName + L"_" + caseName + L"].json")).WriteAllText(astJson, true, BomEncoder::Utf8);
				});
			}
		});
	}
}
