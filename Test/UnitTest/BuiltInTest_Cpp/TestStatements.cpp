#include "TestCppHelper.h"

TEST_FILE
{
	TEST_CASE(L"Only the classic for initializer needs lookup")
	{
		for (WString init : { L"T* p = first", L"T& y = x", L"Count<T> i = 0" })
		{
			auto code = L"for (" + init + L"; keep; next) break;";
			auto loop = RequireCppNode<CppForStat>(GetCppParser().Parse_Stat(code));
			auto header = RequireCppNode<CppForStatLoopCondition>(loop->conditionPart);
			auto choice = RequireCppNode<CppTypeOrExprOrOthersToResolve>(header->varsDecl);
			AssertAmbiguousBranches<CppVariablesDeclaration, CppBinaryExpr>::AssertCandidates(choice->candidates);
			TEST_ASSERT(choice->candidates.Count() == 2);
			for (auto candidate : choice->candidates) AssertSource(code, candidate, init);
			auto assignment = From(choice->candidates).FindType<CppBinaryExpr>().First();
			TEST_ASSERT(assignment->op == CppOperators::Assign);
			auto left = RequireCppNode<CppBinaryExpr>(assignment->left);
			if (init[0] == L'C')
			{
				TEST_ASSERT(left->op == CppOperators::GT);
				TEST_ASSERT(RequireCppNode<CppBinaryExpr>(left->left)->op == CppOperators::LT);
			}
			else
			{
				TEST_ASSERT(left->op == (init[1] == L'*' ? CppOperators::Mul : CppOperators::BitwiseAnd));
			}
			AssertSource(code, header->condition, L"keep");
			AssertSource(code, header->sideEffect, L"next");
			RequireCppNode<CppBreakStat>(loop->stat);
		}
	});

	TEST_CASE(L"Coroutine operands and statement terminators")
	{
		auto& parser = GetCppParser();
		auto ret = [&](const WString& input)
		{
			auto node = RequireCppNode<CppCoReturnStat>(parser.Parse_Stat(input));
			AssertSource(input, node, input);
			return node->expr;
		};
		TEST_ASSERT(!ret(L"co_return;"));
		AssertName(ret(L"co_return value;"), CppQualifiedNameKinds::Context, { L"value" });
		auto pair = RequireCppNode<CppBraceExprCommon>(ret(L"co_return {first, second};"));
		TEST_ASSERT(pair->arguments.Count() == 2);
		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(ret(L"co_return first, second;"))->op == CppOperators::Comma);
		RequireCppNode<CppReturnStat>(parser.Parse_Stat(L"return value;"));
		for (auto input : { L"co_yield;", L"co_await;", L"co_return value" })
		{
			CheckRecognition(parser, false, [&]() { return parser.Parse_Stat(input); });
		}
		CheckRecognition(parser, false, [&]() { return parser.Parse_Expr(L"co_return value"); });
	});

	TEST_CASE(L"Block semicolons are statements")
	{
		auto& parser = GetCppParser();
		auto block = RequireCppNode<CppBlockStat>(parser.Parse_Stat(L"{ int x;;; }"));
		TEST_ASSERT(block->statements.Count() == 3);
		RequireCppNode<CppDeclStat>(block->statements[0]);
		for (vint i : { 1, 2 }) RequireCppNode<CppEmptyStat>(block->statements[i]);
		auto branch = RequireCppNode<CppIfElseStat>(parser.Parse_Stat(L"if (ok); else f();"));
		RequireCppNode<CppEmptyStat>(branch->trueStat);
		TEST_ASSERT(branch->falseStat);
		RequireCppNode<CppEmptyStat>(RequireCppNode<CppWhileStat>(parser.Parse_Stat(L"while (ok);"))->stat);
		auto loop = RequireCppNode<CppForStat>(parser.Parse_Stat(L"for (;;);"));
		RequireCppNode<CppEmptyStat>(loop->stat);
		auto header = RequireCppNode<CppForStatLoopCondition>(loop->conditionPart);
		TEST_ASSERT(!header->varsDecl && !header->condition && !header->sideEffect);
	});

	TEST_CASE(L"Statement attributes, labels and nearest else")
	{
		auto& parser = GetCppParser();
		auto statement = [&](const WString& code)
		{
			auto wrapper = RequireCppNode<CppAttributedStat>(parser.Parse_Stat(code));
			AssertSource(code, wrapper, code);
			TEST_ASSERT(wrapper->attributes.Count() == 1);
			return wrapper->stat;
		};
		RequireCppNode<CppEmptyStat>(statement(L"[[fallthrough]];"));
		RequireCppNode<CppLabelStat>(statement(L"[[attr]] retry: break;"));
		RequireCppNode<CppCaseStat>(statement(L"[[attr]] case 0: break;"));
		RequireCppNode<CppDefaultStat>(statement(L"[[attr]] default: break;"));
		auto local = RequireCppNode<CppDeclStat>(statement(L"[[maybe_unused]] int x;"));
		TEST_ASSERT(RequireCppNode<CppVariablesDeclaration>(local->decl)->attributes.Count() == 0);
		auto outer = RequireCppNode<CppIfElseStat>(parser.Parse_Stat(L"if (a) if constexpr (b) x(); else y();"));
		TEST_ASSERT(outer->constexprKeyword.value.Length() == 0 && !outer->falseStat);
		auto inner = RequireCppNode<CppIfElseStat>(outer->trueStat);
		TEST_ASSERT(inner->constexprKeyword.value == L"constexpr" && inner->falseStat);
		auto chain = RequireCppNode<CppIfElseStat>(parser.Parse_Stat(L"if constexpr (int x = 0; x) ; else if constexpr (y) ;"));
		TEST_ASSERT(chain->varsDecl && chain->constexprKeyword.value == L"constexpr");
		TEST_ASSERT(RequireCppNode<CppIfElseStat>(chain->falseStat)->constexprKeyword.value == L"constexpr");
	});

	TEST_DECL_PARSER(L"Decls", L"MsvcStatementPragmas.txt")
	{
		auto file = parser.Parse_File(lines);
		TEST_ASSERT(file->decls.Count() == 2);
		auto store = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[1]));
		auto block = RequireCppNode<CppVarStatInit>(store->init)->stat;
		TEST_ASSERT(block->statements.Count() == 2);
		auto prefix = RequireCppNode<CppAttributedStat>(block->statements[0]);
		TEST_ASSERT(prefix->pragmas.Count() == 2 && prefix->attributes.Count() == 0);
		AssertSource(lines, prefix->pragmas[0]->payload, L"(warning(push))");
		AssertSource(lines, prefix->pragmas[1]->payload, L"(warning(disable : 4996))");
		auto choice = RequireCppNode<CppStatementToResolve>(prefix->stat);
		auto expr = From(choice->candidates).FindType<CppExprStat>().First();
		AssertSource(lines, RequireCppNode<CppCallExpr>(expr->expr), L"_ReadWriteBarrier()");
		TEST_ASSERT(expr->trailingPragmas.Count() == 1);
		AssertSource(lines, expr->trailingPragmas[0]->payload, L"(warning(pop))");
		AssertSource(lines, expr, L"_ReadWriteBarrier() __pragma(warning(pop));");
		auto next = RequireCppNode<CppExprStat>(block->statements[1]);
		TEST_ASSERT(next->trailingPragmas.Count() == 0);
		AssertSource(lines, RequireCppNode<CppCallExpr>(next->expr)->operand, L"__iso_volatile_store32");
	});

	TEST_CASE(L"Statement pragmas stay inside an unbraced branch")
	{
		auto& parser = GetCppParser();
		WString input = L"if (ok) __pragma(warning(push)) f(1) __pragma(warning(pop)); else g();";
		auto branch = RequireCppNode<CppIfElseStat>(parser.Parse_Stat(input));
		auto prefix = RequireCppNode<CppAttributedStat>(branch->trueStat);
		TEST_ASSERT(prefix->pragmas.Count() == 1);
		AssertSource(input, prefix, L"__pragma(warning(push)) f(1) __pragma(warning(pop));");
		auto expr = RequireCppNode<CppExprStat>(prefix->stat);
		AssertSource(input, expr->expr, L"f(1)");
		TEST_ASSERT(expr->trailingPragmas.Count() == 1);
		AssertSource(input, branch->falseStat, L"g();");
		for (auto invalid : { L"__pragma(warning(push) f(1);", L"f(1) __pragma(warning(pop);" })
		{
			CheckRecognition(parser, false, [&]() { return parser.Parse_Stat(invalid); });
		}
	});

	TEST_CASE(L"Mixed statement prefixes wrap both local readings")
	{
		auto& parser = GetCppParser();
		WString input = L"[[first]] __pragma(warning(push)) [[second]] A<B>C __pragma(warning(pop));";
		auto prefix = RequireCppNode<CppAttributedStat>(parser.Parse_Stat(input));
		TEST_ASSERT(prefix->attributes.Count() == 2 && prefix->pragmas.Count() == 1);
		auto push = prefix->pragmas[0];
		TEST_ASSERT(prefix->attributes[0]->codeRange.end.index < push->codeRange.start.index);
		TEST_ASSERT(push->codeRange.end.index < prefix->attributes[1]->codeRange.start.index);
		auto choice = RequireCppNode<CppStatementToResolve>(prefix->stat);
		TEST_ASSERT(choice->candidates.Count() == 2);
		AssertAmbiguousBranches<CppExprStat, CppDeclStat>::AssertCandidates(choice->candidates);
		auto expr = From(choice->candidates).FindType<CppExprStat>().First();
		auto decl = From(choice->candidates).FindType<CppDeclStat>().First();
		TEST_ASSERT(expr->trailingPragmas.Count() == 1 && decl->trailingPragmas.Count() == 1);
		AssertSource(input, expr->expr, L"A<B>C");
		AssertSource(input, decl->decl, L"A<B>C");
		AssertSource(input, expr->trailingPragmas[0], L"__pragma(warning(pop))");
		AssertSource(input, decl->trailingPragmas[0], L"__pragma(warning(pop))");
	});

	TEST_CASE(L"Global qualifiers after statement-specific bases")
	{
		auto& parser = GetCppParser();
		auto check = [&](const WString& prefix, const WString& suffix)
		{
			CheckRecognition(parser, true, [&]() { return parser.Parse_Stat(prefix + L"int ::C::*p" + suffix); });
			CheckRecognition(parser, false, [&]() { return parser.Parse_Stat(prefix + L"const T ::C::*p" + suffix); });
		};
		check(L"try {} catch (", L") {}");
		check(L"if (", L" = v) {}");
		check(L"for (", L" : items) {}");
	});

	TEST_PARSER(L"Statements", L"SingleLevel")
	{
		ParseStatement<CppStatement>(parser, line);
	});
}
