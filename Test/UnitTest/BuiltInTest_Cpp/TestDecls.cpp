#include "TestCppHelper.h"

TEST_FILE
{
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