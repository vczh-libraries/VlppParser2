# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

# Fixing Recognized Unsupported Syntax

The [VlppOS.i experiment](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-vlpposi) found ten syntax gaps, five failures during execution ordering and two AST assembly failures. The unmodified Release x64 parser first stops at `final` on line 48783. Acceptance requires parsing the original 193,945 lines with no edits.

Treat these changes as one proposal. Paths in the diffs are relative to `<VlppParser2 repo>/`. Later hunks use the text produced by earlier hunks. Concatenate the `diff` blocks in order with LF line endings and use `git apply --cached --check --unidiff-zero -` to check them against the index without changing it. The patches cover grammar, AST definitions and tests. The execution-order changes also need the algorithms and checks described under [nested arguments](#nested-template-ids-in-initializer-lists-and-calls), [parameter defaults](#consecutive-defaulted-non-type-template-parameters) and [local declarations](#local-declarations-with-nested-template-ids).

Before changing recognition, save the failing examples and their successful controls. Capture the surviving branch and merge structure with the current grammar. Fix and test the independent replay defects against that structure so a smaller grammar cannot hide them. The five late failures occur after recognition succeeds. Measure both stages separately.

[TestDecls.cpp](Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp) discovers the proposed declaration files automatically. Each item adds focused traces in [TestTraced.cpp](Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp). Compare peak concurrent paths, allocated traces and return stacks from `MeasureRecognition` with the matching control and existing tests. Inspect the final candidates, replay instructions, source ranges and JSON round trips as well. A small result tree can hide substantial failed speculation.

## Qualified Class Heads and Class Final

[Cases](doc/cpp/Cases_17.md#qualified-class-heads-and-class-final) combine the class specifier from line 48783 with the qualified head from line 163351. Start with the common name representation.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
@@ -46,2 +46,2 @@ ClassDeclaration
-    var name : token;
-    var arguments : GenericArguments;
+    var name : QualifiedName;
+    var finalKeyword : token;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
@@ -49 +49 @@ _ClassDecl
-  ::= _ClassHead [ID:name [_GenericArguments:arguments] ["abstract":abstractKeyword]]
+  ::= _ClassHead [_QualifiedTypeName:name ["abstract":abstractKeyword] ["final":finalKeyword]]
@@ -54 +54 @@ _ClassForwardDecl
-  ::= _ClassHead ID:name [_GenericArguments:arguments] as ClassDeclaration
+  ::= _ClassHead _QualifiedTypeName:name as ClassDeclaration
```

The last name component now owns its template arguments. Its `parent` chain keeps the qualifier. An anonymous definition has no name, and a forward declaration cannot consume a class specifier. The declaration kind, head attributes, extension keywords and body stay on `ClassDeclaration`.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -151 +151 @@
-				TEST_ASSERT(cls->name.value == (i <= 2 ? L"Box" : L"ObjectString"));
+				TEST_ASSERT(RequireCppNode<CppNameIdentifier>(cls->name->id)->name.value == (i <= 2 ? L"Box" : L"ObjectString"));
@@ -264 +264 @@
-		TEST_ASSERT(lockit->kind == CppClassKind::Class && lockit->name.value == L"_Lockit" && lockit->body);
+		TEST_ASSERT(lockit->kind == CppClassKind::Class && RequireCppNode<CppNameIdentifier>(lockit->name->id)->name.value == L"_Lockit" && lockit->body);
@@ -269 +269 @@
-		TEST_ASSERT(record->kind == CppClassKind::Struct && record->name.value == L"Record");
+		TEST_ASSERT(record->kind == CppClassKind::Struct && RequireCppNode<CppNameIdentifier>(record->name->id)->name.value == L"Record");
@@ -279 +279 @@
-		TEST_ASSERT(forward->kind == CppClassKind::Union && forward->name.value == L"U" && !forward->body);
+		TEST_ASSERT(forward->kind == CppClassKind::Union && RequireCppNode<CppNameIdentifier>(forward->name->id)->name.value == L"U" && !forward->body);
@@ -283 +283 @@
-		TEST_ASSERT(prefix->name.value == L"Prefix" && prefix->headKeywords.Count() == 0 && prefix->keywords.Count() == 1);
+		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(prefix->name->id)->name.value == L"Prefix" && prefix->headKeywords.Count() == 0 && prefix->keywords.Count() == 1);
@@ -288 +288 @@
-		TEST_ASSERT(context->name.value == L"Context" && context->body->firstVarPart);
+		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(context->name->id)->name.value == L"Context" && context->body->firstVarPart);
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -456 +456 @@
-		TEST_ASSERT(cls->name.value == L"_Lockit" && cls->headKeywords.Count() == 1);
+		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(cls->name->id)->name.value == L"_Lockit" && cls->headKeywords.Count() == 1);
@@ -725,0 +726,10 @@
+	});
+
+	TEST_CASE(L"Class head names and final")
+	{
+		traceFile(L"NestedClassHead", L"struct Outer::Inner {};");
+		auto file = traceFile(L"NestedClassFinal", L"struct Outer::Inner final {};");
+		auto cls = RequireCppNode<CppClassDeclaration>(file->decls[0]);
+		AssertName(cls->name, CppQualifiedNameKinds::Context, { L"Outer", L"Inner" });
+		TEST_ASSERT(cls->body && cls->finalKeyword.value == L"final");
+		traceFile(L"PartialClassFinal", L"template<class T> struct Box<T*> final {};");
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/QualifiedClassHeads.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/QualifiedClassHeads.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/QualifiedClassHeads.txt
@@ -0,0 +1,8 @@
+struct Outer { struct Inner; };
+struct Outer::Inner final {};
+struct Plain final { int data; };
+template<class T> struct Box;
+template<class T> struct Box<T*> final {};
+class PlainBase {};
+class SocketHttpClient { class Impl; };
+class SocketHttpClient::Impl : public PlainBase {};
```

Recheck the existing MSVC heads and explicit instantiations after migrating the name field. With the contextual names below, `struct S final {};` can also resemble a variable of elaborated type. Inspect the empty-body trace for that competing reading. Use the class definition when the complete class head ends with `final` before `{` or `:`. If the generated parser returns a `DeclarationToResolve` here, isolate the elaborated-type plus bare declarator route and exclude it only at that boundary. Apply the same check to `class Console abstract {};` in `MsvcDeclarations.txt`. Preserve the variable reading of `struct S final = {};` and the ordinary name in `struct final {};`.

## Defaulted Functions After a Trailing Requires-Clause

[Cases](doc/cpp/Cases_20.md#defaulted-functions-after-a-trailing-requires-clause) include a constrained default constructor. Lines 98188 and 118397–118405 also require the destructor and assignment forms. Use one tail after the ordinary parameter and qualifier sequence.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -110,0 +111,8 @@ _FunctionSuffixKeyword
+_FunctionSuffixKeyword
+  ::= "override":keyword as FunctionKeyword
+  ::= "final":keyword as FunctionKeyword
+  ::= "=" '0':keyword as FunctionKeyword
+  ::= "=" "delete":keyword as FunctionKeyword
+  ::= "=" "default":keyword as FunctionKeyword
+  ;
+
@@ -118,2 +125,0 @@ _FunctionKeyword
-  ::= "override":keyword as FunctionKeyword
-  ::= "final":keyword as FunctionKeyword
@@ -123,3 +129 @@ _FunctionKeyword
-  ::= "=" '0':keyword as FunctionKeyword
-  ::= "=" "delete":keyword as FunctionKeyword
-  ::= "=" "default":keyword as FunctionKeyword
+  ::= !_FunctionSuffixKeyword
@@ -127,0 +132,5 @@ _FunctionTail
+_FunctionTail
+  ::= "->" _Type:deferredType ["requires" _ConstraintExpr:constraint] {_FunctionSuffixKeyword:keywords} as partial DeclaratorFunctionPart
+  ::= "requires" _ConstraintExpr:constraint {_FunctionSuffixKeyword:keywords} as partial DeclaratorFunctionPart
+  ;
+
@@ -129 +138 @@ _DeclaratorFunctionPart
-  ::= _DeclaratorFunctionParameters {_FunctionKeyword:keywords} {_AttributeSpecifier:attributes} ["->" _Type:deferredType] ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
+  ::= _DeclaratorFunctionParameters {_FunctionKeyword:keywords} {_AttributeSpecifier:attributes} [_FunctionTail] as DeclaratorFunctionPart
@@ -134,2 +143,2 @@ _DeclaratorFunctionPartOptionalParameters
-  ::= _FunctionKeyword:keywords {_FunctionKeyword:keywords} {_AttributeSpecifier:attributes} ["->" _Type:deferredType] ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
-  ::= "->" _Type:deferredType ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
+  ::= _FunctionKeyword:keywords {_FunctionKeyword:keywords} {_AttributeSpecifier:attributes} [_FunctionTail] as DeclaratorFunctionPart
+  ::= _FunctionTail as DeclaratorFunctionPart
```

Only `->` or `requires` opens the new suffix position. This prevents two routes for plain `= default`. Keep the existing ordered keyword array and its source ranges. The earlier position remains available to the deliberately permissive anonymous-declarator and lambda fixtures. Test the [trailing-return cases](doc/cpp/Cases_17.md#function-suffixes-after-a-trailing-return-type) through the same path.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -737,0 +738,8 @@
+	TEST_CASE(L"Default and delete after the declarator")
+	{
+		traceFile(L"ConstraintOnly", L"struct S { S() requires C<T>; };");
+		traceFile(L"DefaultOnly", L"struct S { S() = default; };");
+		traceFile(L"ConstrainedDefault", L"struct S { S() requires C<T> = default; };");
+		traceFile(L"ReturnConstrainedDefault", L"auto operator=(T) -> S& requires C<T> = default;");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/ConstrainedDefault.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/ConstrainedDefault.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/ConstrainedDefault.txt
@@ -0,0 +1,15 @@
+template<class T> struct Wrapper
+{
+    Wrapper() requires (sizeof(T) > 1) = default;
+    Wrapper(const Wrapper&) requires Copyable<T> = default;
+    ~Wrapper() requires Destructible<T> = default;
+    Wrapper& operator=(const Wrapper&) requires A<T> && B<T> && C<T> = default;
+    auto operator=(Wrapper&&) -> Wrapper& requires Movable<T> = default;
+};
+struct Interface
+{
+    virtual auto first() -> int = 0;
+    virtual auto second() -> int override;
+    auto removed() -> int = delete;
+    auto operator=(const Interface&) -> Interface& = default;
+};
```

Check `constraint`, `deferredType` and the final keyword separately. The constraint must end before `=`. Preserve the comparison operator test that checks the range of `= default`. Check the pure-specifier against the existing variable-initializer alternative.

## Trailing Commas in Braced Initializer Lists

[Cases](doc/cpp/Cases_17.md#trailing-commas-in-braced-initializer-lists) exercise copy initialization, direct initialization and a temporary. Include the braced return on lines 106447–106450. Use one list for all three paths.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
@@ -143 +143 @@ BraceExpr
-class BraceExpr : ExprOnly
+@public @sealed @ambiguous class BraceExpr : ExprOnly
@@ -232,0 +233 @@ CallExpr
+    var braces : BraceExpr;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
@@ -21 +21 @@ VarBraceInit
-    var arguments : TypeOrExpr[];
+    var braces : BraceExpr;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -72,0 +73,4 @@ _BracedInitList
+@public _BracedInitList
+  ::= "{" [_Expr_Argument:arguments {"," _Expr_Argument:arguments} [","]] "}" as BraceExpr
+  ;
+
@@ -90 +94 @@ _PrimitiveExpr
-  ::= ?(allow_brace: "{" {_Expr_Argument:arguments ; ","} "}")            as BraceExpr
+  ::= ?(allow_brace: !_BracedInitList)
@@ -128 +132 @@ _PostfixUnaryExpr
-  ::= _TypeBeforeDeclarator:operand "{" {_Expr_Argument:arguments ; ","} "}" as CallExpr {kind = Brace}
+  ::= _TypeBeforeDeclarator:operand _BracedInitList:braces as CallExpr {kind = Brace}
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
@@ -14 +14 @@ _VarBraceInit
-  ::= "{" {_Expr_Argument:arguments ; ","} "}" as VarBraceInit
+  ::= _BracedInitList:braces as VarBraceInit
```

The comma lives inside the optional nonempty list. Empty braces still work. A braced construction or variable initializer references the list directly. The ambiguity-enabled list can represent two different partitions of its arguments, just as `VarParanthesisInit` already does. Ordinary call parentheses retain their existing `arguments`.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -745,0 +746,9 @@
+	TEST_CASE(L"Commas in brace lists")
+	{
+		traceExpr(L"PointPlain", L"Point{1, 2}");
+		auto call = RequireCppNode<CppCallExpr>(traceExpr(L"PointComma", L"Point{1, 2,}"));
+		auto list = RequireCppNode<CppBraceExprCommon>(call->braces);
+		TEST_ASSERT(list->arguments.Count() == 2);
+		AssertSource(L"Point{1, 2,}", list, L"{1, 2,}");
+	});
+
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
@@ -177 +177 @@
-		TEST_ASSERT(RequireCppNode<CppVarBraceInit>(global->init)->arguments.Count() == 2);
+		TEST_ASSERT(RequireCppNode<CppBraceExprCommon>(RequireCppNode<CppVarBraceInit>(global->init)->braces)->arguments.Count() == 2);
@@ -307 +307,9 @@
-			TEST_ASSERT(call->arguments.Count() == 1);
+			if (kind == CppCallKinds::Brace)
+			{
+				TEST_ASSERT(RequireCppNode<CppBraceExprCommon>(call->braces)->arguments.Count() == 1);
+				TEST_ASSERT(call->arguments.Count() == 0);
+			}
+			else
+			{
+				TEST_ASSERT(!call->braces && call->arguments.Count() == 1);
+			}
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/TrailingBraceCommas.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/TrailingBraceCommas.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/TrailingBraceCommas.txt
@@ -0,0 +1,7 @@
+int values[] = {1, 2, 3,};
+struct Point { int x; int y; };
+Point point{1, 2,};
+Point origin{};
+Point make() { return {1, 2,}; }
+Point* allocate() { return new Point{1, 2,}; }
+auto nested = Point{1, 2,};
```

Check that `{,}`, `{1,,}` and `f(1,)` still fail with `CheckRecognition` outside the trace handlers. Include the existing variadic-element, placement-new, placeholder and compound-requirement tests.

## Static Lambdas

[Cases](doc/cpp/Cases_23.md#static-lambdas) cover both parameter forms and the generic lambda. Line 110344 has the explicit parameter list.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -126,0 +127 @@ _FunctionKeyword
+  ::= "static":keyword as FunctionKeyword
```

Both lambda header paths already consume `_FunctionKeyword`. This also permits a misplaced `static` in unvalidated function suffixes. The compiler has already checked those inputs.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -754,0 +755,13 @@
+	TEST_CASE(L"Static specifiers in lambda headers")
+	{
+		traceExpr(L"LambdaPlain", L"[]() {}");
+		for (auto node : { traceExpr(L"StaticWithParameters", L"[]() static {}"),
+			traceExpr(L"StaticNoParameters", L"[] static {}"),
+			traceExpr(L"StaticGeneric", L"[]<class T>(T t) static { return t; }") })
+		{
+			auto lambda = RequireCppNode<CppLambdaExpr>(node);
+			auto header = RequireCppNode<CppDeclaratorFunctionPartCommon>(lambda->functionHeader);
+			TEST_ASSERT(header->keywords[0]->keyword.value == L"static");
+		}
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/StaticLambdas.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/StaticLambdas.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/StaticLambdas.txt
@@ -0,0 +1,4 @@
+auto a = []() static {};
+auto b = [] static {};
+auto c = []<class T>(T value) static { return value; };
+auto d = [](const auto& a, const auto& b) static { return a < b; };
```

Compare the explicit and omitted parameter traces. Ensure that an ordinary `static int f();` still has one declaration keyword.

## MSVC Pragmas at the End of a Block

[Cases](doc/cpp/Cases_MSVC.md#msvc-pragmas-at-the-end-of-a-block) place the pop after the semicolon and immediately before `}`, as on lines 126093 and 126391.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
@@ -18,0 +19 @@
+    var trailingPragmas : StatementPragma[];
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
@@ -15 +15 @@ _BlockStat
-  ::= "{" { _Stat:statements } "}" as BlockStat
+  ::= "{" {_Stat:statements} {_MSVC_StatementPragma:trailingPragmas} "}" as BlockStat
```

Only the block can finish a pragma sequence without another statement. Before a semicolon the existing statement owns it. Before another statement the attribute wrapper owns it. Neither case needs an artificial empty statement.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -767,0 +768,10 @@
+	TEST_CASE(L"Pragma ownership at a closing brace")
+	{
+		traceFile(L"PragmaNext", L"void f() { ++x; __pragma(warning(pop)) ++y; }");
+		auto file = traceFile(L"PragmaEnd", L"void f() { ++x; __pragma(warning(pop)) }");
+		auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(file->decls[0]));
+		auto body = RequireCppNode<CppVarStatInit>(part->init)->stat;
+		TEST_ASSERT(body->statements.Count() == 1 && body->trailingPragmas.Count() == 1);
+		TEST_ASSERT(RequireCppNode<CppExprStat>(body->statements[0])->trailingPragmas.Count() == 0);
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcBlockEnd.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcBlockEnd.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcBlockEnd.txt
@@ -0,0 +1,8 @@
+void increment(int& value)
+{
+    __pragma(warning(push))
+    ++value;
+    __pragma(warning(pop))
+}
+void empty() { __pragma(warning(push)) __pragma(warning(pop)) }
+void next(int& x) { ++x; __pragma(warning(pop)) ++x; }
```

Compare with the existing `BarrierBefore`, `BarrierAfter` and `BarrierRepeated` traces. Inspect how soon a following statement eliminates the possible block-tail path.

## Structured Bindings

[Cases](doc/cpp/Cases_17.md#structured-bindings) include the copy, lvalue, rvalue and range forms. Lines 141756 and 151426 also require leading `const` and more than two names.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
@@ -43,0 +44,8 @@ StructuredBindingDeclaration
+@public @sealed class StructuredBindingDeclaration : Declaration
+{
+    var type : TypeOrExpr;
+    var reference : token;
+    var bindings : Identifier[];
+    var init : VarInit;
+}
+
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
@@ -98,0 +99,9 @@ _BindingHead
+_BindingHead
+  ::= _TypeBeforeDeclarator_Else:type ["&":reference | "&&":reference]
+      "[" _NameIdentifier:bindings {"," _NameIdentifier:bindings} "]" as partial StructuredBindingDeclaration
+  ;
+
+_BindingDeclaration
+  ::= _BindingHead _VarInit:init as StructuredBindingDeclaration
+  ;
+
@@ -99,0 +109 @@ _ExprOrVarCondition
+  ::= {_DeclaratorKeyword:keywords} !_BindingDeclaration
@@ -106,0 +117 @@ _ForEachParameter
+  ::= _BindingHead as StructuredBindingDeclaration
@@ -140,0 +152 @@ _MultiVarsDeclWithoutKeyword
+  ::= !_BindingDeclaration
@@ -185,0 +198 @@ _MultiVarsOrFuncDeclWithoutKeyword
+  ::= !_BindingDeclaration ";" {_DeclSemicolon}
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
@@ -93 +93 @@ IfElseStat
-    var varsDecl : VariablesDeclaration;
+    var varsDecl : Declaration;
@@ -112 +112 @@ ForStatIterateCondition
-    var decl : VariablesDeclaration;
+    var decl : Declaration;
```

The head keeps a nonempty, ordered identifier list. A range consumes the head alone and leaves the colon to `_ForStatConditionPart`. All other uses require `_VarInit`. The forward path into `_DeclNeedSemicolon` already passes through `_MultiVarsDeclWithoutKeyword`. The shared keyword loop also covers [static and thread-local bindings](doc/cpp/Cases_20.md#static-and-thread-local-structured-bindings). Using the existing non-name type view admits a few invalid types but keeps cv-qualifiers and placeholder syntax in one place.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -777,0 +778,12 @@
+	TEST_CASE(L"Structured bindings and declarators")
+	{
+		traceFile(L"BindingArray", L"int values[2] = {1, 2};");
+		auto file = traceFile(L"BindingConst", L"const auto& [x, y] = pair;");
+		auto decl = RequireCppNode<CppStructuredBindingDeclaration>(file->decls[0]);
+		TEST_ASSERT(decl->reference.value == L"&" && decl->bindings.Count() == 2);
+		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->bindings[1])->name.value == L"y");
+		RequireCppNode<CppVarValueInit>(decl->init);
+		traceFile(L"BindingRange", L"void f() { for (auto [x, y] : pairs) {} }");
+		traceFile(L"BindingLambda", L"auto f = [x, y] {};");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/StructuredBindings.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/StructuredBindings.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/StructuredBindings.txt
@@ -0,0 +1,19 @@
+struct Pair { int first; int second; };
+Pair pair{};
+auto [a, b] = pair;
+auto& [c, d] = pair;
+auto&& [e, f](Pair{});
+const auto [g, h]{pair};
+static auto [pg, ph] = pair;
+thread_local auto [tg, th] = pair;
+void iterate()
+{
+    Pair pairs[1]{};
+    for (auto [x, y] : pairs) {}
+    for (const auto& [x, y] : pairs) {}
+    const auto [next, valid] = decode();
+    auto [p, n, capacity] = release();
+    static auto [s, t] = pair;
+    thread_local auto [u, v] = pair;
+    if (auto [i, j] = pair; i) {}
+}
```

Check file, block, selection and range ownership. A range has a null initializer. Reject `auto [] = pair;` and `auto [x, y];`. An array requires a preceding declarator name. A lambda capture follows an initializer boundary. Neither should add binding candidates to the result.

## User-Defined Literal Tokens

[Cases](doc/cpp/Cases_Tokenizer.md#user-defined-literal-tokens) cover numeric and character tokens plus ordinary, raw and concatenated strings. Keep the standard-library suffixes on lines 142858–142867.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
@@ -32,0 +33 @@
+    var suffix : Identifier;
@@ -44,0 +46 @@
+    var suffix : Identifier;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -7,2 +7,2 @@ _StringLiteralFragment
-  ::= STRING:literal as StringLiteralFragment {kind = String}
-  ::= RAWSTRING:literal as StringLiteralFragment {kind = String}
+  ::= STRING:literal [_NameIdentifier:suffix]    as StringLiteralFragment {kind = String}
+  ::= RAWSTRING:literal [_NameIdentifier:suffix] as StringLiteralFragment {kind = String}
@@ -83,6 +83,6 @@ _PrimitiveExpr
-  ::= INT:literal                                                         as NumericExprLiteral {kind = Integer}
-  ::= HEX:literal                                                         as NumericExprLiteral {kind = Hex}
-  ::= BIN:literal                                                         as NumericExprLiteral {kind = Binary}
-  ::= FLOAT:literal                                                       as NumericExprLiteral {kind = Float}
-  ::= FLOATHEX:literal                                                    as NumericExprLiteral {kind = FloatHex}
-  ::= CHAR:literal                                                        as NumericExprLiteral {kind = Char}
+  ::= INT:literal [_NameIdentifier:suffix]                                  as NumericExprLiteral {kind = Integer}
+  ::= HEX:literal [_NameIdentifier:suffix]                                  as NumericExprLiteral {kind = Hex}
+  ::= BIN:literal [_NameIdentifier:suffix]                                  as NumericExprLiteral {kind = Binary}
+  ::= FLOAT:literal [_NameIdentifier:suffix]                                as NumericExprLiteral {kind = Float}
+  ::= FLOATHEX:literal [_NameIdentifier:suffix]                             as NumericExprLiteral {kind = FloatHex}
+  ::= CHAR:literal [_NameIdentifier:suffix]                                 as NumericExprLiteral {kind = Char}
```

Use the existing name rule directly after each literal. Retain the original token, its kind, and each suffix position without allocating a wrapper for an unsuffixed literal. This deliberately accepts whitespace before the suffix. Keep built-in numeric postfixes in the lexer and leave `operator "" _tag` in the operator-name grammar.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -789,0 +790,12 @@
+	TEST_CASE(L"User-defined suffixes stay on each fragment")
+	{
+		traceExpr(L"LiteralPlain", L"\"0b\"");
+		auto sv = RequireCppNode<CppStringLiteral>(traceExpr(L"LiteralView", L"\"0b\"sv"));
+		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(sv->fragments[0]->suffix)->name.value == L"sv");
+		auto both = RequireCppNode<CppStringLiteral>(traceExpr(L"LiteralPair", L"\"A\"_tag \"B\"_tag"));
+		TEST_ASSERT(both->fragments.Count() == 2 && both->fragments[0]->suffix && both->fragments[1]->suffix);
+		auto number = RequireCppNode<CppNumericExprLiteral>(traceExpr(L"LiteralInteger", L"42_tag"));
+		TEST_ASSERT(number->literal.value == L"42");
+		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(number->suffix)->name.value == L"_tag");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/LiteralSuffixes.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/LiteralSuffixes.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/LiteralSuffixes.txt
@@ -0,0 +1,14 @@
+using namespace std::literals;
+auto integer = 42_tag;
+auto hex = 0xff_tag;
+auto binary = 0b11_tag;
+auto floating = 1.25_tag;
+auto hexFloat = 0x1.0p2_tag;
+auto character = 'x'_tag;
+auto string = "x"_tag;
+auto raw = R"(x)"_tag;
+auto value = "text"s;
+auto prefix = "0b"sv;
+auto suffixOnLast = "A" "B"_tag;
+auto suffixOnFirst = "A"_tag "B";
+auto repeatedSuffix = "A"_tag "B"_tag;
```

Test the suffix on the first, last and both fragments. Check that `42ULL` stays a single built-in literal and that the ordinary raw-string call trace retains five arguments. The lexer remains responsible for distinguishing any suffix already absorbed into a numeric token.

## Designated Initializers

[Cases](doc/cpp/Cases_20.md#designated-initializers) require `.x = 1`, `.x{1}` and `.y = {2}`. Line 192462 nests designators under `.character`.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
@@ -144,0 +145,7 @@ DesignatedInitializer
+class DesignatedInitializer : ExprOnly
+{
+    var name : Identifier;
+    var assign : token;
+    var value : TypeOrExpr;
+}
+
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -72,0 +73,5 @@ _InitializerClause
+_InitializerClause
+  ::= !_Expr_Argument
+  ::= "." _NameIdentifier:name ("=":assign _Expr_NoComma:value | _BracedInitList:value) as DesignatedInitializer
+  ;
+
@@ -74 +79 @@ _BracedInitList
-  ::= "{" [_Expr_Argument:arguments {"," _Expr_Argument:arguments} [","]] "}" as BraceExpr
+  ::= "{" [_InitializerClause:arguments {"," _InitializerClause:arguments} [","]] "}" as BraceExpr
```

The initial dot distinguishes a designator before any expression work. The optional assignment token distinguishes direct braces from an equals-initializer. Recursion goes through the same braced list. A comma in the outer list stays outside the value. Ordinary calls still consume `_Expr_Argument`.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -801,0 +802,15 @@
+	TEST_CASE(L"Designators in braced lists")
+	{
+		traceExpr(L"DesignatorsPlain", L"Point{1, 2}");
+		auto node = traceExpr(L"DesignatorsMixed", L"Point{.x{1}, .y = {2},}");
+		auto list = RequireCppNode<CppBraceExprCommon>(RequireCppNode<CppCallExpr>(node)->braces);
+		TEST_ASSERT(list->arguments.Count() == 2);
+		for (auto&& [element, i] : indexed(list->arguments))
+		{
+			auto item = RequireCppNode<CppDesignatedInitializer>(element);
+			TEST_ASSERT(item->assign.value.Length() == i);
+			RequireCppNode<CppBraceExprCommon>(item->value);
+		}
+		traceFile(L"DesignatorsNested", L"Cell c{.character = {.c = ch, .style = opt.style},};");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/DesignatedInitializers.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/DesignatedInitializers.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/DesignatedInitializers.txt
@@ -0,0 +1,6 @@
+struct Point { int x; int y; };
+Point direct{.x = 1, .y = 2};
+auto a = Point{.x = 1, .y = 2};
+auto b = Point{.x{1}, .y = {2},};
+Point make() { return {.x = 1, .y = 2}; }
+Cell cell{.character = { .c = code, .style = options.style },};
```

Check both designator names and full element ranges. Test member access in `options.style` and a negative `f(.x = 1)`. Mixing positional and designated items remains a bounded extension for compiler-validated input.

## Virtual Base Specifiers

[Cases](doc/cpp/Cases_17.md#virtual-base-specifiers) require both orders. Lines 146739 and 147779 fail at `public`. On line 48785 the existing `_Type` consumes `virtual` as a declarator keyword.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
@@ -23,0 +24 @@ ClassInheritance
+    var virtualKeyword : token;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
@@ -4,0 +5,6 @@ _BaseAccess
+_BaseAccess
+  ::= "private" as partial ClassInheritance {accessor = Private}
+  ::= "protected" as partial ClassInheritance {accessor = Protected}
+  ::= "public" as partial ClassInheritance {accessor = Public}
+  ;
+
@@ -6,4 +12,3 @@ _ClassInheritance
-  ::= {_AttributeSpecifier:attributes}             _Type:type ["...":variadic] as ClassInheritance {accessor = Default}
-  ::= {_AttributeSpecifier:attributes} "private"   _Type:type ["...":variadic] as ClassInheritance {accessor = Private}
-  ::= {_AttributeSpecifier:attributes} "protected" _Type:type ["...":variadic] as ClassInheritance {accessor = Protected}
-  ::= {_AttributeSpecifier:attributes} "public"    _Type:type ["...":variadic] as ClassInheritance {accessor = Public}
+  ::= {_AttributeSpecifier:attributes}
+      ["virtual":virtualKeyword [_BaseAccess] | _BaseAccess ["virtual":virtualKeyword]]
+      _QualifiedTypeName:type ["...":variadic] as ClassInheritance {accessor ?= Default}
```

The first token selects one order. The weak default applies only if no access was written. A base is a qualified class name or a `decltype` spelling. Using `_QualifiedTypeName` here removes the second path that would absorb `virtual` into the type. Keep attributes and pack expansion on the base.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -816,0 +817,12 @@
+	TEST_CASE(L"Base access and virtuality")
+	{
+		traceFile(L"BasePlain", L"struct D : public B {};");
+		for (auto file : { traceFile(L"VirtualFirst", L"struct D : virtual public B {};"),
+			traceFile(L"AccessFirst", L"struct D : public virtual B {};") })
+		{
+			auto base = RequireCppNode<CppClassDeclaration>(file->decls[0])->body->inheritances[0];
+			TEST_ASSERT(base->accessor == CppClassAccessor::Public && base->virtualKeyword.value == L"virtual");
+			AssertName(base->type, CppQualifiedNameKinds::Context, { L"B" });
+		}
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/VirtualBases.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/VirtualBases.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/VirtualBases.txt
@@ -0,0 +1,5 @@
+struct Base {};
+struct First : virtual public Base {};
+struct Second : public virtual Base {};
+struct Third : virtual Base {};
+template<class... T> struct More : private virtual Base, virtual protected T... {};
```

Check bare, access-only, virtual-only and both two-token orders. Inspect `[[attr]] virtual protected Base<T>...` and a `decltype` base. Neither order should construct a `DeclaratorType` solely for `virtual`.

## Over-Reserved Identifiers

[Cases](doc/cpp/Cases_Tokenizer.md#over-reserved-identifiers) cover names in declarations and expressions. Line 193629 enters `_DeclaratorId`, while the comparison and switch on lines 193630 and 193795 enter `_Identifier` through a qualified name. Extend both paths.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -154 +154 @@ _DeclaratorId
-  ::= ID:name as NameIdentifier {kind = Normal}
+  ::= _NameToken as NameIdentifier {kind = Normal}
@@ -157 +157,2 @@
-// Sharing _NameIdentifier here splits the type and expression paths at the first ID.
+// Inline the shared token alternatives. Calling _NameIdentifier here splits the
+// type and expression paths on the first identifier.
@@ -159 +160 @@ _DeclaratorUntypedFuncId
-  ::= ID:name as NameIdentifier {kind = Normal}
+  ::= _NameToken as NameIdentifier {kind = Normal}
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
@@ -55,2 +55,2 @@ _OtherStats
-  ::= ID:label ":" _Stat:stat as LabelStat
-  ::= "goto" ID:label ";" as GotoStat
+  ::= (ID:label | DECL_FINAL:label | OVERRIDE:label | DECL_ABSTRACT:label) ":" _Stat:stat as LabelStat
+  ::= "goto" (ID:label | DECL_FINAL:label | OVERRIDE:label | DECL_ABSTRACT:label) ";" as GotoStat
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
@@ -4,0 +5,4 @@ _NameToken
+@public _NameToken
+  ::= (ID:name | DECL_FINAL:name | OVERRIDE:name | DECL_ABSTRACT:name) as partial NameIdentifier
+  ;
+
@@ -6 +10 @@ _NameIdentifier
-  ::= ID:name                       as NameIdentifier {kind = Normal}
+  ::= _NameToken as NameIdentifier {kind = Normal}
@@ -10 +14 @@ _DtorIdentifier
-  ::= "~" ID:name                   as NameIdentifier {kind = Dtor}
+  ::= "~" _NameToken                   as NameIdentifier {kind = Dtor}
@@ -15,5 +19,5 @@ _TypeIdentifier
-  ::= "enum" ID:name                as NameIdentifier {kind = Enum}
-  ::= "enum" "class" ID:name        as NameIdentifier {kind = EnumClass}
-  ::= "class" ID:name               as NameIdentifier {kind = Class}
-  ::= "struct" ID:name              as NameIdentifier {kind = Struct}
-  ::= "union" ID:name               as NameIdentifier {kind = Union}
+  ::= "enum" _NameToken                as NameIdentifier {kind = Enum}
+  ::= "enum" "class" _NameToken        as NameIdentifier {kind = EnumClass}
+  ::= "class" _NameToken               as NameIdentifier {kind = Class}
+  ::= "struct" _NameToken              as NameIdentifier {kind = Struct}
+  ::= "union" _NameToken               as NameIdentifier {kind = Union}
@@ -33 +37 @@ _OperatorName
-  ::= '""' ID:name       as NameIdentifier {kind = UserDefinedLiteral}
+  ::= '""' _NameToken       as NameIdentifier {kind = UserDefinedLiteral}
@@ -82 +86 @@ _Identifier
-  ::= ID:name as NameIdentifier {kind = Normal}
+  ::= _NameToken as NameIdentifier {kind = Normal}
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -76 +76 @@ _ConceptDecl
-  ::= "concept" ID:name "=" _Expr_NoComma:constraint as ConceptDeclaration
+  ::= "concept" (ID:name | DECL_FINAL:name | OVERRIDE:name | DECL_ABSTRACT:name) "=" _Expr_NoComma:constraint as ConceptDeclaration
@@ -110 +110 @@ _NsName
-  ::= ["inline":inlineKeyword] ID:name as NamespaceName
+  ::= ["inline":inlineKeyword] (ID:name | DECL_FINAL:name | OVERRIDE:name | DECL_ABSTRACT:name) as NamespaceName
@@ -135 +135 @@ _UsingTypeDecl
-  ::= "using" ID:name {_AttributeSpecifier:nameAttributes} "=" _Type:type as UsingTypeDeclaration
+  ::= "using" (ID:name | DECL_FINAL:name | OVERRIDE:name | DECL_ABSTRACT:name) {_AttributeSpecifier:nameAttributes} "=" _Type:type as UsingTypeDeclaration
@@ -151 +151 @@ _EnumItem
-  ::= ID:name {_AttributeSpecifier:attributes} ["=" _Expr_NoComma:expr] as EnumItem
+  ::= (ID:name | DECL_FINAL:name | OVERRIDE:name | DECL_ABSTRACT:name) {_AttributeSpecifier:attributes} ["=" _Expr_NoComma:expr] as EnumItem
@@ -159,2 +159,2 @@ _EnumDecl
-  ::= "enum" {_AttributeSpecifier:headAttributes} [ID:name] [":" _Type:type] _EnumBody:body as EnumDeclaration {kind = Enum}
-  ::= "enum" "class" {_AttributeSpecifier:headAttributes} ID:name [":" _Type:type] _EnumBody:body as EnumDeclaration {kind = EnumClass}
+  ::= "enum" {_AttributeSpecifier:headAttributes} [(ID:name | DECL_FINAL:name | OVERRIDE:name | DECL_ABSTRACT:name)] [":" _Type:type] _EnumBody:body as EnumDeclaration {kind = Enum}
+  ::= "enum" "class" {_AttributeSpecifier:headAttributes} (ID:name | DECL_FINAL:name | OVERRIDE:name | DECL_ABSTRACT:name) [":" _Type:type] _EnumBody:body as EnumDeclaration {kind = EnumClass}
@@ -164,2 +164,2 @@ _EnumForwardDecl
-  ::= "enum" {_AttributeSpecifier:headAttributes} ID:name [":" _Type:type] as EnumDeclaration {kind = Enum}
-  ::= "enum" "class" {_AttributeSpecifier:headAttributes} ID:name [":" _Type:type] as EnumDeclaration {kind = EnumClass}
+  ::= "enum" {_AttributeSpecifier:headAttributes} (ID:name | DECL_FINAL:name | OVERRIDE:name | DECL_ABSTRACT:name) [":" _Type:type] as EnumDeclaration {kind = Enum}
+  ::= "enum" "class" {_AttributeSpecifier:headAttributes} (ID:name | DECL_FINAL:name | OVERRIDE:name | DECL_ABSTRACT:name) [":" _Type:type] as EnumDeclaration {kind = EnumClass}
```

The partial rule in `QualifiedName.txt` expands into the existing name-building clauses, including destructor and elaborated-type names. It avoids a new shared reduction at the first identifier. Token-valued fields on unrelated AST classes need inline choices because they cannot accept a `NameIdentifier` object. The lexer keeps the three dedicated tokens. `module`, `import`, `pre` and `post` remain `ID`. Exclude true keywords such as `auto` from the name alternatives.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -828,0 +829,9 @@
+	TEST_CASE(L"Names and contextual specifiers")
+	{
+		traceFile(L"LocalOrdinaryName", L"void f() { auto x = a[i]; switch (x) {} }");
+		traceFile(L"LocalFinalName", L"void f() { auto final = a[i]; switch (final) {} }");
+		AssertName(traceExpr(L"MemberFinal", L"ns::final"), CppQualifiedNameKinds::Context, { L"ns", L"final" });
+		traceFile(L"VirtSpecifiers", L"struct C final : B { void final() override final; };");
+		traceFile(L"ElaboratedFinal", L"struct S final = {};");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/ContextualIdentifiers.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/ContextualIdentifiers.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/ContextualIdentifiers.txt
@@ -0,0 +1,26 @@
+int abstract;
+int final;
+int override;
+int module;
+int import;
+int pre;
+int post;
+struct S { void final(); int override; };
+struct Base { virtual void f(); };
+struct Derived final : public Base { void f() override final; };
+class Managed abstract {};
+namespace names { int final; }
+void visit() {
+    auto final = inputBytes[end];
+    if (final == 'u') ++names::final;
+    switch (final) {}
+}
+struct Other { int abstract; };
+namespace objects { struct Other final = {}; }
+namespace extra
+{
+    struct final {};
+    enum class override { abstract };
+    using abstract = int;
+    void labels() { goto final; final: return; }
+}
```

Check that ordinary `NameIdentifier` nodes have `NameKinds::Normal` and that token fields retain the original spelling. Compare the paired recognition counts. Preserve the class and function specifiers as tokens in their own positions. Compare with the existing ambiguous type/expression, declarator, constraint and operator traces before accepting the extra alternatives.

## Ambiguity in Variable Template Partial Specializations

[Cases](doc/cpp/Cases_17.md#ambiguity-in-variable-template-partial-specializations) reproduce the failures on lines 92388 and 175484. On the unmodified parser, a nested specialization ends in an invalid trace lookup and an array specialization raises `BuildStepList corrupted with a currentTrace after startIns`. Both controls with `(f<T>)` pass.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -251,2 +251,2 @@ _BExpr5
-  ::= _BExpr5:left "<" "=" _BExpr4:right as BinaryExpr {op = LE}
-  ::= _BExpr5:left ">" "=" _BExpr4:right as BinaryExpr {op = GE}
+  ::= _BExpr5:left "<=" _BExpr4:right as BinaryExpr {op = LE}
+  ::= _BExpr5:left ">=" _BExpr4:right as BinaryExpr {op = GE}
@@ -300,2 +300,2 @@ _BExpr_NoComma
-  ::= _BExpr11:left "<" "<" "=" _BExpr_NoComma:right as BinaryExpr {op = LeftShiftAssign}
-  ::= _BExpr11:left ">" ">" "=" _BExpr_NoComma:right as BinaryExpr {op = RightShiftAssign}
+  ::= _BExpr11:left "<" "<=" _BExpr_NoComma:right as BinaryExpr {op = LeftShiftAssign}
+  ::= _BExpr11:left ">" ">=" _BExpr_NoComma:right as BinaryExpr {op = RightShiftAssign}
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -41 +41 @@ _BalancedToken
-  ::= (VARIADIC:first | SCOPE:first | LT:first | GT:first | EQ:first | NE:first | COMPARE:first
+  ::= (VARIADIC:first | SCOPE:first | LT:first | GT:first | LE:first | GE:first | EQ:first | NE:first | COMPARE:first
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -126,0 +127,2 @@
+LE                      :<=
+GE                      :>=
```

Add just `<=` (`LE`) and `>=` (`GE`) to the lexer. The old rules could read `T[N]> = f<T` as `T[N] >= f < T` inside a single template argument. With the new rules, `f<T[N]> = f<T>` ends the argument at `GT` and starts the initializer at `ASSIGN`. Likewise `f<C<T, U>> = f<T>` has `GT GT ASSIGN` at the boundary. Without the space, `>>=` gives `GT GE`. Remove the split `"<" "="` and `">" "="` alternatives everywhere. Keep the existing `allow_GT` restrictions on `>` and `>>` and allow real `<=` and `>=` inside arguments.

Apply the [operator-name and fold changes](#mixed-comparisons-in-a-logical-or-expression) before generation. Keep `<<` and `>>` split. Compose `<<=` from `LT LE` and `>>=` from `GT GE`. This also leaves two closing angles before `GE` in `value<C<int>>>=0`. Keep the existing longest match for `<=>`. Update the [composite punctuator policy](doc/cpp/Cases_Tokenizer.md#composite-punctuators) alongside the implementation.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -837,0 +838,18 @@
+	TEST_CASE(L"Variable template arguments end before the initializer")
+	{
+		traceFile(L"NestedPartialControl", L"template<class T, class U> constexpr bool f<C<T, U>> = (f<T>);");
+		traceFile(L"ArrayPartialControl", L"template<class T, int N> constexpr bool f<T[N]> = (f<T>);");
+		for (auto file : {
+			traceFile(L"NestedPartialValue", L"template<class T, class U> constexpr bool f<C<T, U>> = f<T>;"),
+			traceFile(L"ArrayPartialValue", L"template<class T, int N> constexpr bool f<T[N]> = f<T>;") })
+		{
+			auto decl = RequireCppNode<CppTemplateDeclaration>(file->decls[0])->decl;
+			auto part = FirstPart(RequireCppNode<CppVariablesDeclaration>(decl));
+			auto target = RequireCppNode<CppDeclaratorCommon>(part->declarator);
+			TEST_ASSERT(target->arguments && target->arguments->arguments.Count() == 1);
+			auto init = RequireCppNode<CppVarValueInit>(part->init);
+			auto rhs = AssertName(init->expr, CppQualifiedNameKinds::Context, { L"f" });
+			TEST_ASSERT(rhs->arguments && rhs->arguments->arguments.Count() == 1);
+		}
+	});
+
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
@@ -132,0 +133,2 @@
+		case CppTokens::LE:
+		case CppTokens::GE:
@@ -352,0 +355,27 @@
+
+	TEST_CASE(L"Comparison tokens, shifts and closing template angles")
+	{
+		auto check = [&](const WString& input, std::initializer_list<CppTokens> expected)
+		{
+			List<RegexToken> tokens;
+			cppLexer->Parse(input).ReadToEnd(tokens);
+			TEST_ASSERT(CheckTokens(tokens) == (vint)expected.size());
+			vint i = 0;
+			for (auto kind : expected)
+			{
+				TEST_ASSERT(tokens[i].token == (vint)kind);
+				i++;
+			}
+		};
+		check(L"<=", { CppTokens::LE });
+		check(L">=", { CppTokens::GE });
+		check(L"<=>", { CppTokens::COMPARE });
+		check(L"<<", { CppTokens::LT, CppTokens::LT });
+		check(L">>", { CppTokens::GT, CppTokens::GT });
+		check(L"<<=", { CppTokens::LT, CppTokens::LE });
+		check(L">>=", { CppTokens::GT, CppTokens::GE });
+		check(L">>>=", { CppTokens::GT, CppTokens::GT, CppTokens::GE });
+		check(L"< =", { CppTokens::LT, CppTokens::SPACE, CppTokens::ASSIGN });
+		check(L"> =", { CppTokens::GT, CppTokens::SPACE, CppTokens::ASSIGN });
+		check(L">> =", { CppTokens::GT, CppTokens::GT, CppTokens::SPACE, CppTokens::ASSIGN });
+	});
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/GenericPS_Decls/VariableTemplateInitializers.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/GenericPS_Decls/VariableTemplateInitializers.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/GenericPS_Decls/VariableTemplateInitializers.txt
@@ -0,0 +1,7 @@
+template<class> constexpr bool f = true;
+template<class T, class U> struct C {};
+template<class T, class U> constexpr bool f<C<T, U>> = f<T>;
+template<class T, int N> constexpr bool f<T[N]> = f<T>;
+template<class T> constexpr bool handled = true;
+template<class T> struct Traits {};
+template<class T> constexpr bool handled<Traits<T>> = f<T>;
```

Check the full range of the specialization and the distinct `VarValueInit`, including a different name on the right. Preserve any type/index choice inside `T[N]`. The debugger found execution position 351 already past the target 344 before `GetTrace(-1)` in the three-declaration nested example. Save the original trace before changing tokenization. Verify the execution-order repair on the original trace even if the new tokens eliminate this path.

## Nested Template-Ids in Initializer Lists and Calls

[Cases](doc/cpp/Cases_17.md#nested-template-ids-in-initializer-lists-and-calls) reproduce the delegating constructor, single argument and qualified value at lines 98213, 104533 and 160493. Give a bare braced list initializer precedence. Keep typed `T{...}` construction at postfix precedence.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -99 +98,0 @@ _PrimitiveExpr
-  ::= ?(allow_brace: !_BracedInitList)
@@ -126,2 +125,2 @@ _ConstraintAnd
-  ::= !(!allow_brace; !_QualifiedName_PrimitiveExpr)
-  ::= _ConstraintAnd:left "&&" !(!allow_brace; _QualifiedName_PrimitiveExpr:right) as BinaryExpr {op = And}
+  ::= !_QualifiedName_PrimitiveExpr
+  ::= _ConstraintAnd:left "&&" _QualifiedName_PrimitiveExpr:right as BinaryExpr {op = And}
@@ -290,0 +290 @@ _BExpr_NoComma
+  ::= ?(allow_brace: !_BracedInitList)
```

A bare `{}` can initialize an object or an argument. It cannot serve as the right operand of `U >> {}`. Moving this alternative to the assignment-expression entry prevents the latter path while retaining `x = {}`, `return {}`, `f({})` and braced pack expansions. Keep `allow_brace` on simple requirements. Constraints now reach primary expressions without bare lists, so remove their unused switch settings. The qualified-value case has a real alternative where the comma separates two outer items and `Y >> ::value` ends the second.

**Execution-order repair.** In [TmRa_BuildExecutionOrder.cpp](Source/TraceManager/TmRa_BuildExecutionOrder.cpp), the qualified-value reproduction reaches position 209 while walking to merge 196. A topological index can rule out reachability but cannot prove it. Reproduce this before the grammar edits and repair the shared [branch walk](doc/AmbiguityAndAstExecution.md#nested-ambiguities).

1. At a fork with multiple exits, mark the incoming arms of the active merge by walking predecessors back to the owning branch. Follow the compressed straight segments. Cache the eligible fork edges per active region, only when an overlapping fork needs them. Include same-range merges via `overridedAmbiguity`.
2. Apply the selection both to the initial successor loop in `BuildStepListForAmbiguity` and to the raw-fork loop in `BuildStepLeafsForAmbiguityBranch`. An exit that bypasses the inner merge must be enumerated once by the enclosing choice, with its own copy of the shared prefix. Carry the selected path to the negative-end calculation instead of following `successors.first` across a fork.
3. Preserve the range checks. A missing candidate, early return at the end of a trace or skipped exception would leave an invalid replay. Test with a small parser where one inner fork has two paths to its merge and one escape to the outer merge. Verify both inner candidates and the escape.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -855,0 +856,10 @@
+	TEST_CASE(L"Nested template arguments and outer separators")
+	{
+		traceFile(L"DelegatingControl", L"S() : S{(A<B<X, Y>>{}), 0} {}");
+		traceFile(L"DelegatingNested", L"S() : S{A<B<X, Y>>{}, 0} {}");
+		traceExpr(L"ConsumeTwo", L"consume(A<B<X>>{})");
+		traceExpr(L"ConsumeThree", L"consume(A<B<C<X>>>{})");
+		traceFile(L"QualifiedElementControl", L"void f() { int v{(A<B<X, Y>>::value)}; }");
+		traceFile(L"QualifiedElement", L"void f() { int v{A<B<X, Y>>::value}; }");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/NestedInitializerArguments.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/NestedInitializerArguments.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/NestedInitializerArguments.txt
@@ -0,0 +1,18 @@
+template<class> struct A { static constexpr int value = 1; };
+template<class, class> struct B {};
+template<class> struct C {};
+template<class> struct D {};
+template<class T> void consume(T);
+
+template<class X, class Y>
+struct S
+{
+    S(A<B<X, Y>>, int);
+    S() : S{A<B<X, Y>>{}, 0} {}
+};
+
+template<class X, class Y> void send()
+{
+    consume(A<D<C<X>>>{});
+    int v{A<B<X, Y>>::value};
+}
```

Check the argument counts for the constructor and call. The qualified initializer must retain a one-element reading with both template arguments. Preserve an alternative list partition when it survives. Also run the existing `CtorComma`, `ArgumentLocal` and `ArgumentLambda` traces.

## Consecutive Defaulted Non-Type Template Parameters

[Cases](doc/cpp/Cases_17.md#consecutive-defaulted-non-type-template-parameters) include the constructor header on line 123094. Parse `A<T> U` once, whether lookup will find a type or a concept named `A`.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
@@ -67,8 +66,0 @@ ConstrainedGenericParameter
-class ConstrainedGenericParameter : TypeOrExprOrOthers
-{
-    var constraint : QualifiedName;
-    var variadic : token;
-    var id : Identifier;
-    var init : TypeOrExpr;
-}
-
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt
@@ -30,4 +29,0 @@ _ConstrainedGenericParameter
-_ConstrainedGenericParameter
-  ::= _TypeConstraint:constraint ["...":variadic] [_NameIdentifier:id] ["=" _TypeOrExpr_NoComma_NoGT:init] as ConstrainedGenericParameter
-  ;
-
@@ -37 +32,0 @@ _GenericParameter
-  ::= !_ConstrainedGenericParameter
```

Use the existing `_TypedGenericParameter` path for both readings. A single `VariablesDeclaration` stores `A<T>` in `type` and `U` in `firstVarPart.declarator.id`. For `A<T>... Us` the declarator also stores the `variadic` token. For `A<U> = 0` the declarator is absent and the initializer is present. A bare `A<T>` without a declarator or default still returns a `QualifiedName` directly. Leave `class` and `typename` parameters, constrained placeholders such as `Any auto` and compound requirements unchanged.

Keep `_TypedGenericParameterInit` and its `_TypeOrExpr_NoComma_NoGT` entry. The `VarValueInit.expr` field accepts `0`, `int*` and a name such as `T`. Lookup decides whether the parameter denotes a value or a type. Retain any genuine alternatives inside a default without duplicating the whole parameter. The [comparison tokens](#ambiguity-in-variable-template-partial-specializations) keep `=` outside `A<U>`. Update [lookup-dependent choices](doc/cpp/SyntaxDesign.md#lookup-dependent-choices) and regenerate the affected AST and trace baselines when implementing this change.

**Execution-order repair.** The debugger stopped on stack overflow `0xC00000FD`. Successive frames held ambiguity 7 in the three-declaration reproduction. [BuildStepListForAmbiguity](Source/TraceManager/TmRa_BuildExecutionOrder.cpp) walked its own shared prefix and entered the same region through `BuildStepListThroughAmbiguity`. Pass the active region through `BSL_Guidance` even when `CollectNestedAmbiguities` returns no other regions. When scanning `ambiguityBegins`, exclude the active region for that prefix and keep scanning the other links. Carry the path selection into nested walks. Legitimate sibling regions sharing a start must still run. Verify this on the original graph with a small same-start ambiguity test. A depth limit would mask the cycle.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -196,2 +196 @@
-			auto choice = RequireCppNode<CppTypeOrExprOrOthersToResolve>(generic(i)->genericHeader->parameters[0]);
-			TEST_ASSERT(choice->candidates.Count() == 2);
+			auto param = generic(i)->genericHeader->parameters[0];
@@ -200,5 +199,2 @@
-				AssertAmbiguousBranches<CppConstrainedGenericParameter, CppQualifiedName>::AssertCandidates(choice->candidates);
-			}
-			else
-			{
-				AssertAmbiguousBranches<CppConstrainedGenericParameter, CppVariablesDeclaration>::AssertCandidates(choice->candidates);
+				AssertName(param, CppQualifiedNameKinds::Context, { L"Any" });
+				continue;
@@ -206,3 +202,5 @@
-			auto param = From(choice->candidates).FindType<CppConstrainedGenericParameter>().First();
-			TEST_ASSERT((param->id != nullptr) == (i <= 2));
-			TEST_ASSERT((param->variadic.value == L"...") == (i % 2 == 0));
+			auto vars = RequireCppNode<CppVariablesDeclaration>(param);
+			AssertName(vars->type, CppQualifiedNameKinds::Context, { L"Any" });
+			auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
+			TEST_ASSERT((decl->id != nullptr) == (i <= 2));
+			TEST_ASSERT((decl->variadic.value == L"...") == (i % 2 == 0));
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -421,3 +421,4 @@
-		auto choice = RequireCppNode<CppTypeOrExprOrOthersToResolve>(first);
-		TEST_ASSERT(choice->candidates.Count() == 2);
-		AssertAmbiguousBranches<CppConstrainedGenericParameter, CppVariablesDeclaration>::AssertCandidates(choice->candidates);
+		auto vars = RequireCppNode<CppVariablesDeclaration>(first);
+		AssertName(vars->type, CppQualifiedNameKinds::Context, { L"std", L"regular" });
+		auto declarator = AssertPrefix(FirstPart(vars)->declarator, {});
+		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(declarator->id)->name.value == L"T");
@@ -675 +676 @@
-	TEST_CASE(L"Localize a constrained parameter after an ordinary one")
+	TEST_CASE(L"Keep one declaration for a parameter with a dependent type")
@@ -682,3 +683,4 @@
-		auto choice = RequireCppNode<CppTypeOrExprOrOthersToResolve>(header->parameters[1]);
-		TEST_ASSERT(choice->candidates.Count() == 2);
-		AssertAmbiguousBranches<CppConstrainedGenericParameter, CppVariablesDeclaration>::AssertCandidates(choice->candidates);
+		auto vars = RequireCppNode<CppVariablesDeclaration>(header->parameters[1]);
+		AssertName(vars->type, CppQualifiedNameKinds::Context, { L"T" });
+		auto declarator = AssertPrefix(FirstPart(vars)->declarator, {});
+		TEST_ASSERT(RequireCppNode<CppNameIdentifier>(declarator->id)->name.value == L"Value");
@@ -865,0 +868,45 @@
+	TEST_CASE(L"Adjacent unnamed non-type defaults")
+	{
+		traceFile(L"OneDefaultNT", L"template<class T, class U = T, A<U> = 0> void f();");
+		traceFile(L"NamedDefaultNT", L"template<class T, class U = T, A<U> a = 0, B<T> b = 0> void f();");
+		traceFile(L"FirstNamedNT", L"template<class T, class U = T, A<U> a = 0, B<T> = 0> void f();");
+		traceFile(L"SecondNamedNT", L"template<class T, class U = T, A<U> = 0, B<T> b = 0> void f();");
+		WString code = L"template<class T, class U = T, A<U> = 0, B<T> = 0> void f();";
+		auto file = traceFile(L"UnnamedDefaultNT", code);
+		auto header = RequireCppNode<CppTemplateDeclaration>(file->decls[0])->genericHeader;
+		TEST_ASSERT(header->parameters.Count() == 4);
+		for (vint i : { 2, 3 })
+		{
+			auto param = RequireCppNode<CppVariablesDeclaration>(header->parameters[i]);
+			AssertSource(code, param->type, i == 2 ? L"A<U>" : L"B<T>");
+			auto part = FirstPart(param);
+			TEST_ASSERT(!part->declarator);
+			AssertSource(code, RequireCppNode<CppVarValueInit>(part->init)->expr, L"0");
+		}
+	});
+
+	TEST_CASE(L"Shared template parameter syntax")
+	{
+		auto check = [&](const wchar_t* label, const WString& input)
+		{
+			auto file = traceFile(label, input);
+			auto header = RequireCppNode<CppTemplateDeclaration>(file->decls[0])->genericHeader;
+			TEST_ASSERT(header->parameters.Count() == 2);
+			RequireCppNode<CppOrdinaryGenericParameter>(header->parameters[0]);
+			auto vars = RequireCppNode<CppVariablesDeclaration>(header->parameters[1]);
+			AssertSource(input, vars->type, L"A<T>");
+			auto part = FirstPart(vars);
+			auto decl = AssertPrefix(part->declarator, {});
+			TEST_ASSERT(RequireCppNode<CppNameIdentifier>(decl->id)->name.value == L"U");
+			return part;
+		};
+		auto plain = check(L"SharedParameter", L"template<class T, A<T> U> struct X {};");
+		TEST_ASSERT(!plain->init);
+		WString code = L"template<class T, A<T> U = int*> struct X {};";
+		auto typed = check(L"SharedTypeDefault", code);
+		auto expr = RequireCppNode<CppVarValueInit>(typed->init)->expr;
+		AssertSource(code, RequireCppNode<CppDeclaratorType>(expr), L"int*");
+		auto named = check(L"SharedNameDefault", L"template<class T, A<T> U = T> struct X {};");
+		AssertName(RequireCppNode<CppVarValueInit>(named->init)->expr, CppQualifiedNameKinds::Context, { L"T" });
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/DefaultedNonTypes.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/DefaultedNonTypes.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/DefaultedNonTypes.txt
@@ -0,0 +1,9 @@
+template<class T> using A = int;
+template<class T> using B = int;
+template<class T, class U = T, A<U> = 0, B<T> = 0> void f();
+template<class T, class U = T, A<U> a = 0, B<T> = 0> void firstNamed();
+template<class T, class U = T, A<U> = 0, B<T> b = 0> void secondNamed();
+template<class T, class U, A<U> = 0, B<T> = 0> void noTypeDefault();
+template<class T> concept Any = true;
+template<Any T = int> struct Box {};
+template<class T, A<T> U> struct ValueParameter {};
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/ConstrainedTypeDefaults.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/ConstrainedTypeDefaults.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/ConstrainedTypeDefaults.txt
@@ -0,0 +1,6 @@
+template<class, class> concept A = true;
+template<class T, A<T> U> struct TypeParameter {};
+template<class T, A<T> U = int*> struct TypeDefault {};
+template<class T, A<T> = int*> struct UnnamedDefault {};
+template<class T, A<T>... Us> struct Pack {};
+template<class T, A<T>> struct Bare {};
```

The original parser overflows when the first of the two parameters is unnamed. Naming the first or keeping just one parameter succeeds. Removing `= T` alone still overflows. Check the two default ranges and the comma between them. Compare `TemplateRequires` and `ParameterChoice` with their controls. Expect the same declaration shape for `A<T> U` in both fixtures and one parameter node per slot.

## Local Declarations with Nested Template-Ids

[Cases](doc/cpp/Cases_17.md#local-declarations-with-nested-template-ids) isolate the duplicate branch key at lines 143864–143866 even when the initializer is removed. Compare a declaration with the same tokens in statement context.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -29 +29 @@ _DeclNeedSemicolon
-@public _DeclNeedSemicolon
+@public @parser _DeclNeedSemicolon
diff --git a/Source/TraceManager/TraceManager.h b/Source/TraceManager/TraceManager.h
--- a/Source/TraceManager/TraceManager.h
+++ b/Source/TraceManager/TraceManager.h
@@ -704 +704 @@
-					collections::Dictionary<Trace*, TraceAmbiguity*>	branchTraces;		// branchTrace to TraceAmbiguities
+					collections::Group<Trace*, TraceAmbiguity*>		branchTraces;		// Regions sharing a fork have distinct merge boundaries.
```

The grammar already recognizes the declaration. The entry annotation lets the traced test measure it independently of `_ExprStat`. The runtime change removes the one-region-per-fork assumption in [CollectNestedAmbiguities](Source/TraceManager/TmRa_BuildExecutionOrder.cpp). Its existing `Add` and `Keys().Contains` calls work on a group. Keep the ordered list of regions and each region’s successor choices distinct. Deduplicate only repeated references to the same region. For two regions sharing a fork, use the active merge and the selected successor to decide nesting as described above. Changing the container alone cannot prove correct replay.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -912,0 +913,12 @@
+	TEST_CASE(L"A local declaration and an expression share a fork")
+	{
+		traceFile(L"NestedDeclNamespace", L"template<class T, class U> A<B<C<T>, U>> h;");
+		traceFile(L"NestedDeclShallow", L"void f() { A<B<T, U>> h; }");
+		auto& parser = GetCppParser();
+		WString core = L"A<B<C<T>, U>> h";
+		TEST_ASSERT(parser.MeasureRecognition(ParserStates::_DeclNeedSemicolon, core, L"Decl_NestedOnly"));
+		runParser.operator()<CppDeclaration>(L"Decl", L"NestedOnly", [&]() { return parser.Parse_DeclNeedSemicolon(core); });
+		traceFile(L"NestedDeclLocal", L"void f() { A<B<C<T>, U>> h; }");
+		traceFile(L"NestedDeclCall", L"void f() { A<B<C<T>, U>> k(C<T>{}, value); }");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/LocalNestedType.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/LocalNestedType.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/LocalNestedType.txt
@@ -0,0 +1,9 @@
+template<class> struct A {};
+template<class, class> struct B {};
+template<class> struct C {};
+template<class T, class U> A<B<C<T>, U>> global;
+template<class T, class U> void f()
+{
+    A<B<C<T>, U>> h;
+    A<B<C<T>, U>> k(C<T>{}, value);
+}
```

In the local trace look for the declaration of `h` and the expression reading `((A < B) < C<T>), (U >> h)`. Both are possible before lookup. Confirm that the one-argument outer and two-argument inner lists and the original braced constructor argument survive. In the small runtime test, use one fork and two distinct merge points and assert both results.

## Mixed Comparisons in a Logical OR Expression

[Cases](doc/cpp/Cases_17.md#mixed-comparisons-in-a-logical-or-expression) use four comparisons. The full condition on line 192511 has one more leading comparison. Complete the [variable template](#ambiguity-in-variable-template-partial-specializations) changes by giving operator names and folds the same spelling as binary operators.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -50,2 +50,2 @@ _FoldOperator
-  ::= "<" "="     as FoldOperator {op = LE}
-  ::= ">" "="     as FoldOperator {op = GE}
+  ::= "<="        as FoldOperator {op = LE}
+  ::= ">="        as FoldOperator {op = GE}
@@ -65,2 +65,2 @@ _FoldOperator
-  ::= "<" "<" "=" as FoldOperator {op = LeftShiftAssign}
-  ::= ">" ">" "=" as FoldOperator {op = RightShiftAssign}
+  ::= "<" "<="    as FoldOperator {op = LeftShiftAssign}
+  ::= ">" ">="    as FoldOperator {op = RightShiftAssign}
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
@@ -70,2 +70 @@ _OperatorName
-  ::= "<" "=" ">"        as OperatorIdentifier {op = Compare}
-  ::= "<" "<" "="        as OperatorIdentifier {op = LeftShiftAssign}
+  ::= "<" "<="           as OperatorIdentifier {op = LeftShiftAssign}
@@ -73 +72 @@ _OperatorName
-  ::= "<" "="            as OperatorIdentifier {op = LE}
+  ::= "<="               as OperatorIdentifier {op = LE}
@@ -75 +74 @@ _OperatorName
-  ::= ">" ">" "="        as OperatorIdentifier {op = RightShiftAssign}
+  ::= ">" ">="           as OperatorIdentifier {op = RightShiftAssign}
@@ -77 +76 @@ _OperatorName
-  ::= ">" "="            as OperatorIdentifier {op = GE}
+  ::= ">="               as OperatorIdentifier {op = GE}
```

In `a < b || c < d || a >= b || c >= d`, neither `GE` token can close a speculative template opened at an earlier `<`. Preserve the precedence of `||`. Use `COMPARE` for `operator<=>`. A split shift can still span whitespace. In `value<C<int>>>=0` the final `GT GE` also permits a speculative `>>=`. Check that the comparison survives with both closing angles in its left operand.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -924,0 +925,39 @@
+	TEST_CASE(L"Comparisons and closing angles")
+	{
+		traceExpr(L"OrThree", L"a < b || c < d || a >= b");
+		traceExpr(L"OrGroup", L"(a < b) || c < d || a >= b || c >= d");
+		auto result = traceExpr(L"OrFour", L"a < b || c < d || a >= b || c >= d");
+		for (auto op : { CppOperators::GE, CppOperators::GE, CppOperators::LT })
+		{
+			auto node = RequireCppNode<CppBinaryExpr>(result);
+			TEST_ASSERT(node->op == CppOperators::Or);
+			TEST_ASSERT(RequireCppNode<CppBinaryExpr>(node->right)->op == op);
+			result = node->left;
+		}
+		TEST_ASSERT(RequireCppNode<CppBinaryExpr>(result)->op == CppOperators::LT);
+		auto check = [&](const wchar_t* label, const WString& input, CppOperators op)
+		{
+			TEST_ASSERT(RequireCppNode<CppBinaryExpr>(traceExpr(label, input))->op == op);
+		};
+		check(L"LessEqual", L"a <= b", CppOperators::LE);
+		check(L"GreaterEqual", L"a >= b", CppOperators::GE);
+		check(L"SplitShift", L"a > > b", CppOperators::RightShift);
+		check(L"LeftAssign", L"a <<= 1", CppOperators::LeftShiftAssign);
+		check(L"RightAssign", L"a >>= 1", CppOperators::RightShiftAssign);
+		WString code = L"value<C<int>>>=0";
+		auto nested = traceExpr(L"NestedComparison", code);
+		auto comparison = nested.Cast<CppBinaryExpr>();
+		if (auto choice = nested.Cast<CppTypeOrExprToResolve>())
+		{
+			for (auto candidate : choice->candidates)
+			{
+				auto binary = candidate.Cast<CppBinaryExpr>();
+				if (binary && binary->op == CppOperators::GE) comparison = binary;
+			}
+		}
+		TEST_ASSERT(comparison && comparison->op == CppOperators::GE);
+		AssertSource(code, comparison->left, L"value<C<int>>");
+		traceFile(L"ComparisonArgument", L"template<int N> using X = Flag<N >= 0>;");
+		traceFile(L"ClippingCondition", L"void f() { if (clip.x1 >= clip.x2 || x2 < clip.x1 || y2 < clip.y1 || x1 >= clip.x2 || y1 >= clip.y2) return; }");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MixedComparisons.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MixedComparisons.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MixedComparisons.txt
@@ -0,0 +1,13 @@
+void f(int a, int b, int c, int d)
+{
+    if (a < b || c < d || a >= b || c >= d) return;
+    if (a >= b || c < d || a < b || c >= d || a >= b) return;
+    a <<= 1;
+    a >>= 1;
+}
+template<bool> struct Flag {};
+template<int N> using Nonnegative = Flag<N >= 0>;
+template<int N> using Nonpositive = Flag<N <= 0>;
+template<class> struct C {};
+template<class> constexpr int value = 1;
+static_assert(value<C<int>>>=0);
```

Check the left-associated disjunction, genuine comparisons in template arguments and both shift assignments. Run the existing operator-name and fold cases for `<=`, `>=`, `<<=` and `>>=`, plus the `<=>` and `a > > b` controls. Compare trace counts with the original grammar after the execution-order repair. Record the two new tokens and the shift spelling in [Syntax Design](doc/cpp/SyntaxDesign.md).

## Ambiguous Classic-For Init-Statements

[Cases](doc/cpp/Cases_17.md#ambiguous-classic-for-init-statements) cover four pointer, seven reference and three template-id occurrences. The current branches construct competing `ForStatLoopCondition` objects even when only the tokens before the first semicolon differ.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
@@ -38,0 +39,5 @@ _ForInit
+_ForInit : TypeOrExprOrOthers
+  ::= !_Expr
+  ::= !_MultiVarsDecl
+  ;
+
@@ -40,3 +45 @@ _ForStatConditionPart
-  ::= ";" [_Expr:condition] ";" [_Expr:sideEffect] as ForStatLoopCondition
-  ::= _Expr:varsDecl ";" [_Expr:condition] ";" [_Expr:sideEffect] as ForStatLoopCondition
-  ::= _MultiVarsDecl:varsDecl ";" [_Expr:condition] ";" [_Expr:sideEffect] as ForStatLoopCondition
+  ::= [_ForInit:varsDecl] ";" [_Expr:condition] ";" [_Expr:sideEffect] as ForStatLoopCondition
```

A single nonempty rule returns either a declaration or an expression at their existing ambiguity-enabled common base. The caller owns the optional, both semicolons, the condition and the increment. Store a `TypeOrExprOrOthersToResolve` in `varsDecl`. The range alternative and the surrounding `ForStat` stay unchanged. This preserves overloaded-operator and dependent-name possibilities without a lookup heuristic.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -963,0 +964,8 @@
+	TEST_CASE(L"Declaration or expression in one for initializer")
+	{
+		traceFile(L"LoopAuto", L"void f() { for (auto* p = first; p; ++p) break; }");
+		traceFile(L"LoopPointer", L"void f() { for (T* p = first; p; ++p) break; }");
+		traceFile(L"LoopReference", L"void f() { for (T& y = x; ; ) break; }");
+		traceFile(L"LoopTemplate", L"void f() { for (Count<T> i = 0; i < 2; ++i) {} }");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/ClassicForInit.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/ClassicForInit.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/ClassicForInit.txt
@@ -0,0 +1,11 @@
+template<class T> using Count = int;
+template<class T> void walk(T* first, T& x)
+{
+    for (T* p = first; p; ++p) break;
+    for (T& y = x; ; ) break;
+    for (Count<T> i = 0; i < 2; ++i) {}
+    for (auto* p = first; p; ++p) break;
+    for (int i = 0, j = 1; i < j; ++i) {}
+    for (i = 0; i < 2; ++i) {}
+    for (;;) break;
+}
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp
@@ -4,0 +5,16 @@
+	TEST_CASE(L"Only the classic for initializer needs lookup")
+	{
+		for (WString init : { L"T* p = first", L"T& y = x", L"Count<T> i = 0" })
+		{
+			auto code = L"for (" + init + L"; keep; next) break;";
+			auto loop = RequireCppNode<CppForStat>(GetCppParser().Parse_Stat(code));
+			auto header = RequireCppNode<CppForStatLoopCondition>(loop->conditionPart);
+			auto choice = RequireCppNode<CppTypeOrExprOrOthersToResolve>(header->varsDecl);
+			AssertAmbiguousBranches<CppVariablesDeclaration, CppBinaryExpr>::AssertCandidates(choice->candidates);
+			for (auto candidate : choice->candidates) AssertSource(code, candidate, init);
+			AssertSource(code, header->condition, L"keep");
+			AssertSource(code, header->sideEffect, L"next");
+			RequireCppNode<CppBreakStat>(loop->stat);
+		}
+	});
+
```

Inspect the alternatives for `T* p = first` and `T& y = x`. The expression branches assign to a product and a bitwise AND respectively. For `Count<T> i = 0` the expression branch compares twice before assignment. Verify a single condition, increment and body, and a null initializer in `for (;;)`. Keep the existing range-for and selection tests.

## Function Bodies with Ambiguous Sizeof Conditions

[Cases](doc/cpp/Cases_17.md#function-bodies-with-ambiguous-sizeof-conditions) reproduce lines 106672 and 117623. The direct `if` with no `else` fails at `VarStatInit.stat`. The debugger showed two blocks containing the same comparison. One `SizeofExpr.argument` was a `QualifiedName` and the other a `ParenthesisExpr`.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -95 +95 @@ _PrimitiveExpr
-  ::= "(" _Expr:expr ")"                                                  as ParenthesisExpr
+  ::= ?(allow_group: "(" _Expr:expr ")")                                 as ParenthesisExpr
@@ -125,2 +125,2 @@ _ConstraintAnd
-  ::= !_QualifiedName_PrimitiveExpr
-  ::= _ConstraintAnd:left "&&" _QualifiedName_PrimitiveExpr:right as BinaryExpr {op = And}
+  ::= !(allow_group; !_QualifiedName_PrimitiveExpr)
+  ::= _ConstraintAnd:left "&&" !(allow_group; _QualifiedName_PrimitiveExpr:right) as BinaryExpr {op = And}
@@ -138,6 +138,6 @@ _PostfixUnaryExpr
-  ::= _PostfixUnaryExpr:left "." _AccessName:right as BinaryExpr {op = Member}
-  ::= _PostfixUnaryExpr:left "->" _AccessName:right as BinaryExpr {op = Pointer}
-  ::= _PostfixUnaryExpr:operand "++" as PostfixUnaryExpr {op = Increase}
-  ::= _PostfixUnaryExpr:operand "--" as PostfixUnaryExpr {op = Decrease}
-  ::= _PostfixUnaryExpr:operand "[" _Expr:index "]" as IndexExpr
-  ::= _PostfixUnaryExpr:operand "(" {_Expr_Argument:arguments ; ","} ")" as CallExpr {kind = Parenthesis}
+  ::= !(allow_group; _PostfixUnaryExpr:left) "." _AccessName:right as BinaryExpr {op = Member}
+  ::= !(allow_group; _PostfixUnaryExpr:left) "->" _AccessName:right as BinaryExpr {op = Pointer}
+  ::= !(allow_group; _PostfixUnaryExpr:operand) "++" as PostfixUnaryExpr {op = Increase}
+  ::= !(allow_group; _PostfixUnaryExpr:operand) "--" as PostfixUnaryExpr {op = Decrease}
+  ::= !(allow_group; _PostfixUnaryExpr:operand) "[" _Expr:index "]" as IndexExpr
+  ::= !(allow_group; _PostfixUnaryExpr:operand) "(" {_Expr_Argument:arguments ; ","} ")" as CallExpr {kind = Parenthesis}
@@ -183 +183 @@ _SizeofExpr
-  ::= _SizeOfPrefix _PostfixUnaryExpr:argument as SizeofExpr
+  ::= _SizeOfPrefix !(!allow_group; _PostfixUnaryExpr:argument) as SizeofExpr
@@ -185 +185 @@ _SizeofExpr
-  ::= _SizeOfPrefix "(" _Type:argument ")" as SizeofExpr
+  ::= _SizeOfPrefix "(" _TypeOrExpr:argument ")" as SizeofExpr
@@ -208 +208 @@ _PrefixUnaryExpr
-  ::= !_PostfixUnaryExpr
+  ::= !(allow_group; !_PostfixUnaryExpr)
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
@@ -1 +1 @@
-switch allow_GT, allow_global, allow_brace, !allow_unnamed_bitfield;
+switch allow_GT, allow_global, allow_brace, !allow_unnamed_bitfield, allow_group;
```

A complete pair of `sizeof` parentheses now owns one `_TypeOrExpr`. A plain name has one spelling with its role deferred. Genuinely different type and expression trees can still be represented inside the operand. Exclude a standalone group only at the top of the competing postfix path. Re-enable grouping on its left operand so `sizeof (p)[i]` still takes the subscript. Ordinary unary expressions and constraints restore the default. Leave `BlockStat`, the body field and nearest-`else` priority intact.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -971,0 +972,22 @@
+	TEST_CASE(L"Keep sizeof operands local to the if condition")
+	{
+		traceFile(L"SizeofBuiltin", L"template<class T> void f() { if (sizeof(int) > 0) {} }");
+		traceFile(L"SizeofElse", L"template<class T> void f() { if (sizeof(T) > 0) {} else {} }");
+		traceFile(L"SizeofParens", L"template<class T> void f() { if ((sizeof(T) > 0)) {} }");
+		WString code = L"template<class T> void f() { if (sizeof(T) > 0) {} }";
+		auto file = traceFile(L"SizeofBare", code);
+		auto top = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
+		auto fn = FirstPart(RequireCppNode<CppVariablesDeclaration>(top->decl));
+		auto body = RequireCppNode<CppVarStatInit>(fn->init)->stat;
+		TEST_ASSERT(body->statements.Count() == 1);
+		auto branch = RequireCppNode<CppIfElseStat>(body->statements[0]);
+		auto cond = RequireCppNode<CppBinaryExpr>(branch->condition);
+		auto size = RequireCppNode<CppSizeofExpr>(cond->left);
+		AssertName(size->argument, CppQualifiedNameKinds::Context, { L"T" });
+		AssertSource(code, size, L"sizeof(T)");
+		traceFile(L"SizeofConstexpr", L"template<class T> void f() { if constexpr (sizeof(T) < sizeof(unsigned int)) {} }");
+		traceExpr(L"SizeofIndex", L"sizeof (p)[i]");
+		traceExpr(L"SizeofMember", L"sizeof (x).member");
+		traceExpr(L"SizeofCall", L"sizeof (fn)(x)");
+	});
+
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/SizeofConditions.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/SizeofConditions.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/SizeofConditions.txt
@@ -0,0 +1,24 @@
+template<class T> void f() { if (sizeof(T) > 0) {} }
+template<class T, class U> void convert()
+{
+    if constexpr (sizeof(T) > sizeof(U)) { return; }
+}
+template<class T> void ceil()
+{
+    if constexpr (sizeof(T) < sizeof(unsigned int)) {}
+}
+template<class T> void control()
+{
+    if (sizeof(T) > 0) {} else {}
+    if ((sizeof(T) > 0)) {}
+    if (sizeof(int) > 0) {}
+}
+void postfix() {
+    sizeof (x).member;
+    sizeof (p)[i];
+    sizeof (fn)(x);
+    sizeof (n)++;
+    sizeof (*p);
+    sizeof ((a + b));
+    sizeof (int) * p;
+}
```

Check that `sizeof (int) * p` is multiplication, `sizeof (fn)(x)` contains a call and both forms of `sizeof...` keep their pack token. Verify `sizeof(int())` and `sizeof(int(a))` retain the distinctions in [the operand cases](doc/cpp/Cases_Improvement.md#type-id-and-expression-ambiguity). Review the generated switch variants and compare the existing `SizeofA`, nested-if and constraint traces for unexpected growth.

### Combined verification

- Regenerate through the [project verification sequence](Project.md#projects-for-verification). Run the listed projects in order, rebuilding at the prescribed points, then prepare and build the TypeScript checks. Keep manually edited files, generated artifacts, AST output and logs in their designated commits.
- Compare the baseline and new traces for unchanged syntax. Check the case files and the original spellings in [Current Progress](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-vlpposi). Verify that repeated runs give stable outputs. Update [Syntax Design](doc/cpp/SyntaxDesign.md) and the [execution-order documentation](doc/AmbiguityAndAstExecution.md) for the accepted changes.
- Run the first unchecked input, `VlppOS.i`, in Release x64. Leave it unchecked until the unmodified file succeeds. Preserve the progress history and apply the status rules below.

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

Run Release x64 on all 193,945 lines of `VlppOS.i` (SHA-256 `7003F4D93A699200B34F6CFE0EA5345C840EDA5998C062B28C53151858092C52`). Preserve the file and check the digest again after the experiment. Measure recognition independently for each of the 17 groups and their controls. Save the surviving forks, merges and object boundaries before changing the grammar. Exercise the replay repair with the old tables and small independent grammars, including a bypass, two merges sharing a fork and regions sharing a start. Verify all alternatives, ordering, instruction ranges and stack balance.

With regenerated tables check the declaration fixtures, focused AST and source-range assertions, negative inputs, JSON round trips and replay listings. Compare peak paths, trace and return-stack allocations, and existing trace IDs. Keep only changes with acceptable cost. Run all twelve projects and the five generator rebuilds in the prescribed order, check for leaks and skips, run TypeScript preparation and build, repeat outputs for stability, then run the original file in Release x64.

All 34 patch blocks passed the combined cached check. The original Release x64 run stopped on `final` at (48783,30) with exit code 1. Temporary probes in <VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp measured 73 examples and controls before regeneration. The graph capture and existing tests passed 1,114/1,114. A second run under CDB executed those graphs separately. The nested specialization and its three-declaration version hit an invalid pool index. The array, delegating initializer, triple call, qualified element and disjunctions overshot the target. Both local cases failed on duplicate dictionary keys. With only the second parameter named, CDB stopped on stack overflow 0xC00000FD. Frames 5 and 9 were building the same region at the shared-prefix call. All three ambiguous loops reached assembly and failed on ForStatLoopCondition. The direct and constexpr sizeof tests reached assembly and failed on VarStatInit.stat.

#### Original recognition and surviving graph

The labels refer to the inputs above. FirstFinal uses `class HttpRequestConnection final {};` and ThreePart combines the first three lines of the partial specialization fixture. Numbers are dense execution positions. F gives a fork and each successor/next junction. M gives the ambiguity number, owner->merge, [start:prefix,end:-postfix], any overridden region and the next junction. Straight runs are compressed. A rejected count covers only the prefix.

```text
!NestedClassHead rejected peak=13 traces=25 stacks=22
!NestedClassFinal rejected peak=13 traces=25 stacks=22
!PartialClassFinal rejected peak=36 traces=110 stacks=115
!ConstraintOnly accepted peak=14 traces=77 stacks=64
!DefaultOnly accepted peak=11 traces=54 stacks=36
!ConstrainedDefault rejected peak=14 traces=59 stacks=62
!ReturnConstrainedDefault rejected peak=36 traces=157 stacks=134
!PointPlain accepted peak=22 traces=75 stacks=65
!PointComma rejected peak=22 traces=55 stacks=65
!LambdaPlain accepted peak=24 traces=33 stacks=25
!StaticWithParameters rejected peak=3 traces=8 stacks=24
!StaticNoParameters rejected peak=1 traces=3 stacks=21
!StaticGeneric rejected peak=10 traces=42 stacks=45
!PragmaNext accepted peak=36 traces=114 stacks=82
!PragmaEnd rejected peak=36 traces=90 stacks=72
!BindingArray accepted peak=22 traces=117 stacks=101
!BindingConst rejected peak=6 traces=12 stacks=14
!BindingRange rejected peak=11 traces=46 stacks=87
!BindingLambda accepted peak=25 traces=60 stacks=46
!LiteralPlain accepted peak=23 traces=24 stacks=21
!LiteralView rejected peak=23 traces=24 stacks=21
!LiteralPair rejected peak=23 traces=24 stacks=21
!LiteralInteger rejected peak=22 traces=23 stacks=20
!DesignatorsPlain accepted peak=22 traces=75 stacks=65
!DesignatorsMixed rejected peak=7 traces=9 stacks=23
!DesignatorsNested rejected peak=10 traces=19 stacks=21
!BasePlain accepted peak=11 traces=36 stacks=23
!VirtualFirst rejected peak=11 traces=18 stacks=18
!AccessFirst accepted peak=14 traces=46 stacks=31
!LocalOrdinaryName accepted peak=27 traces=148 stacks=139
!LocalFinalName rejected peak=11 traces=39 stacks=52
!MemberFinal rejected peak=8 traces=11 stacks=25
!VirtSpecifiers rejected peak=11 traces=15 stacks=14
!ElaboratedFinal rejected peak=11 traces=15 stacks=14
!NestedPartialControl accepted peak=364 traces=1454 stacks=1319
F 3 > 4/17 12/17
F 18 > 19/32 27/32
M 0 3->17 [3:2,17:-1] >18
M 1 18->32 [18:1,32:-1] >143
!ArrayPartialControl accepted peak=156 traces=787 stacks=745
F 3 > 4/17 12/17
F 43 > 44/124 78/124
M 0 3->17 [3:2,17:-1] >43
M 1 43->124 [39:0,125:-1] >200
!NestedPartialValue accepted peak=254 traces=966 stacks=621
F 3 > 4/17 12/17
F 18 > 19/32 27/32
F 45 > 46/66 158/241
F 66 > 67/241 112/248
M 0 3->17 [3:2,17:-1] >18
M 1 18->32 [18:1,32:-1] >45
M 2 45->241 [43:0,241:-1] >248
M 3 45->248 [41:0,248:-1] >256
!ArrayPartialValue accepted peak=106 traces=575 stacks=463
F 3 > 4/17 12/17
F 43 > 44/124 78/112
F 112 > 113/124 170/221
M 0 3->17 [3:2,17:-1] >43
M 1 43->124 [39:0,125:-1] >221
M 2 43->221 [36:0,221:-1] >229
!DelegatingControl accepted peak=126 traces=644 stacks=573
F 17 > 18/20 127/141
F 20 > 21/185 62/185
F 141 > 142/185 194/263
M 0 17->185 [16:0,265:-1] >263
M 1 17->263 [16:0,265:-1] +0 >325
!DelegatingNested accepted peak=63 traces=432 stacks=301
F 16 > 17/19 126/140
F 19 > 20/184 61/184
F 140 > 141/184 220/318
M 0 16->184 [15:0,194:-1] >318
M 1 16->318 [14:0,319:-1] >331
!ConsumeTwo accepted peak=70 traces=315 stacks=201
F 9 > 10/12 103/117
F 12 > 13/191 46/191
F 117 > 118/191 153/191
M 0 9->191 [8:0,201:-1] >221
!ConsumeThree accepted peak=142 traces=650 stacks=424
F 9 > 10/12 222/236
F 12 > 13/15 90/96
F 15 > 16/158 54/193
F 96 > 97/158 161/193
F 236 > 237/239 337/385
F 239 > 240/385 282/385
M 0 12->158 [8:0,395:-1] >385
M 1 12->193 [11:0,194:-1] >385
M 2 9->385 [8:0,395:-1] +0 >415
!QualifiedElementControl accepted peak=126 traces=681 stacks=659
F 25 > 26/28 137/151
F 28 > 29/197 70/197
F 151 > 152/197 206/277
M 0 25->197 [24:0,279:-1] >277
M 1 25->277 [24:0,279:-1] +0 >324
!QualifiedElement accepted peak=69 traces=436 stacks=362
F 24 > 25/27 136/150
F 27 > 28/196 69/196
F 150 > 151/196 209/286
M 0 24->196 [23:0,206:-1] >286
M 1 24->286 [22:0,287:-1] >307
!OneDefaultNT accepted peak=70 traces=243 stacks=159
F 3 > 4/17 12/17
F 18 > 19/53 40/53
F 54 > 55/104 77/104
F 113 > 114/129 121/129
M 0 3->17 [3:2,17:-1] >18
M 1 18->53 [18:1,53:-1] >54
M 2 54->104 [54:1,104:-1] >113
M 3 113->129 [110:0,129:-1] >137
!NamedDefaultNT accepted peak=20 traces=258 stacks=211
F 3 > 4/17 12/17
F 18 > 19/53 40/53
F 54 > 55/108 79/108
F 109 > 110/163 134/163
F 172 > 173/188 180/188
M 0 3->17 [3:2,17:-1] >18
M 1 18->53 [18:1,53:-1] >54
M 2 54->108 [54:1,108:-1] >109
M 3 109->163 [109:1,163:-1] >172
M 4 172->188 [169:0,188:-1] >196
!FirstNamedNT accepted peak=70 traces=316 stacks=225
F 3 > 4/17 12/17
F 18 > 19/53 40/53
F 54 > 55/108 79/108
F 109 > 110/159 132/159
F 168 > 169/184 176/184
M 0 3->17 [3:2,17:-1] >18
M 1 18->53 [18:1,53:-1] >54
M 2 54->108 [54:1,108:-1] >109
M 3 109->159 [109:1,159:-1] >168
M 4 168->184 [165:0,184:-1] >192
!SecondNamedNT accepted peak=90 traces=482 stacks=425
F 3 > 4/17 12/17
F 18 > 19/53 40/53
F 54 > 55/63 149/156
F 63 > 64/235 136/257
F 156 > 157/235 238/257
F 258 > 259/312 283/312
F 322 > 323/338 330/338
M 0 3->17 [3:2,17:-1] >18
M 1 18->53 [18:1,53:-1] >54
M 2 54->235 [54:1,235:-1] >315
M 3 54->257 [54:1,257:-1] >258
M 4 258->312 [258:1,312:-1] >315
M 5 54->315 [3:0,315:-1] >322
M 6 322->338 [319:0,338:-1] >346
!NestedDeclNamespace accepted peak=72 traces=293 stacks=253
F 3 > 4/17 12/17
F 18 > 19/32 27/32
M 0 3->17 [3:2,17:-1] >18
M 1 18->32 [18:1,32:-1] >93
!NestedDeclShallow accepted peak=143 traces=744 stacks=582
F 15 > 16/18 130/135
F 18 > 19/265 60/265
F 135 > 136/260 189/260
M 0 135->260 [14:0,262:-2] >265
M 1 15->265 [14:0,267:-1] >277
!NestedDeclLocal accepted peak=284 traces=1364 stacks=1010
F 15 > 16/18 270/275
F 18 > 19/21 106/112
F 21 > 22/470 70/145
F 112 > 113/145 187/470
F 275 > 276/278 383/420
F 278 > 279/465 339/420
M 0 18->145 [17:0,146:-1] >470
M 1 275->420 [14:0,428:-2] >465
M 2 275->465 [14:0,467:-2] >470
M 3 15->470 [14:0,472:-1] >482
!NestedDeclCall accepted peak=284 traces=2516 stacks=1742
F 15 > 16/18 592/597
F 18 > 19/21 214/220
F 21 > 22/64 178/253
F 64 > 65/131 91/131
F 220 > 221/253 402/468
F 277 > 278/344 304/344
F 468 > 469/535 495/535
F 597 > 598/600 812/849
F 600 > 601/647 768/849
F 647 > 648/714 674/714
F 881 > 882/948 908/948
M 0 64->131 [63:0,141:-1] >1006
M 1 18->253 [17:0,254:-1] >277
M 2 277->344 [276:0,354:-1] >1006
M 3 468->535 [467:0,545:-1] >1006
M 4 647->714 [646:0,724:-1] >1001
M 5 597->849 [14:0,857:-2] >881
M 6 881->948 [880:0,958:-1] >1001
M 7 597->1001 [14:0,1003:-2] >1006
M 8 15->1006 [14:0,1008:-1] >1018
!OrThree accepted peak=141 traces=513 stacks=287
F 2 > 3/181 92/127
F 127 > 128/181 206/277
M 0 2->181 [1:0,181:-0] >277
M 1 2->277 [1:0,280:-0] >280
!OrGroup accepted peak=91 traces=529 stacks=356
F 61 > 62/82 269/377
F 82 > 83/377 176/377
M 0 61->377 [1:0,380:-0] >380
!OrFour accepted peak=183 traces=934 stacks=507
F 2 > 3/12 260/295
F 12 > 13/203 111/157
F 157 > 158/203 228/443
F 295 > 296/316 505/613
F 316 > 317/386 411/443
M 0 12->203 [4:0,207:-1] >386
M 1 2->386 [1:0,386:-0] >613
M 2 2->443 [1:0,443:-0] >613
M 3 2->613 [1:0,616:-0] >616
!ComparisonArgument accepted peak=25 traces=115 stacks=76
!ClippingCondition accepted peak=200 traces=1302 stacks=746
F 72 > 73/105 403/447
F 105 > 106/346 236/291
F 291 > 292/346 371/636
F 447 > 448/491 716/851
F 491 > 492/570 604/636
M 0 105->346 [74:0,350:-1] >570
M 1 72->570 [14:0,865:-1] >851
M 2 72->636 [14:0,865:-1] +1 >851
M 3 72->851 [16:0,855:-2] >875
!LoopAuto accepted peak=29 traces=172 stacks=142
!LoopPointer accepted peak=55 traces=282 stacks=236
F 20 > 21/217 113/217
M 0 20->217 [16:0,217:-1] >236
!LoopReference accepted peak=54 traces=171 stacks=126
F 20 > 21/113 61/113
M 0 20->113 [16:0,113:-1] >132
!LoopTemplate accepted peak=55 traces=393 stacks=314
F 17 > 18/266 133/266
M 0 17->266 [16:0,266:-1] >285
!SizeofBuiltin accepted peak=23 traces=130 stacks=137
F 3 > 4/17 12/17
M 0 3->17 [3:2,17:-1] >92
!SizeofElse accepted peak=46 traces=230 stacks=214
F 3 > 4/17 12/17
F 34 > 35/159 87/159
M 0 3->17 [3:2,17:-1] >34
M 1 34->159 [33:0,161:-1] >174
!SizeofParens accepted peak=74 traces=292 stacks=202
F 3 > 4/17 12/17
F 35 > 36/144 80/144
M 0 3->17 [3:2,17:-1] >35
M 1 35->144 [35:2,144:-1] >170
!SizeofConstexpr accepted peak=48 traces=264 stacks=278
F 3 > 4/17 12/17
F 35 > 36/170 93/170
M 0 3->17 [3:2,17:-1] >35
M 1 35->170 [32:0,170:-2] >181
!SizeofIndex accepted peak=37 traces=119 stacks=101
!SizeofMember accepted peak=37 traces=101 stacks=84
!SizeofCall accepted peak=37 traces=119 stacks=101
!UnnamedDefaultNT accepted peak=238 traces=718 stacks=497
F 3 > 4/17 12/17
F 18 > 19/53 40/53
F 54 > 55/63 147/154
F 63 > 64/231 134/253
F 154 > 155/231 234/253
F 254 > 255/304 277/304
F 314 > 315/330 322/330
M 0 3->17 [3:2,17:-1] >18
M 1 18->53 [18:1,53:-1] >54
M 2 54->231 [54:1,231:-1] >307
M 3 54->253 [54:1,253:-1] >254
M 4 254->304 [254:1,304:-1] >307
M 5 54->307 [3:0,307:-1] >314
M 6 314->330 [311:0,330:-1] >338
!SizeofBare accepted peak=46 traces=225 stacks=202
F 3 > 4/17 12/17
F 34 > 35/155 85/155
M 0 3->17 [3:2,17:-1] >34
M 1 34->155 [32:0,155:-2] >166
!FirstFinal rejected peak=11 traces=15 stacks=14
!ThreePart accepted peak=254 traces=1092 stacks=713
F 56 > 57/70 65/70
F 71 > 72/85 80/85
F 106 > 107/120 115/120
F 121 > 122/135 130/135
F 148 > 149/169 261/344
F 169 > 170/344 215/351
M 0 56->70 [56:2,70:-1] >71
M 1 71->85 [71:1,85:-1] >106
M 2 106->120 [106:2,120:-1] >121
M 3 121->135 [121:1,135:-1] >148
M 4 148->344 [146:0,344:-1] >351
M 5 148->351 [144:0,351:-1] >359
!NestedComparison accepted peak=65 traces=230 stacks=161
F 2 > 3/117 53/117
M 0 2->117 [1:0,120:-0] >120
```

# PROPOSALS

- No.1 Route replay by reachable merges and factor the C++ grammar [CONFIRMED]

## No.1 Route replay by reachable merges and factor the C++ grammar

The original three-declaration graph forks at 148 and 169. Both routes through 344 belong to the inner object. The exit at 215 reaches 351 directly. Likewise the qualified element can reach 286 through 209 without reaching 196. A topological comparison alone admits both wrong exits. The two defaults have distinct regions at 54, and the local declaration has two regions at 275. Associate paths with the requested merge, retain all starts, and pass the active region through shared prefixes. When a nested object is selected, the enclosing walk must also emit the paths that avoid its merge exactly once. A range ending inside a predecessor needs the predecessor actually reached on that path.

Then use the supplied grammar and AST changes as one proposal. Reserve comparison tokens for adjacent punctuation, share type and expression names and parameter declarations, and keep lookup choices local to initializer lists, loop initializers and sizeof operands. Reuse declaration, declarator and expression rules for the ten rejected syntax groups. Check empty final and abstract definitions separately from elaborated declarations.

### CODE CHANGE

Replace the single nested chain in <VlppParser2 repo>/Source/TraceManager/TmRa_BuildExecutionOrder.cpp and its private guidance records in TraceManager.h with a region walk. Mark compressed segments backwards from the destination, cache them on demand for overlapping forks, and partition the enclosing paths at nested merges. Keep the linear instruction and step tree contracts and the range checks. Retain distinct same-start regions and the merge history of each range. Exercise the unchanged C++ tables first and add focused parser regressions. Apply the supplied grammar, AST and test hunks after this check, adjust them for the observed candidates, regenerate and update the owning design and gap documents.

The first replay run removed the old five order failures on the reduced inputs. The longer clipping condition exposes an extra overlap. Merges 570 and 636 report a range ending at 865, beyond merge 851 at the same fork. That last merge resolves a more local object from 16 to 855 and covers all incoming arms. Select the local range so its single common parent is built once. Validate the generated instruction stream with a temporary untyped slot receiver as well as the old generated assembler. The old schema cannot wrap competing generic argument lists, headers or braced initializers.

Before changing the grammar, the second run passed 1,114/1,114 tests with all original fork and merge records unchanged. Every ambiguous probe reached the end of slot replay. The nested partial had two GenericArguments and two declarator choices, the qualified element and delegating call each had three inner alternatives and two list partitions, and the two unnamed defaults had two GenericHeader candidates. The local statement had four candidates. The full clipping condition resolved groups of two and five. The old typed assembler still rejected the unsupported list/header, loop and block alternatives as expected. All previous C++ JSON and instruction listings were unchanged.

In the independent GenericAmbiguity parser, `f(a<b>(c),d>(e))` has merges 58 and 118 at fork 6. The shorter region resolves a call and a comparison. The escape places the comma inside the template list. In `f(a<b<c>(d),e>(f))` two starts at 6 end at 130 and 249, with another merge at 266. Keep the assertions in <VlppParser2 repo>/Test/UnitTest/ParserTest_ParserGen_Generated/TestParser_Generated.cpp and remove the temporary graph probes.

The independent two C++ parser regressions passed. The existing Feature_BO BO_1 case exposed a third kind of overlap. CDB showed merge 4 choosing the end of a different arm at 7. Only merge 11 gathers all three alternatives. Require the reporting merge to dominate the proposed end segment before treating it as an independent nested choice. This also recognizes the earlier non-dominating merges in the clipping case. Continue to enumerate their paths under the common choice.

The proposed allow_group switch moved the recursive postfix clauses into a combined rule that calls the enabled variant. The variant calls the combined rule back, so compact NFA construction correctly reports indirect left recursion. Instead use a single parenthesized expression rule, available to the prefix and constraint entries and as the left operand of a postfix operation. The sizeof postfix entry excludes a lone group. Keep direct left recursion and avoid an extra switch family.

The first generated Release parser recognizes the entire input and reaches an incompatible VarStatInit.stat. Locate the surviving alternatives during assembly and reduce that case. Bare braces cannot follow a relational operator any more, so move the three A<B>{...} controls from the ambiguous list into the ordinary expression list. In the generic parser, Generic_Ambiguous4 shows a call followed immediately by a second merge of the very same result slot. Flatten this intermediate merge when there are no instructions between the two ends, retaining all four peer candidates and the genuine nested choice on the last arm. Verify against the independently maintained baseline.

The independent parser now passes 477 tests. The existing Console assertion confirms the extra elaborated-variable candidate. Split class-key names at the beginning of a declaration from ordinary qualified bases. For a variable immediately after a class-key name, handle an undecorated final or abstract identifier separately. It still accepts assignment, parentheses, suffixes and comma tails. Reserve immediate braces or a base colon for the definition. Share the ordinary declarator suffixes and the function-definition and comma-tail rules. Check this at both declaration entries and measure the cost on unchanged examples.

Add explicit checks outside the trace handlers for the rejected comma, designator and binding forms. Check the expression tree at the left of each loop assignment and the empty initializer. Exercise sizeof postfix operands, packs, the ambiguous function type and the cast with a named argument. Inspect nested list partitions, default ranges, contextual names and the original spellings in the traced fixtures.

The large input failed at the end of memcpy_s on line 25524. The first ambiguous call in a block reduced as part of two copies of the block. In the small example with bad(), the Stat field return 677 had separate stack records 70 and 122, pushed from 44 and 50. The added pragma tail shares an initial rule with a statement prefix, so prefix merging also moved other statement continuations. Give the tail a distinct entry, as with the two declaration attribute positions. The Count<T> loop had the same effect from the shared range and classic header prefixes. The ForInit return 1249 came from 98 and 38, whereas both pointer readings returned through stack 32 from 38. Use separate header entry rules beginning with the opening tokens. Keep the condition fields and their ranges inside the parentheses and the statement in a single continuation. This lets the initializer and statement finish before their parents without changing return-stack sharing globally.

The adjusted stack records now merge at token 13 in Count<T> i = 0 and at the statement semicolon in the block probes. Both declaration entries select ClassDeclaration on the empty heads. Function_ResolveWithTypeAlias.txt uses G((U){}). Retain the existing explicit C-style cast with a brace operand as a dedicated alternative after the cast type. Keep the ordinary binary operand grammar free of bare lists. Remove the temporary receiver and token diagnostics.

The original declaration corpus passes again. Replace the obsolete positive trace T*{a} with T*U{a}, which really can multiply a constructed value. Keep T*{a} as a rejection. Add direct assertions on the discovered constrained function, constrained default and binding fixtures.

Release x64 parsed the original 193,945 lines with exit code zero. The focused SharedParameter output still wraps class T in a choice between Class and OrdinaryGenericParameter. Keep a plain class-key plus identifier in the keyword parameter route when it has no declarator. An elaborated class with a declarator, template arguments, a qualification, or a struct or union key still works as a type. Move elaborated classes to the type-only view and share the ordinary name base again. The first comparison showed 2,078 allocated traces for ArgumentLambda against 1,546, so measure this factoring before accepting it.

UsingTypes.txt also needs elaborated names on friend declarations. Keep the shared qualified-name entry for friend and expression consumers and expose elaborated names explicitly to the type entry. Preserve one route in the type-or-expression union. Add paired traces for literal suffixes, class specifier boundaries, designator ranges and base packs.

All 1,177 tests now pass with trace text temporarily disabled. However, placing separate class identifier rules on the primary name path took ClassHeadPlain from 11/27/17 to 35/51/69 and comparisons with calls grew. Combine the three class keys into one direct name rule on that path and limit the exceptional class parameter view to generic headers. Keep one shared name entry for types and expressions. Strengthen the traced AST and range checks for the two list partitions and sizeof.

Combining the class keys cuts ClassHeadPlain to 17/33/23. The remaining increases affect ordinary calls and comparisons. The parenthesized rule is reachable by two paths from the prefix entry, which can trigger cross-rule prefix expansion even for unrelated tokens. Inline the standalone group there, retaining the shared operand form for postfix operators and constraints, and compare the same 106 accepted controls. Also assert the precise declaration, relational, comma and shift readings of the nested local name.

Inlining the group duplicated work and raised CompareParens to 2,004 traces. Discard that variant. Specialize only the direct postfix recursion with allow_group. In the ordinary variant the standalone group is a base. In the sizeof variant a parenthesized operand can start the first suffix. Leave the recursive call in its own variant so it cannot induce indirect left recursion.

The switch variant generated without recursion but used 29,461 traces across the controls. The single shared parenthesis rule was cheaper at 29,040. Restore it. The old CompareLeft return stack reduced a name into PostfixUnaryExpr, while the revised one lifted that choice through the entire precedence ladder to BExpr_NoComma. Separate assignment expressions from the initial brace check and restore braces after the entry token. A simple requirement can contain x = {} while its initial brace still starts a compound requirement.

The extra assignment wrapper increased work, so remove it. Test the direct-recursion switch with the standalone group in PrimitiveExpr as in the original design. This keeps all ordinary postfix bases together and the separate parenthesis entry is used only for a required postfix continuation after sizeof.

The ordinary group in PrimitiveExpr did not restore the old prefix. Return to the smaller shared group. The initial-brace switch was also propagated through every recursive assignment, leaving the simple expression base in a separate combined variant. Test keeping that switch at the full-expression entry. Share a switch-independent assignment ladder between comma-free and full expressions and permit the list after an assignment operator.

Remove the two unused allow_brace settings at comma-free API entries reported by PushedSwitchIsNotTested. The switch still guards the start of a simple requirement.

The shared assignment ladder brings the 106 controls to 27,004 traces and 17,497 stack records from 26,735 and 17,341. ArgumentLambda now needs 1,476 traces and CompareParens 555, both below baseline. Keep that arrangement. Compare the common ordinary-name entry on its own with the current combined class-key entry, now that the class-key productions have been simplified. Check specialization targets, right-hand names and array alternatives in the discovered partial-specialization file.

The final factoring uses 26,841 traces and 17,200 stack records with a maximum peak of 246 over the original controls. Keep it. In the replay review, skip the active record before inspecting its end, consume only the remaining prefix when a nested region starts in the same fork successor, and reuse each shared step on its last visit. The previous post-increment compared a zero-based visit number to a one-based copy count and always allocated an unnecessary last copy. Retain the range and missing-branch checks. Restore the regular trace and instruction handlers before full verification.

The final changes add 18 declaration inputs, 85 traced inputs, negative tests and two small independent replay tests. Updated <VlppParser2 repo>/doc/AmbiguityAndAstExecution.md and <VlppParser2 repo>/doc/cpp/SyntaxDesign.md with the accepted execution and AST contracts. Removed resolved examples from the gap lists and kept the historical reproductions under Current Progress in <VlppParser2 repo>/.github/Jobs/job.experiment-cpp.prompt.md.

### CONFIRMED

Release x64 accepted the original 193,945 lines of `VlppOS.i` and returned 0. SHA-256 before and after was `7003F4D93A699200B34F6CFE0EA5345C840EDA5998C062B28C53151858092C52`. The original run failed at line 48,783, column 30. All ten recognition gaps, five execution-order failures and two assembly failures have passing coverage. Marked the 17 headings fixed and checked only this input. No new unsupported syntax or unresolved parser generator crash was observed.

#### Replay and AST checks

The saved graphs separate recognition from execution. With the original C++ grammar, the repaired walk reproduced the same forks and merges and completed slot replay, including the paths that disappear with the new tokens. Backward marking selects the exits reaching each merge. The enclosing walk takes the remaining exits once, with their shared prefix. Carrying the active region through the prefix removes self-entry while allowing siblings. The independent short and long argument tests check two outer choices, the inner calls and comparisons, and the source boundaries of each. A reporting merge can resolve its own object only when it dominates that object's end. The unchanged external parser baselines cover adjacent peer merges as well as nested choices.

The regenerated parser keeps one qualified class name, including its template arguments, and retains contextual identifiers. The tests check each binding, literal suffix, designator, base specifier, lambda and constrained default, including rejected delimiters and ownership of the last pragma. Comparison tokens separate the specialization from its initializer. The delegating constructor has two arguments and the nested call has one. The qualified initializer keeps the one-element template reading and the two-element comparison and shift reading. Both default ranges and their separator survive. The local statement retains the declaration of `h` and the comma expression with its shift. For a classic loop, the pointer, reference and template-id alternatives share the remaining header and body. A complete `sizeof` group owns the operand once. Subscript, member and call continuations, packs, ambiguous function types and casts still have their own tests.

Of the 101 pre-existing C++ JSON files, 60 changed. Comparing parsed trees after accounting for schema fields, braced lists, qualified class names and candidate order leaves five files where duplicate parameter readings collapsed and one changed multiplication input. The old `T*{a}` is covered as a rejection. Its positive replacement `T*U{a}` multiplies by a constructed value. The external parsers retained all 424 JSON baselines and instruction listings. Changes to their last trace phase reflect replay step allocation and slicing. Removed stale second and third phase logs for cases now finished in the first phase.

#### Recognition cost

Each cell gives peak concurrent paths, allocated traces and return-stack records in that order. The original graph capture above includes the partial counts for stopped inputs. Only complete recognitions enter the cost totals. The two additional original probes, FirstFinal and ThreePart, exercise the exact first failure and the combined declarations. Their spellings are covered by the full input and declaration cases. The following 71 pairs use identical source text on both sides.

| Group and probe | Original | Final |
| --- | ---: | ---: |
| 1. NestedClassHead | stopped | 19/53/28 |
| 1. NestedClassFinal | stopped | 19/68/44 |
| 1. PartialClassFinal | stopped | 36/157/156 |
| 2. ConstraintOnly | 14/77/64 | 17/80/60 |
| 2. DefaultOnly | 11/54/36 | 17/61/43 |
| 2. ConstrainedDefault | stopped | 17/84/61 |
| 2. ReturnConstrainedDefault | stopped | 36/166/116 |
| 3. PointPlain | 22/75/65 | 22/77/66 |
| 3. PointComma | stopped | 22/79/66 |
| 4. LambdaPlain | 24/33/25 | 23/32/24 |
| 4. StaticWithParameters | stopped | 23/35/25 |
| 4. StaticNoParameters | stopped | 23/30/23 |
| 4. StaticGeneric | stopped | 24/105/85 |
| 5. PragmaNext | 36/114/82 | 36/128/90 |
| 5. PragmaEnd | stopped | 36/115/81 |
| 6. BindingArray | 22/117/101 | 22/103/86 |
| 6. BindingConst | stopped | 26/55/44 |
| 6. BindingRange | stopped | 25/119/140 |
| 6. BindingLambda | 25/60/46 | 24/59/45 |
| 7. LiteralPlain | 23/24/21 | 22/23/20 |
| 7. LiteralView | stopped | 23/26/21 |
| 7. LiteralPair | stopped | 23/32/23 |
| 7. LiteralInteger | stopped | 22/25/20 |
| 8. DesignatorsPlain | 22/75/65 | 22/77/66 |
| 8. DesignatorsMixed | stopped | 22/98/76 |
| 8. DesignatorsNested | stopped | 27/113/84 |
| 9. BasePlain | 11/36/23 | 17/41/28 |
| 9. VirtualFirst | stopped | 17/42/28 |
| 9. AccessFirst | 14/46/31 | 17/42/28 |
| 10. LocalOrdinaryName | 27/148/139 | 28/150/143 |
| 10. LocalFinalName | stopped | 28/150/143 |
| 10. MemberFinal | stopped | 23/34/26 |
| 10. VirtSpecifiers | stopped | 18/119/120 |
| 10. ElaboratedFinal | stopped | 18/52/42 |
| 11. NestedPartialControl | 364/1454/1319 | 64/403/358 |
| 11. NestedPartialValue | 254/966/621 | 64/335/269 |
| 11. ArrayPartialControl | 156/787/745 | 96/435/467 |
| 11. ArrayPartialValue | 106/575/463 | 96/367/378 |
| 12. DelegatingControl | 126/644/573 | 126/551/438 |
| 12. DelegatingNested | 63/432/301 | 64/337/214 |
| 12. ConsumeTwo | 70/315/201 | 65/252/142 |
| 12. ConsumeThree | 142/650/424 | 133/522/290 |
| 12. QualifiedElementControl | 126/681/659 | 126/628/542 |
| 12. QualifiedElement | 69/436/362 | 69/410/315 |
| 13. OneDefaultNT | 70/243/159 | 19/136/101 |
| 13. NamedDefaultNT | 20/258/211 | 19/182/135 |
| 13. FirstNamedNT | 70/316/225 | 19/174/129 |
| 13. SecondNamedNT | 90/482/425 | 19/174/129 |
| 13. UnnamedDefaultNT | 238/718/497 | 19/166/123 |
| 14. NestedDeclNamespace | 72/293/253 | 68/284/217 |
| 14. NestedDeclShallow | 143/744/582 | 144/692/473 |
| 14. NestedDeclLocal | 284/1364/1010 | 266/1251/792 |
| 14. NestedDeclCall | 284/2516/1742 | 266/2248/1378 |
| 15. OrThree | 141/513/287 | 99/328/237 |
| 15. OrGroup | 91/529/356 | 49/314/275 |
| 15. OrFour | 183/934/507 | 99/472/349 |
| 15. ComparisonArgument | 25/115/76 | 23/98/70 |
| 15. ClippingCondition | 200/1302/746 | 112/777/564 |
| 15. NestedComparison | 65/230/161 | 63/197/138 |
| 16. LoopAuto | 29/172/142 | 30/179/151 |
| 16. LoopPointer | 55/282/236 | 56/236/198 |
| 16. LoopReference | 54/171/126 | 56/179/137 |
| 16. LoopTemplate | 55/393/314 | 50/315/252 |
| 17. SizeofBuiltin | 23/130/137 | 22/134/137 |
| 17. SizeofBare | 46/225/202 | 37/165/146 |
| 17. SizeofElse | 46/230/214 | 37/176/153 |
| 17. SizeofParens | 74/292/202 | 74/234/180 |
| 17. SizeofConstexpr | 48/264/278 | 37/186/176 |
| 17. SizeofIndex | 37/119/101 | 37/116/81 |
| 17. SizeofMember | 37/101/84 | 37/98/64 |
| 17. SizeofCall | 37/119/101 | 37/116/81 |

The 49 pairs that previously finished recognition went from 20,854 to 14,740 traces and 15,740 to 10,978 stack records. Their maximum peak fell from 364 to 266. The remaining 22 now finish recognition and assembly. These totals include the successful controls alongside the original late failures.

Across 106 previously accepted measurements from the existing suite, the maximum peak went from 248 to 246, traces from 26,735 to 26,841 (+0.40%) and stack records from 17,341 to 17,200 (−0.81%). All previous rejection results stayed the same in this comparison. Selected unchanged inputs follow.

| Existing control | Original | Final |
| --- | ---: | ---: |
| `File_ClassHeadPlain` | 11/27/17 | 17/33/23 |
| `File_BarrierPlain` | 48/122/95 | 51/125/99 |
| `File_BarrierBefore` | 28/108/78 | 29/124/88 |
| `File_BarrierAfter` | 48/152/111 | 51/155/115 |
| `File_BarrierRepeated` | 28/157/104 | 29/192/124 |
| `File_TemplateRequiresControl` | 42/716/605 | 42/693/520 |
| `File_TemplateRequires` | 42/746/617 | 42/703/524 |
| `File_ParameterControl` | 25/84/66 | 25/84/67 |
| `File_ParameterChoice` | 25/97/73 | 25/87/70 |
| `File_CtorComma` | 61/269/198 | 60/259/184 |
| `File_ArgumentLocal` | 248/1027/786 | 246/973/717 |
| `File_ArgumentLambda` | 248/1546/1238 | 246/1476/1097 |
| `Expr_CompareParens` | 95/588/531 | 94/555/466 |
| `32 x int* p;` | 9/833/544 | 9/833/544 |
| `32 x T const ::C::*m;` | 9/1377/928 | 9/1505/1120 |

Class heads pay for qualified and contextual names. A leading pragma can now also begin the block tail, which adds a short-lived path per pragma. The repeated barrier case adds one peak path, 35 traces and 20 stack records. The repeated qualified member pointer adds four traces and six stack records per declaration at 8, 16 and 32 repetitions with a constant peak of nine. The larger call, template and comparison cases all shrink. The single execution range of SizeofA ends at trace 16, previously 17. The extra work stays localized and the largest examples improve, so no item was deferred for performance.

#### Verification

The x64 Debug solution and all five prescribed generator rebuilds succeeded. The ordered run passed 3,153 of 3,153 cases, with no reported skips or leaks.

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
| `BuiltInTest_Cpp` | 1179/1179 |

The TypeScript package root is <VlppParser2 repo>/Test/TypeScript. Ran `prepare.ps1` and `npm run build` there successfully. A separate strict TypeScript check assigned the 186 C++ JSON trees to their generated declarations and reported zero diagnostics.

A Release incremental link hit MSVC C1001 and LNK1000. Rebuilding the affected intermediates resolved this without a source workaround. The x64 Release solution built with zero warnings and errors. Repeated the generated-parser and C++ tests in Release, passing 477/477 and 1,179/1,179. Recognition measurements agreed exactly between Debug and Release. SHA-256 comparisons matched for all 186 C++ outputs and instruction files, 187 first-phase traces, 56 traces in each later phase, and all 1,436 corresponding external parser files. Repeated the built-in compiler tests in Release (56/56) and rebuilt. All 19 C++ generated files and the rewritten grammar and AST logs were byte-identical. No test output baseline under <VlppParser2 repo>/Test/Source changed.
