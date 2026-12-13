# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

# Fixing Recognized Unsupported Syntax

## Complete Friend Type Forms

Fix [the GacUI.i failure](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-gacuii) and [both C++17 cases](doc/cpp/Cases_17.md#complete-friend-type-forms). Release x64 stops at the semicolon on line 104263, column 55. Removing the leading `::` after 300 `friend class` and 486 `friend struct` prefixes let the file parse. The AST must preserve that global scope. Also accept `friend int;` and the two dependent `typename` forms.

### Recognize the type and preserve its first scope

All patch paths are relative to `<VlppParser2 repo>/`.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -88,4 +88,4 @@
 class FriendTypeDeclaration : Declaration
 {
-    var type : QualifiedName;
+    var type : TypeOrExpr;
 }
\ No newline at end of file
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
@@ -18,5 +18,13 @@
-_ClassIdentifier
-  ::= "class" _NameToken               as NameIdentifier {kind = Class}
-  ::= "struct" _NameToken              as NameIdentifier {kind = Struct}
-  ::= "union" _NameToken               as NameIdentifier {kind = Union}
+_ClassKey
+  ::= "class"  as partial NameIdentifier {kind = Class}
+  ::= "struct" as partial NameIdentifier {kind = Struct}
+  ::= "union"  as partial NameIdentifier {kind = Union}
+  ;
+
+_ClassIdentifier
+  ::= _ClassKey _NameToken as NameIdentifier
+  ;
+
+_RootClassIdentifier
+  ::= _ClassKey "::" _NameToken as NameIdentifier
   ;
@@ -119,4 +127,5 @@
 @public _ElaboratedClassName
   ::= _ClassIdentifier:id [_GenericArguments:arguments] as QualifiedName {kind = Context}
+  ::= _RootClassIdentifier:id [_GenericArguments:arguments] as QualifiedName {kind = Root}
   ::= _ElaboratedClassName:parent _NextLevelQualifiedName as QualifiedName
   ;
@@ -130,5 +139,6 @@
 @public _OtherElaboratedClassName
   ::= _StructOrUnionIdentifier:id as QualifiedName {kind = Context}
   ::= _ClassIdentifier:id _GenericArguments:arguments as QualifiedName {kind = Context}
+  ::= _RootClassIdentifier:id [_GenericArguments:arguments] as QualifiedName {kind = Root}
   ::= _ElaboratedClassName:parent _NextLevelQualifiedName as QualifiedName
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -142,3 +142,3 @@
 @public _FriendTypeDecl
-  ::= "friend" _QualifiedName:type as FriendTypeDeclaration
+  ::= "friend" (_QualifiedName:type | _PrimitiveType:type) as FriendTypeDeclaration
   ;
```

`_ClassKey` sets the first identifier's class, struct or union kind. The next token distinguishes a relative name from a global one. In `class ::N::Type`, `N` carries `Root` and `Class`, and `Type` is a `Member`. Making `::` optional without changing `kind` would lose the scope. The existing recursion handles the remaining components and template arguments. [Generic parameters](Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt) need the same rooted first component even when no member follows. The special exclusion of bare `class T` in `_OtherElaboratedClassName` stays intact.

[`_PrimitiveType`](Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt) already recognizes built-in types and `typename` followed by a qualified name. Its first tokens are distinct from those of `_QualifiedName`. Their results share `TypeOrExpr`, so the generated `CppFriendTypeDeclaration::type` changes from `Ptr<CppQualifiedName>` to `Ptr<CppTypeOrExpr>`. Using all of `_Type` alongside `_QualifiedName` would duplicate named types and explore abstract declarators.

Keep the [shared declaration rules](Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt) and [keyword handling](doc/cpp/SyntaxDesign.md#declaration-keywords-participate-in-the-shared-declarator-grammar). A semicolon after the type completes a friend type declaration. A following function name and parameter list use the existing declarator path, where `friend` remains in the declaration's keywords. This preserves template wrapping and flexible keyword order without adding a second function path.

### Add the two cases and the GacUI declarations

[The declaration tests](Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp) discover files in `Members_Decls` automatically. Keep the relative declarations as controls and reproduce lines 104263 and 122532 with their original qualification.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/FriendTypes.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/FriendTypes.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/FriendTypes.txt
@@ -0,0 +1,34 @@
+namespace Friends
+{
+    class Type;
+    struct Record;
+    template<typename> class Template;
+}
+
+template<typename T>
+struct Owner
+{
+    friend int;
+    friend typename T::Nested;
+    friend typename T::template Rebind<int>;
+
+    friend class Friends::Type;
+    friend class Friends::Template<int>;
+    friend class ::Friends::Type;
+    friend struct ::Friends::Record;
+
+    friend int compare(const Owner&, const Owner&);
+    template<typename U> friend void visit(U value);
+};
+
+namespace vl::presentation { class AutomationService; }
+namespace vl::reflection::description
+{
+    template<typename> struct CustomTypeDescriptorSelector;
+}
+
+struct ColorComponentControlConstructor
+{
+    friend class ::vl::presentation::AutomationService;
+    friend struct ::vl::reflection::description::CustomTypeDescriptorSelector<ColorComponentControlConstructor>;
+};
```

### Trace scope, template arguments and declaration boundaries

Insert these cases after the local `traceFile` and `traceExpr` helpers. The first pair differs only by the leading scope operators. The second case forces the parser to choose between a complete type and the start of a function declaration. The third checks a rooted template-id with no following member in the restricted generic parameter rule.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -451,0 +452,63 @@ before TEST_CASE(L"Class head specifiers")
+	TEST_CASE(L"Preserve the class key and the first scope of a friend type")
+	{
+		auto check = [&](const wchar_t* label, const WString& input, CppQualifiedNameKinds head)
+		{
+			auto file = traceFile(label, input);
+			auto owner = RequireCppNode<CppClassDeclaration>(file->decls[0]);
+			auto&& decls = owner->body->memberParts[0]->decls;
+			TEST_ASSERT(decls.Count() == 3);
+			auto type = AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[0])->type, head, { L"N", L"Type" });
+			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(type->parent->id)->kind == CppNameKinds::Class);
+			auto box = AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[1])->type, head, { L"N", L"Box" });
+			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(box->parent->id)->kind == CppNameKinds::Struct);
+			auto&& args = RequireArgumentList(box->arguments);
+			TEST_ASSERT(args.Count() == 1);
+			AssertName(args[0], CppQualifiedNameKinds::Context, { L"T" });
+			auto u = AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[2])->type, head, { L"U" });
+			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(u->id)->kind == CppNameKinds::Union);
+		};
+		check(L"FriendRelative", L"struct X { friend class N::Type; friend struct N::Box<T>; friend union U; };", CppQualifiedNameKinds::Context);
+		check(L"FriendRoot", L"struct X { friend class ::N::Type; friend struct ::N::Box<T>; friend union ::U; };", CppQualifiedNameKinds::Root);
+	});
+
+	TEST_CASE(L"Distinguish friend types from friend functions")
+	{
+		auto file = traceFile(L"FriendTypes", L"template<typename T> struct X { friend int; friend typename T::Nested; "
+			L"friend typename T::template Rebind<int>; friend int f(double); template<class U> friend void visit(U value); };");
+		auto generic = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
+		auto owner = RequireCppNode<CppClassDeclaration>(generic->decl);
+		auto&& decls = owner->body->memberParts[0]->decls;
+		TEST_ASSERT(decls.Count() == 5);
+		auto primitive = RequireCppNode<CppFriendTypeDeclaration>(decls[0]);
+		TEST_ASSERT(RequireCppNode<CppPrimitiveType>(primitive->type)->literal1.value == L"int");
+		AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[1])->type, CppQualifiedNameKinds::Context, { L"T", L"Nested" });
+		auto rebind = AssertName(RequireCppNode<CppFriendTypeDeclaration>(decls[2])->type, CppQualifiedNameKinds::Context, { L"T", L"Rebind" });
+		TEST_ASSERT(rebind->templateKeyword.value == L"template");
+		auto&& args = RequireArgumentList(rebind->arguments);
+		TEST_ASSERT(args.Count() == 1 && RequireCppNode<CppPrimitiveType>(args[0])->literal1.value == L"int");
+
+		auto checkFunction = [](Ptr<CppDeclaration> child, const wchar_t* name)
+		{
+			auto vars = RequireCppNode<CppVariablesDeclaration>(child);
+			TEST_ASSERT(vars->keywords.Count() == 1 && vars->keywords[0]->keyword.value == L"friend");
+			auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
+			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == name);
+			RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
+		};
+		checkFunction(decls[3], L"f");
+		checkFunction(RequireCppNode<CppTemplateDeclaration>(decls[4])->decl, L"visit");
+	});
+
+	TEST_CASE(L"Keep class T distinct from an unnamed parameter of class ::Box<int>")
+	{
+		auto file = traceFile(L"RootClassParameter", L"template<class T, class ::Box<int>> struct X {};");
+		auto generic = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
+		auto&& parameters = generic->genericHeader->parameters;
+		TEST_ASSERT(parameters.Count() == 2);
+		RequireCppNode<CppOrdinaryGenericParameter>(parameters[0]);
+		auto box = AssertName(parameters[1], CppQualifiedNameKinds::Root, { L"Box" });
+		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(box->id)->kind == CppNameKinds::Class);
+		auto&& args = RequireArgumentList(box->arguments);
+		TEST_ASSERT(args.Count() == 1 && RequireCppNode<CppPrimitiveType>(args[0])->literal1.value == L"int");
+	});
+
```

### Verification

1. Concatenate the three diff blocks with LF line endings and check them against `16c21048` using `git apply --cached --check --unidiff-zero -`. Apply the syntax and fixture changes. Follow the [project verification order](Project.md#projects-for-verification), including all five rebuilds. Add the traced tests after `BuiltInTest_Compiler` regenerates the parser and before the next rebuild. Finish the C++ tests and the TypeScript schema build.
2. Check that the generated assembler, JSON reader and TypeScript declarations accept the widened field. Inspect the traced instructions and round-tripped JSON for a single friend declaration per type, concrete argument lists and the two function declarators. Recheck the mixed keyword orders in [UsingTypes.txt](Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/UsingTypes.txt).
3. Compare [recognition measurements](Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp) for `File_FriendRelative` and `File_FriendRoot` before AST replay. Record peak concurrent paths, allocated traces and return stacks. Inspect the first-phase traces for branches that survive past the scope operator or the terminating semicolon. Investigate large increases even when the final AST is unique.
4. Compare the maximum trace ID across each complete [first-phase log](Test/ParserLog/BuiltIn-Cpp) with the existing baseline. The maxima are 32 for `File_ClassHeadPlain`, 209 for `File_ClassBoundary`, 52 for `File_NestedClassHead`, 94 for `File_SharedParameter`, 98 for `File_SimpleAlias` and 973 for `File_ArgumentLocal`. Check for regressions in unchanged declarations and nested arguments.
5. Rerun the [experiment](.github/Jobs/job.experiment-cpp.prompt.md#pick-the-first-file) with Current Progress preserved. Require Release x64 `Experiment_Cpp` to accept all 348,107 lines of the original `GacUI.i` with exit code 0 before checking that file. Verify the input SHA-256 against the recorded hash. Continue to the next failure or the end of the list. On success, document the new AST and grammar in [Syntax Design](doc/cpp/SyntaxDesign.md#declaration-keywords-participate-in-the-shared-declarator-grammar), update the resolved progress link and remove the C++17 entry and its index line.

## Additional Instruction

- Quality of the Syntax: **MUST READ SECTION** `## Quality of Syntax Design` in `job.fix-cpp.prompt.md`.
- During review and execution, although there are multiple work items, but the whole work should be treated as one single task.
- Once a work item is confirmed working, append `[FIXED]` to the recognized unsupported syntax in `job.experiment-cpp.prompt.md`, and if a `doc/cpp/Cases*.md` file is referenced, remove the item from that markdown file.
- If a parsergen crashes is found because of feeding a specific syntax:
  - Make sure the first section in `TODO.md` under its title is `## ParserGen Crashes`.
  - Describe what syntax causes the parsergen crashes, it should be a concrete example.
  - Describe a reason why it crashes in simple words.
  - If such bug prevent you from writing a high performance (highest priority), clear and compact syntax, instead of logging it in `TODO.md`, you should just fix it. `TODO.md` will only log crashes that are not fixed.
- To verify your work, run `job.experiment-cpp.prompt.md` again to see if every recognized unsupported syntax becomes supported.
  - Skip the instruction which want you to remove the `## Current Progress:` section.
  - If supporting a syntax making the performance significantly worse, we should stop fixing that one and append `[PENDING]` after the title in `job.experiment-cpp.prompt.md`.
  - If we recognize new unsupported syntax, don't fix it, just add it in `job.experiment-cpp.prompt.md`.

# UPDATES

# TEST [CONFIRMED]

The three LF-normalized patches in `<VlppParser2 repo>/TODO_TASK_CPP.md` passed `git apply --cached --check --unidiff-zero -` together against an isolated index at `16c21048`. Add the auto-discovered `FriendTypes.txt` fixture under `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls` first. Run it against the old parser and reproduce the Release x64 failure on the original `GacUI.i`. Isolate the new spellings and compare them with the relative forms and friend functions.

- After regenerating with `BuiltInTest_Compiler`, add the supplied traces in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp` before the next build. Check first-component scope and class key, member links, dependent names, concrete argument lists and the distinction between a type parameter and an unnamed parameter with a rooted class type.
- Inspect the generated assembler, JSON reader, schema, trace instructions and round trips. Require one declaration per friend type, ordinary function declarators with the friend keyword, template wrapping and both keyword orders in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/UsingTypes.txt`.
- Compare peak paths, allocated traces and return stacks before replay for the paired files. Follow the branches at scope operators and semicolons. Compare maximum trace IDs over complete first-phase logs with `16c21048`, including the six specified controls. Investigate any substantial increase.
- Run the twelve Debug x64 projects in order with all five rebuilds and finish the TypeScript checks. Require Release x64 exit 0 on all 348,107 original lines with the recorded SHA-256 before marking the experiment successful. Continue to the next failure or the end, preserving the earlier progress.

Both baseline x64 builds completed with zero warnings and errors. Debug `BuiltInTest_Cpp` found the new file and exited 3 during parsing. Release `Experiment_Cpp` returned 1 on the semicolon at line 104263, column 55 of the original `GacUI.i` (348,107 lines, SHA-256 `DC65357DE86FAFE027DABA760D62CC1497F08E228AA5BA0BEE602AE128AA2DDC`). Lines 104263 and 122532 match the two fixture declarations.

In isolated Release runs, the relative class, struct and union declarations plus both functions passed together. Each of the following failed separately at its semicolon with exit 1 — `friend int`, `friend typename T::Nested`, `friend typename T::template Rebind<int>`, each of the two GacUI declarations and `friend union ::U`. The two-parameter template stopped on the leading `::` of `class ::Box<int>`. Restored the complete fixture after these checks.

# PROPOSALS

- No.1 Preserve scope on the first class-key name and reuse the primitive type rule [CONFIRMED]

## No.1 Preserve scope on the first class-key name and reuse the primitive type rule

In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt`, the class key currently requires a name immediately. A later scope operator extends an existing name, so that recursion cannot express an initial global qualifier. Share the three key assignments in a partial rule. The first identifier consumes either a name or `::` and a name. Set the scope on the corresponding first qualified-name node. Reuse the existing member recursion and template arguments. Allow the same rooted start in the restricted parameter rule, where bare `class T` must still declare a type parameter.

In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt`, a complete friend type can currently only be a qualified name. The ordinary function path can read a fundamental or dependent return type but still needs a declarator. Add the disjoint `_PrimitiveType` entry from `Types.txt` to the friend type rule and use the common `TypeOrExpr` field. This admits both built-ins and the existing qualified form after `typename`. Including the full type-id grammar would duplicate named types and introduce abstract declarators. Leave semicolon ownership, declaration keywords and template wrapping in the existing declaration rules.

### CODE CHANGE

- Under `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax`, widened `FriendTypeDeclaration.type` in `Ast/Decls.txt`, factored `_ClassKey` and used `_RootClassIdentifier` in both elaborated-name views in `Syntax/QualifiedName.txt`. Extended `_FriendTypeDecl` with `_PrimitiveType` in `Syntax/DeclarationOthers.txt`.
- Regenerated through `BuiltInTest_Compiler` and added the paired name, friend declaration and template parameter checks in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp`. Kept the ordinary function and keyword grammar unchanged.

The existing automatic fixture loop checks parsing only. Added a focused check in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp` for the two keyword orders in `UsingTypes.txt`. It verifies that both keywords stay in source order on a function declaration and that the adjacent `friend X` and `friend struct X` remain friend types.

The syntax guide in `<VlppParser2 repo>/doc/cpp/SyntaxDesign.md` now describes the declaration boundary and both first-component scopes. Removed the resolved section and index entry from `<VlppParser2 repo>/doc/cpp/Cases_17.md`. Kept the original experiment evidence and linked the fixed entry to the guide in `<VlppParser2 repo>/.github/Jobs/job.experiment-cpp.prompt.md`.

### CONFIRMED

Release x64 `Experiment_Cpp` returned 0 on the original 348,107 lines of `GacUI.i`. The SHA-256 matched the failing input before and after the run. The file still contains 300 `friend class ::` and 486 `friend struct ::` prefixes. Regenerating the 25 experiment inputs changed neither the file list nor any hash.

#### Name and declaration boundaries

Both name traces contain exactly three `FriendTypeDeclaration` objects. The first `N` carries `Class` or `Struct` and the standalone `U` carries `Union`. These three nodes start at `Context` in the relative file and `Root` in the global file. The later `Type` and `Box` nodes are members. The concrete list on `Box` contains the relative name `T`. In the separate parameter trace, `class T` retained its ordinary type-parameter node and `class ::Box<int>` produced a single rooted class name with one primitive argument.

The mixed trace builds friend types at tokens 9, 15 and 25. They contain a primitive `int`, the qualified name `T::Nested` and the member `Rebind` with the `template` token and a concrete list containing `int`. The ordinary function parts for `f` and `visit` end at tokens 32 and 45. At their semicolons the assembler creates variable declarations with the `friend` keyword and retains the template wrapper on `visit`. Both keyword orders in `UsingTypes.txt` passed the new assertions.

Under `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Generated`, `CppAst.h` and the builder use `vl::Ptr<cpp_parser::CppTypeOrExpr>`. In `Cpp_Assembler.cpp`, the unchanged member pointer to `cpp_parser::CppFriendTypeDeclaration::type` makes `vl::glr::AssemblerSetObjectField` in `<VlppParser2 repo>/Source/AstBase.h` deduce the wider field type. The reader in `CppAst_Json.cpp` casts to the same base. The union behind `TypeOrExpr | null` in `CppAst_Json.d.ts` includes both `PrimitiveType` and `QualifiedName`. All four JSON round trips passed without ambiguity wrappers.

#### Recognition cost

`CppTestParser::MeasureRecognition` in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp` samples the two allocation pools before replay. Retained counts are distinct IDs in the complete first-phase logs under `<VlppParser2 repo>/Test/ParserLog/BuiltIn-Cpp`.

| Case | Peak paths | Allocated traces | Retained traces | Allocated stacks | Retained stacks |
| --- | ---: | ---: | ---: | ---: | ---: |
| `File_FriendRelative` | 24 | 196 | 74 | 150 | 42 |
| `File_FriendRoot` | 24 | 202 | 77 | 147 | 42 |
| `File_FriendTypes` | 38 | 392 | 160 | 300 | 98 |
| `File_RootClassParameter` | 23 | 133 | 48 | 101 | 27 |

The three additional scope operators cost six allocated traces and three fewer allocated return stacks at the same peak. Only the three token steps were added to the surviving chain. The rooted scope operators after the class keys occur at trace IDs 35, 83 and 170. The three friend semicolons occur at 66, 153 and 186, compared with 64, 149 and 180 for the relative input. All four first-phase graphs are linear. No second path survives a scope operator or semicolon.

Compared every trace header in all 196 pre-existing first-phase logs with the baseline at `16c21048`. The sum of maximum IDs increased from 36,865 to 36,949 (0.23%). Of those logs, 132 were unchanged in maximum ID, 46 increased by one, 17 by two and one by four. In every file the increase equals the number of class-key tokens. The root alternative is available at each key and the next token distinguishes the two starts. No old file retained more traces or return stacks. All 195 previous JSON trees are unchanged. Only the `File_ClassBoundary` and `File_ElaboratedFinal` instruction listings changed, reflecting the slots used by the shared class-key fragment.

| First-phase log | Original maximum | New maximum |
| --- | ---: | ---: |
| `File_ClassHeadPlain` | 32 | 33 |
| `File_ClassBoundary` | 209 | 213 |
| `File_NestedClassHead` | 52 | 53 |
| `File_SharedParameter` | 94 | 96 |
| `File_SimpleAlias` | 98 | 98 |
| `File_ArgumentLocal` | 973 | 973 |

#### Verification

The twelve Debug x64 test projects passed 3,170 cases in order, with no skipped files or memory leak reports. Rebuilt the solution after each of the five generators. All Debug builds reported zero warnings and errors.

| Project | Passed |
| --- | ---: |
| `ParserTest_AstGen` | 3/3 |
| `ParserTest_AstParserGen` | 44/44 |
| `ParserTest_LexerAndParser` | 5/5 |
| `ParserTest_ParserGen` | 152/152 |
| `ParserTest_ParserGen_Compiler` | 180/180 |
| `BuiltInTest_Compiler` | 56/56 |
| `ParserTest_LexerAndParser_Generated` | 29/29 |
| `ParserTest_ParserGen_Generated` | 477/477 |
| `BuiltInTest_Json` | 142/142 |
| `BuiltInTest_Xml` | 25/25 |
| `BuiltInTest_Workflow` | 861/861 |
| `BuiltInTest_Cpp` | 1196/1196 |

The first Release link of `BuiltInTest_Cpp` reported LNK4209 for `TestTraced.obj`. Recompiling that file triggered C1001 and LNK1000 during incremental link-time code generation. A clean Release x64 rebuild of the test project and a subsequent solution build both completed with zero warnings and errors. No source or project setting changes were needed. All 1,196 Release cases passed. All 716 generated log files matched Debug by SHA-256 and all 207 recognition measurements agreed.

In `<VlppParser2 repo>/Test/TypeScript`, `prepare.ps1` and `npm run build` passed for JSON, XML and Workflow. An additional strict TypeScript check assigned all 199 C++ JSON trees to their generated types in memory with zero diagnostics.

#### Next experiment result

The Release x64 CLI accepted the full `FriendTypes.txt` fixture. From the first unchecked input, six original files passed in order — `GacUI.i`, `DarkSkin.i`, `DarkSkinReflection.i`, `GacUI.UnitTest.i`, `GacUI.UnitTest.UI.i` and `GacUI.UnitTest.UIReflection.i`.

The next file, `GacUI.Windows.i`, returned 1 at line 438277, column 14 on `__declspec(selectany)` between `const` and a type name. Removing just that specifier exposed the same failure at line 447221, column 14. Removing both let all 594,375 lines parse with exit 0. In isolation both declarations parsed with the specifier moved before `const`. The new example in `<VlppParser2 repo>/doc/cpp/Cases_MSVC.md` passed through its control declaration and stopped at line 3, column 14 on the second spelling.

Restored the input byte for byte (SHA-256 `36E80263DA23249CC26EE9B835F0146CD13806B879DB41FB2FB7B39D06608AC3`) and reproduced the original failure. Recorded the gap in `<VlppParser2 repo>/.github/Jobs/job.experiment-cpp.prompt.md`. Left this file unchecked and stopped there. No parser rule changed for this separate feature.
