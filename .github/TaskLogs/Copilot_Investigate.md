# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

# Fixing Recognized Unsupported Syntax

## MSVC Declspec After a Leading Const Qualifier

Accept both declarations in [GacUI.Windows.i](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-gacuiwindowsi) and both orders in [MSVC case No.1](doc/cpp/Cases_MSVC.md#msvc-declspec-after-a-leading-const-qualifier). Release x64 `Experiment_Cpp` stops at `__declspec` on line 438277, column 14. Removing that specifier exposes the same failure on line 447221. Removing both lets the entire file parse.

### Keep the specifier inside the leading qualifier

[The declaration prefix](Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt) accepts `extern __declspec(selectany)` through `_DeclaratorKeyword`. Once `_LeadingCVQName` consumes `const`, it expects a type and cannot return to that prefix. Let the type following a leading qualifier carry a nonempty sequence of [`_MSVC_Declspec` specifiers](Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt). All patch paths are relative to `<VlppParser2 repo>/`.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
@@ -42,5 +42,13 @@
+_DeclspecQName
+  ::= _MSVC_Declspec:keywords {_MSVC_Declspec:keywords} _TypeBeforeDeclarator_EndingWithQName:type as DeclaratorType
+  ;
+
+_DeclspecElse
+  ::= _MSVC_Declspec:keywords {_MSVC_Declspec:keywords} _ShortTypeElse:type as DeclaratorType
+  ;
+
 _LeadingCVQName
-  ::= "const" _TypeBeforeDeclarator_EndingWithQName:type as ConstType
-  ::= "volatile" _TypeBeforeDeclarator_EndingWithQName:type as VolatileType
-  ::= "__unaligned" _TypeBeforeDeclarator_EndingWithQName:type as UnalignedType
+  ::= "const" (_TypeBeforeDeclarator_EndingWithQName:type | _DeclspecQName:type) as ConstType
+  ::= "volatile" (_TypeBeforeDeclarator_EndingWithQName:type | _DeclspecQName:type) as VolatileType
+  ::= "__unaligned" (_TypeBeforeDeclarator_EndingWithQName:type | _DeclspecQName:type) as UnalignedType
   ;
@@ -48,5 +56,5 @@
 _LeadingCVElse
-  ::= "const" _ShortTypeElse:type as ConstType
-  ::= "volatile" _ShortTypeElse:type as VolatileType
-  ::= "__unaligned" _ShortTypeElse:type as UnalignedType
+  ::= "const" (_ShortTypeElse:type | _DeclspecElse:type) as ConstType
+  ::= "volatile" (_ShortTypeElse:type | _DeclspecElse:type) as VolatileType
+  ::= "__unaligned" (_ShortTypeElse:type | _DeclspecElse:type) as UnalignedType
   ;
```

The original alternatives still handle plain qualified types directly. Each new alternative starts with a required `__declspec`, so it cannot also match `const Default`. Keeping the two helpers private to the leading qualifier rules gives `__declspec` before `const` just one owner. The same placement works after `volatile` and `__unaligned` without admitting arbitrary declaration keywords between a qualifier and its operand.

Use the [existing `DeclaratorType` fields](Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt) as in [`_TypeExceptSharedName`](Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt). In `extern const __declspec(selectany) Default value;`, the declaration's `keywords` list contains only `extern`. The `ConstType` wraps a `DeclaratorType` with the ordered keywords, their balanced payloads, the name `Default` and a null `declarator`. The variable part owns `value`. No lexer or AST schema change is needed.

Preserve the [base type boundary](doc/cpp/SyntaxDesign.md#why-base-types-and-declarators-are-separate). A name still disables an initial global qualifier on the first declarator. Built-ins and placeholders still use `_ShortTypeElse`. Using the full `_TypeBeforeDeclarator_Else` inside the new helper would let a trailing `volatile` attach both inside and outside `const __declspec(selectany) Default`.

### Cover the two orders and both Windows declarations

[The declaration suite](Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp) discovers the new file in `Decls` automatically. The first three lines reproduce case No.1. The last two reproduce lines 438277 and 447221 verbatim.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcDeclspecAfterCV.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcDeclspecAfterCV.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcDeclspecAfterCV.txt
@@ -0,0 +1,6 @@
+struct Default {};
+extern __declspec(selectany) const Default first;
+extern const __declspec(selectany) Default second;
+
+extern const __declspec(selectany) CD3D11_DEFAULT D3D11_DEFAULT;
+extern const __declspec(selectany) CD3D11_VIDEO_DEFAULT D3D11_VIDEO_DEFAULT;
```

[`CppTestParser::CheckBase`](Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp) tests the name-ending rule and the other base rule independently. The last two checks keep a bare declaration prefix outside both base rules and require an operand after the payload.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
@@ -249,0 +250,13 @@ before TEST_CASE(L"Classify each complete base by its ending")
+	TEST_CASE(L"Classify bases with __declspec after a leading qualifier")
+	{
+		typeParser.CheckBase(L"const __declspec(selectany) Default", true, false);
+		typeParser.CheckBase(L"volatile __declspec(deprecated) N::T", true, false);
+		typeParser.CheckBase(L"__unaligned __declspec(deprecated) T", true, false);
+		typeParser.CheckBase(L"const __declspec(selectany) int", false, true);
+		typeParser.CheckBase(L"volatile __declspec(deprecated) int", false, true);
+		typeParser.CheckBase(L"__unaligned __declspec(deprecated) int", false, true);
+		typeParser.CheckBase(L"const __declspec(selectany) Default volatile", false, true);
+		typeParser.CheckBase(L"__declspec(selectany) Default", false, false);
+		typeParser.CheckBase(L"const __declspec(selectany)", false, false);
+	});
+
```

### Trace attachment and recognition cost

Insert the tests before `Class head specifiers` in [TestTraced.cpp](Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp). The first pair moves only `__declspec(selectany)`. The second test checks that a nested payload and the next specifier stay in one ordered list. The existing `traceFile` measures recognition before replay, logs the traces and instructions, and round-trips the AST through JSON.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -514,0 +515,43 @@ before TEST_CASE(L"Class head specifiers")
+	TEST_CASE(L"Preserve the position of __declspec around const")
+	{
+		auto check = [&](const wchar_t* label, const WString& input, bool afterConst)
+		{
+			auto file = traceFile(label, input);
+			TEST_ASSERT(file->decls.Count() == 1);
+			auto vars = RequireCppNode<CppVariablesDeclaration>(file->decls[0]);
+			TEST_ASSERT(vars->keywords.Count() == (afterConst ? 1 : 2));
+			TEST_ASSERT(vars->keywords[0]->keyword.value == L"extern");
+			auto cv = RequireCppNode<CppConstType>(vars->type);
+			auto inner = cv->type.Cast<CppDeclaratorType>();
+			TEST_ASSERT((inner != nullptr) == afterConst);
+			if (inner) TEST_ASSERT(!inner->declarator && inner->keywords.Count() == 1);
+			auto spec = inner ? inner->keywords[0] : vars->keywords[1];
+			TEST_ASSERT(spec->keyword.value == L"__declspec");
+			AssertSource(input, spec, L"__declspec(selectany)");
+			AssertSource(input, spec->payload, L"(selectany)");
+			TEST_ASSERT(spec->payload->children.Count() == 1);
+			TEST_ASSERT(spec->payload->children[0]->first.value == L"selectany");
+			AssertName(inner ? inner->type : cv->type, CppQualifiedNameKinds::Context, { L"Default" });
+			auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
+			TEST_ASSERT(decl->keywords.Count() == 0);
+			AssertSource(input, decl->id, L"value");
+		};
+		check(L"DeclspecBeforeConst", L"extern __declspec(selectany) const Default value;", false);
+		check(L"DeclspecAfterConst", L"extern const __declspec(selectany) Default value;", true);
+	});
+
+	TEST_CASE(L"Keep consecutive specifiers in one list before a built-in type")
+	{
+		WString input = L"extern const __declspec(align(16)) __declspec(selectany) int value;";
+		auto file = traceFile(L"DeclspecAfterConstInt", input);
+		TEST_ASSERT(file->decls.Count() == 1);
+		auto vars = RequireCppNode<CppVariablesDeclaration>(file->decls[0]);
+		auto cv = RequireCppNode<CppConstType>(vars->type);
+		auto inner = RequireCppNode<CppDeclaratorType>(cv->type);
+		TEST_ASSERT(!inner->declarator && inner->keywords.Count() == 2);
+		AssertSource(input, inner->keywords[0]->payload, L"(align(16))");
+		AssertSource(input, inner->keywords[1]->payload, L"(selectany)");
+		TEST_ASSERT(RequireCppNode<CppPrimitiveType>(inner->type)->literal1.value == L"int");
+		AssertSource(input, FirstPart(vars)->declarator, L"value");
+	});
+
```

### Verification

1. Concatenate the four diff blocks with LF endings and check them against `786eee87` with `git apply --cached --check --unidiff-zero -`. Apply the tests first. Confirm that the original parser accepts the specifier before `const` and fails when it follows `const`. Apply the grammar change and follow the [project verification order](Project.md#projects-for-verification), including the rebuild after each generator, the full C++ suite and the TypeScript schema build.
2. Compare `File_DeclspecBeforeConst` and `File_DeclspecAfterConst` for peak concurrent paths, allocated traces and return stacks. Inspect the [first-phase logs](Test/ParserLog/BuiltIn-Cpp) through the closing parenthesis, base and declarator. Check that only the correct base path survives once the ending is known. Inspect `File_DeclspecAfterConstInt` for repeated parsing of the nested payload. Each of the three inputs should yield one concrete declaration and no `ToResolve` nodes.
3. Compare maximum trace IDs across each complete first-phase log with the current baselines. They are 54 for `File_BindingConst`, 333 for `File_CtorIdControl`, 48 for `File_ClassHeadImport`, 80 for `File_TypedefAfter` and 32 for `Type_TrailingConst`. Investigate substantial increases even when the final AST is unchanged.
4. Rerun the [experiment](.github/Jobs/job.experiment-cpp.prompt.md#pick-the-first-file) with the progress sections preserved. Require exit code 0 for all 594,375 original lines of `GacUI.Windows.i` in Release x64 before checking the file. Verify SHA-256 `36E80263DA23249CC26EE9B835F0146CD13806B879DB41FB2FB7B39D06608AC3` before and after parsing. Continue to the next failure or the end of the list.
5. Once verified, document both attachment points in [Syntax Design](doc/cpp/SyntaxDesign.md#declaration-keywords-participate-in-the-shared-declarator-grammar) and update the [specifier rule description](doc/cpp/SyntaxDesign.md#declaratorcomponentstxt). Redirect the progress link to the design guide when removing the resolved MSVC case.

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

Checked the four diff blocks in `<VlppParser2 repo>/TODO_TASK_CPP.md` together with LF endings and `git apply --cached --check --unidiff-zero -` against an isolated index at `786eee87`. Apply the three test patches first.

- Run the new `MsvcDeclspecAfterCV.txt` declaration fixture and the base and traced tests in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp`. Use Release x64 `Experiment_Cpp` to compare the two orders in isolation and reproduce the failure on the original Windows input.
- Require each complete base to match only the expected ending. Check the three leading qualifiers, trailing `volatile` and both rejection cases. Verify which node owns each specifier, the ordered balanced payloads and the separate variable name. Each traced input must round-trip through JSON as one concrete declaration with no `ToResolve` node.
- Compare peak paths and both allocation counts before replay. Inspect the surviving paths through both payloads, the base and the declarator. Compare maximum trace IDs across each complete first-phase log under `<VlppParser2 repo>/Test/ParserLog/BuiltIn-Cpp` with the baseline, including all five named controls. Investigate any substantial increase.
- Run all twelve Debug x64 test projects in order, rebuilding after every generator, then run the TypeScript schema build. Require Release x64 exit 0 on the unmodified 594,375 lines of `GacUI.Windows.i` with the recorded SHA-256 before and after parsing. Continue through the remaining experiment files to the first failure or the end. Preserve previous progress and record any new gap separately.

The original parser reproduced the failure. Both x64 solution builds completed with zero warnings and errors. Debug `BuiltInTest_Cpp` discovered the fixture and stopped during parsing with exit code 3. Release `Experiment_Cpp` accepted `extern __declspec(selectany) const Default value;` in isolation. Moving only the specifier past `const` failed at column 14 with exit code 1. Each Windows declaration failed independently at the same token and column. The full fixture stopped on line 3, column 14, after the control declaration.

Lines 438277 and 447221 of the original `GacUI.Windows.i` matched the fixture exactly. Release x64 stopped at `__declspec` on line 438277, column 14 with exit code 1. The input had 594,375 lines and SHA-256 `36E80263DA23249CC26EE9B835F0146CD13806B879DB41FB2FB7B39D06608AC3` before and after the run.

# PROPOSALS

- No.1 Attach a nonempty specifier list to the operand of a leading qualifier

## No.1 Attach a nonempty specifier list to the operand of a leading qualifier

In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt`, the declaration can consume `_DeclaratorKeyword` until its base starts. After a leading qualifier, the two base rules in `Types.txt` only admit a type operand. Neither can consume `__declspec` there. Extending the declaration prefix would lose the location of the specifier relative to the qualifier.

Keep the ordinary type operands. Add one private helper for each ending after `const`, `volatile` or `__unaligned`. Require at least one `_MSVC_Declspec` from `DeclaratorComponents.txt` to enter either helper. Reuse the balanced payload and collect successive keywords in one `DeclaratorType` from `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt`. Its type holds the operand and its declarator stays empty. The variable part retains the name.

Use `_TypeBeforeDeclarator_EndingWithQName` for a name and `_ShortTypeElse` for the other ending. This preserves the choice of global qualification on the following declarator. Only the outer trailing-qualifier rule can consume a final `volatile`. Check for duplicated work on the shared payload and for any extra paths on existing inputs.

### CODE CHANGE
