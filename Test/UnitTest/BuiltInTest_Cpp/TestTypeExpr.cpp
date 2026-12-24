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
	TEST_CASE(L"Only nonempty braced lists allow a trailing comma or a designator")
	{
		auto& parser = GetCppParser();
		for (auto input : { L"{,}", L"{1,,}", L"f(1,)", L"f(.x = 1)", L"U >> {}", L"T*{a}" })
		{
			CheckRecognition(parser, false, [&]() { return parser.Parse_Expr(input); });
		}
		for (auto input : { L"auto [] = pair;", L"auto [x, y];" })
		{
			CheckRecognition(parser, false, [&]() { return parser.Parse_File(input); });
		}
	});

	TEST_CASE(L"Parentheses and postfix operands of sizeof")
	{
		auto& parser = GetCppParser();
		auto product = RequireCppNode<CppBinaryExpr>(parser.Parse_Expr(L"sizeof (int) * p"));
		TEST_ASSERT(product->op == CppOperators::Mul);
		RequireCppNode<CppPrimitiveType>(RequireCppNode<CppSizeofExpr>(product->left)->argument);
		for (auto code : { L"sizeof...(Ts)", L"sizeof... Ts" })
		{
			auto size = RequireCppNode<CppSizeofExpr>(parser.Parse_Expr(code));
			TEST_ASSERT(size->variadic.value == L"...");
			AssertName(size->argument, CppQualifiedNameKinds::Context, { L"Ts" });
		}
		for (WString code : { L"sizeof(int())", L"sizeof(int(a))" })
		{
			auto size = RequireCppNode<CppSizeofExpr>(parser.Parse_Expr(code));
			auto operand = RequireCppNode<CppTypeOrExprToResolve>(size->argument);
			AssertAmbiguousBranches<CppCallExpr, CppDeclaratorType>::AssertCandidates(operand->candidates);
			auto call = From(operand->candidates).FindType<CppCallExpr>().First();
			TEST_ASSERT(call->arguments.Count() == (code == L"sizeof(int())" ? 0 : 1));
			if (call->arguments.Count()) AssertSource(code, call->arguments[0], L"a");
		}
	});

	TEST_CASE(L"Recognition cost of a yield at the start of a function body")
	{
		auto& parser = GetCppParser();
		for (WString keyword : { L"return", L"throw", L"co_yield" })
		{
			auto statement = keyword + L" state->values.Get(index++)->Value(); ";
			for (vint count : { 1, 8, 16 })
			{
				WString body;
				for (vint i = 0; i < count; i++) body += statement;
				auto label = keyword + L" x " + itow(count);
				TEST_ASSERT(parser.MeasureRecognition(ParserStates::_File, L"task f() { " + body + L"}", label));
				// The first semicolon rules out a braced initializer after the declarator.
				TEST_ASSERT(parser.MeasureRecognition(ParserStates::_File, L"task f() { ; " + body + L"}", label + L" after ;"));
			}
		}
	});

	TEST_CASE(L"Recognition cost of declaration semicolons")
	{
		auto& parser = GetCppParser();
		for (vint count : { 1, 8, 16, 32 })
		{
			WString semis, markers, declarations;
			for (vint i = 0; i < count; i++)
			{
				semis += L";";
				markers += L"[[indexer::marker]];";
				declarations += L"[[maybe_unused]] int v" + itow(i) + L";";
			}
			auto probe = [&](const WString& name, const WString& input)
			{
				TEST_ASSERT(parser.MeasureRecognition(ParserStates::_File, input, name + L" x " + itow(count)));
			};
			probe(L"Typed", L"struct X { void f() {}" + semis + L" };");
			probe(L"Constructor", L"struct X { X(T) {}" + semis + L" };");
			probe(L"Access", L"struct X { public: " + semis + L" int n; };");
			probe(L"Linkage", L"extern \"C\" int n" + semis);
			probe(L"Template", L"template<class T> void f(T)" + semis);
			probe(L"Nested", L"extern \"C++\" template<class T> void f(T)" + semis);
			probe(L"Markers", markers + L"int n;" + markers);
			probe(L"Attributed", declarations);
		}
	});

	TEST_CASE(L"Type traits, dependent names and terminal identifiers")
	{
		auto& parser = GetCppParser();
		WString input = L"__is_convertible_to(const volatile T*, const volatile U*)";
		auto trait = RequireCppNode<CppTypeTraitExpr>(parser.Parse_Expr(input));
		TEST_ASSERT(trait->types.Count() == 2);
		AssertSource(input, trait->types[0], L"const volatile T*");
		AssertSource(input, trait->types[1], L"const volatile U*");
		auto bare = RequireCppNode<CppTypeTraitExpr>(parser.Parse_Expr(L"__is_convertible_to(T, U)"));
		AssertName(bare->types[0], CppQualifiedNameKinds::Context, { L"T" });
		auto call = RequireCppNode<CppCallExpr>(parser.Parse_Expr(L"convertible(x, y)"));
		TEST_ASSERT(call->arguments.Count() == 2);
		for (auto text : { L"Apply<T::template Rebind, int>", L"Apply<T::template Rebind<U>, int>" })
		{
			auto type = RequireCppNode<CppQualifiedName>(parser.Parse_Type(text));
			auto argument = AssertName(RequireArgumentList(type->arguments)[0], CppQualifiedNameKinds::Context, { L"T", L"Rebind" });
			TEST_ASSERT(argument->templateKeyword.value == L"template");
			TEST_ASSERT((argument->arguments != nullptr) == (WString(text).IndexOf(L'U') != -1));
		}
		auto type = RequireCppNode<CppQualifiedName>(parser.Parse_Type(L"Apply<_Add_qualifiers<_Ty1>::template _Apply, _Add_qualifiers<_Ty2>::template _Apply>"));
		auto&& args = RequireArgumentList(type->arguments);
		TEST_ASSERT(args.Count() == 2);
		for (auto arg : args)
		{
			auto name = AssertName(arg, CppQualifiedNameKinds::Context, { L"_Add_qualifiers", L"_Apply" });
			TEST_ASSERT(!name->arguments && name->templateKeyword.value == L"template");
		}

		auto member = [&](const WString& code, CppOperators op)
		{
			auto outer = RequireCppNode<CppCallExpr>(parser.Parse_Expr(code));
			auto access = RequireCppNode<CppBinaryExpr>(outer->operand);
			TEST_ASSERT(access->op == op);
			return RequireCppNode<CppQualifiedName>(access->right)->id;
		};
		RequireCppNode<CppOperatorTypeIdentifier>(member(L"object.operator int()", CppOperators::Member));
		RequireCppNode<CppDecltypeDtorIdentifier>(member(L"object.~decltype(value)()", CppOperators::Member));
		auto dot = member(L"object.~Type()", CppOperators::Member);
		auto arrow = member(L"pointer->~Type()", CppOperators::Pointer);
		for (auto id : { dot, arrow })
		{
			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(id)->kind == CppNameKinds::Dtor);
		}
		TEST_ASSERT(RequireCppNode<CppPrefixUnaryExpr>(parser.Parse_Expr(L"~x"))->op == CppOperators::Revert);
		CheckRecognition(parser, false, [&]() { return parser.Parse_Expr(L"object.~Type::member()"); });
	});

	TEST_CASE(L"Fold directions, delimiters and operators")
	{
		auto& parser = GetCppParser();
		const wchar_t* operators[] = {
			L".*", L"->*", L"*", L"/", L"%", L"+", L"-", L"<<", L">>", L"<", L">", L"<=", L">=", L"==", L"!=", L"&",
			L"^", L"|", L"&&", L"||", L"=", L"*=", L"/=", L"%=", L"+=", L"-=", L"<<=", L">>=", L"&=", L"|=", L"^=", L","
		};
		SortedList<CppOperators> seen;
		for (auto op : operators)
		{
			auto code = L"(values " + WString::Unmanaged(op) + L" ...)";
			auto fold = RequireCppNode<CppFoldExpr>(parser.Parse_Expr(code));
			TEST_ASSERT(fold->left && fold->leftOp && !fold->rightOp && !fold->right);
			AssertSource(code, fold->leftOp, op);
			TEST_ASSERT(!seen.Contains(fold->leftOp->op));
			seen.Add(fold->leftOp->op);
		}
		auto unary = RequireCppNode<CppFoldExpr>(parser.Parse_Expr(L"(... + arguments)"));
		TEST_ASSERT(!unary->left && !unary->leftOp && unary->rightOp->op == CppOperators::Plus && unary->right);
		auto binary = RequireCppNode<CppFoldExpr>(parser.Parse_Expr(L"(values | ... | init)"));
		TEST_ASSERT(binary->leftOp->op == CppOperators::BitwiseOr && binary->rightOp->op == binary->leftOp->op);
		AssertName(binary->left, CppQualifiedNameKinds::Context, { L"values" });
		AssertName(binary->right, CppQualifiedNameKinds::Context, { L"init" });
		auto fold = RequireCppNode<CppFoldExpr>(parser.Parse_Expr(L"(is_same_v<_Ty, _Types> || ...)"));
		TEST_ASSERT(fold->leftOp->op == CppOperators::Or && fold->variadic.value == L"...");
	});

	TEST_CASE(L"Allocation type, placement, dimensions and initializer")
	{
		auto& parser = GetCppParser();
		auto allocation = [&](const WString& code)
		{
			auto expr = RequireCppNode<CppNewExpr>(parser.Parse_Expr(code));
			AssertSource(code, expr, code);
			TEST_ASSERT(expr->type.Count() == 1);
			return expr;
		};
		RequireCppNode<CppPrimitiveType>(allocation(L"new int")->type[0]);
		RequireCppNode<CppConstType>(allocation(L"new const Type")->type[0]);
		auto pointer = RequireCppNode<CppDeclaratorType>(allocation(L"new Type*")->type[0]);
		AssertPrefix(pointer->declarator, { CppAdvancedTypeKinds::Pointer });
		auto array = [&](const WString& code, bool parens, vint placement, vint dimensions)
		{
			auto expr = allocation(code);
			TEST_ASSERT(expr->placementArguments.Count() == placement);
			TEST_ASSERT((expr->typeOpen.value == L"(") == parens);
			auto type = RequireCppNode<CppDeclaratorType>(expr->type[0]);
			auto decl = RequireCppNode<CppDeclaratorCommon>(type->declarator);
			TEST_ASSERT(decl->arrayParts.Count() == dimensions);
			return decl;
		};
		TEST_ASSERT(allocation(L"new (Type)")->typeOpen.value == L"(");
		array(L"new (Type[count])", true, 0, 1);
		array(L"new (storage) unsigned long[count]", false, 1, 1);
		auto pointers = array(L"new Type*[count]", false, 0, 1);
		TEST_ASSERT(pointers->advancedTypes[0]->kind == CppAdvancedTypeKinds::Pointer);
		auto wide = array(L"new wchar_t[bufferLength + 1]", false, 0, 1);
		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(wide->arrayParts[0]->argument)->op == CppOperators::Plus);
		array(L"::new Type[3][4]{1, 2}", false, 0, 2);
		auto global = allocation(L"::new Type[3][4]{1, 2}");
		TEST_ASSERT(global->scope == CppOperatorScope::Root);
		TEST_ASSERT(RequireCppNode<CppBraceExprCommon>(RequireCppNode<CppVarBraceInit>(global->init)->braces)->arguments.Count() == 2);
		auto both = RequireCppNode<CppTypeOrExprToResolve>(parser.Parse_Expr(L"new (T)(x)"));
		TEST_ASSERT(both->candidates.Count() == 2);
		for (auto candidate : both->candidates)
		{
			auto expr = RequireCppNode<CppNewExpr>(candidate);
			TEST_ASSERT((expr->placementArguments.Count() == 1) != (expr->init != nullptr));
		}
		auto logical = RequireCppNode<CppBinaryExpr>(parser.Parse_Expr(L"new T && (p)"));
		TEST_ASSERT(logical->op == CppOperators::And);
		RequireCppNode<CppNewExpr>(logical->left);
	});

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

	TEST_CASE(L"Classify bases with __declspec after a leading qualifier")
	{
		typeParser.CheckBase(L"const __declspec(selectany) Default", true, false);
		typeParser.CheckBase(L"volatile __declspec(deprecated) N::T", true, false);
		typeParser.CheckBase(L"__unaligned __declspec(deprecated) T", true, false);
		typeParser.CheckBase(L"const __declspec(selectany) int", false, true);
		typeParser.CheckBase(L"volatile __declspec(deprecated) int", false, true);
		typeParser.CheckBase(L"__unaligned __declspec(deprecated) int", false, true);
		typeParser.CheckBase(L"const __declspec(selectany) Default volatile", false, true);
		typeParser.CheckBase(L"__declspec(selectany) Default", false, false);
		typeParser.CheckBase(L"const __declspec(selectany)", false, false);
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
		auto&& args = RequireArgumentList(name->arguments);
		TEST_ASSERT(args.Count() == 1);
		AssertName(args[0], CppQualifiedNameKinds::Root, { L"U" });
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
			if (kind == CppCallKinds::Brace)
			{
				TEST_ASSERT(RequireCppNode<CppBraceExprCommon>(call->braces)->arguments.Count() == 1);
				TEST_ASSERT(call->arguments.Count() == 0);
			}
			else
			{
				TEST_ASSERT(!call->braces && call->arguments.Count() == 1);
			}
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
		ParseTypeExpr<CppConstType, CppVolatileType, CppUnalignedType, CppAttributedType>(parser, line);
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
