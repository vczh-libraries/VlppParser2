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
		errors.Clear();
		traced = ready = false;
		auto ast = parse();
		TEST_ASSERT(traced && ready && errors.Count() == 0);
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
	
	TEST_CASE(L"T*U{a}")
	{
		runParser.operator()<CppBinaryExpr>(L"TypeOrExpr", L"Multiply", [&]() { return GetCppParser().Parse_TypeOrExpr(L"T*U{a}"); });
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

	TestDeclParser(L"Generic_Decls", L"Function_Requires.txt", [&](cpp_parser::Parser& parser, const WString& lines)
	{
		auto traceTemplate = [&](const wchar_t* label, const WString& input)
		{
			TEST_ASSERT(GetCppParser().MeasureRecognition(ParserStates::_File, input, L"File_" + WString::Unmanaged(label)));
			auto file = runParser.operator()<CppFile>(L"File", label, [&]() { return parser.Parse_File(input); });
			TEST_ASSERT(file->decls.Count() == 1);
			auto generic = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
			auto header = generic->genericHeader;
			TEST_ASSERT(header && header->parameters.Count() == 2);
			RequireCppNode<CppOrdinaryGenericParameter>(header->parameters[1]);

			auto body = RequireCppNode<CppRequiresExpr>(header->constraint);
			TEST_ASSERT(body->parameters.Count() == 2 && body->requirements.Count() == 4);
			for (auto requirement : body->requirements)
			{
				TEST_ASSERT(input[requirement->codeRange.end.index] == L';');
				TEST_ASSERT(requirement->codeRange.start.index > body->codeRange.start.index);
				TEST_ASSERT(requirement->codeRange.end.index < body->codeRange.end.index);
			}
			auto type = RequireCppNode<CppTypeRequirement>(body->requirements[0]);
			auto name = AssertName(type->name, CppQualifiedNameKinds::Context, { L"T", L"Rebind" });
			auto checkArgs = [](Ptr<CppQualifiedName> target, std::initializer_list<const wchar_t*> ids)
			{
				auto&& args = RequireArgumentList(target->arguments);
				TEST_ASSERT(args.Count() == (vint)ids.size());
				vint index = 0;
				for (auto id : ids)
				{
					AssertName(args[index++], CppQualifiedNameKinds::Context, { id });
				}
			};
			checkArgs(name, { L"U", L"T" });
			auto simple = RequireCppNode<CppSimpleRequirement>(body->requirements[1]);
			RequireCppNode<CppCallExpr>(simple->expr);
			auto compound = RequireCppNode<CppCompoundRequirement>(body->requirements[2]);
			RequireCppNode<CppCallExpr>(compound->expr);
			TEST_ASSERT(compound->noexceptKeyword.value == L"noexcept");
			checkArgs(AssertName(compound->constraint, CppQualifiedNameKinds::Context, { L"std", L"same_as" }), { L"U" });
			auto nested = RequireCppNode<CppNestedRequirement>(body->requirements[3]);
			auto both = RequireCppNode<CppBinaryExpr>(nested->constraint);
			TEST_ASSERT(both->op == CppOperators::And);
			checkArgs(AssertName(both->left, CppQualifiedNameKinds::Context, { L"std", L"regular" }), { L"T" });
			checkArgs(AssertName(both->right, CppQualifiedNameKinds::Context, { L"std", L"regular" }), { L"U" });

			auto vars = RequireCppNode<CppVariablesDeclaration>(generic->decl);
			auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
			auto suffix = RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
			checkArgs(AssertName(suffix->constraint, CppQualifiedNameKinds::Context, { L"std", L"swappable" }), { L"T" });
			return header->parameters[0];
		};

		WString prefix = L"template<std::regular T,";
		TEST_ASSERT(lines.Length() >= prefix.Length() && lines.Left(prefix.Length()) == prefix);
		auto control = L"template<typename T," + lines.Right(lines.Length() - prefix.Length());
		RequireCppNode<CppOrdinaryGenericParameter>(traceTemplate(L"TemplateRequiresControl", control));
		auto first = traceTemplate(L"TemplateRequires", lines);
		auto vars = RequireCppNode<CppVariablesDeclaration>(first);
		AssertName(vars->type, CppQualifiedNameKinds::Context, { L"std", L"regular" });
		auto declarator = AssertPrefix(FirstPart(vars)->declarator, {});
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(declarator->id)->name.value == L"T");
	});

	TEST_CASE(L"template<typename T = X()> struct S{};")
	{
		runParser.operator()<CppFile>(L"File", L"AmbiguousGenericParameter", [&]() { return GetCppParser().Parse_File(L"template<typename T = X()> struct S{};"); });
	});

	TEST_CASE(L"struct S<X()>;")
	{
		runParser.operator()<CppFile>(L"File", L"AmbiguousGenericArgument", [&]() { return GetCppParser().Parse_File(L"struct S<X()>;"); });
	});

	auto traceFile = [&](const wchar_t* label, const WString& input)
	{
		auto& parser = GetCppParser();
		TEST_ASSERT(parser.MeasureRecognition(ParserStates::_File, input, L"File_" + WString::Unmanaged(label)));
		return runParser.operator()<CppFile>(L"File", label, [&]() { return parser.Parse_File(input); });
	};

	auto traceExpr = [&](const wchar_t* label, const WString& input)
	{
		auto& parser = GetCppParser();
		TEST_ASSERT(parser.MeasureRecognition(ParserStates::_Expr, input, L"Expr_" + WString::Unmanaged(label)));
		return runParser.operator()<CppTypeOrExpr>(L"Expr", label, [&]() { return parser.Parse_Expr(input); });
	};

	TEST_CASE(L"Preserve the class key and the first scope of a friend type")
	{
		auto check = [&](const wchar_t* label, const WString& input, CppQualifiedNameKinds head)
		{
			auto file = traceFile(label, input);
			auto owner = RequireCppNode<CppClassDeclaration>(file->decls[0]);
			auto&& decls = owner->body->memberParts[0]->decls;
			TEST_ASSERT(decls.Count() == 3);
			auto type = AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[0])->type, head, { L"N", L"Type" });
			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(type->parent->id)->kind == CppNameKinds::Class);
			auto box = AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[1])->type, head, { L"N", L"Box" });
			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(box->parent->id)->kind == CppNameKinds::Struct);
			auto&& args = RequireArgumentList(box->arguments);
			TEST_ASSERT(args.Count() == 1);
			AssertName(args[0], CppQualifiedNameKinds::Context, { L"T" });
			auto u = AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[2])->type, head, { L"U" });
			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(u->id)->kind == CppNameKinds::Union);
		};
		check(L"FriendRelative", L"struct X { friend class N::Type; friend struct N::Box<T>; friend union U; };", CppQualifiedNameKinds::Context);
		check(L"FriendRoot", L"struct X { friend class ::N::Type; friend struct ::N::Box<T>; friend union ::U; };", CppQualifiedNameKinds::Root);
	});

	TEST_CASE(L"Distinguish friend types from friend functions")
	{
		auto file = traceFile(L"FriendTypes", L"template<typename T> struct X { friend int; friend typename T::Nested; "
			L"friend typename T::template Rebind<int>; friend int f(double); template<class U> friend void visit(U value); };");
		auto generic = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
		auto owner = RequireCppNode<CppClassDeclaration>(generic->decl);
		auto&& decls = owner->body->memberParts[0]->decls;
		TEST_ASSERT(decls.Count() == 5);
		auto primitive = RequireCppNode<CppFriendTypeDeclaration>(decls[0]);
		TEST_ASSERT(RequireCppNode<CppPrimitiveType>(primitive->type)->literal1.value == L"int");
		AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[1])->type, CppQualifiedNameKinds::Context, { L"T", L"Nested" });
		auto rebind = AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[2])->type, CppQualifiedNameKinds::Context, { L"T", L"Rebind" });
		TEST_ASSERT(rebind->templateKeyword.value == L"template");
		auto&& args = RequireArgumentList(rebind->arguments);
		TEST_ASSERT(args.Count() == 1 && RequireCppNode<CppPrimitiveType>(args[0])->literal1.value == L"int");

		auto checkFunction = [](Ptr<CppDeclaration> child, const wchar_t* name)
		{
			auto vars = RequireCppNode<CppVariablesDeclaration>(child);
			TEST_ASSERT(vars->keywords.Count() == 1 && vars->keywords[0]->keyword.value == L"friend");
			auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == name);
			RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
		};
		checkFunction(decls[3], L"f");
		checkFunction(RequireCppNode<CppTemplateDeclaration>(decls[4])->decl, L"visit");
	});

	TEST_CASE(L"Keep class T distinct from an unnamed parameter of class ::Box<int>")
	{
		auto file = traceFile(L"RootClassParameter", L"template<class T, class ::Box<int>> struct X {};");
		auto generic = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
		auto&& parameters = generic->genericHeader->parameters;
		TEST_ASSERT(parameters.Count() == 2);
		RequireCppNode<CppOrdinaryGenericParameter>(parameters[0]);
		auto box = AssertName(parameters[1], CppQualifiedNameKinds::Root, { L"Box" });
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(box->id)->kind == CppNameKinds::Class);
		auto&& args = RequireArgumentList(box->arguments);
		TEST_ASSERT(args.Count() == 1 && RequireCppNode<CppPrimitiveType>(args[0])->literal1.value == L"int");
	});

	TEST_CASE(L"Preserve the position of __declspec around const")
	{
		auto check = [&](const wchar_t* label, const WString& input, bool afterConst)
		{
			auto file = traceFile(label, input);
			TEST_ASSERT(file->decls.Count() == 1);
			auto vars = RequireCppNode<CppVariablesDeclaration>(file->decls[0]);
			TEST_ASSERT(vars->keywords.Count() == (afterConst ? 1 : 2));
			TEST_ASSERT(vars->keywords[0]->keyword.value == L"extern");
			auto cv = RequireCppNode<CppConstType>(vars->type);
			auto inner = cv->type.Cast<CppDeclaratorType>();
			TEST_ASSERT((inner != nullptr) == afterConst);
			if (inner) TEST_ASSERT(!inner->declarator && inner->keywords.Count() == 1);
			auto spec = inner ? inner->keywords[0] : vars->keywords[1];
			TEST_ASSERT(spec->keyword.value == L"__declspec");
			AssertSource(input, spec, L"__declspec(selectany)");
			AssertSource(input, spec->payload, L"(selectany)");
			TEST_ASSERT(spec->payload->children.Count() == 1);
			TEST_ASSERT(spec->payload->children[0]->first.value == L"selectany");
			AssertName(inner ? inner->type : cv->type, CppQualifiedNameKinds::Context, { L"Default" });
			auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
			TEST_ASSERT(decl->keywords.Count() == 0);
			AssertSource(input, decl->id, L"value");
		};
		check(L"DeclspecBeforeConst", L"extern __declspec(selectany) const Default value;", false);
		check(L"DeclspecAfterConst", L"extern const __declspec(selectany) Default value;", true);
	});

	TEST_CASE(L"Keep consecutive specifiers in one list before a built-in type")
	{
		WString input = L"extern const __declspec(align(16)) __declspec(selectany) int value;";
		auto file = traceFile(L"DeclspecAfterConstInt", input);
		TEST_ASSERT(file->decls.Count() == 1);
		auto vars = RequireCppNode<CppVariablesDeclaration>(file->decls[0]);
		auto cv = RequireCppNode<CppConstType>(vars->type);
		auto inner = RequireCppNode<CppDeclaratorType>(cv->type);
		TEST_ASSERT(!inner->declarator && inner->keywords.Count() == 2);
		AssertSource(input, inner->keywords[0]->payload, L"(align(16))");
		AssertSource(input, inner->keywords[1]->payload, L"(selectany)");
		TEST_ASSERT(RequireCppNode<CppPrimitiveType>(inner->type)->literal1.value == L"int");
		AssertSource(input, FirstPart(vars)->declarator, L"value");
	});

	TEST_CASE(L"Class head specifiers")
	{
		traceFile(L"ClassHeadPlain", L"class _Lockit {};");
		WString input = L"class __declspec(dllimport) _Lockit {};";
		auto file = traceFile(L"ClassHeadImport", input);
		auto cls = RequireCppNode<CppClassDeclaration>(file->decls[0]);
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(cls->name->id)->name.value == L"_Lockit" && cls->headKeywords.Count() == 1);
		TEST_ASSERT(cls->keywords.Count() == 0 && cls->headAttributes.Count() == 0);
		AssertSource(input, cls->headKeywords[0]->payload, L"(dllimport)");
	});

	TEST_CASE(L"Keep warning pragmas in the class head")
	{
		traceFile(L"HeadSpecifiers", L"typedef struct __declspec(align(16)) __declspec(no_init_all) C {} C;");
		auto file = traceFile(L"HeadPragmas", L"typedef struct __declspec(align(16)) __pragma(warning(push)) "
			L"__pragma(warning(disable:4845)) __declspec(no_init_all) __pragma(warning(pop)) C {} C;");
		TEST_ASSERT(file->decls.Count() == 1);
		auto alias = RequireCppNode<CppTypedefDeclaration>(file->decls[0]);
		TEST_ASSERT(RequireCppNode<CppClassDeclaration>(alias->decl)->headKeywords.Count() == 5);
	});

	TEST_CASE(L"Linkage owns one complete declaration")
	{
		traceFile(L"LinkagePlain", L"extern \"C++\" int f();");
		WString input = L"extern \"C++\" [[nodiscard]] int f();";
		auto file = traceFile(L"LinkageAttribute", input);
		auto linkage = RequireCppNode<CppExternDeclaration>(file->decls[0]);
		TEST_ASSERT(linkage->language.value == L"\"C++\"" && linkage->openBrace.value.Length() == 0);
		TEST_ASSERT(linkage->attributes.Count() == 0 && linkage->decls.Count() == 1);
		auto child = RequireCppNode<CppVariablesDeclaration>(linkage->decls[0]);
		TEST_ASSERT(child->attributes.Count() == 1);
		AssertSource(input, child->attributes[0], L"[[nodiscard]]");
		traceFile(L"LinkageBlock", L"extern \"C++\" { [[nodiscard]] int f(); }");
		traceFile(L"LinkageClass", L"extern \"C++\" class __declspec(dllimport) _Lockit {};");
	});

	TEST_CASE(L"Compare bit-field lists inside a class")
	{
		traceFile(L"NamedFields", L"struct B { unsigned a : 1, b : 2, c : 3; };");
		auto file = traceFile(L"PaddingFields", L"struct B { unsigned a : 1, : 2, c : 3; unsigned : 0; };");
		auto body = RequireCppNode<CppClassDeclaration>(file->decls[0])->body;
		TEST_ASSERT(body->memberParts[0]->decls.Count() == 2);
		traceFile(L"PaddingAfterAccess", L"struct B { public: int :7; int value; int :16; };");
		traceFile(L"MemberColons", L"struct B : Base { B() : value(1) {} int value; };");
	});

	TEST_CASE(L"Pragmas at the two edges of a statement")
	{
		traceFile(L"BarrierPlain", L"void f() { _ReadWriteBarrier(); }");
		traceFile(L"BarrierBefore", L"void f() { __pragma(warning(push)) _ReadWriteBarrier(); }");
		traceFile(L"BarrierAfter", L"void f() { _ReadWriteBarrier() __pragma(warning(pop)); }");
		traceFile(L"BarrierRepeated", L"void f() { __pragma(warning(push)) __pragma(warning(disable : 4996)) _ReadWriteBarrier() __pragma(warning(pop)); }");
		WString input = L"void f() { __pragma(warning(push)) _ReadWriteBarrier() __pragma(warning(pop)); }";
		auto file = traceFile(L"BarrierBoth", input);
		auto function = RequireCppNode<CppVariablesDeclaration>(file->decls[0]);
		auto block = RequireCppNode<CppVarStatInit>(FirstPart(function)->init)->stat;
		TEST_ASSERT(block->statements.Count() == 1);
		auto prefix = RequireCppNode<CppAttributedStat>(block->statements[0]);
		TEST_ASSERT(prefix->pragmas.Count() == 1);
		AssertSource(input, prefix->pragmas[0]->payload, L"(warning(push))");
		auto choice = RequireCppNode<CppStatementToResolve>(prefix->stat);
		AssertAmbiguousBranches<CppExprStat, CppDeclStat>::AssertCandidates(choice->candidates);
		auto expr = From(choice->candidates).FindType<CppExprStat>().First();
		auto decl = From(choice->candidates).FindType<CppDeclStat>().First();
		AssertSource(input, RequireCppNode<CppCallExpr>(expr->expr), L"_ReadWriteBarrier()");
		TEST_ASSERT(expr->trailingPragmas.Count() == 1 && decl->trailingPragmas.Count() == 1);
		AssertSource(input, expr->trailingPragmas[0], L"__pragma(warning(pop))");
		AssertSource(input, decl->trailingPragmas[0], L"__pragma(warning(pop))");
	});

	TEST_CASE(L"Compare specifier positions on a callback typedef")
	{
		traceFile(L"TypedefPlain", L"typedef BOOL (__stdcall *Callback)(DWORD flags);");
		traceFile(L"TypedefBefore", L"__declspec(dllimport) typedef BOOL (__stdcall *Callback)(DWORD flags);");
		auto file = traceFile(L"TypedefAfter", L"typedef __declspec(dllimport) BOOL (__stdcall *Callback)(DWORD flags);");
		auto alias = RequireCppNode<CppTypedefDeclaration>(file->decls[0]);
		auto vars = RequireCppNode<CppVariablesDeclaration>(alias->decl);
		TEST_ASSERT(alias->keywords.Count() == 0 && vars->keywords.Count() == 1);
		FirstPart(vars);
	});

	TEST_CASE(L"Keep both readings of a typed body in one member")
	{
		auto checkChoice = [](const WString& input, Ptr<CppVariablesDeclaration> vars, const WString& expected)
		{
			auto choice = RequireCppNode<CppDeclaratorVariablePartToResolve>(vars->firstVarPart);
			TEST_ASSERT(choice->candidates.Count() == 2);
			vint bodies = 0;
			for (auto candidate : choice->candidates)
			{
				AssertSource(input, candidate, expected);
				auto part = RequireCppNode<CppDeclaratorVariablePartCommon>(candidate);
				if (auto init = part->init.Cast<CppVarStatInit>())
				{
					AssertSource(input, init->stat, L"{}");
					bodies++;
				}
				else
				{
					AssertSource(input, RequireCppNode<CppVarBraceInit>(part->init), L"{}");
				}
			}
			TEST_ASSERT(bodies == 1);
		};
		auto check = [&](const wchar_t* label, const WString& tail)
		{
			auto member = L"void f() {}" + tail;
			auto input = L"struct X { " + member + L" };";
			auto file = traceFile(label, input);
			TEST_ASSERT(file->decls.Count() == 1);
			auto body = RequireCppNode<CppClassDeclaration>(file->decls[0])->body;
			TEST_ASSERT(body->memberParts.Count() == 1);
			auto section = body->memberParts[0];
			TEST_ASSERT(section->decls.Count() == 1);
			auto vars = RequireCppNode<CppVariablesDeclaration>(section->decls[0]);
			AssertSource(input, vars, member);
			if (tail.Length() == 0)
			{
				AssertSource(input, RequireCppNode<CppVarStatInit>(FirstPart(vars)->init)->stat, L"{}");
				return;
			}
			checkChoice(input, vars, L"f() {}" + tail);
		};
		check(L"TypedBody", L"");
		check(L"TypedBodySemi", L";");
		check(L"TypedBodyRun", L";;;");

		WString pair = L"struct X { void f() {};;; void g() {};; int n; };";
		auto file = traceFile(L"TypedPair", pair);
		auto section = RequireCppNode<CppClassDeclaration>(file->decls[0])->body->memberParts[0];
		TEST_ASSERT(section->decls.Count() == 3);
		for (vint i : { 0, 1 })
		{
			auto vars = RequireCppNode<CppVariablesDeclaration>(section->decls[i]);
			checkChoice(pair, vars, i == 0 ? L"f() {};;;" : L"g() {};;");
		}
		AssertSource(pair, section->decls[2], L"int n;");

		WString nonempty = L"struct X { void f() { return; }; };";
		auto single = traceFile(L"TypedReturn", nonempty);
		auto members = RequireCppNode<CppClassDeclaration>(single->decls[0])->body->memberParts[0];
		TEST_ASSERT(members->decls.Count() == 1);
		auto function = RequireCppNode<CppVariablesDeclaration>(members->decls[0]);
		AssertSource(nonempty, RequireCppNode<CppVarStatInit>(FirstPart(function)->init)->stat, L"{ return; }");
	});

	TEST_CASE(L"Wrapped declarations and markers have one separator owner")
	{
		WString wrapped = L"extern \"C\" int n;;; template<class T> void f(T);;;";
		auto wrappers = traceFile(L"WrappedRun", wrapped);
		TEST_ASSERT(wrappers->decls.Count() == 2);
		auto linkage = RequireCppNode<CppExternDeclaration>(wrappers->decls[0]);
		TEST_ASSERT(linkage->decls.Count() == 1);
		AssertSource(wrapped, linkage->decls[0], L"int n;;;");
		AssertSource(wrapped, RequireCppNode<CppTemplateDeclaration>(wrappers->decls[1])->decl, L"void f(T);;;");

		WString marked = L";[[a]]; int n; [[b]] [[c]];;; [[d]] int m;";
		auto declarations = traceFile(L"MarkerRun", marked);
		TEST_ASSERT(declarations->decls.Count() == 2);
		auto first = RequireCppNode<CppVariablesDeclaration>(declarations->decls[0]);
		auto second = RequireCppNode<CppVariablesDeclaration>(declarations->decls[1]);
		TEST_ASSERT(first->attributes.Count() == 0 && second->attributes.Count() == 1);
		AssertSource(marked, first, L"int n; [[b]] [[c]];;;");
		AssertSource(marked, second->attributes[0], L"[[d]]");
	});

	TEST_CASE(L"Keep the constructor and object alternatives in one declaration")
	{
		auto checkChoice = [](const WString& input, Ptr<CppDeclaration> decl, const WString& name)
		{
			auto choice = RequireCppNode<CppDeclarationToResolve>(decl);
			TEST_ASSERT(choice->candidates.Count() == 2);
			vint bodies = 0;
			for (auto candidate : choice->candidates)
			{
				auto vars = RequireCppNode<CppVariablesDeclaration>(candidate);
				auto part = FirstPart(vars);
				auto declarator = AssertPrefix(part->declarator, {});
				if (vars->type)
				{
					AssertSource(input, declarator->innerDeclarator, name);
					RequireCppNode<CppVarBraceInit>(part->init);
				}
				else
				{
					auto suffix = RequireCppNode<CppDeclaratorFunctionPartCommon>(declarator->funcPart);
					TEST_ASSERT(suffix->parameters.Count() == 1);
					AssertSource(input, suffix->parameters[0], name);
					AssertSource(input, RequireCppNode<CppVarStatInit>(part->init)->stat, L"{}");
					TEST_ASSERT(candidate->codeRange.end.index == decl->codeRange.end.index);
					bodies++;
				}
			}
			TEST_ASSERT(bodies == 1);
		};
		traceFile(L"CtorNamedSemi", L"struct Owner { public: Owner(T n) {}; };");
		WString owner = L"struct Owner { public: Owner(T) {}; };";
		auto file = traceFile(L"CtorUnnamedSemi", owner);
		auto section = RequireCppNode<CppClassDeclaration>(file->decls[0])->body->memberParts[0];
		TEST_ASSERT(section->decls.Count() == 1);
		checkChoice(owner, section->decls[0], L"T");
		WString historical = L"template<class T> struct Box { Box<T>(T) {}; };";
		auto templ = RequireCppNode<CppTemplateDeclaration>(traceFile(L"CtorIdChoice", historical)->decls[0]);
		auto part = RequireCppNode<CppClassDeclaration>(templ->decl)->body->memberParts[0];
		TEST_ASSERT(part->decls.Count() == 1);
		checkChoice(historical, part->decls[0], L"T");
		WString ptr = L"template<class T> class Ptr { public: Ptr(std::nullptr_t) {}; int next; };";
		auto wrapper = RequireCppNode<CppTemplateDeclaration>(traceFile(L"CtorNullSemi", ptr)->decls[0]);
		section = RequireCppNode<CppClassDeclaration>(wrapper->decl)->body->memberParts[0];
		TEST_ASSERT(section->decls.Count() == 2);
		checkChoice(ptr, section->decls[0], L"std::nullptr_t");
		AssertSource(ptr, section->decls[1], L"int next;");
		WString pair = L"struct Pair { int before; Pair(A) {}; Pair(B) {}; int after; };";
		auto both = traceFile(L"CtorTwoSemis", pair);
		auto members = RequireCppNode<CppClassDeclaration>(both->decls[0])->body->memberParts[0];
		TEST_ASSERT(members->decls.Count() == 4);
		checkChoice(pair, members->decls[1], L"A");
		checkChoice(pair, members->decls[2], L"B");
		WString box = L"template<class T> struct Box {}; Box() -> Box<int>; Box (object){}; Box direct{};";
		auto objects = traceFile(L"DeductionAndParens", box);
		TEST_ASSERT(objects->decls.Count() == 4);
		auto guide = FirstPart(RequireCppNode<CppVariablesDeclaration>(objects->decls[1]));
		auto suffix = RequireCppNode<CppDeclaratorFunctionPartCommon>(AssertPrefix(guide->declarator, {})->funcPart);
		AssertSource(box, suffix->deferredType, L"Box<int>");
		checkChoice(box, objects->decls[2], L"object");
		auto direct = RequireCppNode<CppVariablesDeclaration>(objects->decls[3]);
		AssertSource(box, direct->type, L"Box");
		RequireCppNode<CppVarBraceInit>(FirstPart(direct)->init);
	});

	TEST_CASE(L"Template arguments on in-class constructor declarators")
	{
		auto check = [&](const wchar_t* label, const WString& input, bool historical)
		{
			auto file = traceFile(label, input);
			auto wrapper = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
			auto section = RequireCppNode<CppClassDeclaration>(wrapper->decl)->body->memberParts[0];
			TEST_ASSERT(section->decls.Count() == 2);
			for (vint i = 0; i < 2; i++)
			{
				auto vars = RequireCppNode<CppVariablesDeclaration>(section->decls[i]);
				TEST_ASSERT(!vars->type);
				auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
				TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == L"Box");
				if (historical)
				{
					AssertSource(input, decl->arguments, L"<T>");
					auto&& args = RequireArgumentList(decl->arguments);
					TEST_ASSERT(args.Count() == 1);
					AssertName(args[0], CppQualifiedNameKinds::Context, { L"T" });
				}
				else
				{
					TEST_ASSERT(!decl->arguments);
				}
				auto fn = RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
				TEST_ASSERT(fn->parameters.Count() == 1);
				AssertSource(input, fn->parameters[0], i == 0 ? L"const Box<T>&" : L"Box<T>&&");
				if (i == 0)
				{
					TEST_ASSERT(fn->keywords.Count() == 0);
				}
				else
				{
					TEST_ASSERT(fn->keywords.Count() == 1);
					AssertSource(input, fn->keywords[0], L"= delete");
				}
			}
		};
		check(L"CtorIdControl", L"template<class T> struct Box { Box(const Box<T>&); Box(Box<T>&&) = delete; };", false);
		check(L"CtorIdTemplate", L"template<class T> struct Box { Box<T>(const Box<T>&); Box<T>(Box<T>&&) = delete; };", true);
	});

	TEST_CASE(L"Keep template arguments on conversion targets, calls and object types")
	{
		WString input = L"struct X { operator Box<int>() const; void run() { f<int>(); } }; "
			L"Box<int> (item);";
		auto file = traceFile(L"CtorIdBoundary", input);
		TEST_ASSERT(file->decls.Count() == 2);
		auto section = RequireCppNode<CppClassDeclaration>(file->decls[0])->body->memberParts[0];
		TEST_ASSERT(section->decls.Count() == 2);
		auto conversion = FirstPart(RequireCppNode<CppVariablesDeclaration>(section->decls[0]));
		auto decl = AssertPrefix(conversion->declarator, {});
		TEST_ASSERT(!decl->arguments);
		AssertSource(input, RequireCppNode<CppOperatorTypeIdentifier>(decl->id)->type, L"Box<int>");
		auto run = FirstPart(RequireCppNode<CppVariablesDeclaration>(section->decls[1]));
		auto block = RequireCppNode<CppVarStatInit>(run->init)->stat;
		TEST_ASSERT(block->statements.Count() == 1);
		RequireCppNode<CppCallExpr>(RequireCppNode<CppExprStat>(block->statements[0])->expr);
		auto object = RequireCppNode<CppVariablesDeclaration>(file->decls[1]);
		AssertSource(input, object->type, L"Box<int>");
		AssertSource(input, AssertPrefix(FirstPart(object)->declarator, {})->innerDeclarator, L"item");
	});

	TEST_CASE(L"Keep one declaration for a parameter with a dependent type")
	{
		auto control = traceFile(L"ParameterControl", L"template<typename T, int Value> auto Id = Value;");
		auto file = traceFile(L"ParameterChoice", L"template<typename T, T Value> auto Id = Value;");
		RequireCppNode<CppVariablesDeclaration>(RequireCppNode<CppTemplateDeclaration>(control->decls[0])->genericHeader->parameters[1]);
		auto header = RequireCppNode<CppTemplateDeclaration>(file->decls[0])->genericHeader;
		RequireCppNode<CppOrdinaryGenericParameter>(header->parameters[0]);
		auto vars = RequireCppNode<CppVariablesDeclaration>(header->parameters[1]);
		AssertName(vars->type, CppQualifiedNameKinds::Context, { L"T" });
		auto declarator = AssertPrefix(FirstPart(vars)->declarator, {});
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(declarator->id)->name.value == L"Value");
	});

	TEST_CASE(L"Attachment, template terminals, parentheses and allocation")
	{
		traceFile(L"BaseControl", L"struct D : public Base {};");
		traceFile(L"BaseAttributes", L"struct D : [[first, second(1, [2], {3})]] [[third]] public Base {};");
		traceFile(L"BareDependent", L"using X = Apply<T::template Rebind, int>;");
		traceFile(L"AppliedDependent", L"using X = Apply<T::template Rebind<U>, int>;");
		traceExpr(L"Parenthesized", L"(a | b)");
		RequireCppNode<CppFoldExpr>(traceExpr(L"Fold", L"(a | ... | b)"));
		traceExpr(L"NewPlacement", L"new (storage) Type[count]");
		traceExpr(L"NewParenthesized", L"new (Type[count])");
		traceExpr(L"NewAmbiguous", L"new (T)(x)");
	});

	TEST_CASE(L"Declaration boundaries through recognition and replay")
	{
		traceFile(L"EnumControl", L"enum E { A = 1 };");
		traceFile(L"EnumCommas", L"enum E { A = 1, B = 2, C = 3 };");
		traceFile(L"CtorControl", L"struct Owner { public: Owner(T n) {} };");
		traceFile(L"CtorUnnamed", L"struct Owner { public: Owner(T) {} };");
		traceFile(L"CtorComma", L"Owner() : member(new Pair<T, U>(n)) {}");
		traceFile(L"CtorParens", L"Owner() : member((new Pair<T, U>(n))) {}");
		traceFile(L"CtorTwo", L"Owner() : member(x, y) {}");
		traceFile(L"ArgumentGlobal", L"Func<Ptr<U>(T)> value;");
		traceFile(L"ArgumentLocal", L"void make() { Func<Ptr<U>(T)> value; }");
		traceFile(L"ArgumentAlias", L"void make() { Func<Result(T)> value; }");
		traceFile(L"ArgumentLambda", L"void make() { Func<Ptr<U>(T)> f = [](T t)->Ptr<U> {return t.template Cast<U>(); }; }");
	});

	TEST_CASE(L"Template names in expressions and comparisons")
	{
		traceExpr(L"SimpleValue", L"A<T>::value");
		traceExpr(L"NestedValue", L"A<B<T>>::value");
		traceFile(L"SimpleAlias", L"using X = typename A<T>::template C<T>::type;");
		traceFile(L"NestedAlias", L"using X = typename A<B<T>>::template C<D<E<T>>, T>::type;");
		traceExpr(L"CompareLeft", L"f<T>(a) <=> b");
		traceExpr(L"CompareRight", L"a <=> f<T>(b)");
		traceExpr(L"CompareBoth", L"f<T>(a) <=> f<T>(b)");
		traceExpr(L"CompareParens", L"(f<T>(a)) <=> (f<T>(b))");
		traceExpr(L"CompareForward", L"::std::forward<_Ty1>(_Left) <=> ::std::forward<_Ty2>(_Right)");
	});

	TEST_CASE(L"Class head names and final")
	{
		traceFile(L"NestedClassHead", L"struct Outer::Inner {};");
		auto file = traceFile(L"NestedClassFinal", L"struct Outer::Inner final {};");
		auto cls = RequireCppNode<CppClassDeclaration>(file->decls[0]);
		AssertName(cls->name, CppQualifiedNameKinds::Context, { L"Outer", L"Inner" });
		TEST_ASSERT(cls->body && cls->finalKeyword.value == L"final");
		auto partial = traceFile(L"PartialClassFinal", L"template<class T> struct Box<T*> final {};");
		auto box = RequireCppNode<CppClassDeclaration>(RequireCppNode<CppTemplateDeclaration>(partial->decls[0])->decl);
		TEST_ASSERT(RequireArgumentList(box->name->arguments).Count() == 1 && box->finalKeyword.value == L"final");
		auto heads = traceFile(L"ClassBoundary", L"struct S final {}; class Console abstract {}; struct final {}; S final{}; struct S *final{};");
		TEST_ASSERT(RequireCppNode<CppClassDeclaration>(heads->decls[0])->finalKeyword.value == L"final");
		TEST_ASSERT(RequireCppNode<CppClassDeclaration>(heads->decls[1])->abstractKeyword.value == L"abstract");
		AssertName(RequireCppNode<CppClassDeclaration>(heads->decls[2])->name, CppQualifiedNameKinds::Context, { L"final" });
		for (vint i : { 3, 4 })
		{
			auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(heads->decls[i]));
			RequireCppNode<CppVarBraceInit>(part->init);
		}
	});

	TEST_CASE(L"Default and delete after the declarator")
	{
		traceFile(L"ConstraintOnly", L"struct S { S() requires C<T>; };");
		traceFile(L"DefaultOnly", L"struct S { S() = default; };");
		traceFile(L"ConstrainedDefault", L"struct S { S() requires C<T> = default; };");
		traceFile(L"ReturnConstrainedDefault", L"auto operator=(T) -> S& requires C<T> = default;");
	});

	TEST_CASE(L"Coroutine operand boundaries")
	{
		traceFile(L"YieldMemberControl", L"task f() { return state->values.Get(index++)->Value(); }");
		traceFile(L"YieldMember", L"task f() { co_yield state->values.Get(index++)->Value(); }");
		traceFile(L"CoReturnControl", L"task f() { return {first, second}; }");
		traceFile(L"CoReturnList", L"task f() { co_return {first, second}; }");
		traceFile(L"AwaitOperator", L"struct Awaitable { int operator co_await(); };");

		WString code = L"co_yield x = co_await task.ready() + 1, tail";
		auto comma = RequireCppNode<CppBinaryExpr>(traceExpr(L"YieldAssign", code));
		TEST_ASSERT(comma->op == CppOperators::Comma);
		AssertSource(code, comma->right, L"tail");
		auto yield = RequireCppNode<CppYieldExpr>(comma->left);
		AssertSource(code, yield, L"co_yield x = co_await task.ready() + 1");
		auto assign = RequireCppNode<CppBinaryExpr>(yield->argument);
		TEST_ASSERT(assign->op == CppOperators::Assign);
		auto sum = RequireCppNode<CppBinaryExpr>(assign->right);
		TEST_ASSERT(sum->op == CppOperators::Plus);
		auto wait = RequireCppNode<CppPrefixUnaryExpr>(sum->left);
		TEST_ASSERT(wait->op == CppOperators::CoAwait);
		AssertSource(code, RequireCppNode<CppCallExpr>(wait->operand), L"task.ready()");

		auto list = RequireCppNode<CppYieldExpr>(traceExpr(L"YieldList", L"co_yield {first, second}"));
		TEST_ASSERT(RequireCppNode<CppBraceExprCommon>(list->argument)->arguments.Count() == 2);
		auto prefix = RequireCppNode<CppPrefixUnaryExpr>(traceExpr(L"AwaitCallOrCast", L"co_await (T)(a)"));
		TEST_ASSERT(prefix->op == CppOperators::CoAwait);
		auto choice = RequireCppNode<CppTypeOrExprToResolve>(prefix->operand);
		TEST_ASSERT(choice->candidates.Count() == 2);
		AssertAmbiguousBranches<CppCallExpr, CppCastExpr>::AssertCandidates(choice->candidates);
		for (auto candidate : choice->candidates) AssertSource(L"co_await (T)(a)", candidate, L"(T)(a)");
	});

	TEST_CASE(L"Preserve both readings of the comma in a yielded template call")
	{
		auto control = RequireCppNode<CppYieldExpr>(traceExpr(L"YieldPairBraces", L"co_yield Pair<T, U>{*x, *y}"));
		TEST_ASSERT(RequireCppNode<CppCallExpr>(control->argument)->kind == CppCallKinds::Brace);
		WString code = L"co_yield Pair<T, U>(*x, *y)";
		auto choice = RequireCppNode<CppTypeOrExprToResolve>(traceExpr(L"YieldPair", code));
		TEST_ASSERT(choice->candidates.Count() == 2);
		AssertAmbiguousBranches<CppYieldExpr, CppBinaryExpr>::AssertCandidates(choice->candidates);
		for (auto candidate : choice->candidates) AssertSource(code, candidate, code);
		auto yield = From(choice->candidates).FindType<CppYieldExpr>().First();
		auto call = RequireCppNode<CppCallExpr>(yield->argument);
		TEST_ASSERT(call->arguments.Count() == 2);
		auto name = AssertName(call->operand, CppQualifiedNameKinds::Context, { L"Pair" });
		TEST_ASSERT(RequireArgumentList(name->arguments).Count() == 2);
		auto comma = From(choice->candidates).FindType<CppBinaryExpr>().First();
		TEST_ASSERT(comma->op == CppOperators::Comma);
		auto less = RequireCppNode<CppBinaryExpr>(RequireCppNode<CppYieldExpr>(comma->left)->argument);
		TEST_ASSERT(less->op == CppOperators::LT);
		AssertSource(code, less, L"Pair<T");
		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(comma->right)->op == CppOperators::GT);
		AssertSource(code, comma->right, L"U>(*x, *y)");
	});

	TEST_CASE(L"Commas in brace lists")
	{
		traceExpr(L"PointPlain", L"Point{1, 2}");
		auto call = RequireCppNode<CppCallExpr>(traceExpr(L"PointComma", L"Point{1, 2,}"));
		auto list = RequireCppNode<CppBraceExprCommon>(call->braces);
		TEST_ASSERT(list->arguments.Count() == 2);
		AssertSource(L"Point{1, 2,}", list, L"{1, 2,}");
	});

	TEST_CASE(L"Static specifiers in lambda headers")
	{
		traceExpr(L"LambdaPlain", L"[]() {}");
		for (auto node : { traceExpr(L"StaticWithParameters", L"[]() static {}"),
			traceExpr(L"StaticNoParameters", L"[] static {}"),
			traceExpr(L"StaticGeneric", L"[]<class T>(T t) static { return t; }") })
		{
			auto lambda = RequireCppNode<CppLambdaExpr>(node);
			auto header = RequireCppNode<CppDeclaratorFunctionPartCommon>(lambda->functionHeader);
			TEST_ASSERT(header->keywords[0]->keyword.value == L"static");
		}
	});

	TEST_CASE(L"Pragma ownership at a closing brace")
	{
		traceFile(L"PragmaNext", L"void f() { ++x; __pragma(warning(pop)) ++y; }");
		auto file = traceFile(L"PragmaEnd", L"void f() { ++x; __pragma(warning(pop)) }");
		auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[0]));
		auto body = RequireCppNode<CppVarStatInit>(part->init)->stat;
		TEST_ASSERT(body->statements.Count() == 1 && body->trailingPragmas.Count() == 1);
		TEST_ASSERT(RequireCppNode<CppExprStat>(body->statements[0])->trailingPragmas.Count() == 0);
	});

	TEST_CASE(L"Structured bindings and declarators")
	{
		traceFile(L"BindingArray", L"int values[2] = {1, 2};");
		auto file = traceFile(L"BindingConst", L"const auto& [x, y] = pair;");
		auto decl = RequireCppNode<CppStructuredBindingDeclaration>(file->decls[0]);
		TEST_ASSERT(decl->reference.value == L"&" && decl->bindings.Count() == 2);
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->bindings[1])->name.value == L"y");
		RequireCppNode<CppVarValueInit>(decl->init);
		traceFile(L"BindingRange", L"void f() { for (auto [x, y] : pairs) {} }");
		traceFile(L"BindingLambda", L"auto f = [x, y] {};");
	});

	TEST_CASE(L"User-defined suffixes stay on each fragment")
	{
		traceExpr(L"LiteralPlain", L"\"0b\"");
		auto first = RequireCppNode<CppStringLiteral>(traceExpr(L"LiteralFirst", L"\"A\"_tag \"B\""));
		auto last = RequireCppNode<CppStringLiteral>(traceExpr(L"LiteralLast", L"\"A\" \"B\"_tag"));
		TEST_ASSERT(first->fragments[0]->suffix && !first->fragments[1]->suffix);
		TEST_ASSERT(!last->fragments[0]->suffix && last->fragments[1]->suffix);
		auto builtin = RequireCppNode<CppNumericExprLiteral>(traceExpr(L"LiteralBuiltin", L"42ULL"));
		TEST_ASSERT(!builtin->suffix && builtin->literal.value == L"42ULL");
		auto sv = RequireCppNode<CppStringLiteral>(traceExpr(L"LiteralView", L"\"0b\"sv"));
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(sv->fragments[0]->suffix)->name.value == L"sv");
		auto both = RequireCppNode<CppStringLiteral>(traceExpr(L"LiteralPair", L"\"A\"_tag \"B\"_tag"));
		TEST_ASSERT(both->fragments.Count() == 2 && both->fragments[0]->suffix && both->fragments[1]->suffix);
		auto number = RequireCppNode<CppNumericExprLiteral>(traceExpr(L"LiteralInteger", L"42_tag"));
		TEST_ASSERT(number->literal.value == L"42");
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(number->suffix)->name.value == L"_tag");
	});

	TEST_CASE(L"Designators in braced lists")
	{
		traceExpr(L"DesignatorsPlain", L"Point{1, 2}");
		WString code = L"Point{.x{1}, .y = {2},}";
		auto node = traceExpr(L"DesignatorsMixed", code);
		auto list = RequireCppNode<CppBraceExprCommon>(RequireCppNode<CppCallExpr>(node)->braces);
		TEST_ASSERT(list->arguments.Count() == 2);
		for (auto&& [element, i] : indexed(list->arguments))
		{
			auto item = RequireCppNode<CppDesignatedInitializer>(element);
			TEST_ASSERT(item->assign.value.Length() == i);
			AssertSource(code, item->name, i ? L"y" : L"x");
			AssertSource(code, item, i ? L".y = {2}" : L".x{1}");
			RequireCppNode<CppBraceExprCommon>(item->value);
		}
		traceFile(L"DesignatorsNested", L"Cell c{.character = {.c = ch, .style = opt.style},};");
	});

	TEST_CASE(L"Base access and virtuality")
	{
		traceFile(L"BasePlain", L"struct D : public B {};");
		auto file = traceFile(L"BasePack", L"struct D : B, virtual C, [[attr]] virtual protected Base<T>..., decltype(expr) {};");
		auto& bases = RequireCppNode<CppClassDeclaration>(file->decls[0])->body->inheritances;
		TEST_ASSERT(bases.Count() == 4 && bases[0]->virtualKeyword.value.Length() == 0);
		TEST_ASSERT(bases[1]->accessor == CppClassAccessor::Default && bases[1]->virtualKeyword.value == L"virtual");
		TEST_ASSERT(bases[2]->attributes.Count() == 1 && bases[2]->accessor == CppClassAccessor::Protected);
		TEST_ASSERT(bases[2]->variadic.value == L"..." && bases[2]->virtualKeyword.value == L"virtual");
		TEST_ASSERT(AssertName(bases[2]->type, CppQualifiedNameKinds::Context, { L"Base" })->arguments);
		TEST_ASSERT(RequireCppNode<CppQualifiedName>(bases[3]->type)->kind == CppQualifiedNameKinds::Decltype);
		for (auto file : { traceFile(L"VirtualFirst", L"struct D : virtual public B {};"),
			traceFile(L"AccessFirst", L"struct D : public virtual B {};") })
		{
			auto base = RequireCppNode<CppClassDeclaration>(file->decls[0])->body->inheritances[0];
			TEST_ASSERT(base->accessor == CppClassAccessor::Public && base->virtualKeyword.value == L"virtual");
			AssertName(base->type, CppQualifiedNameKinds::Context, { L"B" });
		}
	});

	TEST_CASE(L"Names and contextual specifiers")
	{
		traceFile(L"LocalOrdinaryName", L"void f() { auto x = a[i]; switch (x) {} }");
		traceFile(L"LocalFinalName", L"void f() { auto final = a[i]; switch (final) {} }");
		AssertName(traceExpr(L"MemberFinal", L"ns::final"), CppQualifiedNameKinds::Context, { L"ns", L"final" });
		traceFile(L"VirtSpecifiers", L"struct C final : B { void final() override final; };");
		auto file = traceFile(L"ElaboratedFinal", L"struct S final = {};");
		auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[0]));
		auto name = RequireCppNode<CppNameIdentifier>(AssertPrefix(part->declarator, {})->id);
		TEST_ASSERT(name->kind == CppNameKinds::Normal && name->name.value == L"final");
		RequireCppNode<CppBraceExprCommon>(RequireCppNode<CppVarValueInit>(part->init)->expr);
	});

	TEST_CASE(L"Variable template arguments end before the initializer")
	{
		traceFile(L"NestedPartialControl", L"template<class T, class U> constexpr bool f<C<T, U>> = (f<T>);");
		traceFile(L"ArrayPartialControl", L"template<class T, int N> constexpr bool f<T[N]> = (f<T>);");
		for (auto file : {
			traceFile(L"NestedPartialValue", L"template<class T, class U> constexpr bool f<C<T, U>> = f<T>;"),
			traceFile(L"ArrayPartialValue", L"template<class T, int N> constexpr bool f<T[N]> = f<T>;") })
		{
			auto decl = RequireCppNode<CppTemplateDeclaration>(file->decls[0])->decl;
			auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(decl));
			auto target = RequireCppNode<CppDeclaratorCommon>(part->declarator);
			TEST_ASSERT(RequireArgumentList(target->arguments).Count() == 1);
			auto init = RequireCppNode<CppVarValueInit>(part->init);
			auto rhs = AssertName(init->expr, CppQualifiedNameKinds::Context, { L"f" });
			TEST_ASSERT(RequireArgumentList(rhs->arguments).Count() == 1);
		}
	});

	TEST_CASE(L"Nested template arguments and outer separators")
	{
		traceFile(L"DelegatingControl", L"S() : S{(A<B<X, Y>>{}), 0} {}");
		auto ctor = traceFile(L"DelegatingNested", L"S() : S{A<B<X, Y>>{}, 0} {}");
		auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(ctor->decls[0]));
		auto init = RequireCppNode<CppVarStatInit>(part->init);
		TEST_ASSERT(init->initItems.Count() == 1);
		auto list = RequireCppNode<CppVarBraceInit>(init->initItems[0]->init);
		auto args = RequireCppNode<CppBraceExprCommon>(list->braces);
		TEST_ASSERT(args->arguments.Count() == 2);
		auto check = [](Ptr<CppTypeOrExpr> operand)
		{
			auto name = AssertName(operand, CppQualifiedNameKinds::Context, { L"A" });
			auto&& outerArgs = RequireArgumentList(name->arguments);
			TEST_ASSERT(outerArgs.Count() == 1);
			auto inner = AssertName(outerArgs[0], CppQualifiedNameKinds::Context, { L"B" });
			auto&& innerArgs = RequireArgumentList(inner->arguments);
			TEST_ASSERT(innerArgs.Count() == 2);
			AssertName(innerArgs[0], CppQualifiedNameKinds::Context, { L"X" });
			AssertName(innerArgs[1], CppQualifiedNameKinds::Context, { L"Y" });
		};
		check(RequireCppNode<CppCallExpr>(args->arguments[0])->operand);
		for (auto node : { traceExpr(L"ConsumeTwo", L"consume(A<B<X>>{})"),
			traceExpr(L"ConsumeThree", L"consume(A<B<C<X>>>{})") })
		{
			auto call = RequireCppNode<CppCallExpr>(node);
			TEST_ASSERT(call->arguments.Count() == 1);
			TEST_ASSERT(RequireCppNode<CppCallExpr>(call->arguments[0])->kind == CppCallKinds::Brace);
		}
		traceFile(L"QualifiedElementControl", L"void f() { int v{(A<B<X, Y>>::value)}; }");
		WString code = L"void f() { int v{A<B<X, Y>>::value}; }";
		auto file = traceFile(L"QualifiedElement", code);
		auto fn = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[0]));
		auto body = RequireCppNode<CppVarStatInit>(fn->init)->stat;
		auto local = RequireCppNode<CppDeclStat>(body->statements[0]);
		auto var = FirstPart(RequireCppNode<CppVariablesDeclaration>(local->decl));
		auto lists = RequireCppNode<CppBraceExprToResolve>(RequireCppNode<CppVarBraceInit>(var->init)->braces);
		TEST_ASSERT(lists->candidates.Count() == 2);
		bool single = false, split = false;
		for (auto candidate : lists->candidates)
		{
			AssertSource(code, candidate, L"{A<B<X, Y>>::value}");
			auto items = RequireCppNode<CppBraceExprCommon>(candidate);
			if (items->arguments.Count() == 1)
			{
				auto values = RequireCppNode<CppTypeOrExprToResolve>(items->arguments[0]);
				auto value = From(values->candidates).FindType<CppQualifiedName>().First();
				AssertSource(code, value->id, L"value");
				check(value->parent);
				single = true;
			}
			else
			{
				TEST_ASSERT(items->arguments.Count() == 2);
				AssertSource(code, items->arguments[0], L"A<B<X");
				AssertSource(code, items->arguments[1], L"Y>>::value");
				split = true;
			}
		}
		TEST_ASSERT(single && split);
	});

	TEST_CASE(L"Adjacent unnamed non-type defaults")
	{
		traceFile(L"OneDefaultNT", L"template<class T, class U = T, A<U> = 0> void f();");
		traceFile(L"NamedDefaultNT", L"template<class T, class U = T, A<U> a = 0, B<T> b = 0> void f();");
		traceFile(L"FirstNamedNT", L"template<class T, class U = T, A<U> a = 0, B<T> = 0> void f();");
		traceFile(L"SecondNamedNT", L"template<class T, class U = T, A<U> = 0, B<T> b = 0> void f();");
		WString code = L"template<class T, class U = T, A<U> = 0, B<T> = 0> void f();";
		auto file = traceFile(L"UnnamedDefaultNT", code);
		auto header = RequireCppNode<CppTemplateDeclaration>(file->decls[0])->genericHeader;
		TEST_ASSERT(header->parameters.Count() == 4);
		for (vint i : { 2, 3 })
		{
			auto param = RequireCppNode<CppVariablesDeclaration>(header->parameters[i]);
			AssertSource(code, param->type, i == 2 ? L"A<U>" : L"B<T>");
			auto part = FirstPart(param);
			TEST_ASSERT(!part->declarator);
			AssertSource(code, param, i == 2 ? L"A<U> = 0" : L"B<T> = 0");
			AssertSource(code, part->init, L"= 0");
			AssertSource(code, RequireCppNode<CppVarValueInit>(part->init)->expr, L"0");
		}
	});

	TEST_CASE(L"Shared template parameter syntax")
	{
		auto check = [&](const wchar_t* label, const WString& input)
		{
			auto file = traceFile(label, input);
			auto header = RequireCppNode<CppTemplateDeclaration>(file->decls[0])->genericHeader;
			TEST_ASSERT(header->parameters.Count() == 2);
			RequireCppNode<CppOrdinaryGenericParameter>(header->parameters[0]);
			auto vars = RequireCppNode<CppVariablesDeclaration>(header->parameters[1]);
			AssertSource(input, vars->type, L"A<T>");
			auto part = FirstPart(vars);
			auto decl = AssertPrefix(part->declarator, {});
			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == L"U");
			return part;
		};
		auto plain = check(L"SharedParameter", L"template<class T, A<T> U> struct X {};");
		TEST_ASSERT(!plain->init);
		WString code = L"template<class T, A<T> U = int*> struct X {};";
		auto typed = check(L"SharedTypeDefault", code);
		auto expr = RequireCppNode<CppVarValueInit>(typed->init)->expr;
		AssertSource(code, RequireCppNode<CppDeclaratorType>(expr), L"int*");
		auto named = check(L"SharedNameDefault", L"template<class T, A<T> U = T> struct X {};");
		AssertName(RequireCppNode<CppVarValueInit>(named->init)->expr, CppQualifiedNameKinds::Context, { L"T" });
	});

	TEST_CASE(L"A local declaration and an expression share a fork")
	{
		traceFile(L"NestedDeclNamespace", L"template<class T, class U> A<B<C<T>, U>> h;");
		traceFile(L"NestedDeclShallow", L"void f() { A<B<T, U>> h; }");
		auto& parser = GetCppParser();
		WString core = L"A<B<C<T>, U>> h";
		TEST_ASSERT(parser.MeasureRecognition(ParserStates::_DeclNeedSemicolon, core, L"Decl_NestedOnly"));
		runParser.operator()<CppDeclaration>(L"Decl", L"NestedOnly", [&]() { return parser.Parse_DeclNeedSemicolon(core); });
		auto statement = [&](const wchar_t* label, const WString& code)
		{
			auto file = traceFile(label, code);
			auto fn = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[0]));
			auto body = RequireCppNode<CppVarStatInit>(fn->init)->stat;
			TEST_ASSERT(body->statements.Count() == 1);
			return RequireCppNode<CppStatementToResolve>(body->statements[0]);
		};
		auto local = statement(L"NestedDeclLocal", L"void f() { A<B<C<T>, U>> h; }");
		auto decl = From(local->candidates).FindType<CppDeclStat>().First();
		auto vars = RequireCppNode<CppVariablesDeclaration>(decl->decl);
		auto id = RequireCppNode<CppNameIdentifier>(AssertPrefix(FirstPart(vars)->declarator, {})->id);
		TEST_ASSERT(id->name.value == L"h");
		auto outer = AssertName(vars->type, CppQualifiedNameKinds::Context, { L"A" });
		auto&& outerArgs = RequireArgumentList(outer->arguments);
		TEST_ASSERT(outerArgs.Count() == 1);
		auto inner = AssertName(outerArgs[0], CppQualifiedNameKinds::Context, { L"B" });
		auto&& innerArgs = RequireArgumentList(inner->arguments);
		TEST_ASSERT(innerArgs.Count() == 2);
		AssertName(innerArgs[1], CppQualifiedNameKinds::Context, { L"U" });

		bool found = false;
		for (auto expr : From(local->candidates).FindType<CppExprStat>())
		{
			auto choices = expr->expr.Cast<CppTypeOrExprToResolve>();
			if (!choices) continue;
			for (auto binary : From(choices->candidates).FindType<CppBinaryExpr>())
			{
				if (binary->op != CppOperators::Comma) continue;
				auto shift = RequireCppNode<CppBinaryExpr>(binary->right);
				TEST_ASSERT(shift->op == CppOperators::RightShift);
				AssertName(shift->left, CppQualifiedNameKinds::Context, { L"U" });
				AssertName(shift->right, CppQualifiedNameKinds::Context, { L"h" });
				auto left = RequireCppNode<CppTypeOrExprToResolve>(binary->left);
				for (auto less : From(left->candidates).FindType<CppBinaryExpr>())
				{
					auto first = less->left.Cast<CppBinaryExpr>();
					if (!first || first->op != CppOperators::LT || less->op != CppOperators::LT) continue;
					AssertName(first->left, CppQualifiedNameKinds::Context, { L"A" });
					AssertName(first->right, CppQualifiedNameKinds::Context, { L"B" });
					auto name = AssertName(less->right, CppQualifiedNameKinds::Context, { L"C" });
					AssertName(RequireArgumentList(name->arguments)[0], CppQualifiedNameKinds::Context, { L"T" });
					found = true;
				}
			}
		}
		TEST_ASSERT(found);

		WString code = L"void f() { A<B<C<T>, U>> k(C<T>{}, value); }";
		auto call = statement(L"NestedDeclCall", code);
		auto k = From(call->candidates).FindType<CppDeclStat>().First();
		auto init = FirstPart(RequireCppNode<CppVariablesDeclaration>(k->decl))->init;
		auto args = RequireCppNode<CppVarParanthesisInitCommon>(init);
		TEST_ASSERT(args->arguments.Count() == 2);
		AssertSource(code, RequireCppNode<CppCallExpr>(args->arguments[0]), L"C<T>{}");
		AssertSource(code, args->arguments[1], L"value");
	});

	TEST_CASE(L"Keep the comma with each candidate template argument list")
	{
		auto outer = [&](const wchar_t* label, const WString& input)
		{
			auto expr = traceExpr(label, input);
			if (auto choice = expr.Cast<CppTypeOrExprToResolve>())
			{
				expr = From(choice->candidates).FindType<CppQualifiedName>().First();
			}
			return AssertName(expr, CppQualifiedNameKinds::Context, { L"A" })->arguments;
		};
		auto two = outer(L"NestedArgsOuter", L"A<(B < C), D<E>>");
		auto one = outer(L"NestedArgsInner", L"A<B<C, (D < E)>>");
		TEST_ASSERT(RequireArgumentList(two).Count() == 2);
		TEST_ASSERT(RequireArgumentList(one).Count() == 1);

		WString input = L"A<B<C, D<E>>";
		auto choice = RequireCppNode<CppGenericArgumentsToResolve>(outer(L"NestedArgsChoice", input));
		TEST_ASSERT(choice->candidates.Count() == 2);
		AssertSource(input, choice, L"<B<C, D<E>>");
		bool commaInA = false, commaInB = false;
		for (auto candidate : choice->candidates)
		{
			AssertSource(input, candidate, L"<B<C, D<E>>");
			auto&& args = RequireArgumentList(candidate);
			if (args.Count() == 2)
			{
				auto less = RequireCppNode<CppBinaryExpr>(args[0]);
				TEST_ASSERT(less->op == CppOperators::LT);
				AssertSource(input, less, L"B<C");
				auto d = AssertName(args[1], CppQualifiedNameKinds::Context, { L"D" });
				auto&& inner = RequireArgumentList(d->arguments);
				TEST_ASSERT(inner.Count() == 1);
				AssertName(inner[0], CppQualifiedNameKinds::Context, { L"E" });
				commaInA = true;
			}
			else
			{
				TEST_ASSERT(args.Count() == 1);
				auto b = AssertName(args[0], CppQualifiedNameKinds::Context, { L"B" });
				auto&& inner = RequireArgumentList(b->arguments);
				TEST_ASSERT(inner.Count() == 2);
				AssertName(inner[0], CppQualifiedNameKinds::Context, { L"C" });
				auto less = RequireCppNode<CppBinaryExpr>(inner[1]);
				TEST_ASSERT(less->op == CppOperators::LT);
				AssertSource(input, less, L"D<E");
				commaInB = true;
			}
		}
		TEST_ASSERT(commaInA && commaInB);
	});

	TEST_CASE(L"Keep the declaration alongside a competing template argument list")
	{
		auto global = traceFile(L"NestedArgsGlobal", L"A<B<C, D<E>>> x;");
		auto local = traceFile(L"NestedArgsLocal", L"void f() { A<B<C, D<E>>> x; }");
		auto fn = FirstPart(RequireCppNode<CppVariablesDeclaration>(local->decls[0]));
		auto body = RequireCppNode<CppVarStatInit>(fn->init)->stat;
		TEST_ASSERT(body->statements.Count() == 1);
		auto stat = RequireCppNode<CppStatementToResolve>(body->statements[0]);
		bool found = false;
		for (auto expr : From(stat->candidates).FindType<CppExprStat>())
		{
			auto comparison = expr->expr.Cast<CppBinaryExpr>();
			if (!comparison || comparison->op != CppOperators::GT) continue;
			auto a = AssertName(comparison->left, CppQualifiedNameKinds::Context, { L"A" });
			TEST_ASSERT(RequireCppNode<CppGenericArgumentsToResolve>(a->arguments)->candidates.Count() == 2);
			AssertName(comparison->right, CppQualifiedNameKinds::Context, { L"x" });
			found = true;
		}
		TEST_ASSERT(found);

		auto decl = From(stat->candidates).FindType<CppDeclStat>().First();
		for (auto node : { global->decls[0], decl->decl })
		{
			auto vars = RequireCppNode<CppVariablesDeclaration>(node);
			auto id = RequireCppNode<CppNameIdentifier>(AssertPrefix(FirstPart(vars)->declarator, {})->id);
			TEST_ASSERT(id->name.value == L"x");
			auto a = AssertName(vars->type, CppQualifiedNameKinds::Context, { L"A" });
			auto&& args = RequireArgumentList(a->arguments);
			TEST_ASSERT(args.Count() == 1);
			auto b = AssertName(args[0], CppQualifiedNameKinds::Context, { L"B" });
			TEST_ASSERT(RequireArgumentList(b->arguments).Count() == 2);
		}
	});

	TEST_CASE(L"Comparisons and closing angles")
	{
		traceExpr(L"OrThree", L"a < b || c < d || a >= b");
		traceExpr(L"OrGroup", L"(a < b) || c < d || a >= b || c >= d");
		auto result = traceExpr(L"OrFour", L"a < b || c < d || a >= b || c >= d");
		for (auto op : { CppOperators::GE, CppOperators::GE, CppOperators::LT })
		{
			auto node = RequireCppNode<CppBinaryExpr>(result);
			TEST_ASSERT(node->op == CppOperators::Or);
			TEST_ASSERT(RequireCppNode<CppBinaryExpr>(node->right)->op == op);
			result = node->left;
		}
		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(result)->op == CppOperators::LT);
		auto check = [&](const wchar_t* label, const WString& input, CppOperators op)
		{
			TEST_ASSERT(RequireCppNode<CppBinaryExpr>(traceExpr(label, input))->op == op);
		};
		check(L"LessEqual", L"a <= b", CppOperators::LE);
		check(L"GreaterEqual", L"a >= b", CppOperators::GE);
		check(L"SplitShift", L"a > > b", CppOperators::RightShift);
		check(L"LeftAssign", L"a <<= 1", CppOperators::LeftShiftAssign);
		check(L"RightAssign", L"a >>= 1", CppOperators::RightShiftAssign);
		WString code = L"value<C<int>>>=0";
		auto nested = traceExpr(L"NestedComparison", code);
		auto comparison = nested.Cast<CppBinaryExpr>();
		if (auto choice = nested.Cast<CppTypeOrExprToResolve>())
		{
			for (auto candidate : choice->candidates)
			{
				auto binary = candidate.Cast<CppBinaryExpr>();
				if (binary && binary->op == CppOperators::GE) comparison = binary;
			}
		}
		TEST_ASSERT(comparison && comparison->op == CppOperators::GE);
		AssertSource(code, comparison->left, L"value<C<int>>");
		traceFile(L"ComparisonArgument", L"template<int N> using X = Flag<N >= 0>;");
		traceFile(L"ClippingCondition", L"void f() { if (clip.x1 >= clip.x2 || x2 < clip.x1 || y2 < clip.y1 || x1 >= clip.x2 || y1 >= clip.y2) return; }");
	});

	TEST_CASE(L"Declaration or expression in one for initializer")
	{
		traceFile(L"LoopAuto", L"void f() { for (auto* p = first; p; ++p) break; }");
		traceFile(L"LoopPointer", L"void f() { for (T* p = first; p; ++p) break; }");
		traceFile(L"LoopReference", L"void f() { for (T& y = x; ; ) break; }");
		traceFile(L"LoopTemplate", L"void f() { for (Count<T> i = 0; i < 2; ++i) {} }");
	});

	TEST_CASE(L"Keep sizeof operands local to the if condition")
	{
		traceFile(L"SizeofBuiltin", L"template<class T> void f() { if (sizeof(int) > 0) {} }");
		traceFile(L"SizeofElse", L"template<class T> void f() { if (sizeof(T) > 0) {} else {} }");
		traceFile(L"SizeofParens", L"template<class T> void f() { if ((sizeof(T) > 0)) {} }");
		WString code = L"template<class T> void f() { if (sizeof(T) > 0) {} }";
		auto file = traceFile(L"SizeofBare", code);
		auto top = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
		auto fn = FirstPart(RequireCppNode<CppVariablesDeclaration>(top->decl));
		auto body = RequireCppNode<CppVarStatInit>(fn->init)->stat;
		TEST_ASSERT(body->statements.Count() == 1);
		auto branch = RequireCppNode<CppIfElseStat>(body->statements[0]);
		auto cond = RequireCppNode<CppBinaryExpr>(branch->condition);
		auto size = RequireCppNode<CppSizeofExpr>(cond->left);
		AssertName(size->argument, CppQualifiedNameKinds::Context, { L"T" });
		AssertSource(code, size, L"sizeof(T)");
		traceFile(L"SizeofConstexpr", L"template<class T> void f() { if constexpr (sizeof(T) < sizeof(unsigned int)) {} }");
		auto index = RequireCppNode<CppSizeofExpr>(traceExpr(L"SizeofIndex", L"sizeof (p)[i]"));
		RequireCppNode<CppIndexExpr>(index->argument);
		auto member = RequireCppNode<CppSizeofExpr>(traceExpr(L"SizeofMember", L"sizeof (x).member"));
		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(member->argument)->op == CppOperators::Member);
		auto call = RequireCppNode<CppSizeofExpr>(traceExpr(L"SizeofCall", L"sizeof (fn)(x)"));
		TEST_ASSERT(RequireCppNode<CppCallExpr>(call->argument)->arguments.Count() == 1);
	});

	GetCppParser().OnError.Remove(handlerOnError);
	GetCppParser().OnTraceProcessing.Remove(handlerOnTraceProcessing);
	GetCppParser().OnReadyToExecute.Remove(handlerOnReadyToExecute);
}
