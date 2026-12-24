# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

# Fixing Recognized Unsupported Syntax

## Coroutines

Fix the [first failure in `Vlpp.i`](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-vlppi) and cover [C++20 coroutine cases 1–7](doc/cpp/Cases_20.md#coroutines) and [Missing Standard Keywords, case 3](doc/cpp/Cases_Tokenizer.md#missing-standard-keywords). Release x64 stops at `->` on line 36003, column 19. Removing `co_yield` at each stop moves the error to line 39763 and then 39782. The parser already accepts the other 16 yields and six bare coroutine returns as ordinary syntax. Check the trees as well as the exit code.

### Recognize the keywords at their grammar positions

All patch paths are relative to `<VlppParser2 repo>/` at `2a2bc184`.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -68,4 +68,5 @@
 STAT_ASM                :__asm
 STAT_RETURN             :return
+STAT_CO_RETURN          :co_return
 STAT_BREAK              :break
 STAT_CONTINUE           :continue
@@ -87,4 +88,6 @@
 STAT___IF_EXISTS        :__if_exists
 STAT___IF_NOT_EXISTS    :__if_not_exists
+EXPR_CO_AWAIT           :co_await
+EXPR_CO_YIELD           :co_yield
 EXPR_TRUE               :true
 EXPR_FALSE              :false
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -19,4 +19,5 @@ _WordToken
       | DECL_USING:first | DECL_FRIEND:first | DECL_EXTERN:first | DECL_TEMPLATE:first
       | STAT_ASM:first | STAT_RETURN:first | STAT_BREAK:first | STAT_CONTINUE:first | STAT_GOTO:first
+      | STAT_CO_RETURN:first | EXPR_CO_AWAIT:first | EXPR_CO_YIELD:first
       | STAT_IF:first | STAT_ELSE:first | STAT_WHILE:first | STAT_DO:first | STAT_FOR:first
       | STAT_SWITCH:first | STAT_CASE:first | STAT_DEFAULT:first | STAT_TRY:first | STAT_CATCH:first
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
@@ -73,3 +73,4 @@ @public enum Operators
     LeftShiftAssign,
     RightShiftAssign,
+    CoAwait,
 }
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
@@ -40,6 +40,7 @@
 @public _OperatorName
   ::= "new"    +[_OperatorIdentifierNewArray]    as OperatorIdentifier {op ?= New}
   ::= "delete" +[_OperatorIdentifierDeleteArray] as OperatorIdentifier {op ?= Delete}
   ::= '""' _NameToken       as NameIdentifier {kind = UserDefinedLiteral}
+  ::= "co_await"         as OperatorIdentifier {op = CoAwait}
   ::= ","                as OperatorIdentifier {op = Comma}
   ::= "(" ")"            as OperatorIdentifier {op = Parantheses}
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
@@ -266,3 +266,8 @@ after ThrowExpr
+class YieldExpr : ExprOnly
+{
+    var argument : TypeOrExpr;
+}
+
 class VariadicExpr : ExprOnly
 {
     var operand : TypeOrExpr;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
@@ -52,3 +52,8 @@ after ReturnStat
+class CoReturnStat : Statement
+{
+    var expr : TypeOrExpr;
+}
+
 class LabelStat : Statement
 {
     var label : token;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -199,4 +199,5 @@ _AllPrefixUnaryExpr_NoCStyleCast
   ::= "&" _PrefixUnaryExpr:operand as PrefixUnaryExpr {op = BitwiseAnd}
   ::= "*" _PrefixUnaryExpr:operand as PrefixUnaryExpr {op = Mul}
+  ::= "co_await" _PrefixUnaryExpr:operand as PrefixUnaryExpr {op = CoAwait}
   ::= !_NewExpr
   ::= !_DeleteExpr
@@ -299,5 +300,6 @@
 _AssignmentExpr
   ::= !_BExpr11
   ::= !_ThrowExpr
+  ::= "co_yield" _BExpr_NoComma:argument as YieldExpr
   ::= _BExpr11:condition "?" _Expr:trueBranch ":" _BExpr_NoComma:falseBranch as IfExpr
   ::= _BExpr11:left "=" _BExpr_NoComma:right as BinaryExpr {op = Assign}
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
@@ -73,4 +73,5 @@ _OtherStats
   ::= "continue" ";" as ContinueStat
   ::= "return" [_Expr:expr] ";" as ReturnStat
+  ::= "co_return" [_Expr:expr] ";" as CoReturnStat
   ::= (ID:label | DECL_FINAL:label | OVERRIDE:label | DECL_ABSTRACT:label) ":" _Stat:stat as LabelStat
   ::= "goto" (ID:label | DECL_FINAL:label | OVERRIDE:label | DECL_ABSTRACT:label) ";" as GotoStat
```

The proposed [lexer](Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt) rules give the three keywords distinct tokens. Keep them out of [`_NameToken`](Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt). An identifier alternative would let `co_yield *item;` compete with a declaration or multiplication and `co_return;` with an expression statement. [`_WordToken`](Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt) still needs all three for balanced payloads such as attributes and pragmas.

- **Await** uses the existing [`PrefixUnaryExpr`](Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt) with `op = CoAwait`. Its required operand includes casts and postfix calls. In `co_await task.ready() + 1`, the addition remains outside the await. The same enum value on [`OperatorIdentifier`](Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt) distinguishes `operator co_await` from a conversion function.
- **Yield** takes [`_BExpr_NoComma`](Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt), which already admits an assignment or a braced list and inherits `allow_GT`. In `co_yield x = y, z`, the assignment belongs to the yield and the comma belongs to the enclosing expression. The existing [`_ExprStat`](Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt) owns the semicolon.
- **Coroutine return** takes the same optional [`_Expr`](Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt) as ordinary return and owns its semicolon. An absent operand leaves [`CoReturnStat.expr`](Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt) null. A braced operand on either return or yield retains its `BraceExpr` child. A separate brace alternative would parse it twice.

### Cover the documented spellings and the failing input

The [expression](Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp) and [statement](Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp) suites read one input per line. The [declaration suite](Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp) reads the new fixture as a complete file. Its first declaration covers the overloaded operator, the second reproduces the tokenizer example, and the third keeps the three failing calls and the previously accepted forms together.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Exprs.txt b/Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Exprs.txt
--- a/Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Exprs.txt
+++ b/Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Exprs.txt
@@ -78,2 +78,6 @@
+co_await task
+co_await (int)x
+object.operator co_await()
+
 ++a
 --a
@@ -160,2 +164,7 @@
+co_yield value
+co_yield {first, second}
+co_yield (first, second)
+co_yield ready ? first : second
+
 throw
 throw a
diff --git a/Test/Source/BuiltIn-Cpp/Input/Statements_SingleLevel.txt b/Test/Source/BuiltIn-Cpp/Input/Statements_SingleLevel.txt
--- a/Test/Source/BuiltIn-Cpp/Input/Statements_SingleLevel.txt
+++ b/Test/Source/BuiltIn-Cpp/Input/Statements_SingleLevel.txt
@@ -4,4 +4,10 @@
 return;
 return 0;
+co_return;
+co_return value;
+co_return {first, second};
+co_return first, second;
+if (done) co_return;
+co_yield *item;
 X:;
 X:0;
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/Coroutines.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/Coroutines.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/Coroutines.txt
@@ -0,0 +1,22 @@
+struct Awaitable
+{
+    int operator co_await();
+};
+
+task coroutine()
+{
+    co_await ready;
+    co_yield 42;
+    co_return;
+}
+
+[[probe(co_await, co_yield, co_return)]]
+task replay()
+{
+    co_yield state->values.Get(index++)->Value();
+    co_yield view.array->Get(j);
+    co_yield snapshot->Get(i - 1);
+    if (!item) co_return;
+    co_yield *item;
+    co_yield Pair<T, U>(*x, *y);
+}
```

### Check token kinds, node types and source ranges

Extend the [keyword table](Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp) so both the spelling and the token kind are checked. Longer identifiers must still lex as one `ID`. Use the existing `FunctionPart` helper to inspect the function reading of the operator declaration. The empty parentheses can also admit a variable initializer. Require concrete statement nodes for the unambiguous coroutine forms.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
@@ -117,3 +117,6 @@ end of CPP_KEYWORD_TOKENS(F)
+	F(STAT_CO_RETURN,			co_return)				\
+	F(EXPR_CO_AWAIT,			co_await)				\
+	F(EXPR_CO_YIELD,			co_yield)				\

 vint CheckTokens(List<RegexToken>& tokens)
 {
@@ -412,1 +415,4 @@ after CPP_KEYWORD_TOKENS(CHECK_KEYWORD)
+		check(CppTokens::ID, L"co_await_ready");
+		check(CppTokens::ID, L"co_yield_value");
+		check(CppTokens::ID, L"co_return_code");
 #undef CHECK_KEYWORD
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -155,1 +155,44 @@ before TEST_DECL_PARSER(L"Members_Decls", L"Comparison.txt")
+
+	TEST_DECL_PARSER(L"Decls", L"Coroutines.txt")
+	{
+		auto file = parser.Parse_File(lines);
+		TEST_ASSERT(file->decls.Count() == 3);
+		auto body = RequireCppNode<CppClassDeclaration>(file->decls[0])->body;
+		auto member = RequireCppNode<CppVariablesDeclaration>(body->memberParts[0]->decls[0]);
+		auto decl = AssertPrefix(FunctionPart(member)->declarator, {});
+		auto id = RequireCppNode<CppOperatorIdentifier>(decl->id);
+		TEST_ASSERT(id->op == CppOperators::CoAwait);
+		AssertSource(lines, id, L"operator co_await");
+
+		auto block = [&](vint index)
+		{
+			auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[index]));
+			return RequireCppNode<CppVarStatInit>(part->init)->stat;
+		};
+		auto simple = block(1);
+		TEST_ASSERT(simple->statements.Count() == 3);
+		auto wait = RequireCppNode<CppPrefixUnaryExpr>(RequireCppNode<CppExprStat>(simple->statements[0])->expr);
+		TEST_ASSERT(wait->op == CppOperators::CoAwait);
+		AssertSource(lines, wait->operand, L"ready");
+		auto number = RequireCppNode<CppYieldExpr>(RequireCppNode<CppExprStat>(simple->statements[1])->expr);
+		AssertSource(lines, number->argument, L"42");
+		TEST_ASSERT(!RequireCppNode<CppCoReturnStat>(simple->statements[2])->expr);
+
+		auto replay = block(2);
+		TEST_ASSERT(replay->statements.Count() == 6);
+		const wchar_t* calls[] = { L"state->values.Get(index++)->Value()", L"view.array->Get(j)", L"snapshot->Get(i - 1)" };
+		for (vint i = 0; i < 3; i++)
+		{
+			auto expr = RequireCppNode<CppExprStat>(replay->statements[i])->expr;
+			auto call = RequireCppNode<CppCallExpr>(RequireCppNode<CppYieldExpr>(expr)->argument);
+			AssertSource(lines, call, calls[i]);
+			TEST_ASSERT(RequireCppNode<CppBinaryExpr>(call->operand)->op == CppOperators::Pointer);
+		}
+		auto branch = RequireCppNode<CppIfElseStat>(replay->statements[3]);
+		TEST_ASSERT(!RequireCppNode<CppCoReturnStat>(branch->trueStat)->expr);
+		auto item = RequireCppNode<CppExprStat>(replay->statements[4])->expr;
+		auto ptr = RequireCppNode<CppPrefixUnaryExpr>(RequireCppNode<CppYieldExpr>(item)->argument);
+		TEST_ASSERT(ptr->op == CppOperators::Mul);
+		AssertSource(lines, ptr, L"*item");
+	});

diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp
@@ -33,1 +33,23 @@ before TEST_CASE(L"Block semicolons are statements")
+
+	TEST_CASE(L"Coroutine operands and statement terminators")
+	{
+		auto& parser = GetCppParser();
+		auto ret = [&](const WString& input)
+		{
+			auto node = RequireCppNode<CppCoReturnStat>(parser.Parse_Stat(input));
+			AssertSource(input, node, input);
+			return node->expr;
+		};
+		TEST_ASSERT(!ret(L"co_return;"));
+		AssertName(ret(L"co_return value;"), CppQualifiedNameKinds::Context, { L"value" });
+		auto pair = RequireCppNode<CppBraceExprCommon>(ret(L"co_return {first, second};"));
+		TEST_ASSERT(pair->arguments.Count() == 2);
+		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(ret(L"co_return first, second;"))->op == CppOperators::Comma);
+		RequireCppNode<CppReturnStat>(parser.Parse_Stat(L"return value;"));
+		for (auto input : { L"co_yield;", L"co_await;", L"co_return value" })
+		{
+			CheckRecognition(parser, false, [&]() { return parser.Parse_Stat(input); });
+		}
+		CheckRecognition(parser, false, [&]() { return parser.Parse_Expr(L"co_return value"); });
+	});

```

### Trace precedence and competing parses

Use [`traceFile` and `traceExpr`](Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp) to measure recognition before replay and round-trip each tree through JSON. The call and cast in `co_await (T)(a)` cover the same operand. Only that operand needs alternatives.

Line 39799 of `Vlpp.i` has a wider choice. One reading yields a call to `Pair<T, U>`. In the other, `co_yield Pair < T` ends at the comma and `U > (*x, *y)` is the right operand of the comma operator. Keep both complete expressions. In the control with braces, a bare list cannot be the right operand of `>`.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -934,1 +934,56 @@ before TEST_CASE(L"Commas in brace lists")
+
+	TEST_CASE(L"Coroutine operand boundaries")
+	{
+		traceFile(L"YieldMemberControl", L"task f() { return state->values.Get(index++)->Value(); }");
+		traceFile(L"YieldMember", L"task f() { co_yield state->values.Get(index++)->Value(); }");
+		traceFile(L"CoReturnControl", L"task f() { return {first, second}; }");
+		traceFile(L"CoReturnList", L"task f() { co_return {first, second}; }");
+		traceFile(L"AwaitOperator", L"struct Awaitable { int operator co_await(); };");
+
+		WString code = L"co_yield x = co_await task.ready() + 1, tail";
+		auto comma = RequireCppNode<CppBinaryExpr>(traceExpr(L"YieldAssign", code));
+		TEST_ASSERT(comma->op == CppOperators::Comma);
+		AssertSource(code, comma->right, L"tail");
+		auto yield = RequireCppNode<CppYieldExpr>(comma->left);
+		AssertSource(code, yield, L"co_yield x = co_await task.ready() + 1");
+		auto assign = RequireCppNode<CppBinaryExpr>(yield->argument);
+		TEST_ASSERT(assign->op == CppOperators::Assign);
+		auto sum = RequireCppNode<CppBinaryExpr>(assign->right);
+		TEST_ASSERT(sum->op == CppOperators::Plus);
+		auto wait = RequireCppNode<CppPrefixUnaryExpr>(sum->left);
+		TEST_ASSERT(wait->op == CppOperators::CoAwait);
+		AssertSource(code, RequireCppNode<CppCallExpr>(wait->operand), L"task.ready()");
+
+		auto list = RequireCppNode<CppYieldExpr>(traceExpr(L"YieldList", L"co_yield {first, second}"));
+		TEST_ASSERT(RequireCppNode<CppBraceExprCommon>(list->argument)->arguments.Count() == 2);
+		auto prefix = RequireCppNode<CppPrefixUnaryExpr>(traceExpr(L"AwaitCallOrCast", L"co_await (T)(a)"));
+		TEST_ASSERT(prefix->op == CppOperators::CoAwait);
+		auto choice = RequireCppNode<CppTypeOrExprToResolve>(prefix->operand);
+		TEST_ASSERT(choice->candidates.Count() == 2);
+		AssertAmbiguousBranches<CppCallExpr, CppCastExpr>::AssertCandidates(choice->candidates);
+		for (auto candidate : choice->candidates) AssertSource(L"co_await (T)(a)", candidate, L"(T)(a)");
+	});
+
+	TEST_CASE(L"Preserve both readings of the comma in a yielded template call")
+	{
+		auto control = RequireCppNode<CppYieldExpr>(traceExpr(L"YieldPairBraces", L"co_yield Pair<T, U>{*x, *y}"));
+		TEST_ASSERT(RequireCppNode<CppCallExpr>(control->argument)->kind == CppCallKinds::Brace);
+		WString code = L"co_yield Pair<T, U>(*x, *y)";
+		auto choice = RequireCppNode<CppTypeOrExprToResolve>(traceExpr(L"YieldPair", code));
+		TEST_ASSERT(choice->candidates.Count() == 2);
+		AssertAmbiguousBranches<CppYieldExpr, CppBinaryExpr>::AssertCandidates(choice->candidates);
+		for (auto candidate : choice->candidates) AssertSource(code, candidate, code);
+		auto yield = From(choice->candidates).FindType<CppYieldExpr>().First();
+		auto call = RequireCppNode<CppCallExpr>(yield->argument);
+		TEST_ASSERT(call->arguments.Count() == 2);
+		auto name = AssertName(call->operand, CppQualifiedNameKinds::Context, { L"Pair" });
+		TEST_ASSERT(RequireArgumentList(name->arguments).Count() == 2);
+		auto comma = From(choice->candidates).FindType<CppBinaryExpr>().First();
+		TEST_ASSERT(comma->op == CppOperators::Comma);
+		auto less = RequireCppNode<CppBinaryExpr>(RequireCppNode<CppYieldExpr>(comma->left)->argument);
+		TEST_ASSERT(less->op == CppOperators::LT);
+		AssertSource(code, less, L"Pair<T");
+		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(comma->right)->op == CppOperators::GT);
+		AssertSource(code, comma->right, L"U>(*x, *y)");
+	});

```

### Verify the change

1. Concatenate the four diff blocks with LF line endings, preserving blank context lines. Check against the original index with `git apply --cached --check --whitespace=error -`. Save the original `Vlpp.i`, reproduce the Release x64 failure and capture the trace baselines before regenerating.
2. Follow the [verification order and rebuild points](Project.md#projects-for-verification). Apply the grammar and input diffs first. Add the C++ test diffs after `BuiltInTest_Compiler` regenerates the parser and before the next rebuild, so the new node and token names exist. Finish the suite and the TypeScript build. [The preparation script](Test/TypeScript/prepare.ps1) covers JSON, XML and Workflow. Separately type-check the new file and expression trace outputs against `File` and `TypeOrExpr` in [the regenerated C++ schema](Test/Source/BuiltIn-Cpp/Generated/CppAst_Json.d.ts).
3. Compare `File_YieldMemberControl` with `File_YieldMember` and `File_CoReturnControl` with `File_CoReturnList`. Inspect peak live paths, allocated traces and return stacks from [`MeasureRecognition`](Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp). Check the [trace logs](Test/ParserLog/BuiltIn-Cpp), instructions and JSON for the two comma readings and the local call/cast choice. Scan all trace headers in each unchanged `Trace-1` log. Baseline maximum IDs include 51 for `Expr_LeftAssign`, 78 for `Expr_PointComma`, 97 for `Expr_SizeofMember`, 136 for `TypeOrExpr_CallOrCast` and 410 for `File_QualifiedElement`. Investigate substantial jumps even when the tree is unchanged.
4. Rerun the [experiment](.github/Jobs/job.experiment-cpp.prompt.md#pick-the-first-file) with progress preserved. Require exit code 0 on the original 44,398 lines of `Vlpp.i` in Release x64. Check its SHA-256 against `1336EA5D3608EE9C32FFEF78DADFE3ACFE4C5BCCB65E107D85895DAB55072618` before and after parsing. If preprocessing changes the input, verify the recorded version and the fresh one separately. Continue through the checklist until the next failure or the end.
5. After verification, document the operator, precedence and statement rules in [Syntax Design](doc/cpp/SyntaxDesign.md#operator-precedence) and redirect the experiment links there. Remove the coroutine section and index entry from [the C++20 gaps](doc/cpp/Cases_20.md), update its introduction and [the C++ index](doc/cpp/Index.md), and remove only the three coroutine spellings, case 3 and its index and implementation notes from [Missing Standard Keywords](doc/cpp/Cases_Tokenizer.md#missing-standard-keywords). Preserve the unrelated gaps and the historical keyword table.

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

Reproduce the first member access failure on the recorded Release x64 input. Compare the unchanged trace headers and matched controls before and after regeneration. Check the coroutine AST shapes, ranges, ambiguity and JSON round trips. Run the ordered C++ projects, both TypeScript checks and the experiment checklist through the next failure. Require the recorded hash on both sides of a successful 44,398-line parse.

The four concatenated diffs passed `git apply --cached --check --whitespace=error -` on the original index. The unmodified Release x64 solution built cleanly. `Experiment_Cpp` returned 1 at `->` on line 36003, column 19. Removing only that yield keyword in a copy exposed `.` at 39763, column 19, then `->` at 39782, column 21 after the next removal. Omitting the third yield keyword let the same file parse with exit 0. The 16 remaining yields and six bare returns still used ordinary identifiers. The original and the restored copy matched the requested SHA-256.

The original `BuiltInTest_Cpp` passed 1,201 tests. I captured 210 recognition measurements and all 19,630 headers from the 203 first-phase trace logs. The header sequences matched the checked-in versions, including the five specified maxima.

# PROPOSALS

- No.1 Recognize the three coroutine keywords at their existing precedence and statement positions [CONFIRMED]

## No.1 Recognize the three coroutine keywords at their existing precedence and statement positions

The current identifier path can consume `co_yield state` as a declaration prefix, which leaves no valid continuation at `->`. A dereference such as `co_yield *item;` can look like a declaration or multiplication. A bare `co_return;` looks like an expression statement. Reserving these words rules out those paths while retaining the spellings inside balanced token payloads.

Let the shared prefix rule consume the operand of `co_await` and use the same operator value in an operator name. Give `co_yield` a required comma-free operand at assignment precedence, and let `co_return` own its optional full expression and semicolon. Both operand rules already admit braces. Test that the call and cast in the await share one operand range, and that the two possible comma owners in the yielded template call produce complete alternative expressions.

### CODE CHANGE

The [lexer](../../Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt) reserves the three keywords. The balanced word rule still accepts them inside attributes. The [name rules](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt) and [expression rules](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt) share `Operators::CoAwait`. The assignment ladder builds `YieldExpr` with one required `_BExpr_NoComma` argument, preserving the caller's `allow_GT`. The [statement rules](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt) build `CoReturnStat` with an optional full expression.

The [coroutine fixture](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/Coroutines.txt) exercises the operator, token payload, previously misclassified statements and the failing calls. The tests check token boundaries, missing operands and terminators, source ranges, both alternatives in the final statement and ten traced JSON round trips. [Recognition probes](../../Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp) compare the same member call after `return`, `throw` and `co_yield`, with and without an initial empty statement.

The initial regeneration succeeded, but MSVC rejected the generated C++ reader with C1061 at line 5337 in both C++ consumers. The generated `ValidateFields` grew from 119 to 121 nested class branches. [The JSON generator](../../Source/Ast/AstCppGen_JsonVisitor.cpp) now emits independent type checks. After duplicate detection a known name continues the field loop. All other names reach the unknown-field exception. The [Calculator regression](../../Test/UnitTest/ParserTest_LexerAndParser_Generated/TestSyntax.cpp) rejects a valid `NumExpr.value` followed by `name`, a field of `Ref`.

### CONFIRMED

The Release x64 solution built with zero warnings and errors at all rebuild points. All 3,230 cases in 12 projects passed, including 1,222 BuiltIn-Cpp cases and 430 external AST baseline comparisons. The 36 regenerated readers retained the original 434 concrete classes and 877 field entries. The two new classes each add one field. The strict TypeScript build checked 114 JSON, 14 XML and 870 Workflow inputs. A separate strict check assigned the five new file trees to `File` and the five expression trees to `TypeOrExpr` in [the C++ schema](../../Test/Source/BuiltIn-Cpp/Generated/CppAst_Json.d.ts).

In the [trace logs](../../Test/ParserLog/BuiltIn-Cpp), the await resolves the call and cast on `(T)(a)` before creating the enclosing prefix node. The yielded template call starts the choice before the keyword. One branch yields the whole call and the other joins a yield of `Pair<T` to `U>(*x, *y)` with the comma operator. The braced control creates a single call. JSON preserved the same choices.

| File input | Peak live paths | Allocated traces | Return stacks |
| --- | ---: | ---: | ---: |
| `File_YieldMemberControl` | 21 | 144 | 101 |
| `File_YieldMember` | 47 | 242 | 172 |
| `File_CoReturnControl` | 25 | 112 | 88 |
| `File_CoReturnList` | 25 | 112 | 88 |

The [declarator grammar](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt) can start either a block or a braced initializer at `task f() {`. A yield or throw can start an initializer element. A return cannot. Adding an empty statement first ruled out the initializer and reduced the yield to 23 peak paths, 151 traces and 106 stacks, close to 21, 148 and 104 for return. Throw fell from 42, 234 and 163 to 21, 144 and 99. From 8 to 16 repetitions each additional yield cost 99 traces and 71 stacks, compared with 96 and 69 for return. The peaks stayed fixed. The first-statement cost does not compound, so the shared expression rule stays in place.

All 210 previous recognition measurements and all 19,630 header IDs across 203 existing first-phase logs matched. The five requested maxima remained 51, 78, 97, 136 and 410. Existing JSON trees were unchanged. The only changes to existing instruction logs were three extra `BalancedToken::first` slots per affected word. Repeating the suite produced byte-identical results across the 680 generated files and 761 BuiltIn-Cpp log files checked.

The original and freshly preprocessed `Vlpp.i` each contained 44,398 lines and matched the recorded SHA-256 before and after a successful Release x64 parse. CDB counted six coroutine returns and 21 yield nodes. Inspecting the yield ranges confirmed all 19 source sites. Lines 39799 and 39845 each had a full call and a shorter yield ending before the template comma.

All 26 [experiment inputs](../Jobs/job.experiment-cpp.prompt.md#files-for-experimentation) passed in checklist order with identical hashes before and after each parse. The combined `FullOrg.i` contained 1,339,650 lines and returned 0. No further syntax gap or generator crash surfaced. The [syntax guide](../../doc/cpp/SyntaxDesign.md#coroutines) now documents the operator, expression and statement rules. The gap lists retain the other cases and the historical keyword table.
