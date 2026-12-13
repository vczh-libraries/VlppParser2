#include "TestCppHelper.h"

TEST_FILE
{
	TEST_CASE(L"Enumerator separators stay outside initializers")
	{
		for (auto suffix : { L"A = 1, B = 2", L"A = 1, B = 2, C = 3", L"A = 1, B = 2, C = 3, D = 4,", L"A, B", L"A, B, C", L"A, B, C, D," })
		{
			auto input = L"enum E { " + WString::Unmanaged(suffix) + L" };";
			auto file = GetCppParser().Parse_File(input);
			auto body = RequireCppNode<CppEnumDeclaration>(file->decls[0])->body;
			vint count = 0;
			for (vint i = 0; i < input.Length(); i++)
			{
				auto c = input[i];
				if (c >= L'A' && c <= L'D') count++;
			}
			TEST_ASSERT(body->items.Count() == count);
			for (vint i = 0; i < count; i++)
			{
				auto item = body->items[i];
				TEST_ASSERT(item->name.value == WString::FromChar((wchar_t)(L'A' + i)));
				if (suffix[1] == L' ')
				{
					auto value = RequireCppNode<CppNumericExprLiteral>(item->expr);
					TEST_ASSERT(value->literal.value == itow(i + 1));
					AssertSource(input, value, itow(i + 1));
				}
				else
				{
					TEST_ASSERT(!item->expr);
				}
			}
		}
		auto file = GetCppParser().Parse_File(L"enum E { A = (1, 2), B = 3 };");
		auto body = RequireCppNode<CppEnumDeclaration>(file->decls[0])->body;
		TEST_ASSERT(body->items.Count() == 2);
		auto pair = RequireCppNode<CppParenthesisExpr>(body->items[0]->expr);
		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(pair->expr)->op == CppOperators::Comma);
	});

	TEST_DECL_PARSER(L"Members_Decls", L"ConstructorParameters.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file->decls.Count() == 6);
		auto owner = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
		for (auto decl : { owner->decl, file->decls[1] })
		{
			auto body = RequireCppNode<CppClassDeclaration>(decl)->body;
			TEST_ASSERT(body->memberParts.Count() == 1);
			auto part = body->memberParts[0];
			TEST_ASSERT(part->accessor == CppClassAccessor::Public && part->decls.Count() == 1);
			auto vars = RequireCppNode<CppVariablesDeclaration>(part->decls[0]);
			TEST_ASSERT(!vars->type);
			auto func = RequireCppNode<CppDeclaratorFunctionPartCommon>(AssertPrefix(FirstPart(vars)->declarator, {})->funcPart);
			TEST_ASSERT(func->parameters.Count() == 1);
			auto param = RequireCppNode<CppQualifiedName>(func->parameters[0]);
			AssertSource(lines, param, decl == owner->decl ? L"T" : L"std::nullptr_t");
		}
		for (vint i = 2; i < file->decls.Count(); i++)
		{
			auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[i]));
			auto outer = i == 5 ? AssertPrefix(part->declarator, { CppAdvancedTypeKinds::Pointer }) : AssertPrefix(part->declarator, {});
			auto inner = RequireCppNode<CppDeclaratorCommon>(outer->innerDeclarator);
			TEST_ASSERT((inner->funcPart != nullptr) == (i != 2));
			TEST_ASSERT((outer->funcPart != nullptr) == (i == 4));
			TEST_ASSERT((part->init != nullptr) == (i != 2));
		}
	});

	TEST_DECL_PARSER(L"Members_Decls", L"ConstructorSemicolons.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file->decls.Count() == 9);
		auto section = [&](vint index, CppClassAccessor access, vint count)
		{
			auto decl = file->decls[index];
			if (auto wrapper = decl.Cast<CppTemplateDeclaration>()) decl = wrapper->decl;
			auto body = RequireCppNode<CppClassDeclaration>(decl)->body;
			TEST_ASSERT(body->memberParts.Count() == 1);
			auto part = body->memberParts[0];
			TEST_ASSERT(part->accessor == access && part->decls.Count() == count);
			return part;
		};
		auto checkSpan = [&](Ptr<CppDeclaration> decl, const WString& text)
		{
			auto choice = RequireCppNode<CppDeclarationToResolve>(decl);
			TEST_ASSERT(choice->candidates.Count() == 2);
			AssertSource(lines, choice, text);
			for (auto candidate : choice->candidates) AssertSource(lines, candidate, text);
		};
		auto owner = section(0, CppClassAccessor::Public, 1);
		checkSpan(owner->decls[0], L"Owner(T) {};");
		auto ptr = section(1, CppClassAccessor::Public, 3);
		AssertSource(lines, ptr->decls[0], L"Ptr() = default;");
		checkSpan(ptr->decls[1], L"Ptr(std::nullptr_t) {};");
		AssertSource(lines, ptr->decls[2], L"int next;");

		auto named = section(2, CppClassAccessor::Default, 2);
		auto ctor = FirstPart(RequireCppNode<CppVariablesDeclaration>(named->decls[0]));
		AssertSource(lines, RequireCppNode<CppVarStatInit>(ctor->init)->stat, L"{}");
		AssertSource(lines, ctor->followingEmpty, L";");
		auto sibling = RequireCppNode<CppEmptyDeclaration>(named->decls[1]);
		AssertSource(lines, sibling, L";");
		TEST_ASSERT(ctor->followingEmpty->codeRange.end.index + 1 == sibling->codeRange.start.index);

		auto pair = section(3, CppClassAccessor::Default, 4);
		AssertSource(lines, pair->decls[0], L"int before;");
		checkSpan(pair->decls[1], L"Pair(A) {};");
		checkSpan(pair->decls[2], L"Pair(B) {};");
		AssertSource(lines, pair->decls[3], L"int after;");
		auto data = section(4, CppClassAccessor::Default, 1);
		auto object = FirstPart(RequireCppNode<CppVariablesDeclaration>(data->decls[0]));
		RequireCppNode<CppVarBraceInit>(object->init);
		AssertSource(lines, AssertPrefix(object->declarator, {})->innerDeclarator, L"member");
		TEST_ASSERT(!object->followingEmpty);
		checkSpan(file->decls[7], L"Box (object){};");
	});

	TEST_CASE(L"Only untyped bodies can own the next empty declaration")
	{
		WString input = L"struct X { X(); X(int n) {}; ~X() {}; operator int() const { return 1; }; void f() { return; }; }; ;;";
		auto file = GetCppParser().Parse_File(input);
		TEST_ASSERT(file->decls.Count() == 3);
		for (vint i : { 1, 2 }) AssertSource(input, RequireCppNode<CppEmptyDeclaration>(file->decls[i]), L";");
		auto members = RequireCppNode<CppClassDeclaration>(file->decls[0])->body->memberParts[0];
		TEST_ASSERT(members->decls.Count() == 6);
		for (vint i = 0; i < 5; i++)
		{
			auto vars = RequireCppNode<CppVariablesDeclaration>(members->decls[i]);
			auto part = FirstPart(vars);
			TEST_ASSERT((part->followingEmpty != nullptr) == (i >= 1 && i <= 3));
			if (part->followingEmpty)
			{
				TEST_ASSERT(!vars->type);
				auto body = RequireCppNode<CppVarStatInit>(part->init)->stat;
				AssertSource(input, body, i == 3 ? L"{ return 1; }" : L"{}");
				AssertSource(input, part->followingEmpty, L";");
				TEST_ASSERT(body->codeRange.end.index + 1 == part->followingEmpty->codeRange.start.index);
			}
		}
		AssertSource(input, RequireCppNode<CppEmptyDeclaration>(members->decls[5]), L";");
	});

	TEST_CASE(L"Resolve a comma at the whole initializer list")
	{
		auto parse = [](const WString& args)
		{
			auto input = L"Owner() : member" + args + L" {}";
			auto file = GetCppParser().Parse_File(input);
			auto init = RequireCppNode<CppVarStatInit>(FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[0]))->init);
			TEST_ASSERT(init->initItems.Count() == 1);
			return init->initItems[0]->init;
		};
		for (WString args : { L"(new Pair<T, U>(n))", L"(new ContainerEnumerator<T, TContainer>(container))" })
		{
			auto choice = RequireCppNode<CppVarParanthesisInitToResolve>(parse(args));
			TEST_ASSERT(choice->candidates.Count() == 2);
			vint counts = 0;
			for (auto candidate : choice->candidates)
			{
				auto list = RequireCppNode<CppVarParanthesisInitCommon>(candidate);
				AssertSource(L"Owner() : member" + args + L" {}", list, args);
				counts += list->arguments.Count();
				if (list->arguments.Count() == 1)
				{
					auto expr = RequireCppNode<CppNewExpr>(list->arguments[0]);
					auto name = RequireCppNode<CppQualifiedName>(expr->type[0]);
					TEST_ASSERT(name->arguments->arguments.Count() == 2);
				}
			}
			TEST_ASSERT(counts == 3);
		}
		TEST_ASSERT(RequireCppNode<CppVarParanthesisInitCommon>(parse(L"((new Pair<T, U>(n)))"))->arguments.Count() == 1);
		TEST_ASSERT(RequireCppNode<CppVarParanthesisInitCommon>(parse(L"(x, y)"))->arguments.Count() == 2);
	});

	TEST_CASE(L"Preserve qualified names and calls alongside relational readings")
	{
		auto& parser = GetCppParser();
		for (WString input : { L"A<T>::value", L"A<B<T>>::value", L"_Is_memfunptr<remove_cv_t<_Ty>>::_Bool_type::value" })
		{
			auto alternatives = RequireCppNode<CppTypeOrExprToResolve>(parser.Parse_Expr(input));
			auto name = From(alternatives->candidates).FindType<CppQualifiedName>().First();
			AssertSource(input, name, input);
			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(name->id)->name.value == L"value");
		}
		auto alias = parser.Parse_File(L"using X = typename A<B<T>>::template C<D<E<T>>, T>::type;");
		auto name = AssertName(RequireCppNode<CppUsingTypeDeclaration>(alias->decls[0])->type, CppQualifiedNameKinds::Context, { L"A", L"C", L"type" });
		TEST_ASSERT(name->parent->templateKeyword.value == L"template");
		TEST_ASSERT(name->parent->arguments->arguments.Count() == 2);
		auto shift = RequireCppNode<CppQualifiedName>(parser.Parse_Type(L"X<(n >> 1)>"));
		auto group = RequireCppNode<CppParenthesisExpr>(shift->arguments->arguments[0]);
		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(group->expr)->op == CppOperators::RightShift);
		for (WString input : { L"f<T>(a) <=> f<T>(b)", L"::std::forward<_Ty1>(_Left) <=> ::std::forward<_Ty2>(_Right)" })
		{
			auto alternatives = RequireCppNode<CppTypeOrExprToResolve>(parser.Parse_Expr(input));
			vint comparisons = 0;
			for (auto candidate : alternatives->candidates)
			{
				auto expr = RequireCppNode<CppBinaryExpr>(candidate);
				if (expr->op == CppOperators::Compare)
				{
					RequireCppNode<CppCallExpr>(expr->left);
					RequireCppNode<CppCallExpr>(expr->right);
					AssertSource(input, expr, input);
					comparisons++;
				}
			}
			TEST_ASSERT(comparisons == 1);
		}
		auto less = RequireCppNode<CppBinaryExpr>(parser.Parse_Expr(L"a < b <=> c"));
		TEST_ASSERT(less->op == CppOperators::LT);
		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(less->right)->op == CppOperators::Compare);
	});

	TEST_CASE(L"Retain a function type inside the declaration candidate")
	{
		auto& parser = GetCppParser();
		for (WString input : { L"Func<Ptr<U>(T)> value;", L"Func<Result(T)> value;", L"Func<Ptr<U>(T)> f = [](T t)->Ptr<U> {return t.template Cast<U>(); };" })
		{
			auto global = parser.Parse_File(input);
			auto stat = RequireCppNode<CppStatementToResolve>(parser.Parse_Stat(input));
			auto local = From(stat->candidates).FindType<CppDeclStat>().First();
			TEST_ASSERT(From(stat->candidates).FindType<CppExprStat>().Count() > 0);
			for (auto decl : { global->decls[0], local->decl })
			{
				auto vars = RequireCppNode<CppVariablesDeclaration>(decl);
				auto name = AssertName(vars->type, CppQualifiedNameKinds::Context, { L"Func" });
				auto arg = RequireCppNode<CppTypeOrExprToResolve>(name->arguments->arguments[0]);
				AssertAmbiguousBranches<CppDeclaratorType, CppCallExpr>::AssertCandidates(arg->candidates);
				auto type = From(arg->candidates).FindType<CppDeclaratorType>().First();
				auto func = RequireCppNode<CppDeclaratorFunctionPartCommon>(AssertPrefix(type->declarator, {})->funcPart);
				TEST_ASSERT(func->parameters.Count() == 1);
				AssertName(func->parameters[0], CppQualifiedNameKinds::Context, { L"T" });
				if (input[5] == L'P')
				{
					auto result = AssertName(type->type, CppQualifiedNameKinds::Context, { L"Ptr" });
					AssertName(result->arguments->arguments[0], CppQualifiedNameKinds::Context, { L"U" });
					AssertSource(input, type, L"Ptr<U>(T)");
				}
				if (auto init = FirstPart(vars)->init)
				{
					RequireCppNode<CppLambdaExpr>(RequireCppNode<CppVarValueInit>(init)->expr);
				}
			}
		}
		ParseAmbiguousStatement<CppStatementToResolve, CppExprStat, CppDeclStat>(parser, L"A<B>C;");
		ParseAmbiguousTypeExpr<CppTypeOrExprToResolve, CppCallExpr, CppBinaryExpr, CppDeclaratorType>(parser, L"A<B>(C)");
	});

	TEST_PARSER(L"TypeOrExpr", L"Ambiguous_EE")
	{
		ParseAmbiguousTypeExpr<CppTypeOrExprToResolve, CppExprOnly>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"Ambiguous_EQ")
	{
		ParseAmbiguousTypeExpr<CppTypeOrExprToResolve, CppExprOnly, CppQualifiedName>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"Ambiguous_ET")
	{
		ParseAmbiguousTypeExpr<CppTypeOrExprToResolve, CppExprOnly, CppDeclaratorType>(parser, line);
	});

	TEST_PARSER(L"TypeOrExpr", L"Ambiguous_CBF")
	{
		ParseAmbiguousTypeExpr<CppTypeOrExprToResolve, CppCallExpr, CppBinaryExpr, CppDeclaratorType>(parser, line);
	});

	TEST_PARSER(L"Statements", L"Ambiguous")
	{
		ParseAmbiguousStatement<CppStatementToResolve, CppExprStat, CppDeclStat>(parser, line);
	});
}
