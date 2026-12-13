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

- No.1 Give each declaration its complete run of separators

## No.1 Give each declaration its complete run of separators

The two typed alternatives already share a common ambiguity-enabled declarator part. Give each the same endpoint by consuming trailing separators on both paths, including the required first literal on the initializer path. Use a single nonempty `_DeclSemicolon` for either a bare semicolon or one with attributes. Calls without a destination use `BuildDiscardRuleSyntax` in <VlppParser2 repo>/Source/ParserGen/CompileSyntax_CompileSyntax.cpp. Discard the returned `BalancedToken` and intermediate attribute results. A failed attempt before a real declaration must leave its leading attributes available.

Let file and body entries and access labels take a leading run. Leave a wrapped declaration as the only owner of its trailing run and keep the empty unbraced linkage form. Remove the old untyped preference and empty-declaration AST. Keep block statements on their existing route. Compare the new paths at attribute prefixes as well as successful replay before deciding whether to keep this design.

### CODE CHANGE
