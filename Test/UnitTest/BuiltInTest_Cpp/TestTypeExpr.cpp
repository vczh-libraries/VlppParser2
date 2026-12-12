#include "TestCppHelper.h"

class TypeTestParser : public cpp_parser::Parser
{
public:
	bool MeasureRecognition(ParserStates state, const WString& input, const WString& label)
	{
		List<RegexToken> tokens;
		Tokenize(input, tokens);
		TraceManager manager(*executable.Obj(), this, 1024);
		manager.Initialize((vint32_t)state);
		vint peak = 0;
		bool accepted = true;
		for (vint32_t i = 0; i < tokens.Count(); i++)
		{
			auto lookAhead = i + 1 == tokens.Count() ? nullptr : &tokens[i + 1];
			accepted = manager.Input(i, &tokens[i], lookAhead);
			if (peak < manager.concurrentCount) peak = manager.concurrentCount;
			if (!accepted) break;
		}

		bool ambiguity = false;
		accepted = accepted && manager.EndOfInput(ambiguity);

		// Both pools use zero-based indices. Sample once, then discard the manager.
		auto traces = manager.AllocateTrace()->allocatedIndex;
		auto stacks = manager.AllocateReturnStack()->allocatedIndex;
		TEST_PRINT(label + (accepted ? L" accepted" : L" rejected") + L" peak=" + itow(peak) + L" traces=" + itow(traces) + L" stacks=" + itow(stacks));
		return accepted;
	}
};

TEST_FILE
{
	TypeTestParser typeParser;

	TEST_CASE(L"Recognition cost of qualified types and repeated declarations")
	{
		bool recognizedInvalid = false;
		for (auto count : { 8, 16, 32 })
		{
			WString chain, pointers, members;
			for (vint i = 0; i < count; i++)
			{
				chain += L"::a";
				pointers += L"int* p;";
				members += L"T const ::C::*m;";
			}
			auto prefix = itow(count) + L" x ";
			TEST_ASSERT(typeParser.MeasureRecognition(ParserStates::_Type, chain + L"*", prefix + L"::a then *"));
			recognizedInvalid |= typeParser.MeasureRecognition(ParserStates::_Type, chain + L"::*", prefix + L"::a then ::*");
			TEST_ASSERT(typeParser.MeasureRecognition(ParserStates::_File, pointers, prefix + L"int* p;"));
			TEST_ASSERT(typeParser.MeasureRecognition(ParserStates::_File, members, prefix + L"T const ::C::*m;"));
		}
		TEST_ASSERT(!recognizedInvalid);
	});

	TEST_PARSER(L"TypeOrExpr", L"Identifier")
	{
		ParseTypeExpr<CppQualifiedName>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"PrimitiveExprs")
	{
		ParseTypeExpr<CppExprOnly>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"PrimitiveTypes")
	{
		ParseTypeExpr<CppTypeOnly>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"Types")
	{
		ParseTypeExpr<CppConstType, CppVolatileType>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"Name")
	{
		ParseTypeExpr<CppQualifiedName>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"Exprs")
	{
		ParseTypeExpr<CppExprOnly>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"Declarators_Anonymous")
	{
		ParseTypeExpr<CppDeclaratorType>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"LambdaExprs")
	{
		ParseTypeExpr<CppLambdaExpr>(parser, line);
	});
}
