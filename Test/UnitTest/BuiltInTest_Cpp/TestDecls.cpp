#include "TestCppHelper.h"

static Ptr<CppDeclaratorVariablePartCommon> FunctionPart(Ptr<CppVariablesDeclaration> vars)
{
	if (auto choice = vars->firstVarPart.Cast<CppDeclaratorVariablePartToResolve>())
	{
		for (auto candidate : choice->candidates)
		{
			auto part = RequireCppNode<CppDeclaratorVariablePartCommon>(candidate);
			if (RequireCppNode<CppDeclaratorCommon>(part->declarator)->funcPart) return part;
		}
	}
	return FirstPart(vars);
}

TEST_FILE
{
	TEST_DECL_PARSER(L"GenericPS_Decls", L"VariableTemplateInitializers.txt")
	{
		auto file = parser.Parse_File(lines);
		for (vint i : { 2, 3, 6 })
		{
			auto decl = RequireCppNode<CppTemplateDeclaration>(file->decls[i])->decl;
			auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(decl));
			auto target = AssertPrefix(part->declarator, {});
			AssertSource(lines, target, i == 2 ? L"f<C<T, U>>" : i == 3 ? L"f<T[N]>" : L"handled<Traits<T>>");
			auto init = RequireCppNode<CppVarValueInit>(part->init);
			AssertSource(lines, init, L"= f<T>");
			AssertSource(lines, init->expr, L"f<T>");
			if (i == 3)
			{
				auto&& args = RequireArgumentList(target->arguments);
				TEST_ASSERT(args.Count() == 1);
				auto array = RequireCppNode<CppTypeOrExprToResolve>(args[0]);
				AssertAmbiguousBranches<CppDeclaratorType, CppIndexExpr>::AssertCandidates(array->candidates);
				AssertSource(lines, array, L"T[N]");
			}
		}
	});

	TEST_DECL_PARSER(L"Generic_Decls", L"ConstrainedDefault.txt")
	{
		auto file = parser.Parse_File(lines);
		auto wrapper = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
		auto body = RequireCppNode<CppClassDeclaration>(wrapper->decl)->body;
		auto suffix = [&](Ptr<CppClassBody> owner, vint i)
		{
			auto vars = RequireCppNode<CppVariablesDeclaration>(owner->memberParts[0]->decls[i]);
			auto decl = RequireCppNode<CppDeclaratorCommon>(FunctionPart(vars)->declarator);
			return RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
		};
		vint index = 0;
		for (auto constraint : { L"(sizeof(T) > 1)", L"Copyable<T>", L"Destructible<T>", L"A<T> && B<T> && C<T>", L"Movable<T>" })
		{
			auto fn = suffix(body, index);
			AssertSource(lines, fn->constraint, constraint);
			TEST_ASSERT(fn->keywords.Count() == 1);
			AssertSource(lines, fn->keywords[0], L"= default");
			if (index == 4) AssertSource(lines, fn->deferredType, L"Wrapper&");
			else TEST_ASSERT(!fn->deferredType);
			index++;
		}
		auto other = RequireCppNode<CppClassDeclaration>(file->decls[1])->body;
		index = 0;
		for (auto keyword : { L"= 0", L"override", L"= delete", L"= default" })
		{
			auto fn = suffix(other, index);
			TEST_ASSERT(!fn->constraint && fn->keywords.Count() == 1);
			AssertSource(lines, fn->deferredType, index == 3 ? L"Interface&" : L"int");
			AssertSource(lines, fn->keywords[0], keyword);
			index++;
		}
	});

	TEST_DECL_PARSER(L"Generic_Decls", L"ConstrainedTypeDefaults.txt")
	{
		auto file = parser.Parse_File(lines);
		auto parameter = [&](vint i)
		{
			auto header = RequireCppNode<CppTemplateDeclaration>(file->decls[i])->genericHeader;
			TEST_ASSERT(header->parameters.Count() == 2);
			return header->parameters[1];
		};
		auto unnamed = FirstPart(RequireCppNode<CppVariablesDeclaration>(parameter(3)));
		TEST_ASSERT(!unnamed->declarator);
		AssertSource(lines, RequireCppNode<CppVarValueInit>(unnamed->init)->expr, L"int*");
		auto pack = AssertPrefix(FirstPart(RequireCppNode<CppVariablesDeclaration>(parameter(4)))->declarator, {});
		TEST_ASSERT(pack->variadic.value == L"...");
		AssertSource(lines, pack->id, L"Us");
		AssertSource(lines, RequireCppNode<CppQualifiedName>(parameter(5)), L"A<T>");
	});

	TEST_DECL_PARSER(L"Decls", L"StructuredBindings.txt")
	{
		auto file = parser.Parse_File(lines);
		for (vint i = 2; i < 8; i++)
		{
			auto binding = RequireCppNode<CppStructuredBindingDeclaration>(file->decls[i]);
			TEST_ASSERT(binding->bindings.Count() == 2 && binding->init);
			if (i >= 6) TEST_ASSERT(binding->keywords[0]->keyword.value == (i == 6 ? L"static" : L"thread_local"));
		}
		auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[8]));
		auto& stats = RequireCppNode<CppVarStatInit>(part->init)->stat->statements;
		for (vint i : { 1, 2 })
		{
			auto loop = RequireCppNode<CppForStat>(stats[i]);
			auto header = RequireCppNode<CppForStatIterateCondition>(loop->conditionPart);
			auto binding = RequireCppNode<CppStructuredBindingDeclaration>(header->decl);
			TEST_ASSERT(!binding->init && binding->bindings.Count() == 2);
			AssertSource(lines, header->collection, L"pairs");
		}
		auto local = RequireCppNode<CppStructuredBindingDeclaration>(RequireCppNode<CppDeclStat>(stats[4])->decl);
		TEST_ASSERT(local->bindings.Count() == 3 && local->init);
		auto branch = RequireCppNode<CppIfElseStat>(stats[7]);
		auto init = RequireCppNode<CppStructuredBindingDeclaration>(branch->varsDecl);
		AssertSource(lines, init, L"auto [i, j] = pair");
		AssertSource(lines, branch->condition, L"i");
	});

	TEST_DECL_PARSER(L"Generic_Decls", L"TypeExtensions.txt")
	{
		auto file = parser.Parse_File(lines);
		auto templ = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
		auto function = FunctionPart(RequireCppNode<CppVariablesDeclaration>(templ->decl));
		auto suffix = RequireCppNode<CppDeclaratorFunctionPartCommon>(AssertPrefix(function->declarator, {})->funcPart);
		auto param = RequireCppNode<CppVariablesDeclaration>(suffix->parameters[0]);
		AssertName(RequireCppNode<CppUnalignedType>(param->type)->type, CppQualifiedNameKinds::Context, { L"T" });
		auto array = AssertPrefix(FirstPart(param)->declarator, {});
		TEST_ASSERT(array->arrayParts.Count() == 1);
		AssertSource(lines, array->arrayParts[0], L"[N]");
		auto ref = AssertPrefix(array->innerDeclarator, { CppAdvancedTypeKinds::LRef });
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(ref->id)->name.value == L"items");
	});

	TEST_DECL_PARSER(L"Generic_Decls", L"CompileTime.txt")
	{
		auto file = parser.Parse_File(lines);
		auto immediate = RequireCppNode<CppVariablesDeclaration>(file->decls[1]);
		TEST_ASSERT(immediate->keywords[0]->keyword.value == L"consteval");
		auto member = [&](vint i)
		{
			auto body = RequireCppNode<CppClassDeclaration>(file->decls[i])->body;
			return RequireCppNode<CppVariablesDeclaration>(body->memberParts[0]->decls[0]);
		};
		TEST_ASSERT(member(2)->keywords[0]->keyword.value == L"consteval");
		TEST_ASSERT(member(3)->keywords.Count() == 2);
		TEST_ASSERT(member(3)->keywords[0]->keyword.value == L"static" && member(3)->keywords[1]->keyword.value == L"consteval");
		for (auto code : { L"[]() consteval {return 1;}", L"[] consteval {return 1;}" })
		{
			auto lambda = RequireCppNode<CppLambdaExpr>(parser.Parse_Expr(code));
			auto header = RequireCppNode<CppDeclaratorFunctionPartCommon>(lambda->functionHeader);
			TEST_ASSERT(header->keywords[0]->keyword.value == L"consteval");
		}
	});

	TEST_DECL_PARSER(L"Decls", L"Coroutines.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file->decls.Count() == 3);
		auto body = RequireCppNode<CppClassDeclaration>(file->decls[0])->body;
		auto member = RequireCppNode<CppVariablesDeclaration>(body->memberParts[0]->decls[0]);
		auto decl = AssertPrefix(FunctionPart(member)->declarator, {});
		auto id = RequireCppNode<CppOperatorIdentifier>(decl->id);
		TEST_ASSERT(id->op == CppOperators::CoAwait);
		AssertSource(lines, id, L"operator co_await");

		auto block = [&](vint index)
		{
			auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[index]));
			return RequireCppNode<CppVarStatInit>(part->init)->stat;
		};
		auto simple = block(1);
		TEST_ASSERT(simple->statements.Count() == 3);
		auto wait = RequireCppNode<CppPrefixUnaryExpr>(RequireCppNode<CppExprStat>(simple->statements[0])->expr);
		TEST_ASSERT(wait->op == CppOperators::CoAwait);
		AssertSource(lines, wait->operand, L"ready");
		auto number = RequireCppNode<CppYieldExpr>(RequireCppNode<CppExprStat>(simple->statements[1])->expr);
		AssertSource(lines, number->argument, L"42");
		TEST_ASSERT(!RequireCppNode<CppCoReturnStat>(simple->statements[2])->expr);

		auto replay = block(2);
		TEST_ASSERT(replay->statements.Count() == 6);
		const wchar_t* calls[] = { L"state->values.Get(index++)->Value()", L"view.array->Get(j)", L"snapshot->Get(i - 1)" };
		for (vint i = 0; i < 3; i++)
		{
			auto expr = RequireCppNode<CppExprStat>(replay->statements[i])->expr;
			auto call = RequireCppNode<CppCallExpr>(RequireCppNode<CppYieldExpr>(expr)->argument);
			AssertSource(lines, call, calls[i]);
			TEST_ASSERT(RequireCppNode<CppBinaryExpr>(call->operand)->op == CppOperators::Pointer);
		}
		auto branch = RequireCppNode<CppIfElseStat>(replay->statements[3]);
		TEST_ASSERT(!RequireCppNode<CppCoReturnStat>(branch->trueStat)->expr);
		auto item = RequireCppNode<CppExprStat>(replay->statements[4])->expr;
		auto ptr = RequireCppNode<CppPrefixUnaryExpr>(RequireCppNode<CppYieldExpr>(item)->argument);
		TEST_ASSERT(ptr->op == CppOperators::Mul);
		AssertSource(lines, ptr, L"*item");
		auto last = RequireCppNode<CppExprStat>(replay->statements[5]);
		AssertSource(lines, last, L"co_yield Pair<T, U>(*x, *y);");
		auto pair = RequireCppNode<CppTypeOrExprToResolve>(last->expr);
		TEST_ASSERT(pair->candidates.Count() == 2);
		AssertAmbiguousBranches<CppYieldExpr, CppBinaryExpr>::AssertCandidates(pair->candidates);
		for (auto candidate : pair->candidates) AssertSource(lines, candidate, L"co_yield Pair<T, U>(*x, *y)");
	});

	TEST_DECL_PARSER(L"Members_Decls", L"Comparison.txt")
	{
		auto file = parser.Parse_File(lines);
		for (vint i = 0; i < 3; i++)
		{
			auto body = RequireCppNode<CppClassDeclaration>(file->decls[i])->body;
			auto vars = RequireCppNode<CppVariablesDeclaration>(body->memberParts[0]->decls[i == 2 ? 0 : 1]);
			auto part = FunctionPart(vars);
			auto id = RequireCppNode<CppOperatorIdentifier>(AssertPrefix(part->declarator, {})->id);
			TEST_ASSERT(id->op == CppOperators::Compare);
			AssertSource(lines, id, L"operator<=>");
			if (i == 1)
			{
				auto suffix = RequireCppNode<CppDeclaratorFunctionPartCommon>(AssertPrefix(part->declarator, {})->funcPart);
				AssertSource(lines, suffix->keywords[1], L"= default");
			}
			if (i == 2) TEST_ASSERT(vars->keywords[0]->keyword.value == L"friend");
		}
	});

	TEST_DECL_PARSER(L"GenericMember_Decls", L"ConstructorTemplateIds.txt")
	{
		auto file = parser.Parse_File(lines);
		auto members = [&](vint index)
		{
			auto templ = RequireCppNode<CppTemplateDeclaration>(file->decls[index]);
			return RequireCppNode<CppClassDeclaration>(templ->decl)->body->memberParts[0];
		};
		auto section = members(1);
		TEST_ASSERT(section->accessor == CppClassAccessor::Public && section->decls.Count() == 4);
		AssertSource(lines, section->decls[0], L"RegexMatch_<T>(const RegexMatch_<T>&) = delete;");
		AssertSource(lines, section->decls[1], L"RegexMatch_<T>(RegexMatch_<T>&&) = delete;");
		AssertSource(lines, section->decls[2], L"RegexMatch_<T>& operator=(const RegexMatch_<T>&) = delete;");
		AssertSource(lines, section->decls[3], L"RegexMatch_<T>& operator=(RegexMatch_<T>&&) = delete;");

		auto wrapper = members(2);
		TEST_ASSERT(wrapper->decls.Count() == 3);
		auto templ = RequireCppNode<CppTemplateDeclaration>(wrapper->decls[0]);
		auto ctor = FirstPart(RequireCppNode<CppVariablesDeclaration>(templ->decl));
		AssertSource(lines, AssertPrefix(ctor->declarator, {})->arguments, L"<T>");
		AssertSource(lines, RequireCppNode<CppVarStatInit>(ctor->init)->stat, L"{}");
		auto dtor = AssertPrefix(FirstPart(RequireCppNode<CppVariablesDeclaration>(wrapper->decls[2]))->declarator, {});
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(dtor->id)->kind == CppNameKinds::Dtor);
		TEST_ASSERT(!dtor->arguments);
	});

	TEST_DECL_PARSER(L"GenericMember_Decls", L"Explicit.txt")
	{
		auto file = parser.Parse_File(lines);
		auto wrapper = RequireCppNode<CppClassDeclaration>(RequireCppNode<CppTemplateDeclaration>(file->decls[0])->decl);
		auto keyword = [](Ptr<CppDeclaration> decl)
		{
			if (auto choice = decl.Cast<CppDeclarationToResolve>())
			{
				for (auto candidate : choice->candidates)
				{
					if (!RequireCppNode<CppVariablesDeclaration>(candidate)->type) decl = candidate;
				}
			}
			auto kw = RequireCppNode<CppVariablesDeclaration>(decl)->keywords[0];
			TEST_ASSERT(kw->keyword.value == L"explicit");
			return kw;
		};
		auto part = wrapper->body->memberParts[0];
		AssertSource(lines, keyword(part->decls[0])->explicitCondition, L"sizeof(T) > 1");
		AssertSource(lines, keyword(part->decls[1])->explicitCondition, L"sizeof(T) == 1");
		auto guide = RequireCppNode<CppTemplateDeclaration>(file->decls[1]);
		AssertSource(lines, keyword(guide->decl)->explicitCondition, L"sizeof(T) > 1");
		auto pair = RequireCppNode<CppClassDeclaration>(file->decls[2])->body->memberParts[0];
		AssertSource(lines, keyword(pair->decls[0])->explicitCondition, L"!conjunction_v<A, B>");
		TEST_ASSERT(!keyword(pair->decls[1])->explicitCondition);
	});

	TEST_DECL_PARSER(L"GenericMember_Decls", L"UsingList.txt")
	{
		auto file = parser.Parse_File(lines);
		auto list = RequireCppNode<CppUsingValueDeclaration>(file->decls[2]);
		TEST_ASSERT(list->items.Count() == 2);
		AssertSource(lines, list->items[0], L"First::function");
		AssertSource(lines, list->items[1], L"Second::value");
		auto templ = RequireCppNode<CppTemplateDeclaration>(file->decls[3]);
		auto member = RequireCppNode<CppClassDeclaration>(templ->decl)->body->memberParts[0]->decls[0];
		for (auto decl : { member, file->decls[4], file->decls[5] })
		{
			auto pack = RequireCppNode<CppUsingValueDeclaration>(decl);
			TEST_ASSERT(pack->items.Count() == 1 && pack->items[0]->variadic.value == L"...");
		}
		auto types = RequireCppNode<CppUsingValueDeclaration>(file->decls[6]);
		for (auto item : types->items) TEST_ASSERT(item->typenameKeyword.value == L"typename");
	});

	TEST_DECL_PARSER(L"GenericMember_Decls", L"Initializers.txt")
	{
		auto file = parser.Parse_File(lines);
		auto init = [&](vint i)
		{
			auto decl = file->decls[i];
			if (auto generic = decl.Cast<CppTemplateDeclaration>()) decl = generic->decl;
			auto body = RequireCppNode<CppClassDeclaration>(decl)->body;
			auto vars = RequireCppNode<CppVariablesDeclaration>(body->memberParts[0]->decls[0]);
			return RequireCppNode<CppVarStatInit>(FirstPart(vars)->init);
		};
		AssertSource(lines, init(1)->initItems[0]->name, L"Library::Base");
		AssertSource(lines, init(2)->initItems[0], L"Bases()...");
		AssertSource(lines, init(5)->initItems[0]->name, L"decltype(base)");
		TEST_ASSERT(init(6)->initItems.Count() == 2);
		AssertSource(lines, init(6)->initItems[0]->name, L"ListBase<T>");
		RequireCppNode<CppVarBraceInit>(init(6)->initItems[1]->init);
		auto pack = init(7)->initItems[0];
		TEST_ASSERT(RequireArgumentList(pack->name->arguments).Count() == 2 && pack->variadic.value == L"...");
		AssertSource(lines, init(8)->initItems[1]->name, L"TConsumerRedirection<typename TReader::ConsumerType>");
	});

	TEST_DECL_PARSER(L"Generic_Decls", L"Instantiation.txt")
	{
		auto file = parser.Parse_File(lines);
		for (vint i : { 1, 2, 4, 5, 6, 7, 8, 9 })
		{
			auto item = RequireCppNode<CppExplicitInstantiationDeclaration>(file->decls[i]);
			TEST_ASSERT((item->externKeyword.value == L"extern") == (i == 2 || i == 5 || i == 6 || i == 8));
			if (i == 1 || i == 2 || i == 6 || i == 7)
			{
				auto cls = RequireCppNode<CppClassDeclaration>(item->decl);
				TEST_ASSERT(RequireCppNode<CppNameIdentifier>(cls->name->id)->name.value == (i <= 2 ? L"Box" : L"ObjectString"));
			}
			else
			{
				auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(item->decl));
				auto name = RequireCppNode<CppNameIdentifier>(AssertPrefix(part->declarator, {})->id);
				TEST_ASSERT(name->name.value == (i <= 5 ? L"identity" : L"_utftoutf"));
			}
		}
		TEST_ASSERT(RequireCppNode<CppTemplateDeclaration>(file->decls[10])->genericHeader->parameters.Count() == 0);
	});

	TEST_DECL_PARSER(L"Decls", L"Alignment.txt")
	{
		auto file = parser.Parse_File(lines);
		auto alignment = [&](vint i, vint j, const wchar_t* value)
		{
			auto vars = RequireCppNode<CppVariablesDeclaration>(file->decls[i]);
			AssertSource(lines, vars->attributes[j]->alignment, value);
		};
		alignment(0, 0, L"32");
		alignment(1, 0, L"double");
		alignment(2, 0, L"8");
		alignment(2, 1, L"16");
		auto storage = RequireCppNode<CppClassDeclaration>(RequireCppNode<CppTemplateDeclaration>(file->decls[3])->decl);
		auto bytes = RequireCppNode<CppVariablesDeclaration>(storage->body->memberParts[0]->decls[0]);
		TEST_ASSERT(bytes->attributes[0]->variadic.value == L"...");
		AssertSource(lines, bytes->attributes[0]->alignment, L"Types");
		auto buffer = RequireCppNode<CppClassDeclaration>(file->decls[4]);
		AssertSource(lines, buffer->headAttributes[0]->alignment, L"16");
		auto members = buffer->body->memberParts[0];
		auto data = RequireCppNode<CppVariablesDeclaration>(members->decls[1]);
		AssertSource(lines, RequireCppNode<CppVariablesDeclaration>(members->decls[0])->attributes[0]->alignment, L"_Ty");
		AssertSource(lines, data->attributes[0]->alignment, L"sizeof(_Ty)");
		TEST_ASSERT(data->keywords[0]->keyword.value == L"mutable");
	});

	TEST_DECL_PARSER(L"Generic_Decls", L"Concepts.txt")
	{
		auto file = parser.Parse_File(lines);
		auto generic = [&](vint index) { return RequireCppNode<CppTemplateDeclaration>(file->decls[index]); };
		auto conceptDecl = RequireCppNode<CppConceptDeclaration>(generic(0)->decl);
		TEST_ASSERT(conceptDecl->name.value == L"Any");
		for (vint i = 1; i <= 4; i++)
		{
			auto param = generic(i)->genericHeader->parameters[0];
			if (i == 3)
			{
				AssertName(param, CppQualifiedNameKinds::Context, { L"Any" });
				continue;
			}
			auto vars = RequireCppNode<CppVariablesDeclaration>(param);
			AssertName(vars->type, CppQualifiedNameKinds::Context, { L"Any" });
			auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
			TEST_ASSERT((decl->id != nullptr) == (i <= 2));
			TEST_ASSERT((decl->variadic.value == L"...") == (i % 2 == 0));
		}
		auto function = [](Ptr<CppDeclaration> decl)
		{
			auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(decl));
			return RequireCppNode<CppDeclaratorFunctionPartCommon>(AssertPrefix(part->declarator, {})->funcPart);
		};
		AssertSource(lines, generic(5)->genericHeader->constraint, L"Any<T>");
		AssertSource(lines, function(generic(6)->decl)->constraint, L"Any<T>");
		auto param = RequireCppNode<CppVariablesDeclaration>(function(file->decls[7])->parameters[0]);
		auto variable = RequireCppNode<CppVariablesDeclaration>(file->decls[8]);
		for (auto vars : { param, variable })
		{
			AssertAuto(RequireCppNode<CppConstrainedPlaceholder>(vars->type)->placeholder);
		}
		auto result = RequireCppNode<CppVariablesDeclaration>(file->decls[9]);
		AssertDecltypeAuto(RequireCppNode<CppConstrainedPlaceholder>(result->type)->placeholder);
		auto complete = RequireCppNode<CppConceptDeclaration>(generic(10)->decl);
		auto body = RequireCppNode<CppRequiresExpr>(complete->constraint);
		TEST_ASSERT(body->requirements.Count() == 7 && body->parameters.Count() == 1);
		AssertSource(lines, body->requirements[0], L"value + value;");
		RequireCppNode<CppTypeRequirement>(body->requirements[1]);
		for (vint i = 0; i < 4; i++)
		{
			auto compound = RequireCppNode<CppCompoundRequirement>(body->requirements[i + 2]);
			TEST_ASSERT((compound->constraint != nullptr) == (i >= 2));
			TEST_ASSERT((compound->noexceptKeyword.value == L"noexcept") == (i % 2 == 1));
		}
		RequireCppNode<CppNestedRequirement>(body->requirements[6]);
		AssertSource(lines, generic(11)->genericHeader->constraint, L"true");
		AssertSource(lines, function(generic(11)->decl)->constraint, L"(!is_const_v<T>)");
		auto noList = RequireCppNode<CppRequiresExpr>(generic(12)->genericHeader->constraint);
		TEST_ASSERT(noList->open.value.Length() == 0);
		RequireCppNode<CppTypeRequirement>(noList->requirements[0]);
		auto emptyList = RequireCppNode<CppRequiresExpr>(parser.Parse_Expr(L"requires() { value; }"));
		TEST_ASSERT(emptyList->open.value == L"(" && emptyList->parameters.Count() == 0);
	});

	TEST_CASE(L"A braced object followed by a semicolon is one declaration")
	{
		auto file = GetCppParser().Parse_File(L"struct X { private: _Ty* _Ptr{}; };");
		auto body = RequireCppNode<CppClassDeclaration>(file->decls[0])->body;
		auto part = body->memberParts[0];
		TEST_ASSERT(part->decls.Count() == 1);
		auto vars = RequireCppNode<CppVariablesDeclaration>(part->decls[0]);
		RequireCppNode<CppVarBraceInit>(FirstPart(vars)->init);
	});

	TEST_DECL_PARSER(L"Decls", L"MsvcClassHeads.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file->decls.Count() == 6);
		auto linkage = RequireCppNode<CppExternDeclaration>(file->decls[0]);
		TEST_ASSERT(linkage->language.value == L"\"C++\"" && linkage->openBrace.value.Length() == 0);
		TEST_ASSERT(linkage->decls.Count() == 1);
		auto lockit = RequireCppNode<CppClassDeclaration>(linkage->decls[0]);
		TEST_ASSERT(lockit->kind == CppClassKind::Class && RequireCppNode<CppNameIdentifier>(lockit->name->id)->name.value == L"_Lockit" && lockit->body);
		TEST_ASSERT(lockit->keywords.Count() == 0 && lockit->headKeywords.Count() == 1);
		AssertSource(lines, lockit->headKeywords[0], L"__declspec(dllimport)");

		auto record = RequireCppNode<CppClassDeclaration>(file->decls[1]);
		TEST_ASSERT(record->kind == CppClassKind::Struct && RequireCppNode<CppNameIdentifier>(record->name->id)->name.value == L"Record");
		TEST_ASSERT(record->headKeywords.Count() == 2 && record->headAttributes.Count() == 1);
		auto attr = record->headAttributes[0];
		AssertSource(lines, record->headKeywords[0]->payload, L"(align(16))");
		AssertSource(lines, attr, L"[[nodiscard]]");
		AssertSource(lines, record->headKeywords[1]->payload, L"(dllexport)");
		TEST_ASSERT(record->headKeywords[0]->codeRange.end.index < attr->codeRange.start.index);
		TEST_ASSERT(attr->codeRange.end.index < record->headKeywords[1]->codeRange.start.index);

		auto forward = RequireCppNode<CppClassDeclaration>(file->decls[2]);
		TEST_ASSERT(forward->kind == CppClassKind::Union && RequireCppNode<CppNameIdentifier>(forward->name->id)->name.value == L"U" && !forward->body);
		TEST_ASSERT(forward->headKeywords.Count() == 1);
		AssertSource(lines, forward->headKeywords[0]->payload, L"(dllexport)");
		auto prefix = RequireCppNode<CppClassDeclaration>(file->decls[3]);
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(prefix->name->id)->name.value == L"Prefix" && prefix->headKeywords.Count() == 0 && prefix->keywords.Count() == 1);
		AssertSource(lines, prefix->keywords[0], L"__declspec(dllexport)");

		auto alias = RequireCppNode<CppTypedefDeclaration>(file->decls[4]);
		auto context = RequireCppNode<CppClassDeclaration>(alias->decl);
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(context->name->id)->name.value == L"Context" && context->body->firstVarPart);
		TEST_ASSERT(context->keywords.Count() == 0 && context->headKeywords.Count() == 5);
		AssertSource(lines, context->headKeywords[0], L"__declspec(align(16))");
		AssertSource(lines, context->headKeywords[1], L"__pragma(warning(push))");
		AssertSource(lines, context->headKeywords[2], L"__pragma(warning(disable:4845))");
		AssertSource(lines, context->headKeywords[3], L"__declspec(no_init_all)");
		AssertSource(lines, context->headKeywords[4], L"__pragma(warning(pop))");
		auto head = RequireCppNode<CppClassDeclaration>(file->decls[5]);
		TEST_ASSERT(!head->body && head->headKeywords.Count() == 2 && head->headAttributes.Count() == 1);
		TEST_ASSERT(head->headKeywords[0]->codeRange.end.index < head->headAttributes[0]->codeRange.start.index);
		TEST_ASSERT(head->headAttributes[0]->codeRange.end.index < head->headKeywords[1]->codeRange.start.index);
	});

	TEST_DECL_PARSER(L"Decls", L"LinkageAttributes.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file->decls.Count() == 8);
		for (vint i = 0; i < 7; i++)
		{
			auto linkage = RequireCppNode<CppExternDeclaration>(file->decls[i]);
			TEST_ASSERT(linkage->language.value == (i < 5 ? L"\"C++\"" : L"\"C\""));
			TEST_ASSERT(linkage->openBrace.value == (i == 6 ? L"{" : L""));
			TEST_ASSERT(linkage->attributes.Count() == 0 && linkage->decls.Count() == 1);
			auto function = RequireCppNode<CppVariablesDeclaration>(linkage->decls[0]);
			TEST_ASSERT(function->keywords.Count() == 0 && function->attributes.Count() == (i == 5 ? 2 : 1));
			if (i == 5)
			{
				AssertSource(lines, function->attributes[0], L"[[first]]");
				AssertSource(lines, function->attributes[1], L"[[second]]");
				AssertSource(lines, function, L"[[first]] [[second]] int g();");
			}
			else
			{
				AssertSource(lines, function->attributes[0], i == 2 || i == 4 ? L"[[noreturn]]" : L"[[nodiscard]]");
			}
			if (i >= 1 && i <= 4)
			{
				auto declarator = AssertPrefix(FunctionPart(function)->declarator, {});
				TEST_ASSERT(declarator->keywords.Count() == 1 && declarator->funcPart);
				AssertSource(lines, declarator->keywords[0], L"__cdecl");
			}
			if (i == 6) AssertSource(lines, function, L"[[nodiscard]] int h();");
		}
		auto value = RequireCppNode<CppVariablesDeclaration>(file->decls[7]);
		TEST_ASSERT(value->keywords.Count() == 1 && value->keywords[0]->keyword.value == L"extern");
		AssertSource(lines, FirstPart(value)->declarator, L"value");
	});

	TEST_DECL_PARSER(L"Decls", L"UsingTypes.txt")
	{
		auto file = parser.Parse_File(lines);
		auto ns = RequireCppNode<CppNamespaceDeclaration>(file->decls[2]);
		auto owner = RequireCppNode<CppClassDeclaration>(ns->decls[0]);
		auto&& decls = owner->body->memberParts[0]->decls;
		RequireCppNode<CppFriendTypeDeclaration>(decls[0]);
		RequireCppNode<CppFriendTypeDeclaration>(decls[1]);
		for (vint i : { 4, 5 })
		{
			auto vars = RequireCppNode<CppVariablesDeclaration>(decls[i]);
			TEST_ASSERT(vars->keywords.Count() == 2);
			TEST_ASSERT(vars->keywords[0]->keyword.value == (i == 4 ? L"friend" : L"extern"));
			TEST_ASSERT(vars->keywords[1]->keyword.value == (i == 4 ? L"extern" : L"friend"));
			auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
			RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
		}
	});

	TEST_DECL_PARSER(L"Decls", L"ExternC.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file->decls.Count() == 4);
		for (auto [decl, index] : indexed(file->decls))
		{
			auto linkage = RequireCppNode<CppExternDeclaration>(decl);
			TEST_ASSERT(linkage->language.value == L"\"C\"");
			TEST_ASSERT(linkage->openBrace.value == (index % 2 == 0 ? L"" : L"{"));
			TEST_ASSERT(linkage->decls.Count() == (index % 2 == 0 ? 1 : 2));
			for (auto child : linkage->decls) RequireCppNode<CppVariablesDeclaration>(child);
		}
	});

	TEST_DECL_PARSER(L"Decls", L"MsvcDeclarations.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file->decls.Count() == 13);
		auto push = RequireCppNode<CppPragmaDeclaration>(file->decls[0]);
		auto pop = RequireCppNode<CppPragmaDeclaration>(file->decls[2]);
		AssertSource(lines, push->payload, L"(pack(push, 8))");
		AssertSource(lines, pop->payload, L"(pack(pop))");
		TEST_ASSERT(push->payload->children[1]->children.Count() == 3);
		TEST_ASSERT(RequireCppNode<CppExternDeclaration>(file->decls[1])->decls.Count() == 1);
		auto fail = RequireCppNode<CppVariablesDeclaration>(file->decls[3]);
		TEST_ASSERT(fail->keywords.Count() == 2);
		AssertSource(lines, fail->keywords[0]->payload, L"(dllimport)");
		AssertSource(lines, fail->keywords[1]->payload, L"(noreturn)");
		auto align = RequireCppNode<CppVariablesDeclaration>(file->decls[6]);
		AssertSource(lines, align->keywords[0]->payload, L"(align(16))");
		for (vint i : { 5, 7, 8 })
		{
			auto decl = RequireCppNode<CppClassDeclaration>(file->decls[i]);
			TEST_ASSERT(decl->abstractKeyword.value == L"abstract");
			TEST_ASSERT(decl->body->inheritances.Count() == (i == 8 ? 0 : 1));
		}
		auto ptr = RequireCppNode<CppVariablesDeclaration>(file->decls[9]);
		AssertPrefix(FirstPart(ptr)->declarator, { CppAdvancedTypeKinds::Pointer, CppAdvancedTypeKinds::Unaligned });

		auto after = RequireCppNode<CppTypedefDeclaration>(file->decls[10]);
		auto vars = RequireCppNode<CppVariablesDeclaration>(after->decl);
		TEST_ASSERT(after->keywords.Count() == 0 && vars->keywords.Count() == 1);
		AssertSource(lines, vars->keywords[0], L"__declspec(dllimport)");
		AssertSource(lines, vars->type, L"BOOL");
		auto outer = RequireCppNode<CppDeclaratorCommon>(FirstPart(vars)->declarator);
		auto inner = AssertPrefix(outer->innerDeclarator, { CppAdvancedTypeKinds::Pointer });
		AssertSource(lines, inner->id, L"Callback");
		TEST_ASSERT(inner->keywords.Count() == 1);
		AssertSource(lines, inner->keywords[0], L"__stdcall");
		auto fn = RequireCppNode<CppDeclaratorFunctionPartCommon>(outer->funcPart);
		TEST_ASSERT(fn->parameters.Count() == 1);
		AssertSource(lines, fn->parameters[0], L"DWORD flags");

		auto before = RequireCppNode<CppTypedefDeclaration>(file->decls[11]);
		TEST_ASSERT(before->keywords.Count() == 1);
		AssertSource(lines, before->keywords[0], L"__declspec(dllimport)");
		TEST_ASSERT(RequireCppNode<CppVariablesDeclaration>(before->decl)->keywords.Count() == 0);
		auto repeated = RequireCppNode<CppTypedefDeclaration>(file->decls[12]);
		auto aligned = RequireCppNode<CppVariablesDeclaration>(repeated->decl);
		TEST_ASSERT(aligned->keywords.Count() == 2);
		AssertSource(lines, aligned->keywords[0]->payload, L"(deprecated)");
		AssertSource(lines, aligned->keywords[1]->payload, L"(align(8))");
	});

	TEST_DECL_PARSER(L"Decls", L"NamespacesAndEmptyDeclarations.txt")
	{
		auto file = parser.Parse_File(lines);
		auto ns = [&](vint i) { return RequireCppNode<CppNamespaceDeclaration>(file->decls[i]); };
		TEST_ASSERT(ns(0)->inlineKeyword.value == L"inline");
		TEST_ASSERT(file->decls.Count() == 7);
		TEST_ASSERT(parser.Parse_File(L";;;")->decls.Count() == 0);
		TEST_ASSERT(ns(1)->decls.Count() == 0);
		for (vint i : { 2, 3 })
		{
			auto body = RequireCppNode<CppClassDeclaration>(file->decls[i])->body;
			TEST_ASSERT(body->memberParts.Count() == 0);
		}
		TEST_ASSERT(ns(4)->inlineKeyword.value == L"inline" && ns(4)->names[0]->name.value == L"_Cpos");
		TEST_ASSERT(ns(5)->names.Count() == 2 && ns(5)->names[0]->inlineKeyword.value.Length() == 0);
		TEST_ASSERT(ns(5)->names[1]->inlineKeyword.value == L"inline");
		auto use = RequireCppNode<CppUsingNamespaceDeclaration>(file->decls[6]);
		TEST_ASSERT(use->names.Count() == 2);
		for (auto name : use->names) TEST_ASSERT(name->inlineKeyword.value.Length() == 0);
	});

	TEST_DECL_PARSER(L"Decls", L"DeclarationSemicolons.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file->decls.Count() == 9);
		TEST_ASSERT(parser.Parse_File(L"[[indexer::marker]];")->decls.Count() == 0);
		TEST_ASSERT(parser.Parse_File(L";[[first]] [[second]];;;")->decls.Count() == 0);
		for (WString input : { L"int value", L"struct X {}" })
		{
			CheckRecognition(parser, false, [&]() { return parser.Parse_File(input); });
		}
		auto ns = RequireCppNode<CppNamespaceDeclaration>(file->decls[0]);
		TEST_ASSERT(ns->decls.Count() == 1);
		for (vint i : { 1, 2, 3 })
		{
			auto linkage = RequireCppNode<CppExternDeclaration>(file->decls[i]);
			TEST_ASSERT(linkage->decls.Count() == (i == 2 ? 0 : 1));
		}
		auto tail = RequireCppNode<CppVariablesDeclaration>(file->decls[7]);
		TEST_ASSERT(tail->attributes.Count() == 0);
		auto name = RequireCppNode<CppDeclaratorCommon>(FirstPart(tail)->declarator);
		TEST_ASSERT(name->nameAttributes.Count() == 1);
		AssertSource(lines, name->nameAttributes[0], L"[[a]]");
		auto next = RequireCppNode<CppVariablesDeclaration>(file->decls[8]);
		AssertSource(lines, next->attributes[0], L"[[maybe_unused]]");
	});

	TEST_DECL_PARSER(L"Members_Decls", L"TypedFunctionSemicolons.txt")
	{
		auto file = parser.Parse_File(lines);
		auto body = [&](vint i) { return RequireCppNode<CppClassDeclaration>(file->decls[i])->body; };
		TEST_ASSERT(file->decls.Count() == 5);
		TEST_ASSERT(body(2)->memberParts[0]->decls.Count() == 4);
		auto access = body(3);
		TEST_ASSERT(access->memberParts.Count() == 3);
		for (vint i : { 0, 1, 2 }) TEST_ASSERT(access->memberParts[i]->decls.Count() == (i == 2 ? 1 : 0));
		auto part = body(4)->memberParts[0];
		TEST_ASSERT(part->decls.Count() == 2);
		TEST_ASSERT(RequireCppNode<CppVariablesDeclaration>(part->decls[0])->attributes.Count() == 0);
		auto n = RequireCppNode<CppVariablesDeclaration>(part->decls[1]);
		TEST_ASSERT(n->attributes.Count() == 1);
		AssertSource(lines, n->attributes[0], L"[[c]]");
	});

	TEST_DECL_PARSER(L"Members_Decls", L"BitFields.txt")
	{
		auto file = parser.Parse_File(lines);
		auto body = RequireCppNode<CppClassDeclaration>(file->decls[0])->body;
		TEST_ASSERT(body->memberParts.Count() == 2);
		auto fields = [&](vint section, vint i)
		{
			return FirstPart(RequireCppNode<CppVariablesDeclaration>(body->memberParts[section]->decls[i]));
		};
		auto check = [&](Ptr<CppDeclaratorVariablePartCommon> part, const wchar_t* width, bool named)
		{
			auto decl = RequireCppNode<CppDeclaratorCommon>(part->declarator);
			TEST_ASSERT((decl->id != nullptr) == named);
			AssertSource(lines, decl->bitfield, width);
			return part->nextVarPart;
		};
		TEST_ASSERT(body->memberParts[0]->decls.Count() == 4);
		check(fields(0, 0), L"0", false);
		check(fields(0, 1), L"3", false);
		check(fields(0, 2), L"7", false);
		check(fields(0, 3), L"16", false);
		TEST_ASSERT(body->memberParts[1]->decls.Count() == 2);
		auto middle = check(fields(1, 0), L"1", true);
		auto last = check(RequireCppNode<CppDeclaratorVariablePartCommon>(middle), L"2", false);
		TEST_ASSERT(!check(RequireCppNode<CppDeclaratorVariablePartCommon>(last), L"3", true));
		auto tail = check(fields(1, 1), L"4", false);
		TEST_ASSERT(!check(RequireCppNode<CppDeclaratorVariablePartCommon>(tail), L"5", true));

		for (WString input : { L"int :7;", L"int a, :7;", L"void f() { int :7; }", L"typedef int :7;", L"struct X { int :; };" })
		{
			CheckRecognition(parser, false, [&]() { return parser.Parse_File(input); });
		}
	});

	TEST_DECL_PARSER(L"Decls", L"Attributes.txt")
	{
		auto file = parser.Parse_File(lines);
		auto vars = [&](vint i) { return RequireCppNode<CppVariablesDeclaration>(file->decls[i]); };
		auto cls = [&](vint i) { return RequireCppNode<CppClassDeclaration>(file->decls[i]); };
		AssertSource(lines, vars(0)->attributes[0], L"[[maybe_unused]]");
		auto alias = RequireCppNode<CppUsingTypeDeclaration>(file->decls[1]);
		AssertSource(lines, alias->nameAttributes[0]->items[0]->payload, L"(\"use NewName\")");
		TEST_ASSERT(cls(3)->attributes.Count() == 0 && cls(3)->headAttributes.Count() == 1);
		auto state = RequireCppNode<CppEnumDeclaration>(file->decls[4]);
		TEST_ASSERT(state->headAttributes.Count() == 1 && state->body->items[0]->attributes.Count() == 1);
		TEST_ASSERT(RequireCppNode<CppNamespaceDeclaration>(file->decls[5])->headAttributes.Count() == 1);
		auto fn = RequireCppNode<CppDeclaratorFunctionPartCommon>(AssertPrefix(FirstPart(vars(6))->declarator, {})->funcPart);
		TEST_ASSERT(RequireCppNode<CppVariablesDeclaration>(fn->parameters[0])->attributes.Count() == 1);
		auto body = cls(8)->body;
		TEST_ASSERT(body->inheritances[0]->attributes.Count() == 1);
		auto field = [&](vint i) { return RequireCppNode<CppVariablesDeclaration>(body->memberParts[0]->decls[i]); };
		auto decl = [&](vint i) { return RequireCppNode<CppDeclaratorCommon>(FirstPart(field(i))->declarator); };
		RequireCppNode<CppAttributedType>(field(0)->type);
		TEST_ASSERT(decl(0)->nameAttributes.Count() == 1 && decl(1)->advancedTypes[0]->attributes.Count() == 1);
		TEST_ASSERT(decl(2)->arrayParts[0]->attributes.Count() == 1);
		TEST_ASSERT(RequireCppNode<CppDeclaratorFunctionPartCommon>(decl(3)->funcPart)->attributes.Count() == 1);
		TEST_ASSERT(decl(4)->nameAttributes.Count() == 1 && decl(4)->bitfield);
		auto item = vars(9)->attributes[0]->items[0];
		TEST_ASSERT(item->qualifier->first.value == L"indexer" && item->name->first.value == L"payload");
		AssertSource(lines, item->payload, L"((1 + 2), {3, 4}, [5])");
		TEST_ASSERT(item->payload->children.Count() == 5);
		AssertSource(lines, item->payload->children[2], L"{3, 4}");
		AssertSource(lines, item->payload->children[4], L"[5]");
		TEST_ASSERT(vars(9)->attributes.Count() == 1 && vars(10)->attributes.Count() == 0);
		AssertSource(lines, FirstPart(vars(10))->declarator, L"control(int value)");
		auto grouped = vars(11)->attributes[0];
		TEST_ASSERT(grouped->usingNamespace->first.value == L"indexer" && grouped->items.Count() == 2);
		auto pack = RequireCppNode<CppTemplateDeclaration>(file->decls[12]);
		TEST_ASSERT(RequireCppNode<CppVariablesDeclaration>(pack->decl)->attributes[0]->items[0]->variadic.value == L"...");
		TEST_ASSERT(vars(14)->attributes.Count() == 2);
		AssertSource(lines, vars(14)->attributes[0], L"[[first]]");
		AssertSource(lines, vars(14)->attributes[1], L"[[second]]");
		auto lambda = RequireCppNode<CppLambdaExpr>(parser.Parse_Expr(L"[]() [[indexer::function_type((1), [2], {3})]] { return 0; }"));
		auto attr = RequireCppNode<CppDeclaratorFunctionPartCommon>(lambda->functionHeader)->attributes[0];
		TEST_ASSERT(attr->items[0]->payload->children.Count() == 5);
	});

	TEST_DECL_PARSER(L"Decls", L"FormFeed.txt")
	{
		auto file = ParseCppFile(parser, lines);
		TEST_ASSERT(file && file->decls.Count() == 2);
		TEST_ASSERT(file->decls[1]->codeRange.start.row == 2);
		AssertSource(lines, file->decls[1], L"int b;");
	});

	TEST_CASE(L"Preprocess continued lines before directives and tokenization")
	{
		auto& parser = GetCppParser();
		List<WString> lines;
		auto path = FilePath(GetTestParserInputPath(L"BuiltIn-Cpp")) / L"Input" / L"LineSplicing.txt";
		TEST_ASSERT(File(path).ReadAllLinesByBom(lines));
		auto count = lines.Count();
		auto input = PreprocessCppFile(parser, lines);
		TEST_ASSERT(lines.Count() == count);
		TEST_ASSERT(lines[0] == L"int foo = 1;");
		TEST_ASSERT(lines[2] == L"const char* text = \"abcd\";");
		TEST_ASSERT(lines[4] == L"int first; // the comment continues int stillCommented;");
		TEST_ASSERT(lines[7] == L"const char* raw = R\"(a\\" && lines[8] == L"b)\";");
		TEST_ASSERT(lines[9] == L"int \\u0061 = 0;");
		TEST_ASSERT(lines[11] == L"int result = test     ? left     : right;");
		TEST_ASSERT(lines[14] == L"//#define IGNORED     int alsoHidden;");
		for (vint i : { 1, 3, 5, 10, 12, 13, 15 }) TEST_ASSERT(lines[i].Length() == 0);

		auto file = ParseCppFile(parser, input);
		TEST_ASSERT(file && file->decls.Count() == 8);
		AssertSource(input, file->decls[3], L"int second;");
		TEST_ASSERT(file->decls[3]->codeRange.start.row == 6);
		AssertSource(input, file->decls[4], L"const char* raw = R\"(a\\\r\nb)\";");
		AssertSource(input, file->decls[5], L"int \\u0061 = 0;");
		TEST_ASSERT(file->decls[6]->codeRange.start.row == 11 && file->decls[6]->codeRange.end.row == 11);
		AssertSource(input, file->decls[7], L"int tail;");
		TEST_ASSERT(file->decls[7]->codeRange.start.row == 16);
	});

	TEST_CASE(L"Keep a backslash immediately after a raw string opener")
	{
		auto& parser = GetCppParser();
		List<WString> lines;
		for (auto line : { L"auto raw = R\"tag(\\", L"#content)tag\";", L"int val\\", L"ue;" }) lines.Add(line);
		auto input = PreprocessCppFile(parser, lines);
		auto file = ParseCppFile(parser, input);
		TEST_ASSERT(file && file->decls.Count() == 2);
		AssertSource(input, file->decls[0], L"auto raw = R\"tag(\\\r\n#content)tag\";");
		AssertSource(input, file->decls[1], L"int value;");
	});

	TEST_CASE(L"Only remove a final backslash with a successor")
	{
		auto& parser = GetCppParser();
		stream::StringReader reader(u8tow(u8"int white\\   \nspace = 0;\n"));
		List<WString> lines;
		while (!reader.IsEnd()) lines.Add(reader.ReadLine());
		auto file = ParseCppFile(parser, PreprocessCppFile(parser, lines));
		TEST_ASSERT(file && file->decls.Count() == 1);
		TEST_ASSERT(lines[0] == L"int whitespace = 0;" && lines[1].Length() == 0);

		lines.Clear();
		for (auto line : { L"a\\\t", L"b\\  ", L"c", L"d\\", L"", L"e\\ x ", L"f\\  " }) lines.Add(line);
		PreprocessCppFile(parser, lines);
		TEST_ASSERT(lines.Count() == 7 && lines[0] == L"abc");
		TEST_ASSERT(lines[1].Length() == 0 && lines[2].Length() == 0);
		TEST_ASSERT(lines[3] == L"d" && lines[4].Length() == 0);
		TEST_ASSERT(lines[5] == L"e\\ x " && lines[6] == L"f\\  ");
	});

	TEST_CASE(L"Preserve source rows and reject lexical errors before accepting an empty file")
	{
		auto& parser = GetCppParser();
		for (WString input : { L"", L"  \t\r\n// trivia\n/* more */" })
		{
			auto file = ParseCppFile(parser, input);
			TEST_ASSERT(file && file->decls.Count() == 0);
		}
		List<WString> lines;
		for (auto line : { L"#line 1 \"test.h\"", L" \t  # 4 \"input.cpp\"", L"/// comments", L" #pragma once", L"#" })
		{
			lines.Add(line);
		}
		auto empty = ParseCppFile(parser, CommentDirectives(parser, lines));
		TEST_ASSERT(empty && empty->decls.Count() == 0);
		TEST_ASSERT(lines[1] == L"// \t  # 4 \"input.cpp\"");
		lines.Clear();
		for (auto line : { L"#line 99", L"auto text = R\"tag(first", L"  #inside", L")tag\";" }) lines.Add(line);
		auto file = ParseCppFile(parser, CommentDirectives(parser, lines));
		TEST_ASSERT(lines[2] == L"  #inside");
		TEST_ASSERT(file && file->decls.Count() == 1);
		TEST_ASSERT(file->decls[0]->codeRange.start.row == 1 && file->decls[0]->codeRange.end.row == 3);
		lines.Clear();
		lines.Add(L"a # b");
		CommentDirectives(parser, lines);
		TEST_ASSERT(lines[0] == L"a # b");
		TEST_ASSERT(!ParseCppFile(parser, L"\\"));
		TEST_ASSERT(!ParseCppFile(parser, L"int \\u012;"));
		TEST_ASSERT(ParseCppFile(parser, L"int finalLine = 0;"));
		TEST_ASSERT(!ParseCppFile(parser, L"@"));
		TEST_ASSERT(!ParseCppFile(parser, L"int x; @"));
	});

	TEST_DECL_PARSER(L"Decls", L"QualifiedMemberPointers.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file && file->decls.Count() == 11);
		auto m = RequireCppNode<CppVariablesDeclaration>(file->decls[1]);
		AssertName(m->type, CppQualifiedNameKinds::Root, { L"a" });
		auto outer = AssertPrefix(FirstPart(m)->declarator, {});
		auto inner = AssertMemberPointer(outer->innerDeclarator, CppQualifiedNameKinds::Root, { L"b", L"c" });
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(inner->id)->name.value == L"m");

		auto q = RequireCppNode<CppVariablesDeclaration>(file->decls[2]);
		AssertName(q->type, CppQualifiedNameKinds::Root, { L"a" });
		auto next = RequireCppNode<CppDeclaratorVariablePartCommon>(FirstPart(q)->nextVarPart);
		auto decl = AssertMemberPointer(next->declarator, CppQualifiedNameKinds::Root, { L"b", L"c" });
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == L"q");

		auto alias = RequireCppNode<CppTypedefDeclaration>(file->decls[3]);
		auto vars = RequireCppNode<CppVariablesDeclaration>(alias->decl);
		AssertName(vars->type, CppQualifiedNameKinds::Context, { L"T" });
		next = RequireCppNode<CppDeclaratorVariablePartCommon>(FirstPart(vars)->nextVarPart);
		decl = AssertMemberPointer(next->declarator, CppQualifiedNameKinds::Root, { L"C" });
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == L"Second");

		auto f = AssertQualifiedFunction(file->decls[6], CppQualifiedNameKinds::Context, { L"C" }, L"f");
		AssertName(f->type, CppQualifiedNameKinds::Context, { L"T" });

		auto p = RequireCppNode<CppVariablesDeclaration>(file->decls[8]);
		AssertAuto(p->type);
		decl = AssertMemberPointer(FirstPart(p)->declarator, CppQualifiedNameKinds::Root, { L"b", L"c" });
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == L"p");

		AssertDecltypeAuto(RequireCppNode<CppVariablesDeclaration>(file->decls[9])->type);
		f = AssertQualifiedFunction(file->decls[10], CppQualifiedNameKinds::Root, { L"b", L"c" }, L"f");
		AssertDecltypeAuto(f->type);
	});

	TEST_CASE(L"Apply the boundary to each parameter and conversion target")
	{
		auto& parser = GetCppParser();
		for (auto input : {
			L"::a::b::c::*p;", L"void f(::a::b::c::*p);", L"void f(int, T ::C::*p);",
			L"template<T ::C::*P> struct S;", L"C::operator T ::D::*() const;" })
		{
			TEST_PRINT(WString(input));
			CheckRecognition(parser, false, [&]() { return parser.Parse_File(input); });
		}
		auto file = CheckRecognition(parser, true, [&]() { return parser.Parse_File(L"C::operator int ::D::*() const;"); });
		TEST_ASSERT(file->decls.Count() == 1);
		auto vars = RequireCppNode<CppVariablesDeclaration>(file->decls[0]);
		TEST_ASSERT(!vars->type);
		auto decl = AssertPrefix(FirstPart(vars)->declarator, { CppAdvancedTypeKinds::Member });
		AssertName(decl->advancedTypes[0]->argument, CppQualifiedNameKinds::Context, { L"C" });
		auto id = RequireCppNode<CppOperatorTypeIdentifier>(decl->id);
		auto target = RequireCppNode<CppDeclaratorType>(id->type);
		TEST_ASSERT(RequireCppNode<CppPrimitiveType>(target->type)->literal1.value == L"int");
		AssertMemberPointer(target->declarator, CppQualifiedNameKinds::Root, { L"D" });
	});

	const wchar_t* categories[] = {
		L"Decls",
		L"Members_Decls",
		L"Generic_Decls",
		L"GenericMember_Decls",
		L"GenericPS_Decls",
	};

	for (auto category : categories)
	{
		TEST_CATEGORY(WString::Unmanaged(category))
		{
			Folder caseFolder(
				FilePath(GetTestParserInputPath(L"BuiltIn-Cpp"))
				/ L"Input"
				/ L"Declarations"
				/ category
				);
			TEST_CASE_ASSERT(caseFolder.Exists());
			List<File> caseFiles;
			TEST_CASE_ASSERT(caseFolder.GetFiles(caseFiles));

			for (auto caseFile : caseFiles)
			{
				TEST_DECL_PARSER(category, caseFile.GetFilePath().GetName().Buffer())
				{
					ParseFile<CppFile>(parser, lines);
				});
			}
		});
	}
}
