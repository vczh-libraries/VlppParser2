#include "../../../Source/Xml/GlrXml.h"
#include "../../../Source/Xml/Generated/XmlAst_Copy.h"
#include "../../../Source/Xml/Generated/XmlAst_Json.h"
#include "../../Source/LogTrace.h"

using namespace vl::glr::xml;

extern WString GetTestParserInputPath(const WString& parserName);
extern FilePath GetOutputDir(const WString& parserName);

TEST_FILE
{
	xml::Parser parser;
	json::Parser jsonParser;
	WString caseName;

	TEST_CASE(L"The generated parser captures XML spelling without decoding")
	{
		auto element = parser.ParseXElement(L"<p a='&amp;'>x<![CDATA[y]]><!--z--></p>");
		TEST_ASSERT(element->name.value == L"p" && element->closingName.value == L"p");
		auto attribute = element->attributes[0];
		TEST_ASSERT(attribute->name.value == L"a" && attribute->valueRaw.value == L"'&amp;'" && !attribute->value);
		auto text = element->subNodes[0].Cast<XmlText>();
		auto cdata = element->subNodes[1].Cast<XmlCData>();
		auto comment = element->subNodes[2].Cast<XmlComment>();
		TEST_ASSERT(text->contentRaw.value == L"x" && !text->content);
		TEST_ASSERT(cdata->contentRaw.value == L"<![CDATA[y]]>" && !cdata->content);
		TEST_ASSERT(comment->contentRaw.value == L"<!--z-->" && !comment->content);
	});

	TEST_CASE(L"Both XML wrappers recover text and preserve source ranges")
	{
		WString input = L"<p a='&amp;'> A &amp; B <b/><![CDATA[&amp;]]><!--&amp;--></p>";
		for (auto document : { false, true })
		{
			auto parse = [&](const WString& xml)
			{
				return document ? XmlParseDocument(xml, parser)->rootElement : XmlParseElement(xml, parser);
			};
			auto element = parse(input);
			TEST_ASSERT(element->attributes.Count() == 1 && element->subNodes.Count() == 4);
			auto attribute = element->attributes[0];
			auto text = element->subNodes[0].Cast<XmlText>();
			auto cdata = element->subNodes[2].Cast<XmlCData>();
			auto comment = element->subNodes[3].Cast<XmlComment>();
			TEST_ASSERT(element->subNodes[1].Cast<XmlElement>()->name.value == L"b");
			AssertEscapingToken(attribute->valueRaw, attribute->value, L"'&amp;'", L"&", 5, 11, 4, XmlTokens::ATTVALUE);
			AssertEscapingToken(text->contentRaw, text->content, L" A &amp; B ", L" A & B ", 14, 22, 6, XmlTokens::NAME);
			TEST_ASSERT(text->codeRange == text->content.codeRange && text->codeRange.codeIndex == text->content.codeRange.codeIndex);
			AssertEscapingToken(cdata->contentRaw, cdata->content, L"<![CDATA[&amp;]]>", L"&amp;", 28, 44, 14, XmlTokens::CDATA);
			AssertEscapingToken(comment->contentRaw, comment->content, L"<!--&amp;-->", L"&amp;", 45, 56, 15, XmlTokens::COMMENT);
			TEST_ASSERT(XmlGetValue(element) == L" A & B &amp;");
			auto saved = copy_visitor::AstVisitor().CopyNode(element.Obj());
			auto printed = XmlToString(element);
			AssertEscapingToken(attribute->valueRaw, attribute->value, L"\"&amp;\"", L"&", 5, 11, 4, XmlTokens::ATTVALUE);
			TEST_ASSERT(printed == L"<p a=\"&amp;\"> A &amp; B <b/><![CDATA[&amp;]]><!--&amp;--></p>");
			TEST_ASSERT(XmlGetValue(parse(printed)) == L" A & B &amp;");
			auto compact = PrintAstJson<json_visitor::AstVisitor>(element);
			AssertAstJsonRoundtrip<json_visitor::AstVisitor, json_reader::AstVisitor>(element, compact, jsonParser);

			attribute->value.value = L"";
			text->content.value = L"";
			TEST_ASSERT(XmlToString(element) == L"<p a=\"\"><b/><![CDATA[&amp;]]><!--&amp;--></p>");
			AssertEscapingToken(attribute->valueRaw, attribute->value, L"\"\"", L"", 5, 11, 4, XmlTokens::ATTVALUE);
			AssertEscapingToken(text->contentRaw, text->content, L"", L"", 14, 22, 6, XmlTokens::NAME);

			auto savedAttribute = saved->attributes[0];
			auto savedText = saved->subNodes[0].Cast<XmlText>();
			auto savedCData = saved->subNodes[2].Cast<XmlCData>();
			auto savedComment = saved->subNodes[3].Cast<XmlComment>();
			AssertEscapingToken(savedAttribute->valueRaw, savedAttribute->value, L"'&amp;'", L"&", 5, 11, 4, XmlTokens::ATTVALUE);
			AssertEscapingToken(savedText->contentRaw, savedText->content, L" A &amp; B ", L" A & B ", 14, 22, 6, XmlTokens::NAME);
			AssertEscapingToken(savedCData->contentRaw, savedCData->content, L"<![CDATA[&amp;]]>", L"&amp;", 28, 44, 14, XmlTokens::CDATA);
			AssertEscapingToken(savedComment->contentRaw, savedComment->content, L"<!--&amp;-->", L"&amp;", 45, 56, 15, XmlTokens::COMMENT);
		}
	});

	TEST_CASE(L"An empty double-quoted XML attribute keeps its range")
	{
		auto element = XmlParseElement(L"<p a=\"\"/>", parser);
		auto attribute = element->attributes[0];
		AssertEscapingToken(attribute->valueRaw, attribute->value, L"\"\"", L"", 5, 6, 4, XmlTokens::ATTVALUE);
	});

	TEST_CASE(L"XML printing uses values supplied without parsing")
	{
		auto element = Ptr(new XmlElement);
		element->name.value = L"p";
		XmlElementWriter(element).Attribute(L"a", L"&").Text(L" < ").CData(L"&amp;").Comment(L"&amp;");
		auto content = stream::GenerateToStream([&](TextWriter& writer)
		{
			XmlPrintContent(element, writer);
		});
		TEST_ASSERT(content == L" &lt; <![CDATA[&amp;]]><!--&amp;-->");
		TEST_ASSERT(element->attributes[0]->valueRaw.value == L"\"&amp;\"");
		TEST_ASSERT(element->subNodes[0].Cast<XmlText>()->contentRaw.value == L" &lt; ");
		TEST_ASSERT(element->subNodes[1].Cast<XmlCData>()->contentRaw.value == L"<![CDATA[&amp;]]>");
		TEST_ASSERT(element->subNodes[2].Cast<XmlComment>()->contentRaw.value == L"<!--&amp;-->");
		TEST_ASSERT(XmlToString(element) == L"<p a=\"&amp;\"> &lt; <![CDATA[&amp;]]><!--&amp;--></p>");
	});

#if !defined _DEBUG || defined NDEBUG
	parser.OnTraceProcessing.Add(
		[&](TraceProcessingArgs& args)
		{
			TEST_PRINT(L"Printing Trace-" + itow((vint)args.phase + 1) + L"[" + caseName + L"].txt ...");
			auto& traceManager = *dynamic_cast<TraceManager*>(args.executor);
			LogTraceManager(
				L"BuiltIn-Xml",
				L"DarkSkin_" + caseName,
				args.executable,
				traceManager,
				args.phase,
				args.tokens,
				[=](vint32_t type) { return WString::Unmanaged(XmlTypeName((XmlClasses)type)); },
				[=](vint32_t field) { return WString::Unmanaged(XmlFieldName((XmlFields)field)); },
				[=](vint32_t token) { return WString::Unmanaged(XmlTokenId((XmlTokens)token)); },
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
				L"BuiltIn-Xml",
				L"DarkSkin_" + caseName,
				[=](vint32_t type) { return WString::Unmanaged(XmlTypeName((XmlClasses)type)); },
				[=](vint32_t field) { return WString::Unmanaged(XmlFieldName((XmlFields)field)); },
				[=](vint32_t token) { return WString::Unmanaged(XmlTokenId((XmlTokens)token)); },
				[&](IAstInsReceiver& receiver)
				{
					traceManager.ExecuteTrace(receiver, args.tokens);
				});
			TEST_PRINT(L"Finished");
		});
#endif

	TEST_CATEGORY(L"Test JSON on Outputs: DarkSkin")
	{
		Folder dirInput = FilePath(GetTestParserInputPath(L"BuiltIn-Xml")) / L"Input";
		FilePath dirOutput = GetOutputDir(L"BuiltIn-Xml");

		List<File> inputFiles;
		dirInput.GetFiles(inputFiles);
		for (auto&& inputFile : inputFiles)
		{
			caseName = inputFile.GetFilePath().GetName();
			if (caseName.Length() < 4 || caseName.Right(4) != L".xml") continue;
			caseName = caseName.Left(caseName.Length() - 4);

			TEST_CASE(caseName)
			{
				auto inputXml = stream::GenerateToStream([&](TextWriter& writer)
				{
					List<WString> lines;
					inputFile.ReadAllLinesByBom(lines);
					for (auto&& line : lines)
					{
						writer.WriteLine(line);
					}
				});
				auto ast = XmlParseDocument(inputXml, parser);
				if (caseName == L"DarkSkin")
				{
					auto instance = XmlGetElement(ast->rootElement, L"Instance");
					TEST_ASSERT(XmlGetAttribute(instance, L"name")->value.value == L"DarkSkinThemeResource");
					TEST_ASSERT(XmlGetValue(instance) == L"Index.xml");
				}
				auto astJson = PrintAstJson<json_visitor::AstVisitor>(ast);
				AssertAstJsonRoundtrip<json_visitor::AstVisitor, json_reader::AstVisitor>(ast, astJson, jsonParser);
				File(dirOutput / (L"Output[DarkSkin_" + caseName + L"].json")).WriteAllText(astJson, true, BomEncoder::Utf8);
			});
		}
	});
}
