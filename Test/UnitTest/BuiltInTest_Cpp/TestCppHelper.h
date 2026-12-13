#include "../../Source/BuiltIn-Cpp/CppFile.h"
#include "../../Source/BuiltIn-Cpp/Generated/CppAst_Json.h"
#include "../../Source/LogTrace.h"

using namespace vl;
using namespace vl::collections;
using namespace vl::filesystem;
using namespace vl::regex;
using namespace cpp_parser;

class CppTestParser : public cpp_parser::Parser
{
public:
	void CheckBase(const WString& input, bool named, bool other);
	bool MeasureRecognition(ParserStates state, const WString& input, const WString& label);
};

extern CppTestParser& GetCppParser();
extern WString GetTestParserInputPath(const WString& parserName);
extern FilePath GetOutputDir(const WString& parserName);

template<typename F>
auto CheckRecognition(cpp_parser::Parser& parser, bool accepted, F&& parse)
{
	List<ErrorType> errors;
	auto handler = parser.OnError.Add([&](ErrorArgs& args)
	{
		args.throwError = false;
		errors.Add(args.error);
	});
	auto ast = parse();
	parser.OnError.Remove(handler);
	if (accepted)
	{
		TEST_ASSERT(ast);
		TEST_ASSERT(errors.Count() == 0);
	}
	else
	{
		TEST_ASSERT(!ast);
		TEST_ASSERT(errors.Count() == 1);
		TEST_ASSERT(errors[0] == ErrorType::InvalidToken || errors[0] == ErrorType::InputIncomplete);
	}
	return ast;
}

template<typename T, typename U>
Ptr<T> RequireCppNode(const Ptr<U>& ast)
{
	auto result = ast.template Cast<T>();
	TEST_ASSERT(result);
	return result;
}

inline const List<Ptr<CppTypeOrExprOrOthers>>& RequireArgumentList(const Ptr<CppGenericArguments>& node)
{
	return RequireCppNode<CppGenericArgumentsCommon>(node)->arguments;
}

template<typename T>
void AssertSource(const WString& input, const Ptr<T>& ast, const WString& expected)
{
	TEST_ASSERT(ast);
	auto&& range = ast->codeRange;
	TEST_ASSERT(0 <= range.start.index && range.start.index <= range.end.index && range.end.index < input.Length());
	auto actual = input.Sub(range.start.index, range.end.index - range.start.index + 1);
	if (actual != expected)
	{
		TEST_PRINT(L"Expected [" + expected + L"], got [" + actual + L"]");
	}
	TEST_ASSERT(actual == expected);
}

inline Ptr<CppQualifiedName> AssertName(Ptr<CppTypeOrExprOrOthers> ast, CppQualifiedNameKinds head, std::initializer_list<const wchar_t*> ids)
{
	auto name = RequireCppNode<CppQualifiedName>(ast);
	auto current = name;
	for (auto it = ids.end(); it != ids.begin();)
	{
		--it;
		TEST_ASSERT(current);
		TEST_ASSERT(current->kind == (it == ids.begin() ? head : CppQualifiedNameKinds::Member));
		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(current->id)->name.value == *it);
		current = current->parent;
	}
	TEST_ASSERT(!current);
	return name;
}

inline Ptr<CppDeclaratorCommon> AssertPrefix(Ptr<CppDeclarator> ast, std::initializer_list<CppAdvancedTypeKinds> kinds)
{
	auto decl = RequireCppNode<CppDeclaratorCommon>(ast);
	TEST_ASSERT(decl->advancedTypes.Count() == (vint)kinds.size());
	vint index = 0;
	for (auto kind : kinds)
	{
		auto component = decl->advancedTypes[index++];
		TEST_ASSERT(component->kind == kind);
		if (kind != CppAdvancedTypeKinds::Member)
		{
			TEST_ASSERT(!component->argument);
		}
	}
	return decl;
}

inline Ptr<CppDeclaratorCommon> AssertMemberPointer(Ptr<CppDeclarator> ast, CppQualifiedNameKinds head, std::initializer_list<const wchar_t*> ids)
{
	auto decl = AssertPrefix(ast, { CppAdvancedTypeKinds::Member, CppAdvancedTypeKinds::Pointer });
	AssertName(decl->advancedTypes[0]->argument, head, ids);
	return decl;
}

inline Ptr<CppDeclaratorVariablePartCommon> FirstPart(Ptr<CppVariablesDeclaration> vars)
{
	return RequireCppNode<CppDeclaratorVariablePartCommon>(vars->firstVarPart);
}

inline Ptr<CppVariablesDeclaration> AssertQualifiedFunction(Ptr<CppDeclaration> ast, CppQualifiedNameKinds head, std::initializer_list<const wchar_t*> scope, const wchar_t* id)
{
	auto vars = RequireCppNode<CppVariablesDeclaration>(ast);
	auto part = FirstPart(vars);
	TEST_ASSERT(!part->nextVarPart);
	auto decl = AssertPrefix(part->declarator, { CppAdvancedTypeKinds::Member });
	AssertName(decl->advancedTypes[0]->argument, head, scope);
	TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == id);
	RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
	TEST_ASSERT(RequireCppNode<CppVarStatInit>(part->init)->stat);
	return vars;
}

inline void AssertAuto(Ptr<CppTypeOrExpr> ast)
{
	TEST_ASSERT(RequireCppNode<CppQualifiedName>(ast)->kind == CppQualifiedNameKinds::Auto);
}

inline void AssertDecltypeAuto(Ptr<CppTypeOrExpr> ast)
{
	auto name = RequireCppNode<CppQualifiedName>(ast);
	TEST_ASSERT(name->kind == CppQualifiedNameKinds::Decltype);
	AssertAuto(name->expr);
}

template<typename ...TArgs>
struct AssertPtrStruct
{
};

template<>
struct AssertPtrStruct<>
{
	static void AssertPtr(glr::ParsingAstBase* ast)
	{
		TEST_ASSERT(false);
	}
};

template<typename T, typename ...TArgs>
struct AssertPtrStruct<T, TArgs...>
{
	static void AssertPtr(glr::ParsingAstBase* ast)
	{
		if (!dynamic_cast<T*>(ast)) AssertPtrStruct<TArgs...>::AssertPtr(ast);
	}
};

template<typename ...TArgs>
void ParseTypeExpr(cpp_parser::Parser& parser, const WString& code)
{
	auto ast = parser.Parse_TypeOrExpr(code);
	TEST_ASSERT(ast);
	AssertPtrStruct<TArgs...>::AssertPtr(ast.Obj());
}

template<typename ...TArgs>
void ParseStatement(cpp_parser::Parser& parser, const WString& code)
{
	auto ast = parser.Parse_Stat(code);
	TEST_ASSERT(ast);
	AssertPtrStruct<TArgs...>::AssertPtr(ast.Obj());
}

template<typename ...TArgs>
void ParseFile(cpp_parser::Parser& parser, const WString& code)
{
	auto ast = ParseCppFile(parser, code);
	TEST_ASSERT(ast);
	AssertPtrStruct<TArgs...>::AssertPtr(ast.Obj());
}

/////////////////////////////////////////////////////////

template<typename ...TArgs>
struct AssertAmbiguousBranches
{
	static_assert(sizeof...(TArgs) > 0);

	template<typename T, size_t ...Is>
	static void AssertCandidatesInternal(List<Ptr<T>>& candidates, std::index_sequence<Is...>)
	{
		vint succeeded[] = {(
			From(candidates)
				.FindType<std::tuple_element_t<Is, std::tuple<TArgs...>>>()
				.Count()
		)...};
		TEST_ASSERT(((succeeded[Is] > 0) && ...));
		TEST_ASSERT((succeeded[Is] + ...) == candidates.Count());
	}

	template<typename T>
	static void AssertCandidates(List<Ptr<T>>& candidates)
	{
		AssertCandidatesInternal(candidates, std::index_sequence_for<TArgs...>());
	}
};

template<typename TToResolve, typename ...TArgs>
void ParseAmbiguousTypeExpr(cpp_parser::Parser& parser, const WString& code)
{
	auto ast = parser.Parse_TypeOrExpr(code);
	TEST_ASSERT(ast);
	auto astToResolve = ast.Cast<TToResolve>();
	TEST_ASSERT(astToResolve);
	AssertAmbiguousBranches<TArgs...>::AssertCandidates(astToResolve->candidates);
}

template<typename TToResolve, typename ...TArgs>
void ParseAmbiguousStatement(cpp_parser::Parser& parser, const WString& code)
{
	auto ast = parser.Parse_Stat(code);
	TEST_ASSERT(ast);
	auto astToResolve = ast.Cast<TToResolve>();
	TEST_ASSERT(astToResolve);
	AssertAmbiguousBranches<TArgs...>::AssertCandidates(astToResolve->candidates);
}

/////////////////////////////////////////////////////////

template<typename TTestCase>
void TestParser(const wchar_t* caseName, const wchar_t* fileName, TTestCase&& testCase)
{
	TEST_CATEGORY(WString::Unmanaged(caseName))
	{
		List<WString> lines;
		bool testFileExists = File(
			FilePath(GetTestParserInputPath(L"BuiltIn-Cpp"))
			/ L"Input"
			/ WString::Unmanaged(fileName)
		).ReadAllLinesByBom(lines);
		TEST_CASE_ASSERT(testFileExists);
		for (auto&& line : lines)
		{
			if (line != L"")
			{
				TEST_CASE(line)
				{
					testCase(GetCppParser(), line);
				});
			}
		}
	});
}

#define TEST_PARSER(CATEGORY, CASE) TestParser(CASE, CATEGORY L"_" CASE L".txt", [](cpp_parser::Parser& parser, const WString& line)

/////////////////////////////////////////////////////////

template<typename TTestCase>
void TestDeclParser(const wchar_t* categoryName, const wchar_t* fileName, TTestCase&& testCase)
{
	TEST_CATEGORY(WString::Unmanaged(fileName))
	{
		WString lines;
		bool testFileExists = File(
			FilePath(GetTestParserInputPath(L"BuiltIn-Cpp"))
			/ L"Input"
			/ L"Declarations"
			/ categoryName
			/ WString::Unmanaged(fileName)
		).ReadAllTextByBom(lines);
		TEST_CASE_ASSERT(testFileExists);
		TEST_CASE(WString::Unmanaged(fileName))
		{
			testCase(GetCppParser(), lines);
		});
	});
}

#define TEST_DECL_PARSER(CATEGORYNAME, FILENAME) TestDeclParser(CATEGORYNAME, FILENAME, [](cpp_parser::Parser& parser, const WString& lines)
