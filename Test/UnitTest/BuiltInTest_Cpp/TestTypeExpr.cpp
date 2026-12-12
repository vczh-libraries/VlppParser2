#include "TestCppHelper.h"

void CppTestParser::CheckBase(const WString& input, bool named, bool other)
{
	CheckRecognition(*this, named, [&]()
	{
		return ParseWithString<CppTypeOrExpr, ParserStates::_TypeBeforeDeclarator_EndingWithQName>(input, this, -1);
	});
	CheckRecognition(*this, other, [&]()
	{
		return ParseWithString<CppTypeOrExpr, ParserStates::_TypeBeforeDeclarator_Else>(input, this, -1);
	});
}

bool CppTestParser::MeasureRecognition(ParserStates state, const WString& input, const WString& label)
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

TEST_FILE
{
	auto& typeParser = GetCppParser();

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

	TEST_CASE(L"Classify each complete base by its ending")
	{
		for (auto input : {
			L"T", L"::a::b::c", L"T<X>", L"typename T::U", L"const volatile T",
			L"decltype(x)", L"decltype((x))", L"decltype(auto(1))", L"decltype(x)::T",
			L"decltype(x + y)", L"decltype(f(auto(1)))", L"decltype(a > b)" })
		{
			TEST_PRINT(WString(input));
			typeParser.CheckBase(input, true, false);
		}
		for (auto input : {
			L"int", L"const int", L"auto", L"const auto", L"decltype(auto)", L"decltype(/*gap*/auto)",
			L"T const", L"const T volatile", L"T<X> const volatile", L"decltype(x) const",
			L"typename T::U const", L"volatile T const", L"decltype(auto(1)) volatile" })
		{
			TEST_PRINT(WString(input));
			typeParser.CheckBase(input, false, true);
		}
		AssertDecltypeAuto(typeParser.Parse_Type(L"decltype(auto)"));
		auto name = RequireCppNode<CppQualifiedName>(typeParser.Parse_Type(L"decltype(auto(1))"));
		TEST_ASSERT(name->kind == CppQualifiedNameKinds::Decltype);
		AssertAuto(RequireCppNode<CppCallExpr>(name->expr)->operand);
	});

	TEST_CASE(L"Do not split a type name at a global qualifier")
	{
		for (auto input : { L"::a::b::c::*", L"::a /*gap*/ ::b::c::*", L"::a::b::*", L"const T ::C::*" })
		{
			TEST_PRINT(WString(input));
			CheckRecognition(typeParser, false, [&]() { return typeParser.Parse_Type(input); });
			CheckRecognition(typeParser, false, [&]() { return typeParser.Parse_TypeOrExpr(input); });
		}
		for (auto input : { L"T<X> ::C::*", L"typename T::U ::C::*", L"decltype(x) ::C::*", L"decltype(x)::T ::C::*" })
		{
			TEST_PRINT(WString(input));
			CheckRecognition(typeParser, false, [&]() { return typeParser.Parse_Type(input); });
		}

		auto type = RequireCppNode<CppDeclaratorType>(typeParser.Parse_Type(L"T C< ::U>::*"));
		AssertName(type->type, CppQualifiedNameKinds::Context, { L"T" });
		auto decl = AssertMemberPointer(type->declarator, CppQualifiedNameKinds::Context, { L"C" });
		auto name = RequireCppNode<CppQualifiedName>(decl->advancedTypes[0]->argument);
		TEST_ASSERT(name->arguments && name->arguments->arguments.Count() == 1);
		AssertName(name->arguments->arguments[0], CppQualifiedNameKinds::Root, { L"U" });
	});

	TEST_CASE(L"Keep conversion target syntax inside the terminal identifier")
	{
		for (WString target : { L"int", L"int const", L"int*", L"int* const", L"N::T" })
		{
			auto input = L"C::operator " + target;
			TEST_PRINT(input);
			typeParser.CheckBase(input, false, false);
			CheckRecognition(typeParser, false, [&]() { return typeParser.Parse_Type(input); });

			for (auto ast : { typeParser.Parse_Expr(input), typeParser.Parse_TypeOrExpr(input) })
			{
				auto name = RequireCppNode<CppQualifiedName>(ast);
				TEST_ASSERT(name->kind == CppQualifiedNameKinds::Member);
				AssertName(name->parent, CppQualifiedNameKinds::Context, { L"C" });
				auto type = RequireCppNode<CppOperatorTypeIdentifier>(name->id)->type;
				if (target == L"N::T")
				{
					AssertName(type, CppQualifiedNameKinds::Context, { L"N", L"T" });
					continue;
				}
				if (target == L"int const")
				{
					type = RequireCppNode<CppConstType>(type)->type;
				}
				else if (target == L"int*" || target == L"int* const")
				{
					auto decorated = RequireCppNode<CppDeclaratorType>(type);
					if (target == L"int*")
					{
						AssertPrefix(decorated->declarator, { CppAdvancedTypeKinds::Pointer });
					}
					else
					{
						AssertPrefix(decorated->declarator, { CppAdvancedTypeKinds::Pointer, CppAdvancedTypeKinds::Const });
					}
					type = decorated->type;
				}
				TEST_ASSERT(RequireCppNode<CppPrimitiveType>(type)->literal1.value == L"int");
			}
		}
	});

	TEST_CASE(L"Placeholder construction in expressions")
	{
		auto checkCall = [](Ptr<CppTypeOrExpr> ast, CppCallKinds kind)
		{
			auto call = RequireCppNode<CppCallExpr>(ast);
			TEST_ASSERT(call->kind == kind);
			TEST_ASSERT(call->arguments.Count() == 1);
			AssertAuto(call->operand);
		};
		AssertAuto(typeParser.Parse_TypeOrExpr(L"auto"));
		checkCall(typeParser.Parse_Expr(L"auto(1)"), CppCallKinds::Parenthesis);
		checkCall(typeParser.Parse_Expr(L"auto{1}"), CppCallKinds::Brace);
		auto sum = RequireCppNode<CppBinaryExpr>(typeParser.Parse_Expr(L"auto(1) + auto{2}"));
		TEST_ASSERT(sum->op == CppOperators::Plus);
		checkCall(sum->left, CppCallKinds::Parenthesis);
		checkCall(sum->right, CppCallKinds::Brace);
		auto allocation = RequireCppNode<CppNewExpr>(typeParser.Parse_Expr(L"new auto(1)"));
		TEST_ASSERT(allocation->type.Count() == 1);
		AssertAuto(allocation->type[0]);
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