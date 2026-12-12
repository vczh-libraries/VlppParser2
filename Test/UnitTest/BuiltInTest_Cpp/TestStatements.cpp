#include "TestCppHelper.h"

TEST_FILE
{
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