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
				TEST_ASSERT(target->arguments && target->arguments->arguments.Count() == (vint)ids.size());
				vint index = 0;
				for (auto id : ids)
				{
					AssertName(target->arguments->arguments[index++], CppQualifiedNameKinds::Context, { id });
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
		auto choice = RequireCppNode<CppTypeOrExprOrOthersToResolve>(first);
		TEST_ASSERT(choice->candidates.Count() == 2);
		AssertAmbiguousBranches<CppConstrainedGenericParameter, CppVariablesDeclaration>::AssertCandidates(choice->candidates);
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

	TEST_CASE(L"Class head specifiers")
	{
		traceFile(L"ClassHeadPlain", L"class _Lockit {};");
		WString input = L"class __declspec(dllimport) _Lockit {};";
		auto file = traceFile(L"ClassHeadImport", input);
		auto cls = RequireCppNode<CppClassDeclaration>(file->decls[0]);
		TEST_ASSERT(cls->name.value == L"_Lockit" && cls->headKeywords.Count() == 1);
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

	TEST_CASE(L"Localize a constrained parameter after an ordinary one")
	{
		auto control = traceFile(L"ParameterControl", L"template<typename T, int Value> auto Id = Value;");
		auto file = traceFile(L"ParameterChoice", L"template<typename T, T Value> auto Id = Value;");
		RequireCppNode<CppVariablesDeclaration>(RequireCppNode<CppTemplateDeclaration>(control->decls[0])->genericHeader->parameters[1]);
		auto header = RequireCppNode<CppTemplateDeclaration>(file->decls[0])->genericHeader;
		RequireCppNode<CppOrdinaryGenericParameter>(header->parameters[0]);
		auto choice = RequireCppNode<CppTypeOrExprOrOthersToResolve>(header->parameters[1]);
		TEST_ASSERT(choice->candidates.Count() == 2);
		AssertAmbiguousBranches<CppConstrainedGenericParameter, CppVariablesDeclaration>::AssertCandidates(choice->candidates);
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

	GetCppParser().OnError.Remove(handlerOnError);
	GetCppParser().OnTraceProcessing.Remove(handlerOnTraceProcessing);
	GetCppParser().OnReadyToExecute.Remove(handlerOnReadyToExecute);
}
