#include "TestCppHelper.h"

TEST_FILE
{
	json::Parser jsonParser;
	WString indexName;
	WString caseName;
	List<ErrorType> errors;
	bool ready = false;
	bool traced = false;
	FilePath dirOutput = GetOutputDir(L"BuiltIn-Cpp");

	auto handlerOnError = GetCppParser().OnError.Add(
		[&](ErrorArgs& args)
		{
			errors.Add(args.error);
			args.throwError = true;

			TraceProcessingArgs tpArgs(args.tokens, args.executable, args.executor, false, TraceProcessingPhase::EndOfInput);
			GetCppParser().OnTraceProcessing(tpArgs);
		});

	auto handlerOnTraceProcessing = GetCppParser().OnTraceProcessing.Add(
		[&](TraceProcessingArgs& args)
		{
			traced = true;
			TEST_PRINT(L"Printing Trace-" + itow((vint)args.phase + 1) + L"[" + caseName + L"].txt ...");
			auto& traceManager = *dynamic_cast<TraceManager*>(args.executor);
			LogTraceManager(
				L"BuiltIn-Cpp",
				indexName + L"_" + caseName,
				args.executable,
				traceManager,
				args.phase,
				args.tokens,
				[=](vint32_t type) { return WString::Unmanaged(CppTypeName((CppClasses)type)); },
				[=](vint32_t field) { return WString::Unmanaged(CppFieldName((CppFields)field)); },
				[=](vint32_t token) { return WString::Unmanaged(CppTokenId((CppTokens)token)); },
				[=](vint32_t rule) { return WString::Unmanaged(ParserRuleName(rule)); },
				[=](vint32_t state) { return WString::Unmanaged(ParserStateLabel(state)); }
			);
			TEST_PRINT(L"Finished");
		});

	auto handlerOnReadyToExecute = GetCppParser().OnReadyToExecute.Add(
		[&](ReadyToExecuteArgs& args)
		{
			ready = true;
			TEST_PRINT(L"Printing Instructions[" + caseName + L"].txt ...");
			auto& traceManager = *dynamic_cast<TraceManager*>(args.executor);
			LogTraceExecution(
				L"BuiltIn-Cpp",
				indexName + L"_" + caseName,
				[=](vint32_t type) { return WString::Unmanaged(CppTypeName((CppClasses)type)); },
				[=](vint32_t field) { return WString::Unmanaged(CppFieldName((CppFields)field)); },
				[=](vint32_t token) { return WString::Unmanaged(CppTokenId((CppTokens)token)); },
				[&](IAstInsReceiver& receiver)
				{
					traceManager.ExecuteTrace(receiver, args.tokens);
				});
			TEST_PRINT(L"Finished");
		});

	auto runParser = [&]<typename T>(const wchar_t* _indexName, const wchar_t* _caseName, auto parse)
	{
		indexName = WString::Unmanaged(_indexName);
		caseName = WString::Unmanaged(_caseName);
		auto ast = parse();
		auto astJson = PrintAstJson<json_visitor::AstVisitor>(ast);
		File(dirOutput / (L"Output[" + indexName + L"_" + caseName + L"].json")).WriteAllText(astJson, true, BomEncoder::Utf8);
		auto typedAst = ast.template Cast<T>();
		TEST_ASSERT(typedAst);
		AssertAstJsonRoundtrip<json_visitor::AstVisitor, json_reader::AstVisitor>(typedAst, astJson, jsonParser);
		return typedAst;
	};

	auto traceType = [&](const wchar_t* label, const WString& input, const WString& base)
	{
		auto type = runParser.operator()<CppDeclaratorType>(L"Type", label, [&]() { return GetCppParser().Parse_Type(input); });
		TEST_ASSERT(type->type);
		TEST_ASSERT(type->type->codeRange.start.index == 0);
		TEST_ASSERT(type->type->codeRange.end.index == base.Length() - 1);
		TEST_ASSERT(input.Left(base.Length()) == base);
		return type;
	};

	TEST_CASE(L"::a::b::c*")
	{
		auto type = traceType(L"QualifiedPointer", L"::a::b::c*", L"::a::b::c");
		AssertName(type->type, CppQualifiedNameKinds::Root, { L"a", L"b", L"c" });
		auto decl = AssertPrefix(type->declarator, { CppAdvancedTypeKinds::Pointer });
		TEST_ASSERT(!decl->innerDeclarator && !decl->funcPart);
	});

	TEST_CASE(L"::a::b::c::*")
	{
		indexName = L"Type";
		caseName = L"InvalidQualifiedPointer";
		errors.Clear();
		ready = false;
		traced = false;
		TEST_ERROR(GetCppParser().Parse_Type(L"::a::b::c::*"));
		TEST_ASSERT(errors.Count() == 1);
		TEST_ASSERT(errors[0] == ErrorType::InvalidToken || errors[0] == ErrorType::InputIncomplete);
		TEST_ASSERT(traced && !ready);
	});

	TEST_CASE(L"::a(::b::c::*)")
	{
		auto type = traceType(L"NestedMember", L"::a(::b::c::*)", L"::a");
		AssertName(type->type, CppQualifiedNameKinds::Root, { L"a" });
		auto outer = AssertPrefix(type->declarator, {});
		TEST_ASSERT(!outer->funcPart);
		auto inner = AssertMemberPointer(outer->innerDeclarator, CppQualifiedNameKinds::Root, { L"b", L"c" });
		TEST_ASSERT(!inner->innerDeclarator && !inner->funcPart);
	});

	auto traceParameter = [&](const wchar_t* label, const WString& input)
	{
		auto type = traceType(label, input, L"::a");
		AssertName(type->type, CppQualifiedNameKinds::Root, { L"a" });
		auto outer = AssertPrefix(type->declarator, {});
		TEST_ASSERT(!outer->innerDeclarator);
		auto func = RequireCppNode<CppDeclaratorFunctionPartCommon>(outer->funcPart);
		TEST_ASSERT(func->parameters.Count() == 1);
		return RequireCppNode<CppVariablesDeclaration>(func->parameters[0]);
	};

	TEST_CASE(L"::a(::b::c*)")
	{
		auto parameter = traceParameter(L"PointerParameter", L"::a(::b::c*)");
		AssertName(parameter->type, CppQualifiedNameKinds::Root, { L"b", L"c" });
		AssertPrefix(FirstPart(parameter)->declarator, { CppAdvancedTypeKinds::Pointer });
	});

	TEST_CASE(L"::a(int ::b::c::*)")
	{
		auto parameter = traceParameter(L"MemberParameter", L"::a(int ::b::c::*)");
		TEST_ASSERT(RequireCppNode<CppPrimitiveType>(parameter->type)->literal1.value == L"int");
		AssertMemberPointer(FirstPart(parameter)->declarator, CppQualifiedNameKinds::Root, { L"b", L"c" });
	});

	TEST_CASE(L"T (::C::*)() const")
	{
		auto type = traceType(L"NestedMemberFunction", L"T (::C::*)() const", L"T");
		AssertName(type->type, CppQualifiedNameKinds::Context, { L"T" });
		auto outer = AssertPrefix(type->declarator, {});
		AssertMemberPointer(outer->innerDeclarator, CppQualifiedNameKinds::Root, { L"C" });
		auto func = RequireCppNode<CppDeclaratorFunctionPartCommon>(outer->funcPart);
		TEST_ASSERT(func->parameters.Count() == 0);
		TEST_ASSERT(func->keywords.Count() == 1);
		TEST_ASSERT(func->keywords[0]->keyword.value == L"const");
	});

	TEST_CASE(L"Declarator boundaries after primitive, named and cv-qualified bases")
	{
		auto pointer = traceType(L"BuiltinPointer", L"int*", L"int");
		TEST_ASSERT(RequireCppNode<CppPrimitiveType>(pointer->type)->literal1.value == L"int");
		AssertPrefix(pointer->declarator, { CppAdvancedTypeKinds::Pointer });

		auto builtin = traceType(L"GlobalMember", L"int ::C::*", L"int");
		TEST_ASSERT(RequireCppNode<CppPrimitiveType>(builtin->type)->literal1.value == L"int");
		AssertMemberPointer(builtin->declarator, CppQualifiedNameKinds::Root, { L"C" });

		auto named = traceType(L"RelativeMember", L"T C::*", L"T");
		AssertName(named->type, CppQualifiedNameKinds::Context, { L"T" });
		AssertMemberPointer(named->declarator, CppQualifiedNameKinds::Context, { L"C" });

		auto cv = traceType(L"TrailingConst", L"T const ::C::*", L"T const");
		AssertName(RequireCppNode<CppConstType>(cv->type)->type, CppQualifiedNameKinds::Context, { L"T" });
		AssertMemberPointer(cv->declarator, CppQualifiedNameKinds::Root, { L"C" });
	});

	TEST_CASE(L"Placeholder declarations")
	{
		auto p = runParser.operator()<CppFile>(L"File", L"AutoMember", [&]() { return GetCppParser().Parse_File(L"auto::b::c::*p = &b::c::m;"); });
		TEST_ASSERT(p->decls.Count() == 1);
		auto vars = RequireCppNode<CppVariablesDeclaration>(p->decls[0]);
		AssertAuto(vars->type);
		AssertMemberPointer(FirstPart(vars)->declarator, CppQualifiedNameKinds::Root, { L"b", L"c" });

		auto x = runParser.operator()<CppFile>(L"File", L"DecltypeAuto", [&]() { return GetCppParser().Parse_File(L"decltype(auto) x = 1;"); });
		TEST_ASSERT(x->decls.Count() == 1);
		AssertDecltypeAuto(RequireCppNode<CppVariablesDeclaration>(x->decls[0])->type);
	});

	TEST_CASE(L"true")
	{
		runParser.operator()<CppPrimitiveExprLiteral>(L"TypeOrExpr", L"TrueExpr", [&]() { return GetCppParser().Parse_TypeOrExpr(L"true"); });
	});

	TEST_CASE(L"Call with raw string literals")
	{
		auto call = runParser.operator()<CppCallExpr>(L"TypeOrExpr", L"RawStringCall", [&]()
		{
			return GetCppParser().Parse_TypeOrExpr(LR"cpp(call(R"(a)", LR"tag(b)"b)tag", uR"(c\c)", UR"(d)" R"(D)", "e" u8R"(E)"))cpp");
		});
		TEST_ASSERT(call->arguments.Count() == 5);
		for (auto&& [argument, index] : indexed(call->arguments))
		{
			auto literal = argument.Cast<CppStringLiteral>();
			TEST_ASSERT(literal);
			TEST_ASSERT(literal->fragments.Count() == (index < 3 ? 1 : 2));
		}
	});

	TEST_CASE(L"int")
	{
		runParser.operator()<CppPrimitiveType>(L"TypeOrExpr", L"IntType", [&]() { return GetCppParser().Parse_TypeOrExpr(L"int"); });
	});

	TEST_CASE(L"int*")
	{
		runParser.operator()<CppDeclaratorType>(L"TypeOrExpr", L"PointerOfInt", [&]() { return GetCppParser().Parse_TypeOrExpr(L"int*"); });
	});

	TEST_CASE(L"Name")
	{
		runParser.operator() <CppQualifiedName> (L"TypeOrExpr", L"Name", [&]() { return GetCppParser().Parse_TypeOrExpr(L"Name"); });
	});
	
	TEST_CASE(L"Name<int>")
	{
		runParser.operator()<CppQualifiedName>(L"TypeOrExpr", L"NameOfInt", [&]() { return GetCppParser().Parse_TypeOrExpr(L"Name<int>"); });
	});
	
	TEST_CASE(L"Name<A...>")
	{
		runParser.operator()<CppQualifiedName>(L"TypeOrExpr", L"NameOfAs", [&]() { return GetCppParser().Parse_TypeOrExpr(L"Name<A...>"); });
	});
	
	TEST_CASE(L"sizeof a()")
	{
		runParser.operator()<CppSizeofExpr>(L"TypeOrExpr", L"SizeofA", [&]() { return GetCppParser().Parse_TypeOrExpr(L"sizeof a()"); });
	});
	
	TEST_CASE(L"[]<typename T, class ...U = int>{}")
	{
		runParser.operator()<CppLambdaExpr>(L"TypeOrExpr", L"LambdaGeneric", [&]() { return GetCppParser().Parse_TypeOrExpr(L"[]<typename T, class ...U = int>{}"); });
	});
	
	TEST_CASE(L"(T)(a)")
	{
		runParser.operator()<CppTypeOrExprToResolve>(L"TypeOrExpr", L"CallOrCast", [&]() { return GetCppParser().Parse_TypeOrExpr(L"(T)(a)"); });
	});
	
	TEST_CASE(L"T*{a}")
	{
		runParser.operator()<CppBinaryExpr>(L"TypeOrExpr", L"Multiply", [&]() { return GetCppParser().Parse_TypeOrExpr(L"T*{a}"); });
	});
	
	TEST_CASE(L"A<B>::C")
	{
		auto ast = runParser.operator()<CppTypeOrExprToResolve>(L"TypeOrExpr", L"BExprOrQName", [&]() { return GetCppParser().Parse_TypeOrExpr(L"A<B>::C"); });
		AssertAmbiguousBranches<CppQualifiedName, CppBinaryExpr>::AssertCandidates(ast->candidates);
	});

	TEST_CASE(L"Name<a < b>")
	{
		runParser.operator()<CppTypeOrExprToResolve>(L"TypeOrExpr", L"BExprOrQName2", [&]() { return GetCppParser().Parse_TypeOrExpr(L"Name<a < b>"); });
	});

	auto checkAmbiguousArgument = [&](const wchar_t* label, const WString& input, vint ellipsis)
	{
		auto type = runParser.operator()<CppDeclaratorType>(L"TypeOrExpr", label, [&]() { return GetCppParser().Parse_TypeOrExpr(input); });
		auto decl = AssertPrefix(type->declarator, {});
		auto func = RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
		TEST_ASSERT(func->parameters.Count() == 1);
		auto parameter = RequireCppNode<CppVariablesDeclaration>(func->parameters[0]);
		auto alternatives = RequireCppNode<CppDeclaratorToResolve>(FirstPart(parameter)->declarator);
		TEST_ASSERT(alternatives->candidates.Count() == 2);

		bool foundFunction = false;
		bool foundNested = false;
		for (auto candidate : alternatives->candidates)
		{
			auto arg = AssertPrefix(candidate, {});
			TEST_ASSERT(arg->codeRange.start.index == ellipsis - 1);
			TEST_ASSERT(arg->codeRange.end.index == ellipsis + 3);
			if (arg->funcPart)
			{
				TEST_ASSERT(!arg->innerDeclarator);
				auto suffix = RequireCppNode<CppDeclaratorFunctionPartCommon>(arg->funcPart);
				TEST_ASSERT(suffix->parameters.Count() == 0);
				TEST_ASSERT(suffix->variadic.value == L"...");
				TEST_ASSERT(suffix->variadic.codeRange.start.index == ellipsis);
				foundFunction = true;
			}
			else
			{
				auto inner = AssertPrefix(arg->innerDeclarator, {});
				TEST_ASSERT(inner->variadic.value == L"...");
				TEST_ASSERT(inner->variadic.codeRange.start.index == ellipsis);
				foundNested = true;
			}
		}
		TEST_ASSERT(foundFunction && foundNested);
	};

	TEST_CASE(L"void(int(...))")
	{
		checkAmbiguousArgument(L"AmbiguousArgument", L"void(int(...))", 9);
	});

	TEST_CASE(L"void(T(...))")
	{
		checkAmbiguousArgument(L"AmbiguousNamedArgument", L"void(T(...))", 7);
	});

	TEST_CASE(L"A<B>C;")
	{
		runParser.operator()<CppStatementToResolve>(L"Stat", L"AmbiguousStat", [&]() { return GetCppParser().Parse_Stat(L"A<B>C;"); });
	});

	TEST_CASE(L"while(int a = 0);")
	{
		runParser.operator() <CppWhileStat> (L"Stat", L"WhileStatement", [&]() { return GetCppParser().Parse_Stat(L"while(int a = 0);"); });
	});

	TEST_CASE(L"class X{};")
	{
		runParser.operator()<CppFile>(L"File", L"SimpleClass", [&]() { return GetCppParser().Parse_File(L"class X{};"); });
	});

	TEST_CASE(L"A X();")
	{
		runParser.operator()<CppFile>(L"File", L"AmbiguousDecl", [&]() { return GetCppParser().Parse_File(L"A X();"); });
	});

	TEST_CASE(L"A::B::X(){}")
	{
		auto file = runParser.operator()<CppFile>(L"File", L"AmbiguousDecl2", [&]() { return GetCppParser().Parse_File(L"A::B::X(){}"); });
		TEST_ASSERT(file->decls.Count() == 1);
		auto vars = AssertQualifiedFunction(file->decls[0], CppQualifiedNameKinds::Context, { L"A", L"B" }, L"X");
		TEST_ASSERT(!vars->type);
	});

	TEST_CASE(L"namespace {A::B::X(){}}")
	{
		auto file = runParser.operator()<CppFile>(L"File", L"AmbiguousDecl3", [&]() { return GetCppParser().Parse_File(L"namespace {A::B::X(){}}"); });
		TEST_ASSERT(file->decls.Count() == 1);
		auto ns = RequireCppNode<CppNamespaceDeclaration>(file->decls[0]);
		TEST_ASSERT(ns->decls.Count() == 1);
		auto vars = AssertQualifiedFunction(ns->decls[0], CppQualifiedNameKinds::Context, { L"A", L"B" }, L"X");
		TEST_ASSERT(!vars->type);
	});

	TEST_CASE(L"template<>A::B::C::D(){}")
	{
		auto file = runParser.operator()<CppFile>(L"File", L"AmbiguousDecl4", [&]() { return GetCppParser().Parse_File(L"template<>A::B::C::D(){}"); });
		TEST_ASSERT(file->decls.Count() == 1);
		auto generic = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
		auto vars = AssertQualifiedFunction(generic->decl, CppQualifiedNameKinds::Context, { L"A", L"B", L"C" }, L"D");
		TEST_ASSERT(!vars->type);
	});

	TEST_CASE(L"int main() {A X();}")
	{
		runParser.operator()<CppFile>(L"File", L"AmbiguousStat", [&]() { return GetCppParser().Parse_File(L"int main() {A X();}"); });
	});

	TEST_CASE(L"template<typename T = X()> struct S{};")
	{
		runParser.operator()<CppFile>(L"File", L"AmbiguousGenericParameter", [&]() { return GetCppParser().Parse_File(L"template<typename T = X()> struct S{};"); });
	});

	TEST_CASE(L"struct S<X()>;")
	{
		runParser.operator()<CppFile>(L"File", L"AmbiguousGenericArgument", [&]() { return GetCppParser().Parse_File(L"struct S<X()>;"); });
	});

	GetCppParser().OnError.Remove(handlerOnError);
	GetCppParser().OnTraceProcessing.Remove(handlerOnTraceProcessing);
	GetCppParser().OnReadyToExecute.Remove(handlerOnReadyToExecute);
}
