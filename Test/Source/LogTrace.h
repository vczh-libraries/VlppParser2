#ifndef VCZH_VLPPPARSER2_UNITTEST_LOGTRACE
#define VCZH_VLPPPARSER2_UNITTEST_LOGTRACE

#include "../../Source/SyntaxBase.h"
#include "../../Source/TraceManager/TraceManager.h"
#include "../../Source/Json/GlrJson.h"

using namespace vl;
using namespace vl::collections;
using namespace vl::stream;
using namespace vl::filesystem;
using namespace vl::regex;
using namespace vl::glr;
using namespace vl::glr::automaton;

FilePath LogTraceExecution(
	const WString& parserName,
	const WString& caseName,
	const Func<WString(vint32_t)>& typeName,
	const Func<WString(vint32_t)>& fieldName,
	const Func<WString(vint32_t)>& tokenName,
	const Func<void(IAstInsReceiver&)>& callback
	);

FilePath LogTraceExecution(
	const WString& parserName,
	const WString& caseName,
	TraceManager& tm,
	List<RegexToken>& tokens,
	const Func<WString(vint32_t)>& typeName,
	const Func<WString(vint32_t)>& fieldName,
	const Func<WString(vint32_t)>& tokenName
	);

FilePath LogTraceManager(
	const WString& parserName,
	const WString& caseName,
	Executable& executable,
	TraceManager& tm,
	TraceProcessingPhase traceProcessingPhase,
	List<RegexToken>& tokens,
	const Func<WString(vint32_t)>& typeName,
	const Func<WString(vint32_t)>& fieldName,
	const Func<WString(vint32_t)>& tokenName,
	const Func<WString(vint32_t)>& ruleName,
	const Func<WString(vint32_t)>& stateLabel
	);

template<typename TVisitor, typename T>
WString PrintAstJson(Ptr<T> ast)
{
	MemoryStream actualStream;
	{
		StreamWriter writer(actualStream);
		TVisitor visitor(writer);
		visitor.printAstCodeRange = false;
		visitor.printTokenCodeRange = false;
		visitor.Print(ast.Obj());
	}
	actualStream.SeekFromBegin(0);
	{
		StreamReader reader(actualStream);
		return reader.ReadToEnd();
	}
}

inline void AssertLines(const WString& expectedString, const WString& actualString)
{
	List<WString> expected, actual;
	{
		StringReader reader(expectedString);
		while (!reader.IsEnd())
		{
			expected.Add(reader.ReadLine());
		}
	}
	{
		StringReader reader(actualString);
		while (!reader.IsEnd())
		{
			actual.Add(reader.ReadLine());
		}
	}

	TEST_ASSERT(expected.Count() == actual.Count());
	for (vint i = 0; i < expected.Count(); i++)
	{
		auto se = expected[i];
		auto sa = actual[i];
		TEST_ASSERT(se == sa);
	}
}

template<typename TToken>
void AssertEscapingToken(const ParsingToken& raw, const ParsingToken& processed, const WString& spelling, const WString& value,
	vint start, vint end, vint index, TToken kind, vint codeIndex = -1)
{
	TEST_ASSERT(raw.value == spelling);
	TEST_ASSERT(processed.value == value);
	for (auto token : { &raw, &processed })
	{
		auto&& range = token->codeRange;
		TEST_ASSERT(range.start.index == start && range.start.row == 0 && range.start.column == start);
		TEST_ASSERT(range.end.index == end && range.end.row == 0 && range.end.column == end);
		TEST_ASSERT(range.codeIndex == codeIndex);
		TEST_ASSERT(token->index == index);
		TEST_ASSERT(token->token == (vint)kind);
	}
}

template<typename TJsonVisitor, typename TJsonReader, typename T>
void AssertAstJsonRoundtrip(Ptr<T> ast, const WString& astJson, const json::Parser& parser)
{
	auto jsonObject = json::JsonParse(astJson, parser).Cast<json::JsonObject>();
	TEST_ASSERT(jsonObject);
	auto restoredAst = TJsonReader().ReadJson(jsonObject.Obj()).template Cast<T>();
	TEST_ASSERT(restoredAst);
	auto restoredJson = PrintAstJson<TJsonVisitor>(restoredAst);
	AssertLines(astJson, restoredJson);
}

template<typename TVisitor, typename T>
void AssertAst(Ptr<T> ast, const wchar_t* output)
{
	auto actual = PrintAstJson<TVisitor>(ast);
	AssertLines(WString::Unmanaged(output), actual);
}

#endif
