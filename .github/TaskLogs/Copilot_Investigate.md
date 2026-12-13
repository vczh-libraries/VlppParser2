# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

# Fixing Recognized Unsupported Syntax

## Historical Template-Ids in Constructor Declarators

The [VlppRegex.i experiment](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-vlppregexi) stops at the `&` in `RegexMatch_<T>(const RegexMatch_<T>&) = delete;` on line 70834, column 39. The missing syntax is the first `<T>`, before the parameter list. Removing just that list from each copy and move constructor on lines 70834, 71122 and 72646 let the original parameter types and assignment operators parse. Cover all six constructors and [both C++17 cases](doc/cpp/Cases_17.md#historical-template-ids-in-constructor-declarators), including the declaration without `= delete`.

### Grammar

Paths in the diffs are relative to `<VlppParser2 repo>/`. To check the proposal without applying it, concatenate the `diff` blocks in order with LF line endings and pass them to `git apply --cached --check --unidiff-zero -`.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
@@ -1,1 +1,1 @@
-switch allow_GT, allow_global, allow_brace, !allow_unnamed_bitfield;
+switch allow_GT, allow_global, allow_brace, !allow_unnamed_bitfield, !allow_ctor_template_id;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -39,3 +39,3 @@
 @public _ClassMemberDecl
-  ::= {_DeclarationAttribute:attributes} !(allow_unnamed_bitfield; !_CompleteDecl)
+  ::= {_DeclarationAttribute:attributes} !(allow_unnamed_bitfield, allow_ctor_template_id; !_CompleteDecl)
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
@@ -175,3 +175,3 @@
 _UntypedFuncForwardDeclVariablePart
-  ::= _DeclaratorUntypedFuncWithoutKeyword:declarator as DeclaratorVariablePart
+  ::= !(!allow_ctor_template_id; _DeclaratorUntypedFuncWithoutKeyword:declarator) as DeclaratorVariablePart
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -157,7 +157,11 @@
 // Inline the shared token alternatives. Calling _NameIdentifier here splits the
 // type and expression paths on the first identifier.
-@public _DeclaratorUntypedFuncId
-  ::= _NameToken as NameIdentifier {kind = Normal}
-  ::= !_DtorIdentifier
-  ::= !_OperatorTypeIdentifier
+_CtorIdentifier
+  ::= _NameToken as NameIdentifier {kind = Normal}
+  ;
+
+@public _DeclaratorUntypedFuncId
+  ::= _CtorIdentifier:id [?(allow_ctor_template_id: _GenericArguments:arguments)] as partial Declarator
+  ::= _DtorIdentifier:id as partial Declarator
+  ::= _OperatorTypeIdentifier:id as partial Declarator
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
@@ -137,3 +137,3 @@
 @public _DeclaratorUntypedFuncWithoutKeyword
-  ::= [_DeclaratorAKCtorDtor] _DeclaratorUntypedFuncId:id {_AttributeSpecifier:nameAttributes} _DeclaratorFunctionPart:funcPart as Declarator
+  ::= [_DeclaratorAKCtorDtor] _DeclaratorUntypedFuncId {_AttributeSpecifier:nameAttributes} _DeclaratorFunctionPart:funcPart as Declarator
   ;
```

The current untyped function rule expects attributes or `(` immediately after the identifier. Making `_DeclaratorUntypedFuncId` a partial `Declarator` lets the ordinary branch fill both `id` and the existing [`arguments` field](Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt). Its sole caller now expands the partial rule directly. The private `_CtorIdentifier` keeps the existing `_NameToken` alternatives inline so the first identifier stays independent of the shared type and expression paths.

Use the [existing template argument grammar](Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt) before name attributes. The function part still owns parameter references and `= delete`. The destructor and conversion branches fill only `id`. In `operator Box<int>()` the conversion target must own `<int>` exactly once.

The switch defaults to off at `_File`, keeping `Box<int> (item);` a typed variable declaration at file scope. A class member enables it, including after an access label and through a member template header. The forward-declaration path used by statements forces it off so `f<int>();` inside a method gains no constructor candidate. Class members ending in `;` still go through `_UntypedFuncDeclVariablePart`. Leave the name match against the enclosing class to lookup.

### Declaration fixture

[The declaration tests](Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp) discover `GenericMember_Decls` inputs automatically. Keep the two deleted assignment operators alongside the constructors to check where each declaration ends.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/GenericMember_Decls/ConstructorTemplateIds.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/GenericMember_Decls/ConstructorTemplateIds.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/GenericMember_Decls/ConstructorTemplateIds.txt
@@ -0,0 +1,24 @@
+template<typename T>
+struct Box
+{
+    Box<T>(const Box<T>&);
+    Box<T>(Box<T>&&) = delete;
+};
+
+template<typename T>
+class RegexMatch_
+{
+public:
+    RegexMatch_<T>(const RegexMatch_<T>&) = delete;
+    RegexMatch_<T>(RegexMatch_<T>&&) = delete;
+    RegexMatch_<T>& operator=(const RegexMatch_<T>&) = delete;
+    RegexMatch_<T>& operator=(RegexMatch_<T>&&) = delete;
+};
+
+template<class T>
+struct Wrapper
+{
+    template<class U> Wrapper<T>(U value) {}
+    operator Box<T>() const;
+    ~Wrapper() = default;
+};
```

### Traced tests

Use `traceFile` to measure recognition before replay and check the JSON round trip. Reuse `checkChoice` for `Box<T>(T) {};` because a parenthesized object name followed by a braced initializer can also consume that member. Both readings belong in one declaration. The copy and move cases must each yield one untyped function.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -651,0 +652,5 @@ TEST_FILE
+		WString historical = L"template<class T> struct Box { Box<T>(T) {}; };";
+		auto templ = RequireCppNode<CppTemplateDeclaration>(traceFile(L"CtorIdChoice", historical)->decls[0]);
+		auto part = RequireCppNode<CppClassDeclaration>(templ->decl)->body->memberParts[0];
+		TEST_ASSERT(part->decls.Count() == 1);
+		checkChoice(historical, part->decls[0], L"T");
@@ -675,0 +681,63 @@ TEST_FILE
+	TEST_CASE(L"Template arguments on in-class constructor declarators")
+	{
+		auto check = [&](const wchar_t* label, const WString& input, bool historical)
+		{
+			auto file = traceFile(label, input);
+			auto wrapper = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
+			auto section = RequireCppNode<CppClassDeclaration>(wrapper->decl)->body->memberParts[0];
+			TEST_ASSERT(section->decls.Count() == 2);
+			for (vint i = 0; i < 2; i++)
+			{
+				auto vars = RequireCppNode<CppVariablesDeclaration>(section->decls[i]);
+				TEST_ASSERT(!vars->type);
+				auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
+				TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == L"Box");
+				if (historical)
+				{
+					AssertSource(input, decl->arguments, L"<T>");
+					TEST_ASSERT(decl->arguments->arguments.Count() == 1);
+					AssertName(decl->arguments->arguments[0], CppQualifiedNameKinds::Context, { L"T" });
+				}
+				else
+				{
+					TEST_ASSERT(!decl->arguments);
+				}
+				auto fn = RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
+				TEST_ASSERT(fn->parameters.Count() == 1);
+				AssertSource(input, fn->parameters[0], i == 0 ? L"const Box<T>&" : L"Box<T>&&");
+				if (i == 0)
+				{
+					TEST_ASSERT(fn->keywords.Count() == 0);
+				}
+				else
+				{
+					TEST_ASSERT(fn->keywords.Count() == 1);
+					AssertSource(input, fn->keywords[0], L"= delete");
+				}
+			}
+		};
+		check(L"CtorIdControl", L"template<class T> struct Box { Box(const Box<T>&); Box(Box<T>&&) = delete; };", false);
+		check(L"CtorIdTemplate", L"template<class T> struct Box { Box<T>(const Box<T>&); Box<T>(Box<T>&&) = delete; };", true);
+	});
+
+	TEST_CASE(L"Keep template arguments on conversion targets, calls and object types")
+	{
+		WString input = L"struct X { operator Box<int>() const; void run() { f<int>(); } }; "
+			L"Box<int> (item);";
+		auto file = traceFile(L"CtorIdBoundary", input);
+		TEST_ASSERT(file->decls.Count() == 2);
+		auto section = RequireCppNode<CppClassDeclaration>(file->decls[0])->body->memberParts[0];
+		TEST_ASSERT(section->decls.Count() == 2);
+		auto conversion = FirstPart(RequireCppNode<CppVariablesDeclaration>(section->decls[0]));
+		auto decl = AssertPrefix(conversion->declarator, {});
+		TEST_ASSERT(!decl->arguments);
+		AssertSource(input, RequireCppNode<CppOperatorTypeIdentifier>(decl->id)->type, L"Box<int>");
+		auto run = FirstPart(RequireCppNode<CppVariablesDeclaration>(section->decls[1]));
+		auto block = RequireCppNode<CppVarStatInit>(run->init)->stat;
+		TEST_ASSERT(block->statements.Count() == 1);
+		RequireCppNode<CppCallExpr>(RequireCppNode<CppExprStat>(block->statements[0])->expr);
+		auto object = RequireCppNode<CppVariablesDeclaration>(file->decls[1]);
+		AssertSource(input, object->type, L"Box<int>");
+		AssertSource(input, AssertPrefix(FirstPart(object)->declarator, {})->innerDeclarator, L"item");
+	});
+
```

### Verification

1. Run the [project verification sequence](Project.md#projects-for-verification) with the prescribed rebuilds and TypeScript check. Inspect the generated switch variants. Confirm `_File` and `_DeclNeedSemicolon` retain their entry names and the historical branch appears only where enabled.
2. Compare `File_CtorIdControl` and `File_CtorIdTemplate` using [`MeasureRecognition`](Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp). Check peak concurrent paths, allocated traces and return stacks, including speculation that disappears before replay. Inspect the two candidates in `File_CtorIdChoice` and the conversion, call and object declaration in `File_CtorIdBoundary`.
3. Compare unchanged [first-phase traces](Test/ParserLog/BuiltIn-Cpp) with commit `cf60f4fc`. Read the maximum trace ID across each file. The baselines are 95 for `File_CtorControl`, 105 for `File_CtorUnnamedSemi`, 212 for `File_CtorTwoSemis`, 201 for `File_DeductionAndParens` and 972 for `File_ArgumentLocal`. Investigate significant growth before marking the feature fixed.
4. Rerun the experiment on unmodified `VlppRegex.i` in Release x64. Require exit code 0 before checking the file and project. Preserve Current Progress. On success, update [Syntax Design](doc/cpp/SyntaxDesign.md#untyped-function-shaped-declarators) for the switch and partial rule, and remove the resolved C++17 section and its index entry.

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

Use the declaration fixture in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/Declarations/GenericMember_Decls/ConstructorTemplateIds.txt` and the traced cases in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp`.

- Parse both historical Box declarations with the same parameters and suffixes as the ordinary constructor control. Each must yield one untyped function. Only the historical names should have a declarator argument list.
- Check the access label, adjacent deleted assignment operators, member template, conversion and destructor. Verify both candidates of the parenthesized member with a braced initializer. Check that the method call and file-scope object retain their original readings. Require successful JSON round trips.
- Compare the pre-replay peak paths, allocated traces and return stacks. Compare maximum first-phase trace IDs for all existing cases against `cf60f4fc`, investigate growth and inspect generated switch routing and entry names.
- Run all twelve Debug x64 projects in the prescribed order with five intervening rebuilds and check the TypeScript package. Require Release x64 `Experiment_Cpp` to return zero on the unchanged 95,699-line input. It contains both deleted constructors and both deleted assignment operators on each of lines 70834, 71122 and 72646.

On the original grammar at `0c215e97`, both x64 builds succeeded without warnings or errors. Release rejected the original `VlppRegex.i` at the first copy constructor's `&` (70834,39) with exit code 1. Its SHA-256 was `9E98B2B85376EA02A5DAFB030F478279673BF5765C7370E7FF512948FD100D9B`. Debug `BuiltInTest_Cpp` discovered the new fixture and stopped there with a parser error (exit code 3). The fixture starts with the non-deleted copy constructor.

# PROPOSALS

- No.1 Allow template arguments on ordinary constructor names in class members

## No.1 Allow template arguments on ordinary constructor names in class members

The original untyped declarator expects attributes or `(` after its identifier. When it sees `<`, the constructor path ends. The type path can read `Box<T>` but cannot finish the parenthesized declaration with the reference parameter. This explains the diagnostic at `&` several tokens after the missing choice.

Use a default-off grammar switch. Enable the historical form for complete class members, including the declaration under a member template header. Disable it explicitly on the untyped forward path used inside statements. File scope inherits the default. This keeps ordinary calls and parenthesized file-scope declarators out of the constructor path.

Let the name fragment populate the existing declarator directly. Only the ordinary identifier can introduce an argument list. Keep the conversion target and destructor rules responsible for their own spelling and leave decisions about the enclosing class name to lookup. Keep the private constructor name rule separate from the name reduction shared with types and expressions. Check the cost of this choice with the trace corpus.

### CODE CHANGE
