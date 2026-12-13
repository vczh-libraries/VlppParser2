#include "TestCppHelper.h"

TEST_FILE
{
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
