# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

# Fixing Recognized Unsupported Syntax

## A Semicolon After an Empty Typed Function Body

Reproduce [the open experiment case](.github/Jobs/job.experiment-cpp.prompt.md#a-semicolon-after-an-empty-typed-function-body) with [Case No.1](doc/cpp/Cases_Improvement.md#a-semicolon-after-an-empty-typed-function-body).

```cpp
struct X { void f() {}; };
```

Recognition succeeds with two readings. The brace initializer consumes the semicolon and produces one member. The function body leaves a sibling `EmptyDeclaration`, producing two. Replay fails when it tries to resolve that difference at `ClassMemberPart`, which cannot represent alternatives. Keep both readings within a single member. The already accepted `Vlpp.i` is a regression control.

The patches below use paths relative to `<VlppParser2 repo>`. Concatenate the `diff` blocks in order and check with `git apply --cached --check --unidiff-zero -`. Take the baseline with just the first patch before changing the grammar.

### Measure performance by testing the parser directly

**Run the same inputs before and after regeneration.** Measure the cost of trying `_DeclSemicolon` when `[[` might start the next declaration. Include paths that die during recognition, even when the final AST is unambiguous.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp
@@ -42,0 +43,27 @@
+	TEST_CASE(L"Recognition cost of declaration semicolons")
+	{
+		auto& parser = GetCppParser();
+		for (vint count : { 1, 8, 16, 32 })
+		{
+			WString semis, markers, declarations;
+			for (vint i = 0; i < count; i++)
+			{
+				semis += L";";
+				markers += L"[[indexer::marker]];";
+				declarations += L"[[maybe_unused]] int v" + itow(i) + L";";
+			}
+			auto probe = [&](const WString& name, const WString& input)
+			{
+				TEST_ASSERT(parser.MeasureRecognition(ParserStates::_File, input, name + L" x " + itow(count)));
+			};
+			probe(L"Typed", L"struct X { void f() {}" + semis + L" };");
+			probe(L"Constructor", L"struct X { X(T) {}" + semis + L" };");
+			probe(L"Access", L"struct X { public: " + semis + L" int n; };");
+			probe(L"Linkage", L"extern \"C\" int n" + semis);
+			probe(L"Template", L"template<class T> void f(T)" + semis);
+			probe(L"Nested", L"extern \"C++\" template<class T> void f(T)" + semis);
+			probe(L"Markers", markers + L"int n;" + markers);
+			probe(L"Attributed", declarations);
+		}
+	});
+
```

1. Save the baseline from `BuiltInTest_Cpp`. For each input and size record acceptance, peak concurrent traces, allocated traces and return stacks. Include the existing repeated plain declarations and constructor controls. Repeat with the regenerated parser and compare the counts side by side as the input doubles.
2. Time full parsing directly in `Release|x64` on both builds. Reuse a warmed parser and identical prebuilt strings, including the unchanged `Vlpp.i` and runs of bare semicolons, markers and attributed declarations. Use the same batch sizes, report median elapsed time over repeated batches and keep file I/O, logging, JSON and trace collection outside the timer. Record a replay failure as a failure. Compare recognition for that input and report successful replay timing only where it completes.
3. Inspect trace ID jumps, surviving alternatives and discarded paths around `[[`, `}` and `;`. Compare the recognition logs with the replay instructions. Record the before/after numbers and any significant change when reporting the result. Apply the performance decision in [Additional Instruction](#additional-instruction) to measured results.

### Consume and discard declaration separators

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -36,8 +36,4 @@
 }

-@public @sealed class EmptyDeclaration : Declaration
-{
-}
-
 class PragmaDeclaration : Declaration
 {
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
@@ -40,4 +40,3 @@
     var init : VarInit;
     var nextVarPart : DeclaratorVariablePart;
-    var followingEmpty : EmptyDeclaration;
 }
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -36,15 +36,14 @@
   ::= {_AttributeSpecifier:attributes} !_CompleteDecl
   ;

-@public _EmptyDecl
-  ::= ";" as EmptyDeclaration
-  ;
-
-_CompleteDecl
-  ::= !_DeclSharedWithoutSemicolon ";"
-  ::= !_EmptyDecl
-  ::= "__pragma" _ParenthesizedTokens:payload as PragmaDeclaration
+@public _DeclSemicolon
+  ::= {_AttributeSpecifier} ";":first as BalancedToken
+  ;
+
+_CompleteDecl
+  ::= !_DeclSharedWithoutSemicolon ";" {_DeclSemicolon}
+  ::= "__pragma" _ParenthesizedTokens:payload {_DeclSemicolon} as PragmaDeclaration
   ::= !_ExternDeclRejectSemicolon
   ::= !_MultiVarsOrFuncDecl
   ::= !_NsDecl
   ::= "template" _GenericHeader:genericHeader _DeclRejectSemicolon:decl as TemplateDeclaration
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
@@ -165,4 +165,5 @@
 _MultiVarsOrTypedFuncDeclVariablePart
-  ::= _DeclaratorRequiredName:declarator [_VarInit:init] ["," _MultiVarsDeclVariablePartSecond:nextVarPart] ";" as DeclaratorVariablePart
-  ::= _FunctionDeclarator:declarator _VarStatInit:init as DeclaratorVariablePart
+  ::= _DeclaratorRequiredName:declarator [_VarInit:init] ["," _MultiVarsDeclVariablePartSecond:nextVarPart]
+      ";" {_DeclSemicolon} as DeclaratorVariablePart
+  ::= _FunctionDeclarator:declarator _VarStatInit:init {_DeclSemicolon} as DeclaratorVariablePart
   ;
@@ -170,4 +171,4 @@
 _UntypedFuncDeclVariablePart
   ::= _DeclaratorUntypedFuncWithoutKeyword:declarator
-      (_VarStatInit:init +[_EmptyDecl:followingEmpty] | ";") as DeclaratorVariablePart
+      (_VarStatInit:init | ";") {_DeclSemicolon} as DeclaratorVariablePart
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
@@ -54,3 +54,4 @@
 @parser _File
-  ::= _DeclRejectSemicolon:decls {_DeclRejectSemicolon:decls} as File
+  ::= (_DeclSemicolon {_DeclSemicolon} | _DeclRejectSemicolon:decls)
+      {_DeclRejectSemicolon:decls} as File
   ;
\ No newline at end of file
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
@@ -16,5 +16,5 @@
 _ClassMemberPartSecond
-  ::= "private"   ":"            {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Private}
-  ::= "protected" ":"            {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Protected}
-  ::= "public"    ":"            {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Public}
+  ::= "private"   ":" {_DeclSemicolon} {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Private}
+  ::= "protected" ":" {_DeclSemicolon} {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Protected}
+  ::= "public"    ":" {_DeclSemicolon} {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Public}
   ;
@@ -22,4 +22,4 @@
 _ClassBody
   ::= [":" _ClassInheritance:inheritances {"," _ClassInheritance:inheritances}]
-      "{" [_ClassMemberPartFirst:memberParts] {_ClassMemberPartSecond:memberParts} "}"
+      "{" {_DeclSemicolon} [_ClassMemberPartFirst:memberParts] {_ClassMemberPartSecond:memberParts} "}"
       [_MultiVarsDeclVariablePartSecond:firstVarPart]
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -92,4 +92,5 @@
 @public _ExternDeclRejectSemicolon
-  ::= "extern" [STRING:language] "{":openBrace {_DeclRejectSemicolon:decls} "}" as ExternDeclaration
-  ::= "extern" STRING:language _DeclRejectSemicolon:decls as ExternDeclaration
+  ::= "extern" [STRING:language] "{":openBrace {_DeclSemicolon} {_DeclRejectSemicolon:decls} "}"
+      {_DeclSemicolon} as ExternDeclaration
+  ::= "extern" STRING:language (_DeclRejectSemicolon:decls | _DeclSemicolon {_DeclSemicolon}) as ExternDeclaration
   ;
@@ -105,4 +106,4 @@
 @public _NsDecl
   ::= ["inline":inlineKeyword] "namespace" {_AttributeSpecifier:headAttributes} {_NsName:names ; "::"}
-      "{" {_DeclRejectSemicolon:decls} "}" as NamespaceDeclaration
+      "{" {_DeclSemicolon} {_DeclRejectSemicolon:decls} "}" {_DeclSemicolon} as NamespaceDeclaration
   ;
```

`_DeclSemicolon` matches zero or more attribute specifiers followed by one mandatory `;`. Every iteration consumes input. The [loop validator](doc/SyntaxValidation.md#path-structure-validation) rejects `{[xxx]}` because its body can match nothing.

The [syntax compiler](Source/ParserGen/CompileSyntax_CompileSyntax.cpp) discards a rule result when the call has no destination field. Use the existing `BalancedToken` for the semicolon. Leave `_AttributeSpecifier` inside this rule and every call to `_DeclSemicolon` unassigned. Discard both `;` and `[[indexer::marker]];` at list starts and after declarations. In `[[a]] int x;`, the separator rule fails at `int` and the declaration keeps `[[a]]`. Retaining standalone markers is out of scope.

- At file scope, after `{` in classes, namespaces and linkage blocks, and after each access label, accept an initial run of separators. A file containing only separators has zero declarations. `_File` still consumes at least one token. [CppFile.h](Test/Source/BuiltIn-Cpp/CppFile.h) handles zero tokens.
- A declaration that requires a terminator consumes `";" {_DeclSemicolon}`. Keep the first token literal so `int n [[a]];` has a single owner for `[[a]]`. A complete body or pragma consumes `{_DeclSemicolon}`. The untyped rule goes back to `(_VarStatInit:init | ";")` followed by the same repetition. Remove `_EmptyDecl`, `EmptyDeclaration` and `followingEmpty`.
- Both typed readings now end after the same run. A body still ends at `}` in `VarStatInit.stat`. A template or single-declaration linkage wrapper lets its child consume the entire run. A second loop on the wrapper would allow multiple splits. Preserve `extern "C" ;` with zero children.
- Leave `_DeclNeedSemicolon` and statement rules alone. A block still needs `EmptyStat`, including `if (ok); else f();`, `while (ok);`, `for (;;);` and `[[fallthrough]];`.

### Exercise declaration lists and existing AST checks

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/TypedFunctionSemicolons.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/TypedFunctionSemicolons.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/TypedFunctionSemicolons.txt
@@ -0,0 +1,5 @@
+struct X { void f() {}; };
+struct Control { void f() {} void g() { return; };;; };
+struct Pair { ;;; int before;;; void f() {};;; void g() {};; int after; };
+struct Access { ;; private: ;; protected: [[a]]; public: ;[[b]] [[c]];;; int n;;; };
+struct Attributed { [[a]]; void f() {} [[b]]; [[c]] int n; };
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/DeclarationSemicolons.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/DeclarationSemicolons.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/DeclarationSemicolons.txt
@@ -0,0 +1,9 @@
+;;[[first]] [[second]];;;
+namespace N { ;; [[marker]]; int n;;; };;;
+extern "C" { ;[[marker]]; int x;;; };;;
+extern "C" ;;;
+extern "C" int value;;;
+template<class T> void f(T);;;
+__pragma(warning(push));;;
+__pragma(warning(pop)) [[marker]];;
+int tail [[a]]; [[marker]]; [[maybe_unused]] int next;
```

Follow the [project verification order](Project.md#projects-for-verification) with the required rebuilds. After `BuiltInTest_Compiler` generates the new AST, apply the remaining C++ patches before rebuilding. Leave generated sources to the generator.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -367,9 +367,12 @@
-		RequireCppNode<CppEmptyDeclaration>(file->decls[1]);
-		RequireCppNode<CppEmptyDeclaration>(ns(2)->decls[0]);
-		auto part = RequireCppNode<CppClassDeclaration>(file->decls[4])->body->memberParts[0];
-		TEST_ASSERT(part->decls.Count() == 2);
-		for (auto decl : part->decls) AssertSource(lines, RequireCppNode<CppEmptyDeclaration>(decl), L";");
-		TEST_ASSERT(ns(5)->inlineKeyword.value == L"inline" && ns(5)->names[0]->name.value == L"_Cpos");
-		TEST_ASSERT(ns(6)->names.Count() == 2 && ns(6)->names[0]->inlineKeyword.value.Length() == 0);
-		TEST_ASSERT(ns(6)->names[1]->inlineKeyword.value == L"inline");
-		auto use = RequireCppNode<CppUsingNamespaceDeclaration>(file->decls[7]);
+		TEST_ASSERT(file->decls.Count() == 7);
+		TEST_ASSERT(parser.Parse_File(L";;;")->decls.Count() == 0);
+		TEST_ASSERT(ns(1)->decls.Count() == 0);
+		for (vint i : { 2, 3 })
+		{
+			auto body = RequireCppNode<CppClassDeclaration>(file->decls[i])->body;
+			TEST_ASSERT(body->memberParts.Count() == 0);
+		}
+		TEST_ASSERT(ns(4)->inlineKeyword.value == L"inline" && ns(4)->names[0]->name.value == L"_Cpos");
+		TEST_ASSERT(ns(5)->names.Count() == 2 && ns(5)->names[0]->inlineKeyword.value.Length() == 0);
+		TEST_ASSERT(ns(5)->names[1]->inlineKeyword.value == L"inline");
+		auto use = RequireCppNode<CppUsingNamespaceDeclaration>(file->decls[6]);
@@ -379,0 +383,43 @@
+	TEST_DECL_PARSER(L"Decls", L"DeclarationSemicolons.txt")
+	{
+		auto file = parser.Parse_File(lines);
+		TEST_ASSERT(file->decls.Count() == 9);
+		TEST_ASSERT(parser.Parse_File(L"[[indexer::marker]];")->decls.Count() == 0);
+		TEST_ASSERT(parser.Parse_File(L";[[first]] [[second]];;;")->decls.Count() == 0);
+		for (WString input : { L"int value", L"struct X {}" })
+		{
+			CheckRecognition(parser, false, [&]() { return parser.Parse_File(input); });
+		}
+		auto ns = RequireCppNode<CppNamespaceDeclaration>(file->decls[0]);
+		TEST_ASSERT(ns->decls.Count() == 1);
+		for (vint i : { 1, 2, 3 })
+		{
+			auto linkage = RequireCppNode<CppExternDeclaration>(file->decls[i]);
+			TEST_ASSERT(linkage->decls.Count() == (i == 2 ? 0 : 1));
+		}
+		auto tail = RequireCppNode<CppVariablesDeclaration>(file->decls[7]);
+		TEST_ASSERT(tail->attributes.Count() == 0);
+		auto name = RequireCppNode<CppDeclaratorCommon>(FirstPart(tail)->declarator);
+		TEST_ASSERT(name->nameAttributes.Count() == 1);
+		AssertSource(lines, name->nameAttributes[0], L"[[a]]");
+		auto next = RequireCppNode<CppVariablesDeclaration>(file->decls[8]);
+		AssertSource(lines, next->attributes[0], L"[[maybe_unused]]");
+	});
+
+	TEST_DECL_PARSER(L"Members_Decls", L"TypedFunctionSemicolons.txt")
+	{
+		auto file = parser.Parse_File(lines);
+		auto body = [&](vint i) { return RequireCppNode<CppClassDeclaration>(file->decls[i])->body; };
+		TEST_ASSERT(file->decls.Count() == 5);
+		TEST_ASSERT(body(2)->memberParts[0]->decls.Count() == 4);
+		auto access = body(3);
+		TEST_ASSERT(access->memberParts.Count() == 3);
+		for (vint i : { 0, 1, 2 }) TEST_ASSERT(access->memberParts[i]->decls.Count() == (i == 2 ? 1 : 0));
+		auto part = body(4)->memberParts[0];
+		TEST_ASSERT(part->decls.Count() == 2);
+		TEST_ASSERT(RequireCppNode<CppVariablesDeclaration>(part->decls[0])->attributes.Count() == 0);
+		auto n = RequireCppNode<CppVariablesDeclaration>(part->decls[1]);
+		TEST_ASSERT(n->attributes.Count() == 1);
+		AssertSource(lines, n->attributes[0], L"[[c]]");
+	});
+
@@ -409,2 +455,3 @@
-		TEST_ASSERT(RequireCppNode<CppEmptyDeclaration>(file->decls[10])->attributes.Count() == 1);
-		auto grouped = vars(12)->attributes[0];
+		TEST_ASSERT(vars(9)->attributes.Count() == 1 && vars(10)->attributes.Count() == 0);
+		AssertSource(lines, FirstPart(vars(10))->declarator, L"control(int value)");
+		auto grouped = vars(11)->attributes[0];
@@ -412 +459 @@
-		auto pack = RequireCppNode<CppTemplateDeclaration>(file->decls[13]);
+		auto pack = RequireCppNode<CppTemplateDeclaration>(file->decls[12]);
@@ -414,3 +461,3 @@
-		TEST_ASSERT(vars(15)->attributes.Count() == 2);
-		AssertSource(lines, vars(15)->attributes[0], L"[[first]]");
-		AssertSource(lines, vars(15)->attributes[1], L"[[second]]");
+		TEST_ASSERT(vars(14)->attributes.Count() == 2);
+		AssertSource(lines, vars(14)->attributes[0], L"[[first]]");
+		AssertSource(lines, vars(14)->attributes[1], L"[[second]]");
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp
@@ -99 +99,2 @@
-		auto named = section(2, CppClassAccessor::Default, 2);
+		auto named = section(2, CppClassAccessor::Default, 1);
+		AssertSource(lines, named->decls[0], L"Named(T value) {};;");
@@ -102,4 +102,0 @@
-		AssertSource(lines, ctor->followingEmpty, L";");
-		auto sibling = RequireCppNode<CppEmptyDeclaration>(named->decls[1]);
-		AssertSource(lines, sibling, L";");
-		TEST_ASSERT(ctor->followingEmpty->codeRange.end.index + 1 == sibling->codeRange.start.index);
@@ -116 +112,0 @@
-		TEST_ASSERT(!object->followingEmpty);
@@ -120 +116 @@
-	TEST_CASE(L"Only untyped bodies can own the next empty declaration")
+	TEST_CASE(L"Runs of semicolons preserve member counts and body ranges")
@@ -124,2 +120 @@
-		TEST_ASSERT(file->decls.Count() == 3);
-		for (vint i : { 1, 2 }) AssertSource(input, RequireCppNode<CppEmptyDeclaration>(file->decls[i]), L";");
+		TEST_ASSERT(file->decls.Count() == 1);
@@ -127,2 +122,2 @@
-		TEST_ASSERT(members->decls.Count() == 6);
-		for (vint i = 0; i < 5; i++)
+		TEST_ASSERT(members->decls.Count() == 5);
+		for (vint i = 0; i < members->decls.Count(); i++)
@@ -132,2 +127,2 @@
-			TEST_ASSERT((part->followingEmpty != nullptr) == (i >= 1 && i <= 3));
-			if (part->followingEmpty)
+			TEST_ASSERT((vars->type != nullptr) == (i == 4));
+			if (i == 0)
@@ -135,5 +130,2 @@
-				TEST_ASSERT(!vars->type);
-				auto body = RequireCppNode<CppVarStatInit>(part->init)->stat;
-				AssertSource(input, body, i == 3 ? L"{ return 1; }" : L"{}");
-				AssertSource(input, part->followingEmpty, L";");
-				TEST_ASSERT(body->codeRange.end.index + 1 == part->followingEmpty->codeRange.start.index);
+				TEST_ASSERT(!part->init);
+				continue;
@@ -140,0 +133,2 @@
+			auto body = RequireCppNode<CppVarStatInit>(part->init)->stat;
+			AssertSource(input, body, i <= 2 ? L"{}" : L"{ return 1; }");
@@ -142 +135,0 @@
-		AssertSource(input, RequireCppNode<CppEmptyDeclaration>(members->decls[5]), L";");
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp
@@ -4,0 +5,12 @@
+	TEST_CASE(L"Block semicolons are statements")
+	{
+		auto& parser = GetCppParser();
+		auto block = RequireCppNode<CppBlockStat>(parser.Parse_Stat(L"{ int x;;; }"));
+		TEST_ASSERT(block->statements.Count() == 3);
+		RequireCppNode<CppDeclStat>(block->statements[0]);
+		for (vint i : { 1, 2 }) RequireCppNode<CppEmptyStat>(block->statements[i]);
+		auto branch = RequireCppNode<CppIfElseStat>(parser.Parse_Stat(L"if (ok); else f();"));
+		RequireCppNode<CppEmptyStat>(branch->trueStat);
+		TEST_ASSERT(branch->falseStat);
+	});
+
```

Confirm that `int value` and `struct X {}` still fail without the required terminator. Keep the old namespace, constructor, deduction guide, parenthesized object and statement fixtures. In particular, `Ptr(std::nullptr_t) {};` must still occupy one slot and `int next;` must remain separate.

### Trace local ambiguity and repeated separators

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -499,0 +500,47 @@
+	TEST_CASE(L"Keep both readings of a typed body in one member")
+	{
+		auto check = [&](const wchar_t* label, const WString& tail)
+		{
+			auto member = L"void f() {}" + tail;
+			auto input = L"struct X { " + member + L" };";
+			auto file = traceFile(label, input);
+			TEST_ASSERT(file->decls.Count() == 1);
+			auto body = RequireCppNode<CppClassDeclaration>(file->decls[0])->body;
+			TEST_ASSERT(body->memberParts.Count() == 1);
+			auto section = body->memberParts[0];
+			TEST_ASSERT(section->decls.Count() == 1);
+			auto vars = RequireCppNode<CppVariablesDeclaration>(section->decls[0]);
+			AssertSource(input, vars, member);
+			if (tail.Length() == 0)
+			{
+				AssertSource(input, RequireCppNode<CppVarStatInit>(FirstPart(vars)->init)->stat, L"{}");
+				return;
+			}
+			auto choice = RequireCppNode<CppDeclaratorVariablePartToResolve>(vars->firstVarPart);
+			TEST_ASSERT(choice->candidates.Count() == 2);
+			vint bodies = 0;
+			for (auto candidate : choice->candidates)
+			{
+				AssertSource(input, candidate, L"f() {}" + tail);
+				auto part = RequireCppNode<CppDeclaratorVariablePartCommon>(candidate);
+				if (auto init = part->init.Cast<CppVarStatInit>())
+				{
+					AssertSource(input, init->stat, L"{}");
+					bodies++;
+				}
+				else
+				{
+					AssertSource(input, RequireCppNode<CppVarBraceInit>(part->init), L"{}");
+				}
+			}
+			TEST_ASSERT(bodies == 1);
+		};
+		check(L"TypedBody", L"");
+		check(L"TypedBodySemi", L";");
+		check(L"TypedBodyRun", L";;;");
+		traceFile(L"TypedPair", L"struct X { void f() {};;; void g() {};; int n; };");
+		traceFile(L"TypedReturn", L"struct X { void f() { return; }; };");
+		traceFile(L"WrappedRun", L"extern \"C\" int n;;; template<class T> void f(T);;;");
+		traceFile(L"MarkerRun", L";[[a]]; int n; [[b]] [[c]];;; [[d]] int m;");
+	});
+
@@ -514 +560,0 @@
-					TEST_ASSERT(!part->followingEmpty);
@@ -524 +570 @@
-					AssertSource(input, part->followingEmpty, L";");
+					TEST_ASSERT(candidate->codeRange.end.index == decl->codeRange.end.index);
```

Check that `TypedBody` has only the body reading. For `TypedBodySemi` and `TypedBodyRun`, verify the predicted pair of candidates at `DeclaratorVariablePart`, their equal outer spans and their distinct initializer kinds. Inspect `TypedPair` for two independent choices. `TypedReturn` should have a single body reading. Compare `WrappedRun` and `MarkerRun` with the constructor and linkage controls. Inspect the intermediate traces even when the final AST is unambiguous. Require successful replay and JSON round trips.

Finish all C++ tests and the [TypeScript checks](Project.md#verifying-generated-dts-files). Recheck the original 44,113 lines of `Vlpp.i`, including the leading semicolons in the atomic classes and the `Ptr` constructor at line 32601. Run the experiment job as directed below, preserving its progress and one-file limit.

Once verified, update [SyntaxDesign.md](doc/cpp/SyntaxDesign.md) for file entry, discarded separators and typed and untyped bodies. Update the constructor note that mentions the old empty declaration. Mark the typed case fixed and remove its entry and section from [Cases_Improvement.md](doc/cpp/Cases_Improvement.md).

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

The five supplied diffs passed `git apply --cached --check --unidiff-zero -` together. With just the first applied, build and run `BuiltInTest_Cpp` in Release x64. Capture recognition before replay for every size, the old plain declarations and constructor controls. Collect matching traces for the seven new cases with the original parser. A recognition success followed by an attempt to resolve `ClassMemberPart` reproduces the defect.

For direct timing, temporarily instrument the existing test using the same prebuilt strings and shared parser in both Release x64 builds. Check a warm-up parse before timing. Report a failing warm-up separately. Use the median of nine batches of 512 calls to `Parse_File` for each short input and one call per batch for the original 44,113-line `Vlpp.i`. Read the file and run `CommentDirectives` once before measurement. Include string tokenization, recognition, AST construction and destruction in each timed call. Keep counters, logging, trace handlers, I/O, assertions and JSON outside the timer. Compare peaks, pool allocations, surviving trace IDs and replay operations alongside elapsed time. Defer the syntax if the measurements establish a significant performance regression.

Require one member containing two equal-span declarator parts for the empty typed body with a semicolon or a run. Verify both initializer kinds, the exact block range, two independent neighboring choices and single readings for the bare body and nonempty body. Check discarded separators at every list boundary, attribute placement, required terminators, wrappers, independent constructor and object readings, statement slots and JSON round trips. Follow the ordered solution builds and twelve test projects in <VlppParser2 repo>/Project.md, including all generator rebuilds, then verify the TypeScript package. Recheck the original experiment file by hash and parse. Preserve progress while running the experiment on just the first unchecked input.

The Release x64 suite passed 1,087 cases with just the first patch. A temporary instrumented run reproduced all 93 recognition results and recorded the additional rows below. All four typed sizes reached the end of recognition and failed the warm-up with `Type "cpp_parser::CppClassMemberPart" is not configured to allow ambiguity.` The paired member case failed the same way. The first-phase trace for the minimal input shows both closing braces at 48 and 51 and both semicolon paths at 60 and 67. Replay constructs a second declaration for the body path, builds the enclosing section twice and calls `ResolveAmbiguity(ClassMemberPart, 0)`. The no-semicolon and nonempty controls both replay successfully.

The original file has SHA-256 `08AB803A171344A636D7BCF2533A995A1BDE4DAE99F76715698E73ADA1A2C03A`. An initial probe equated the reader's list length to the physical line count. The file ends in CRLF, so `ReadAllLinesByBom` returns 44,114 entries including an empty final string. Use the experiment's unchanged reader and verify the 44,113 physical lines separately. Baseline recognition used 576 peak paths, 1,565,440 traces and 1,365,946 return stacks. Median full parsing took 1,074,827 µs.

# PROPOSALS

- No.1 Give each declaration its complete run of separators [CONFIRMED]

## No.1 Give each declaration its complete run of separators

The two typed alternatives already share a common ambiguity-enabled declarator part. Give each the same endpoint by consuming trailing separators on both paths, including the required first literal on the initializer path. Use a single nonempty `_DeclSemicolon` for either a bare semicolon or one with attributes. Calls without a destination use `BuildDiscardRuleSyntax` in <VlppParser2 repo>/Source/ParserGen/CompileSyntax_CompileSyntax.cpp. Discard the returned `BalancedToken` and intermediate attribute results. A failed attempt before a real declaration must leave its leading attributes available.

Let file and body entries and access labels take a leading run. Leave a wrapped declaration as the only owner of its trailing run and keep the empty unbraced linkage form. Remove the old untyped preference and empty-declaration AST. Keep block statements on their existing route. Compare the new paths at attribute prefixes as well as successful replay before deciding whether to keep this design.

### CODE CHANGE

Apply the supplied AST, syntax and declaration fixtures under <VlppParser2 repo>/Test/Source/BuiltIn-Cpp. Regenerate with `BuiltInTest_Compiler` before adapting the C++ consumers under <VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp. Update namespace, constructor, declaration, attribute and statement assertions. Add direct checks for both loop bodies, the two adjacent typed choices, the nonempty body and the children of the wrapper and marker traces. Reuse the paired trace and JSON round-trip helper. Repeat the temporary Release measurements with the same inputs and remove the temporary probes afterwards.

The supplied grammar passed all five typed traces and both wrapper and marker checks. It failed the original constructor fixture. CDB at the generated assembler's ambiguity error showed two public sections, each with one `CppVariablesDeclaration` at indices 23–34 for `Owner(T) {};`. The two semicolon paths at 72 and 79 return through separate declaration continuations created at 22 and 25. They first merge at 78 after both sections have closed. The generator's cross-rule prefix pass expanded the common `_AttributeSpecifier` prefix of the adjacent separator and declaration loops. The access-label rule alone grew from 11 to 542 states.

Keep the separator contract and separate the two starting rules. Factor the syntax for one specifier into a partial rule in `DeclarationOthers.txt`. Use distinct concrete entries for a declaration prefix and for the existing `_AttributeSpecifier` call in `_DeclSemicolon`. This should let both constructor paths use the same declaration continuation and merge inside their section. Check the cost of parsing both prefixes before keeping this change.

The split entry regenerated with 14 access-label states and restored the constructor fixture. Correct the supplied range assertion in `TestAmbiguity.cpp` to check the actual bodies individually. The conversion operator contains `return 1;` while the final void function contains `return;`. Keep the original input.

The final grammar shares `_AttributeSpecifierBody` between `_AttributeSpecifier` and `_DeclarationAttribute`. Only the latter starts a complete declaration. The generated C++ types, assembler, builders, visitors, JSON reader and writer, TypeScript declarations and parser were refreshed through `BuiltInTest_Compiler`. No lexer, parser runtime, statement rule or `_DeclNeedSemicolon` change was needed. A clean Release rebuild of `BuiltInTest_Cpp` and a solution build cleared an intermediate LNK4209 warning on `TestLexer.obj`. The temporary timing and trace-pool diagnostics were removed after measurement. The recognition test and the AST and trace assertions remain.

### CONFIRMED

The two readings now complete the same member. In `struct X { void f() {}; };` one `CppVariablesDeclaration` contains a `CppDeclaratorVariablePartToResolve` with two candidates. Each covers `f() {};`. One holds a brace initializer, the other a statement initializer whose block covers just `{}`. A run of three separators changes both outer spans equally. Neither the member section nor the file has to represent alternative lists.

The tests also cover separator-only files, empty and labeled sections, the namespace and linkage forms, pragmas and the first required semicolon. Both `int value` and `struct X {}` are rejected. Name attributes and leading declaration attributes stay on their own nodes. In blocks the two extra semicolons after `int x;` remain separate empty statements. The conditional, loop and fallthrough controls retain their empty bodies. The constructor, deduction guide and parenthesized object fixtures still pass.

#### Release x64 measurements

All inputs in both tables passed recognition in both builds. The counts in each triple are peak concurrent paths, allocated traces and allocated return stacks, in that order. They include discarded work. All timed inputs completed replay except the four original Typed inputs. Times are median **microseconds per batch** over nine batches. Each short batch parses the same string 512 times. A `Vlpp.i` batch parses the file once. The percentage compares the first two timing columns. The last column repeats the regenerated build to check variation.

Typed through Nested, Markers and Attributed use the inputs from the recognition test above. Bare is a string of just semicolons. Plain uses repeated `int v0;` declarations with successive indices. Pointers and Members use the existing `int* p;` and `T const ::C::*m;` controls. Markers has the specified count on each side of `int n;`.

| Input | Before | After | Before µs | After µs | Change | Repeat µs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Typed x 1 | 12/83/44 | 11/76/42 | failed | 45643 | — | 46259 |
| Typed x 8 | 12/160/86 | 11/125/56 | failed | 50513 | — | 45819 |
| Typed x 16 | 12/248/134 | 11/181/72 | failed | 62725 | — | 57051 |
| Typed x 32 | 12/424/230 | 11/293/104 | failed | 75414 | — | 72682 |
| Constructor x 1 | 23/105/71 | 23/94/68 | 78148 | 58120 | -25.6% | 58235 |
| Constructor x 8 | 23/140/92 | 23/136/82 | 64176 | 54550 | -15.0% | 60072 |
| Constructor x 16 | 23/180/116 | 23/184/98 | 53569 | 59853 | 11.7% | 55447 |
| Constructor x 32 | 23/260/164 | 23/280/130 | 75386 | 74363 | -1.4% | 75837 |
| Access x 1 | 11/54/34 | 11/52/32 | 20027 | 15826 | -21.0% | 15788 |
| Access x 8 | 11/89/55 | 11/73/39 | 17688 | 16073 | -9.1% | 16631 |
| Access x 16 | 11/129/79 | 11/97/47 | 17339 | 17293 | -0.3% | 14897 |
| Access x 32 | 11/209/127 | 11/145/63 | 25216 | 21069 | -16.4% | 20755 |
| Linkage x 1 | 10/29/21 | 10/29/21 | 15228 | 12115 | -20.4% | 12567 |
| Linkage x 8 | 10/64/42 | 11/50/28 | 13969 | 14420 | 3.2% | 15105 |
| Linkage x 16 | 10/104/66 | 11/74/36 | 17424 | 14414 | -17.3% | 13574 |
| Linkage x 32 | 10/184/114 | 11/122/52 | 23415 | 20838 | -11.0% | 19067 |
| Template x 1 | 36/100/69 | 36/100/69 | 70190 | 56304 | -19.8% | 56025 |
| Template x 8 | 36/135/90 | 36/149/83 | 53332 | 65439 | 22.7% | 71747 |
| Template x 16 | 36/175/114 | 36/205/99 | 55819 | 65114 | 16.7% | 60812 |
| Template x 32 | 36/255/162 | 36/317/131 | 73421 | 83519 | 13.8% | 84820 |
| Nested x 1 | 36/108/75 | 36/108/75 | 60333 | 53868 | -10.7% | 54656 |
| Nested x 8 | 36/143/96 | 36/157/89 | 50641 | 65610 | 29.6% | 70733 |
| Nested x 16 | 36/183/120 | 36/213/105 | 57832 | 66526 | 15.0% | 62886 |
| Nested x 32 | 36/263/168 | 36/325/137 | 75472 | 87241 | 15.6% | 86981 |
| Bare x 1 | 5/6/3 | 3/4/1 | 6593 | 6292 | -4.6% | 6065 |
| Bare x 8 | 5/41/24 | 3/25/8 | 8235 | 8898 | 8.1% | 8835 |
| Bare x 16 | 5/81/48 | 3/49/16 | 11470 | 10078 | -12.1% | 9705 |
| Bare x 32 | 5/161/96 | 3/97/32 | 18397 | 14853 | -19.3% | 14154 |
| Markers x 1 | 10/57/29 | 10/84/35 | 19471 | 18281 | -6.1% | 18297 |
| Markers x 8 | 10/309/127 | 10/525/175 | 67172 | 80826 | 20.3% | 80792 |
| Markers x 16 | 10/597/239 | 10/1029/335 | 110850 | 121928 | 10.0% | 109716 |
| Markers x 32 | 10/1173/463 | 10/2037/655 | 218058 | 226802 | 4.0% | 216882 |
| Attributed x 1 | 10/29/18 | 10/37/22 | 12322 | 11572 | -6.1% | 11698 |
| Attributed x 8 | 10/225/144 | 10/289/176 | 44670 | 56774 | 27.1% | 58358 |
| Attributed x 16 | 10/449/288 | 10/577/352 | 80041 | 89060 | 11.3% | 85245 |
| Attributed x 32 | 10/897/576 | 10/1153/704 | 156219 | 169014 | 8.2% | 167385 |
| Plain x 1 | 10/21/15 | 10/21/15 | 10116 | 9017 | -10.9% | 8839 |
| Plain x 8 | 10/161/120 | 10/161/120 | 27937 | 32995 | 18.1% | 33260 |
| Plain x 16 | 10/321/240 | 10/321/240 | 45066 | 46088 | 2.3% | 46919 |
| Plain x 32 | 10/641/480 | 10/641/480 | 86815 | 92909 | 7.0% | 84937 |
| Pointers x 1 | 9/27/16 | 9/27/16 | 10585 | 10165 | -4.0% | 9305 |
| Pointers x 8 | 9/209/128 | 9/209/128 | 33321 | 41302 | 24.0% | 41940 |
| Pointers x 16 | 9/417/256 | 9/417/256 | 55527 | 62574 | 12.7% | 55602 |
| Pointers x 32 | 9/833/512 | 9/833/512 | 104375 | 110927 | 6.3% | 106770 |
| Members x 1 | 9/44/28 | 9/44/28 | 13816 | 12893 | -6.7% | 11988 |
| Members x 8 | 9/345/224 | 9/345/224 | 53179 | 65715 | 23.6% | 68944 |
| Members x 16 | 9/689/448 | 9/689/448 | 98589 | 103845 | 5.3% | 98023 |
| Members x 32 | 9/1377/896 | 9/1377/896 | 196138 | 196161 | 0.0% | 192993 |
| Vlpp.i | 576/1565440/1365946 | 576/1566550/1366518 | 1074827 | 1057036 | -1.7% | 1043363 |

#### Recognition and replay

The last two columns count distinct first-phase trace nodes remaining after recognition. Each row uses the same input in both builds, including the original constructor and linkage controls. Three inputs failed replay before the change, `TypedBodySemi`, `TypedBodyRun` and `TypedPair`. All now complete replay and JSON round trips.

| Traced file | Before | After | Surviving before | Surviving after |
| --- | ---: | ---: | ---: | ---: |
| TypedBody | 12/70/41 | 12/70/41 | 36 | 36 |
| TypedBodySemi | 12/83/44 | 11/76/42 | 58 | 51 |
| TypedBodyRun | 12/105/56 | 11/90/46 | 74 | 59 |
| TypedPair | 40/321/184 | 11/167/89 | 234 | 114 |
| TypedReturn | 11/77/47 | 11/75/45 | 45 | 43 |
| WrappedRun | 36/148/102 | 36/148/96 | 115 | 111 |
| MarkerRun | 10/98/57 | 10/125/62 | 84 | 74 |
| LinkagePlain | 11/49/27 | 11/49/27 | 34 | 34 |
| LinkageAttribute | 11/57/30 | 11/65/34 | 42 | 42 |
| LinkageBlock | 11/59/30 | 11/67/34 | 44 | 44 |
| LinkageClass | 7/45/29 | 7/45/29 | 27 | 27 |
| CtorNamedSemi | 24/101/74 | 24/91/71 | 46 | 46 |
| CtorUnnamedSemi | 23/108/71 | 23/97/68 | 69 | 69 |
| CtorNullSemi | 24/178/106 | 24/167/103 | 113 | 113 |
| CtorTwoSemis | 23/224/156 | 23/202/150 | 149 | 149 |
| DeductionAndParens | 23/194/131 | 23/183/128 | 134 | 134 |
| CtorControl | 24/88/70 | 24/88/70 | 44 | 44 |
| CtorUnnamed | 23/87/67 | 23/87/67 | 39 | 39 |
| CtorComma | 61/268/197 | 61/268/197 | 211 | 211 |
| CtorParens | 85/362/314 | 85/362/314 | 228 | 228 |
| CtorTwo | 24/86/71 | 24/86/71 | 78 | 78 |

#### What the traces show

- `TypedBody` retains only the block at 47/51. With a following semicolon both brace paths at 46/48 and 47/51 survive. In `TypedBodySemi` the old 60/67 semicolon pair becomes 55/62. The new merge at 56 leads to one `ResolveAmbiguity(DeclaratorVariablePartCommon, 0)` at token 9, then one variables declaration and one section. With three semicolons the resolution is at token 11. The initializer takes its required literal and two separators, while the body takes three separators. `TypedReturn` builds a single statement initializer, with the closing brace at 53 and separator at 57.
- In `TypedPair`, first-phase merges 70 and 127 correspond to two separate resolutions at tokens 11 and 19. The next `int` is at trace 137. Replay creates one section with three members. Previously four combinations reached a single section-level choice. The peak fell from 40 to 11.
- In `CtorUnnamedSemi` the closing braces stay at 65/68. Semicolons 77/84 become 72/79 and merge at 77. Replay resolves one variables declaration and builds the section once. The qualified `Ptr` case resolves at token 18 and leaves `int next;` separate. The two constructor choices and the deduction guide controls retain their original scope.
- `WrappedRun` consumes the linkage child's semicolons at 19/21/24 instead of 19/29/34. Each child spans its complete run. The template still resolves its parameter and declarator independently. Plain linkage is unchanged. In the attributed linkage control the first bracket moves from 6 to 7 and the name from 13 to 21. There are eight extra allocations but the same 42 surviving traces.
- A temporary walk of the recognition pool exposed the missing IDs in `MarkerRun`. For `[[a]];`, separator paths 4 and 6 survive the first two brackets. Declaration paths 5 and 7 die before the semicolon at 20. For `[[d]] int m;`, separator paths 89 and 91 reach 102 and die at `int`. Declaration paths 90 and 92 reach 104 and continue at 105. Replay builds the marker values and discards them. Only `[[d]]` attaches to a declaration. The file has two entries and no resolution instruction. The gap between allocated and surviving traces rises from 14 to 51.
- Across the 93 before/after first-phase logs, 80 keep the same sequence of trace IDs and input kinds. The 13 differences are the rows with changed counts in the trace table. All 85 JSON results present before the task match after omitting `followingEmpty` from the old trees, including six non-null instances. The seven new file traces all produce JSON.

#### Performance decision

Keep the change. The full translation unit retains a peak of 576, with 1,110 more traces (0.071%) and 572 more return stacks (0.042%). Median parsing moved from 1,074.827 ms to 1,057.036 ms and repeated at 1,043.363 ms. The original and first regenerated interquartile ranges overlap. These timings support comparable performance.

There is a measurable local cost. Attributed declarations add eight traces and four stacks per declaration. The two marker runs together add 27 traces and six stacks per repetition. Both peaks stay at ten, and doubling the input continues to produce linear growth. At 32 repetitions the two regenerated timings were 8.2% and 7.1% slower for attributed declarations, and 4.0% slower and 0.5% faster for markers. The plain declaration controls have identical counts. At eight repetitions even those controls varied by 18–30%, so the short-batch changes include machine variation.

At 32 semicolons the two template cases take about 14–16% longer. Both declarator readings traverse the run before they can merge. Their trace increase is two per extra separator, with one fewer return stack per extra separator and no peak increase. Bare runs, access labels and plain linkage improve at this size. The paired typed case uses about half the traces, and the original translation unit shows no significant slowdown. The isolated costs on deliberately long runs do not warrant deferring the fix.

#### Final verification

The final Debug x64 pass ran the twelve projects in the order specified by <VlppParser2 repo>/Project.md and rebuilt the solution after each generator. The first eleven passed 1,972 tests and `BuiltInTest_Cpp` passed 1,098, totaling 3,070. No files were skipped and no memory leaks were reported. Both final solution builds reported zero warnings and zero errors. The final Release x64 C++ run passed all 1,098 tests. Its 100 recognition measurements and all 363 trace, instruction and JSON files matched Debug. The TypeScript preparation and package build passed. An additional in-memory strict TypeScript check against the generated C++ schema reported zero diagnostics for the 54 file-entry JSON results.

Preprocessing reproduced all 25 inputs byte-for-byte. Release x64 `Experiment_Cpp` returned 0 for the original `Vlpp.i` with the same hash and line count. The leading semicolons at 30091–30092 and 30313–30314 remain in the atomic classes, and the constructor at 32601 still reads `Ptr(std::nullptr_t) {};`. The one new experiment input was the first unchecked file, `Vlpp.Linux.i` (41,729 lines). It also returned 0. The experiment checklist now records that success and retains the existing progress section. The typed case is marked fixed, the constructor note and syntax guide describe the new ownership, and the resolved case has left the improvement list. No parser-generator crash or new unsupported feature was observed.
