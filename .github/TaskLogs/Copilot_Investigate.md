# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

# Fixing Recognized Unsupported Syntax

## Ambiguous Nested Template Argument Lists

Preserve the competing argument lists in [VlppGlrParserCompiler.i](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-vlppglrparsercompileri) and [both C++17 cases](doc/cpp/Cases_17.md#ambiguous-nested-template-argument-lists). The parser recognizes line 106500, then AST assembly reports `Type "cpp_parser::CppGenericArguments" is not configured to allow ambiguity.` Both candidates cover columns 10–45, ending just before the final `>`. The comma gives `Array` either two arguments or one argument containing a specialization of `Pair`.

### Preserve both lists in the AST

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
@@ -98,1 +98,1 @@
-@public @sealed class GenericArguments
+@public @sealed @ambiguous class GenericArguments
```

[`_GenericArguments`](Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt) already recognizes both readings. In `A<(B < C), D<E>>` the comma belongs to `A`. In `A<B<C, (D < E)>>` it belongs to `B`. An alternative inside a single argument cannot change the length of the enclosing list. Keep the existing expression rules, priorities and `allow_GT` switch. Choosing the comparison requires name lookup.

The [AST compiler](Source/ParserGen/CompileAst.cpp) will generate `CppGenericArgumentsCommon` with an `arguments` field and `CppGenericArgumentsToResolve` with a `candidates` list in [CppAst.h](Test/Source/BuiltIn-Cpp/Generated/CppAst.h). Both derive from `CppGenericArguments`. This follows [`VarParanthesisInit`](Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt). Keep the fields on [`QualifiedName`](Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt) and [`Declarator`](Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt) typed as `GenericArguments`. Preserve per-argument choices such as `T[N]` inside one ordinary list.

### Regression input

[The declaration tests](Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp) discover files in `Generic_Decls` automatically. Include the namespace control, the local declaration, the return expression and the exact declaration from the experiment.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/NestedArgumentLists.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/NestedArgumentLists.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/NestedArgumentLists.txt
@@ -0,0 +1,9 @@
+A<B<C, D<E>>> x;
+
+void f() { A<B<C, D<E>>> x; }
+auto g() { return A<B<C, D<E>>; }
+
+void build()
+{
+    Array<Pair<Ptr<StateList>, Ptr<EdgeList>>> newStatesAndEdges(rules.map.Count());
+}
```

### Update tests that expect a single list

The existing assertions read `arguments` directly through the old concrete type. Require a concrete list explicitly wherever the list boundaries are known. The helper borrows its elements from the owning node. It must fail on an unexpected ambiguity, even when one candidate would satisfy the assertion.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestCppHelper.h b/Test/UnitTest/BuiltInTest_Cpp/TestCppHelper.h
--- a/Test/UnitTest/BuiltInTest_Cpp/TestCppHelper.h
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestCppHelper.h
@@ -54,0 +55,5 @@
+inline const List<Ptr<CppTypeOrExprOrOthers>>& RequireArgumentList(const Ptr<CppGenericArguments>& node)
+{
+	return RequireCppNode<CppGenericArgumentsCommon>(node)->arguments;
+}
+
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp
@@ -163,1 +163,1 @@
-					TEST_ASSERT(name->arguments->arguments.Count() == 2);
+					TEST_ASSERT(RequireArgumentList(name->arguments).Count() == 2);
@@ -185,1 +185,1 @@
-		TEST_ASSERT(name->parent->arguments->arguments.Count() == 2);
+		TEST_ASSERT(RequireArgumentList(name->parent->arguments).Count() == 2);
@@ -187,1 +187,1 @@
-		auto group = RequireCppNode<CppParenthesisExpr>(shift->arguments->arguments[0]);
+		auto group = RequireCppNode<CppParenthesisExpr>(RequireArgumentList(shift->arguments)[0]);
@@ -224,1 +224,1 @@
-				auto arg = RequireCppNode<CppTypeOrExprToResolve>(name->arguments->arguments[0]);
+				auto arg = RequireCppNode<CppTypeOrExprToResolve>(RequireArgumentList(name->arguments)[0]);
@@ -233,1 +233,1 @@
-					AssertName(result->arguments->arguments[0], CppQualifiedNameKinds::Context, { L"U" });
+					AssertName(RequireArgumentList(result->arguments)[0], CppQualifiedNameKinds::Context, { L"U" });
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -32,1 +32,1 @@
-				auto array = RequireCppNode<CppTypeOrExprToResolve>(target->arguments->arguments[0]);
+				auto array = RequireCppNode<CppTypeOrExprToResolve>(RequireArgumentList(target->arguments)[0]);
@@ -263,1 +263,1 @@
-		TEST_ASSERT(pack->name->arguments->arguments.Count() == 2 && pack->variadic.value == L"...");
+		TEST_ASSERT(RequireArgumentList(pack->name->arguments).Count() == 2 && pack->variadic.value == L"...");
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
@@ -121,1 +121,1 @@
-			auto argument = AssertName(type->arguments->arguments[0], CppQualifiedNameKinds::Context, { L"T", L"Rebind" });
+			auto argument = AssertName(RequireArgumentList(type->arguments)[0], CppQualifiedNameKinds::Context, { L"T", L"Rebind" });
@@ -126,2 +126,3 @@
-		TEST_ASSERT(type->arguments->arguments.Count() == 2);
-		for (auto arg : type->arguments->arguments)
+		auto&& args = RequireArgumentList(type->arguments);
+		TEST_ASSERT(args.Count() == 2);
+		for (auto arg : args)
@@ -291,2 +292,3 @@
-		TEST_ASSERT(name->arguments && name->arguments->arguments.Count() == 1);
-		AssertName(name->arguments->arguments[0], CppQualifiedNameKinds::Root, { L"U" });
+		auto&& args = RequireArgumentList(name->arguments);
+		TEST_ASSERT(args.Count() == 1);
+		AssertName(args[0], CppQualifiedNameKinds::Root, { L"U" });
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -389,1 +389,2 @@
-				TEST_ASSERT(target->arguments && target->arguments->arguments.Count() == (vint)ids.size());
+				auto&& args = RequireArgumentList(target->arguments);
+				TEST_ASSERT(args.Count() == (vint)ids.size());
@@ -393,1 +394,1 @@
-					AssertName(target->arguments->arguments[index++], CppQualifiedNameKinds::Context, { id });
+					AssertName(args[index++], CppQualifiedNameKinds::Context, { id });
@@ -698,2 +699,3 @@
-					TEST_ASSERT(decl->arguments->arguments.Count() == 1);
-					AssertName(decl->arguments->arguments[0], CppQualifiedNameKinds::Context, { L"T" });
+					auto&& args = RequireArgumentList(decl->arguments);
+					TEST_ASSERT(args.Count() == 1);
+					AssertName(args[0], CppQualifiedNameKinds::Context, { L"T" });
@@ -807,1 +809,1 @@
-		TEST_ASSERT(box->name->arguments->arguments.Count() == 1 && box->finalKeyword.value == L"final");
+		TEST_ASSERT(RequireArgumentList(box->name->arguments).Count() == 1 && box->finalKeyword.value == L"final");
@@ -951,1 +953,1 @@
-			TEST_ASSERT(target->arguments && target->arguments->arguments.Count() == 1);
+			TEST_ASSERT(RequireArgumentList(target->arguments).Count() == 1);
@@ -954,1 +956,1 @@
-			TEST_ASSERT(rhs->arguments && rhs->arguments->arguments.Count() == 1);
+			TEST_ASSERT(RequireArgumentList(rhs->arguments).Count() == 1);
@@ -971,5 +973,7 @@
-			TEST_ASSERT(name->arguments->arguments.Count() == 1);
-			auto inner = AssertName(name->arguments->arguments[0], CppQualifiedNameKinds::Context, { L"B" });
-			TEST_ASSERT(inner->arguments->arguments.Count() == 2);
-			AssertName(inner->arguments->arguments[0], CppQualifiedNameKinds::Context, { L"X" });
-			AssertName(inner->arguments->arguments[1], CppQualifiedNameKinds::Context, { L"Y" });
+			auto&& outerArgs = RequireArgumentList(name->arguments);
+			TEST_ASSERT(outerArgs.Count() == 1);
+			auto inner = AssertName(outerArgs[0], CppQualifiedNameKinds::Context, { L"B" });
+			auto&& innerArgs = RequireArgumentList(inner->arguments);
+			TEST_ASSERT(innerArgs.Count() == 2);
+			AssertName(innerArgs[0], CppQualifiedNameKinds::Context, { L"X" });
+			AssertName(innerArgs[1], CppQualifiedNameKinds::Context, { L"Y" });
@@ -1087,4 +1091,6 @@
-		TEST_ASSERT(outer->arguments->arguments.Count() == 1);
-		auto inner = AssertName(outer->arguments->arguments[0], CppQualifiedNameKinds::Context, { L"B" });
-		TEST_ASSERT(inner->arguments->arguments.Count() == 2);
-		AssertName(inner->arguments->arguments[1], CppQualifiedNameKinds::Context, { L"U" });
+		auto&& outerArgs = RequireArgumentList(outer->arguments);
+		TEST_ASSERT(outerArgs.Count() == 1);
+		auto inner = AssertName(outerArgs[0], CppQualifiedNameKinds::Context, { L"B" });
+		auto&& innerArgs = RequireArgumentList(inner->arguments);
+		TEST_ASSERT(innerArgs.Count() == 2);
+		AssertName(innerArgs[1], CppQualifiedNameKinds::Context, { L"U" });
@@ -1112,1 +1118,1 @@
-					AssertName(name->arguments->arguments[0], CppQualifiedNameKinds::Context, { L"T" });
+					AssertName(RequireArgumentList(name->arguments)[0], CppQualifiedNameKinds::Context, { L"T" });
```

### Trace the ambiguous expression and the surrounding statement

Use [`traceExpr` and `traceFile`](Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp) to measure recognition before replay and verify the JSON round trip. The expression may also admit a comparison starting at `A`. Inspect the qualified-name branch for the two lists without assuming candidate order. Both must span exactly `<B<C, D<E>>`. The block introduces a separate statement choice because the last `>` can compare the expression with `x`.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -1134,0 +1135,73 @@
+	TEST_CASE(L"Keep the comma with each candidate template argument list")
+	{
+		auto outer = [&](const wchar_t* label, const WString& input)
+		{
+			auto expr = traceExpr(label, input);
+			if (auto choice = expr.Cast<CppTypeOrExprToResolve>())
+			{
+				expr = From(choice->candidates).FindType<CppQualifiedName>().First();
+			}
+			return AssertName(expr, CppQualifiedNameKinds::Context, { L"A" })->arguments;
+		};
+		auto two = outer(L"NestedArgsOuter", L"A<(B < C), D<E>>");
+		auto one = outer(L"NestedArgsInner", L"A<B<C, (D < E)>>");
+		TEST_ASSERT(RequireArgumentList(two).Count() == 2);
+		TEST_ASSERT(RequireArgumentList(one).Count() == 1);
+
+		WString input = L"A<B<C, D<E>>";
+		auto choice = RequireCppNode<CppGenericArgumentsToResolve>(outer(L"NestedArgsChoice", input));
+		TEST_ASSERT(choice->candidates.Count() == 2);
+		AssertSource(input, choice, L"<B<C, D<E>>");
+		bool commaInA = false, commaInB = false;
+		for (auto candidate : choice->candidates)
+		{
+			AssertSource(input, candidate, L"<B<C, D<E>>");
+			auto&& args = RequireArgumentList(candidate);
+			if (args.Count() == 2)
+			{
+				auto less = RequireCppNode<CppBinaryExpr>(args[0]);
+				TEST_ASSERT(less->op == CppOperators::LT);
+				AssertSource(input, less, L"B<C");
+				auto d = AssertName(args[1], CppQualifiedNameKinds::Context, { L"D" });
+				auto&& inner = RequireArgumentList(d->arguments);
+				TEST_ASSERT(inner.Count() == 1);
+				AssertName(inner[0], CppQualifiedNameKinds::Context, { L"E" });
+				commaInA = true;
+			}
+			else
+			{
+				TEST_ASSERT(args.Count() == 1);
+				auto b = AssertName(args[0], CppQualifiedNameKinds::Context, { L"B" });
+				auto&& inner = RequireArgumentList(b->arguments);
+				TEST_ASSERT(inner.Count() == 2);
+				AssertName(inner[0], CppQualifiedNameKinds::Context, { L"C" });
+				auto less = RequireCppNode<CppBinaryExpr>(inner[1]);
+				TEST_ASSERT(less->op == CppOperators::LT);
+				AssertSource(input, less, L"D<E");
+				commaInB = true;
+			}
+		}
+		TEST_ASSERT(commaInA && commaInB);
+	});
+
+	TEST_CASE(L"Keep the declaration alongside a competing template argument list")
+	{
+		auto global = traceFile(L"NestedArgsGlobal", L"A<B<C, D<E>>> x;");
+		auto local = traceFile(L"NestedArgsLocal", L"void f() { A<B<C, D<E>>> x; }");
+		auto fn = FirstPart(RequireCppNode<CppVariablesDeclaration>(local->decls[0]));
+		auto body = RequireCppNode<CppVarStatInit>(fn->init)->stat;
+		TEST_ASSERT(body->statements.Count() == 1);
+		auto stat = RequireCppNode<CppStatementToResolve>(body->statements[0]);
+		TEST_ASSERT(From(stat->candidates).FindType<CppExprStat>().Count() > 0);
+		auto decl = From(stat->candidates).FindType<CppDeclStat>().First();
+		for (auto node : { global->decls[0], decl->decl })
+		{
+			auto vars = RequireCppNode<CppVariablesDeclaration>(node);
+			auto a = AssertName(vars->type, CppQualifiedNameKinds::Context, { L"A" });
+			auto&& args = RequireArgumentList(a->arguments);
+			TEST_ASSERT(args.Count() == 1);
+			auto b = AssertName(args[0], CppQualifiedNameKinds::Context, { L"B" });
+			TEST_ASSERT(RequireArgumentList(b->arguments).Count() == 2);
+		}
+	});
+
```

### Verification

1. Paths in the diffs are relative to `<VlppParser2 repo>/`. To check the proposed edits against the original index, concatenate the four diff blocks in order with LF line endings and pass them to `git apply --cached --check --unidiff-zero -`. The second patch to `TestTraced.cpp` includes the line offsets from the first.
2. Begin the [project verification sequence](Project.md#projects-for-verification) with the AST and input changes. When `BuiltInTest_Compiler` regenerates the parser, apply the test changes before the next solution build. Check the generated assembler, visitors and JSON output. Complete the ordered C++ tests with the prescribed rebuilds and finish with the TypeScript check.
3. Compare the [recognition measurements](Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp) for `Expr_NestedArgsChoice` against `Expr_NestedArgsOuter` and `Expr_NestedArgsInner`, then compare `File_NestedArgsLocal` against `File_NestedArgsGlobal`. Record peak concurrent paths, allocated traces and return stacks. Inspect the instructions and JSON for both list shapes and the separate statement alternatives.
4. Expect stable recognition for unchanged inputs. Compare the maximum trace ID across each complete [first-phase log](Test/ParserLog/BuiltIn-Cpp) with commit `9a9e143b`. The baselines are 284 for `File_NestedDeclNamespace`, 692 for `File_NestedDeclShallow`, 1251 for `File_NestedDeclLocal`, 2248 for `File_NestedDeclCall` and 973 for `File_ArgumentLocal`. Investigate significant increases separately from expected changes to AST names and field IDs.
5. Rerun the [experiment](.github/Jobs/job.experiment-cpp.prompt.md#pick-the-first-file) with Current Progress preserved. Require Release x64 `Experiment_Cpp` to return 0 on the unmodified `VlppGlrParserCompiler.i` before checking that file and the VlppParser2 project. On success, document whole-list ambiguity in [Syntax Design](doc/cpp/SyntaxDesign.md#lookup-dependent-choices), point the resolved progress entry there and remove the C++17 gap and its index entry.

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

The original index at `ca8d0a68` accepts the four diffs together with `git apply --cached --check --unidiff-zero -`. Add the fixture at `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/NestedArgumentLists.txt` first. Run the old parser on that fixture and the unmodified Release x64 experiment input. Reproduce the failure during assembly and compare the corrected parser on the same bytes.

- In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp`, check the parenthesized controls and both partitions of `<B<C, D<E>>`. Check the source ranges and comparison operands independently of candidate order. Require an ordinary list wherever the boundary is known, including the single argument with two readings of `T[N]`.
- Check the namespace declaration and the local statement. The latter must preserve both a declaration with the same nesting and an expression using the last `>`. Verify the return expression and the original declaration from line 106500. Check instructions, visitors, JSON round trips and the generated schema.
- Compare peak paths and trace and return-stack allocations before replay for the five new traces. Compare the maximum IDs across complete first-phase logs with `9a9e143b` and investigate any growth.
- Run the twelve Debug x64 test projects in order with the five required rebuilds, followed by the TypeScript checks. Require zero exit status for the unmodified compiler input before updating the experiment and the C++17 gap. Continue in experiment order to the next unsupported feature or the end of the corpus.

Both x64 builds succeeded with no warnings or errors. Debug `BuiltInTest_Cpp` discovered the fixture and exited 3 on it. Release `Experiment_Cpp` exited 1 on the original 108,664-line `VlppGlrParserCompiler.i` (SHA-256 `6B5800BDA24DDBDA6B9CE907942F71CF23FB524DC5C4007A9025FAECB9ACDFDD`). Both reported `Type "cpp_parser::CppGenericArguments" is not configured to allow ambiguity.` The original nested declaration is present on line 106500.

# PROPOSALS

- No.1 Preserve each complete template argument list [CONFIRMED]

## No.1 Preserve each complete template argument list

In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt`, `_GenericArguments` recognizes an opening angle bracket, a comma-separated sequence and a closing angle bracket. In the expression branch of the local statement the last `>` compares against `x`. The preceding two closers allow either a comparison of `B` with `C` or one of `D` with `E`. Both paths finish the list at the same token. Only one of them assigns the comma to the outer name. Storing alternative values in a single slot cannot preserve the two arities.

Enable ambiguity at the existing shared list type. The AST compiler in `<VlppParser2 repo>/Source/ParserGen/CompileAst.cpp` creates a concrete subtype for the properties and a sibling for the candidates when a class with fields has `@ambiguous`. This matches the treatment of `VarParanthesisInit` in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt`. Both owners can retain their current field type. Lookup can select a reading later. The token transitions, expression priorities and `allow_GT` are independent of this choice and should have the same recognition cost on existing inputs.

### CODE CHANGE

- Add `@ambiguous` to the public sealed `GenericArguments` in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt`. Regenerate through `BuiltInTest_Compiler`. Leave the two owner fields and the grammar intact.
- In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp`, use `RequireArgumentList` in `TestCppHelper.h` to borrow the concrete subtype's elements. Convert the previous direct accesses in `TestAmbiguity.cpp`, `TestDecls.cpp`, `TestTypeExpr.cpp` and `TestTraced.cpp`. Require both list shapes, source ranges and statement alternatives in the new traced tests. Check the fixture against the unchanged experiment spelling.
- Review of the local JSON showed three expression statements. Merely finding one can miss a regression if the comparison against `x` disappears but the shift survives. In `TestTraced.cpp`, find the greater-than comparison, check its operands and require the two complete lists on its left. Check that both declarations still name `x`. In `TestDecls.cpp`, require exactly one list element for `T[N]` before checking its two candidates.
- Updated the lookup-dependent choices and rule summary in `<VlppParser2 repo>/doc/cpp/SyntaxDesign.md`. Removed the resolved section and index entry in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. Recorded the new root-qualified examples under Complete Friend Type Forms. Preserved the previous progress entry and added the next failure in `<VlppParser2 repo>/.github/Jobs/job.experiment-cpp.prompt.md`.

### CONFIRMED

Release x64 `Experiment_Cpp` returned 0 on the original `VlppGlrParserCompiler.i`. The SHA-256 matched the failing input. Regenerating all 25 experiment files had left every hash unchanged.

#### List and statement boundaries

The generated files under `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Generated` reflect the intended contract. Both fields in `CppAst.h` still point to `CppGenericArguments`. The assembler builds `CppGenericArgumentsCommon` with its elements and can wrap competing lists in `CppGenericArgumentsToResolve`. The copy, traversal and JSON visitors dispatch on both concrete classes. The generated TypeScript union distinguishes them by `$ast`.

In the Debug x64 experiment on the new fixture, a breakpoint on the list resolver in `Cpp_Assembler.cpp` fired three times. Each time the two concrete candidates contained one and two arguments over the same range. The namespace control required no list resolution.

| Fixture line | Spelling | Columns, one-based and inclusive |
| --- | --- | --- |
| 3 | Local declaration, expression branch | 13–23 |
| 4 | Return expression | 20–30 |
| 8 | Original `Array` example | 10–45 |

In the expression trace, the two lists for `A` end at token 10. One owns the comparison `B<C` and the name `D<E>`. The other owns only `B`, whose two arguments are `C` and the comparison `D<E`. The enclosing expression also admits a comparison starting at `A`. The instruction stream resolves the list before this outer choice. Each parenthesized control has just the intended list.

The local file trace resolves the competing lists at token 15. Token 16 can compare the resulting name with `x`. At the semicolon, token 18, the statement wrapper contains one declaration and three expression statements. The declaration matches the namespace control, including the single outer argument and both arguments of `B`. In the separate `T[N]` test the sole argument still carries its array-type and indexing candidates. All five new traces passed their JSON round trips.

#### Recognition cost

`MeasureRecognition` in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp` samples both allocation pools after recognition and before replay. The retained counts below are distinct trace and return-stack IDs in the complete first-phase logs under `<VlppParser2 repo>/Test/ParserLog/BuiltIn-Cpp`.

| Case | Peak paths | Allocated traces | Retained traces | Allocated stacks | Retained stacks |
| --- | ---: | ---: | ---: | ---: | ---: |
| `Expr_NestedArgsOuter` | 90 | 427 | 89 | 286 | 73 |
| `Expr_NestedArgsInner` | 180 | 605 | 89 | 454 | 73 |
| `Expr_NestedArgsChoice` | 133 | 498 | 183 | 330 | 130 |
| `File_NestedArgsGlobal` | 68 | 222 | 58 | 201 | 40 |
| `File_NestedArgsLocal` | 266 | 1283 | 474 | 887 | 312 |

The ambiguous expression falls between the controls on all three recognition measures, even though it retains more live branches. The block adds 198 peak paths, 1061 traces and 686 return stacks compared with the namespace input. It includes a function body and allows expression statements, so this difference includes recognition of those extra tokens and competing parses. Its peak of 266 matches the existing local and call cases.

Scanned every trace header in each of the 191 existing first-phase logs against `9a9e143b`. Every maximum stayed the same. The maxima sum to 33,854 in each version.

| Case | Original maximum | Updated maximum |
| --- | ---: | ---: |
| `File_NestedDeclNamespace` | 284 | 284 |
| `File_NestedDeclShallow` | 692 | 692 |
| `File_NestedDeclLocal` | 1251 | 1251 |
| `File_NestedDeclCall` | 2248 | 2248 |
| `File_ArgumentLocal` | 973 | 973 |

Of the 190 previous JSON trees and 190 instruction listings, 61 of each changed. The same 61 first-phase logs and 33 logs in each later phase changed. Replacing `GenericArgumentsCommon` with the original `GenericArguments` spelling and restoring the six spaces of column padding in the trace diagrams reproduced all the old files after line-ending normalization. The retained trace and return-stack counts also matched for every existing input.

#### Verification

All twelve Debug x64 projects passed in order, with a solution rebuild after each of the five generators. The 3,163 cases ran without skipped files or memory leak reports.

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
| `BuiltInTest_Cpp` | 1189/1189 |

After strengthening the assertions, rebuilt and reran `BuiltInTest_Cpp` in Debug and Release x64. Both builds reported zero warnings and errors. Both runs passed all 1,189 cases and matched the first run's SHA-256 hashes for all 704 outputs, including 195 JSON trees, 195 instruction listings and 196, 59 and 59 trace logs across the three phases.

In `<VlppParser2 repo>/Test/TypeScript`, `prepare.ps1` and `npm run build` passed. The package checks JSON, XML and Workflow. A separate strict TypeScript check in memory assigned all 195 C++ JSON trees to the corresponding generated types with zero diagnostics.

#### Next experiment result

The three Workflow files passed in Release x64. The next input, `GacUI.i`, stopped on the semicolon at line 104263, column 55. Removing only the global qualifier after `friend class` in 300 declarations exposed the same gap after `friend struct` on line 122527, column 176. Removing those 486 qualifiers as well let the 348,107-line file parse. The two relative declarations in the updated C++17 friend example succeeded together, and each root-qualified form reproduced the error independently.

Restored the original file (SHA-256 `DC65357DE86FAFE027DABA760D62CC1497F08E228AA5BA0BEE602AE128AA2DDC`) and confirmed the original error again. Left the file unchecked and stopped at this first failed input. No friend grammar changed.
