#include "TestCppHelper.h"

TEST_FILE
{
	TEST_CASE(L"Recognize and replay translation units with nested choices")
	{
		auto& parser = GetCppParser();
		for (WString input : {
			L"enum E { A = 1, B = 2 };",
			L"enum E { A = 1, B = 2, C = 3 };",
			L"template<class T> struct Owner { public: Owner(T) {} };", L"struct ComPtr { public: ComPtr(std::nullptr_t) {} };",
			L"struct Owner { Owner(int n) : member(new Pair<T, U>(n)) {} };",
			L"bool x = A<B<T>>::value;",
			L"using X = typename A<B<T>>::template C<D<E<T>>, T>::type;",
			L"auto compare() { return f<T>(a) <=> f<T>(b); }",
			L"void make() { Func<Ptr<U>(T)> value; }" })
		{
			TEST_ASSERT(parser.MeasureRecognition(ParserStates::_File, input, input));
			try
			{
				TEST_ASSERT(parser.Parse_File(input));
				TEST_PRINT(L"Replay succeeded");
			}
			catch (const Error& error)
			{
				TEST_PRINT(WString(error.Description()));
			}
			catch (const Exception& error)
			{
				TEST_PRINT(error.Message());
			}
		}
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
