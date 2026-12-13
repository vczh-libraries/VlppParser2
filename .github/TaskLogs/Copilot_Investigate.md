# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

# Fixing Recognized Unsupported Syntax

Address the four [Vlpp.i failures](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-vlppi) together. The original file has 44,113 lines. The experiment reached a complete AST only after changing 18 lines. Use the original file for acceptance.

The proposed patches build on one another. Paths in patch headers are relative to `<VlppParser2 repo>`. Concatenate the five diff blocks in order and check them with `git apply --cached --check --unidiff-zero -`. The last block inserts the [paired trace tests](#paired-traces-for-all-four-changes) after the existing trace helpers.

Use the [syntax design](doc/cpp/SyntaxDesign.md) and [indexing priorities](doc/cpp/Philosophy.md) throughout. Keep the existing lexer tokens and balanced payload rule. The declaration fixtures run through the directory scan in [TestDecls.cpp](Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp). Add the focused AST checks described below alongside the existing tests. Update the design guide when the new ownership rules are confirmed.

## MSVC Class-Head Declaration Specifiers

`Vlpp.i` line 22911, [MSVC class-head case](doc/cpp/Cases_MSVC.md#msvc-class-head-declaration-specifiers).

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
@@ -41,4 +41,5 @@
 class ClassDeclaration : Declaration
 {
     var headAttributes : AttributeSpecifier[];
+    var headKeywords : DeclaratorKeyword[];
     var kind : ClassKind;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -36,4 +36,8 @@
 @public _DeclarationKeywordWithoutFriend
   ::= "extern":keyword [STRING] as DeclaratorKeyword
+  ::= !_MSVC_Declspec
+  ;
+
+@public _MSVC_Declspec
   ::= "__declspec":keyword _ParenthesizedTokens:payload as DeclaratorKeyword
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
@@ -36,6 +36,10 @@
   ::= "union"  as partial ClassDeclaration {kind = Union}
   ;

-@public _ClassDecl
-  ::= _ClassDeclPrefix {_AttributeSpecifier:headAttributes} [ID:name [_GenericArguments:arguments] ["abstract":abstractKeyword]]
+_ClassHead
+  ::= _ClassDeclPrefix {_AttributeSpecifier:headAttributes | _MSVC_Declspec:headKeywords} as partial ClassDeclaration
+  ;
+
+@public _ClassDecl
+  ::= _ClassHead [ID:name [_GenericArguments:arguments] ["abstract":abstractKeyword]]
       _ClassBody:body as ClassDeclaration
@@ -44,3 +48,3 @@
 @public _ClassForwardDecl
-  ::= _ClassDeclPrefix {_AttributeSpecifier:headAttributes} ID:name [_GenericArguments:arguments] as ClassDeclaration
+  ::= _ClassHead ID:name [_GenericArguments:arguments] as ClassDeclaration
   ;
\ No newline at end of file
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcClassHeads.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcClassHeads.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcClassHeads.txt
@@ -0,0 +1,4 @@
+extern "C++" class __declspec(dllimport) _Lockit {};
+struct __declspec(align(16)) [[nodiscard]] __declspec(dllexport) Record {};
+union __declspec(dllexport) U;
+__declspec(dllexport) class Prefix {};
```

Share the existing `__declspec` rule between declaration prefixes and class heads. The partial `_ClassHead` puts the same attachment points on definitions and forward declarations. Restrict the new position to `__declspec` and the existing attributes. Taking every declaration keyword here would also admit `friend` and `extern`.

In `TestDecls.cpp`, check the linkage child for `_Lockit` after the next change. Check both balanced payloads on `Record`, with the attribute between them by source range. Require a null body for `U` and keep the specifier on `Prefix` in the inherited `keywords` list. Retain the existing `MsvcDeclarations.txt` and `Attributes.txt` controls.

## Attributes After a Linkage String

`Vlpp.i` lines 24220, 24892, 25144 and 28423, [C++17 case 1](doc/cpp/Cases_17.md#attributes-after-a-linkage-string).

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -47,4 +47,6 @@
 class ExternDeclaration : Declaration
 {
+    var language : token;
+    var openBrace : token;
     var decls : Declaration[];
 }
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -36,4 +36,4 @@
 @public _DeclarationKeywordWithoutFriend
-  ::= "extern":keyword [STRING] as DeclaratorKeyword
+  ::= "extern":keyword as DeclaratorKeyword
   ::= !_MSVC_Declspec
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -92,3 +92,4 @@
 @public _ExternDeclRejectSemicolon
-  ::= "extern" [STRING] "{" {_DeclRejectSemicolon:decls} "}" as ExternDeclaration
+  ::= "extern" [STRING:language] "{":openBrace {_DeclRejectSemicolon:decls} "}" as ExternDeclaration
+  ::= "extern" STRING:language _DeclRejectSemicolon:decls as ExternDeclaration
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/LinkageAttributes.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/LinkageAttributes.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/LinkageAttributes.txt
@@ -0,0 +1,8 @@
+extern "C++" [[nodiscard]] int f();
+extern "C++" [[nodiscard]] int __cdecl uncaught_exceptions() noexcept;
+extern "C++" [[noreturn]] void __cdecl __ExceptionPtrRethrow(const void*);
+extern "C++" [[nodiscard]] new_handler __cdecl get_new_handler() noexcept;
+extern "C++" [[noreturn]] void __cdecl _Throw_Cpp_error(int _Code);
+extern "C" [[first]] [[second]] int g();
+extern "C" { [[nodiscard]] int h(); }
+extern int value;
```

Give both linkage forms one owner. After the language string, a single declaration re-enters `_DeclRejectSemicolon`, which already handles leading attributes, keywords, bodies and terminators. Removing the optional string from the plain `extern` keyword closes the duplicate route for unannotated functions and classes.

This changes the tree for an existing unbraced linkage specification. A `CppExternDeclaration` now holds its one child. The language token preserves the spelling, and `openBrace` distinguishes a one-child block. In `TestDecls.cpp`, check both attributes on `g` in order, the brace on the block containing `h`, and an ordinary `extern` keyword on `value`. Recheck `ExternC.txt`, `extern template` in `Instantiation.txt` and the `__cdecl` declarators. No extra semicolon should be consumed after a complete child.

## MSVC Pragmas Within Statements

`Vlpp.i` lines 28672, 28946 and 29185 represent twelve affected calls. Cover the [MSVC statement case](doc/cpp/Cases_MSVC.md#msvc-pragmas-within-statements) too.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
@@ -5,4 +5,5 @@
 class AttributedStat : Statement
 {
+    var pragmas : StatementPragma[];
     var attributes : AttributeSpecifier[];
     var stat : Statement;
@@ -15,7 +16,12 @@
 @public @sealed class BlockStat : Statement
 {
     var statements : Statement[];
 }
+
+class StatementPragma
+{
+    var payload : BalancedToken;
+}

 class ExprStat : Statement
 {
@@ -22,4 +28,5 @@
     var expr : TypeOrExpr;
+    var trailingPragmas : StatementPragma[];
 }

 class DeclStat : Statement
@@ -26,3 +33,4 @@
 {
     var decl : Declaration;
+    var trailingPragmas : StatementPragma[];
 }
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
@@ -2,7 +2,11 @@
 // Statements
 //////////////////////////////////////////////////////////////////

-_ExprStat
-  ::= _Expr:expr ";" as ExprStat
-  ::= _DeclNeedSemicolon:decl ";" as DeclStat
+_MSVC_StatementPragma
+  ::= "__pragma" _ParenthesizedTokens:payload as StatementPragma
+  ;
+
+_ExprStat
+  ::= _Expr:expr {_MSVC_StatementPragma:trailingPragmas} ";" as ExprStat
+  ::= _DeclNeedSemicolon:decl {_MSVC_StatementPragma:trailingPragmas} ";" as DeclStat
   ;
@@ -58,7 +62,12 @@
   ::= "switch" "(" _ExprOrVarCondition:condition ")" _Stat:stat as SwitchStat
   ;

-@parser _Stat
-  ::= !_StatementCore
-  ::= _AttributeSpecifier:attributes {_AttributeSpecifier:attributes} _StatementCore:stat as AttributedStat
+_StatementPrefix
+  ::= _AttributeSpecifier:attributes as partial AttributedStat
+  ::= _MSVC_StatementPragma:pragmas as partial AttributedStat
+  ;
+
+@parser _Stat
+  ::= !_StatementCore
+  ::= _StatementPrefix {_StatementPrefix} _StatementCore:stat as AttributedStat
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Input/Statements_SingleLevel.txt b/Test/Source/BuiltIn-Cpp/Input/Statements_SingleLevel.txt
--- a/Test/Source/BuiltIn-Cpp/Input/Statements_SingleLevel.txt
+++ b/Test/Source/BuiltIn-Cpp/Input/Statements_SingleLevel.txt
@@ -52,2 +52,8 @@
 [[fallthrough]];
+__pragma(warning(push)) _ReadWriteBarrier();
+_ReadWriteBarrier() __pragma(warning(pop));
+__pragma(warning(push)) __pragma(warning(disable : 4996)) _ReadWriteBarrier() __pragma(warning(pop));
+if (_Order != memory_order_relaxed) { __pragma(warning(push)) __pragma(warning(disable : 4996)) _ReadWriteBarrier() __pragma(warning(pop)); }
+if (ok) __pragma(warning(push)) f(1) __pragma(warning(pop)); else g();
+[[maybe_unused]] __pragma(warning(push)) int value __pragma(warning(pop));
 [[maybe_unused]] int value;
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcStatementPragmas.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcStatementPragmas.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcStatementPragmas.txt
@@ -0,0 +1,4 @@
+void f() { __pragma(warning(push)) _ReadWriteBarrier() __pragma(warning(pop)); }
+void store() {
+    __pragma(warning(push)) __pragma(warning(disable : 4996)) _ReadWriteBarrier() __pragma(warning(pop)); __iso_volatile_store32((reinterpret_cast<int*>(&_Spinlock)), (0));
+}
```

A nonempty prefix creates one `AttributedStat` around the complete statement. A leading pragma therefore cannot become the sole body of an `if` and leave its call outside. At the other end, each simple statement keeps its own semicolon and accepts a list of pragmas immediately before it. The two placements use the same balanced payload. Neither requires a new expression alternative or a change to declaration-level `__pragma`.

In [TestStatements.cpp](Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp), check the push and disable payloads in order, the separate pop and the original call range. Check the unbraced `if` and its `else`, mixed attributes and pragmas, and the second statement after the barrier in `store`. Preserve both local readings of `A<B>C;` when decorated. Check that a missing closing parenthesis fails. Use source ranges to compare the order of mixed attachments.

## A Semicolon After a Constructor Body

`Vlpp.i` line 32601, [constructor case 1](doc/cpp/Cases_Improvement.md#a-semicolon-after-a-constructor-body).

Inside `template<typename T> class Ptr`, `Ptr(std::nullptr_t) {};` defines a [constructor](https://eel.is/c++draft/class.ctor.general) with one unnamed parameter, followed by an empty declaration. Here `Ptr` is the [injected class name](https://eel.is/c++draft/temp.local). The resemblance to class template argument deduction (CTAD) comes from the other syntactic reading. A type can precede a parenthesized object name and a brace initializer. At namespace scope, `Box (object){};` can genuinely use [CTAD](https://eel.is/c++draft/dcl.type.class.deduct) with the [deduction guide](https://eel.is/c++draft/temp.deduct.guide) `Box() -> Box<int>;`. The syntax tree should keep the object reading available without performing deduction.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -35,6 +35,6 @@
     var decl : Declaration;
 }

-class EmptyDeclaration : Declaration
+@public @sealed class EmptyDeclaration : Declaration
 {
 }
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
@@ -40,3 +40,4 @@
     var init : VarInit;
     var nextVarPart : DeclaratorVariablePart;
+    var followingEmpty : EmptyDeclaration;
 }
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -35,8 +35,12 @@
 @public _DeclRejectSemicolon
   ::= {_AttributeSpecifier:attributes} !_CompleteDecl
   ;

-_CompleteDecl
-  ::= !_DeclSharedWithoutSemicolon ";"
-  ::= ";" as EmptyDeclaration
+@public _EmptyDecl
+  ::= ";" as EmptyDeclaration
+  ;
+
+_CompleteDecl
+  ::= !_DeclSharedWithoutSemicolon ";"
+  ::= !_EmptyDecl
   ::= "__pragma" _ParenthesizedTokens:payload as PragmaDeclaration
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
@@ -170,3 +170,4 @@
 _UntypedFuncDeclVariablePart
-  ::= _DeclaratorUntypedFuncWithoutKeyword:declarator (_VarStatInit:init | ";") as DeclaratorVariablePart
+  ::= _DeclaratorUntypedFuncWithoutKeyword:declarator
+      (_VarStatInit:init +[_EmptyDecl:followingEmpty] | ";") as DeclaratorVariablePart
   ;
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/ConstructorSemicolons.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/ConstructorSemicolons.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/ConstructorSemicolons.txt
@@ -0,0 +1,9 @@
+struct Owner { public: Owner(T) {}; };
+template<class T> class Ptr { public: Ptr() = default; Ptr(std::nullptr_t) {}; int next; };
+struct Named { Named(T value) {};; };
+struct Pair { int before; Pair(A) {}; Pair(B) {}; int after; };
+struct Data { int (member){}; };
+template<class T> struct Box {};
+Box() -> Box<int>;
+Box (object){};
+Box direct{};
```

Recognition already reaches the end. Replay fails because the untyped definition and its empty declaration contribute two entries where the typed object contributes one. The smallest common owner then becomes the entire `ClassMemberPart`.

Prefer consuming **one** immediately following bare semicolon on the untyped body path. Store it as a distinct `EmptyDeclaration` with its own range in `followingEmpty`. The block still ends at `}`. The preference settles only which rule owns the semicolon. Both declaration candidates now span the same tokens and can use `CppDeclarationToResolve` in one list slot. Keep `ClassMemberPart` unambiguous and leave the typed initializer and forward declaration paths intact.

In [TestAmbiguity.cpp](Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp), check the new ownership even for unambiguous untyped bodies, including destructors and conversion functions. In `Named`, the first semicolon belongs to the body candidate and the second remains a sibling. Standalone `;;` still produces two empty declarations. Check `Data` has one initialized object. Keep `ConstructorParameters.txt` unchanged as the control without a semicolon. Verify the two independent choices in `Pair` and the unaffected neighbors in both access-section forms. Reject a result that duplicates an entire section or selects a constructor solely because a name looks like a type.

### Paired traces for all four changes

Capture the existing `BuiltInTest_Cpp` results before regeneration. Insert these cases in [TestTraced.cpp](Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp) immediately before the constrained-parameter test. Its `traceFile` helper measures recognition and runs replay, JSON output and round-trip checks.

```diff
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -449,0 +450,110 @@
+	TEST_CASE(L"Class head specifiers")
+	{
+		traceFile(L"ClassHeadPlain", L"class _Lockit {};");
+		WString input = L"class __declspec(dllimport) _Lockit {};";
+		auto file = traceFile(L"ClassHeadImport", input);
+		auto cls = RequireCppNode<CppClassDeclaration>(file->decls[0]);
+		TEST_ASSERT(cls->name.value == L"_Lockit" && cls->headKeywords.Count() == 1);
+		TEST_ASSERT(cls->keywords.Count() == 0 && cls->headAttributes.Count() == 0);
+		AssertSource(input, cls->headKeywords[0]->payload, L"(dllimport)");
+	});
+
+	TEST_CASE(L"Linkage owns one complete declaration")
+	{
+		traceFile(L"LinkagePlain", L"extern \"C++\" int f();");
+		WString input = L"extern \"C++\" [[nodiscard]] int f();";
+		auto file = traceFile(L"LinkageAttribute", input);
+		auto linkage = RequireCppNode<CppExternDeclaration>(file->decls[0]);
+		TEST_ASSERT(linkage->language.value == L"\"C++\"" && linkage->openBrace.value.Length() == 0);
+		TEST_ASSERT(linkage->attributes.Count() == 0 && linkage->decls.Count() == 1);
+		auto child = RequireCppNode<CppVariablesDeclaration>(linkage->decls[0]);
+		TEST_ASSERT(child->attributes.Count() == 1);
+		AssertSource(input, child->attributes[0], L"[[nodiscard]]");
+		traceFile(L"LinkageBlock", L"extern \"C++\" { [[nodiscard]] int f(); }");
+		traceFile(L"LinkageClass", L"extern \"C++\" class __declspec(dllimport) _Lockit {};");
+	});
+
+	TEST_CASE(L"Pragmas at the two edges of a statement")
+	{
+		traceFile(L"BarrierPlain", L"void f() { _ReadWriteBarrier(); }");
+		traceFile(L"BarrierBefore", L"void f() { __pragma(warning(push)) _ReadWriteBarrier(); }");
+		traceFile(L"BarrierAfter", L"void f() { _ReadWriteBarrier() __pragma(warning(pop)); }");
+		traceFile(L"BarrierRepeated", L"void f() { __pragma(warning(push)) __pragma(warning(disable : 4996)) _ReadWriteBarrier() __pragma(warning(pop)); }");
+		WString input = L"void f() { __pragma(warning(push)) _ReadWriteBarrier() __pragma(warning(pop)); }";
+		auto file = traceFile(L"BarrierBoth", input);
+		auto function = RequireCppNode<CppVariablesDeclaration>(file->decls[0]);
+		auto block = RequireCppNode<CppVarStatInit>(FirstPart(function)->init)->stat;
+		TEST_ASSERT(block->statements.Count() == 1);
+		auto prefix = RequireCppNode<CppAttributedStat>(block->statements[0]);
+		TEST_ASSERT(prefix->pragmas.Count() == 1);
+		AssertSource(input, prefix->pragmas[0]->payload, L"(warning(push))");
+		auto choice = RequireCppNode<CppStatementToResolve>(prefix->stat);
+		AssertAmbiguousBranches<CppExprStat, CppDeclStat>::AssertCandidates(choice->candidates);
+		auto expr = From(choice->candidates).FindType<CppExprStat>().First();
+		auto decl = From(choice->candidates).FindType<CppDeclStat>().First();
+		AssertSource(input, RequireCppNode<CppCallExpr>(expr->expr), L"_ReadWriteBarrier()");
+		TEST_ASSERT(expr->trailingPragmas.Count() == 1 && decl->trailingPragmas.Count() == 1);
+		AssertSource(input, expr->trailingPragmas[0], L"__pragma(warning(pop))");
+		AssertSource(input, decl->trailingPragmas[0], L"__pragma(warning(pop))");
+	});
+
+	TEST_CASE(L"Keep the constructor and object alternatives in one declaration")
+	{
+		auto checkChoice = [](const WString& input, Ptr<CppDeclaration> decl, const WString& name)
+		{
+			auto choice = RequireCppNode<CppDeclarationToResolve>(decl);
+			TEST_ASSERT(choice->candidates.Count() == 2);
+			vint bodies = 0;
+			for (auto candidate : choice->candidates)
+			{
+				auto vars = RequireCppNode<CppVariablesDeclaration>(candidate);
+				auto part = FirstPart(vars);
+				auto declarator = AssertPrefix(part->declarator, {});
+				if (vars->type)
+				{
+					TEST_ASSERT(!part->followingEmpty);
+					AssertSource(input, declarator->innerDeclarator, name);
+					RequireCppNode<CppVarBraceInit>(part->init);
+				}
+				else
+				{
+					auto suffix = RequireCppNode<CppDeclaratorFunctionPartCommon>(declarator->funcPart);
+					TEST_ASSERT(suffix->parameters.Count() == 1);
+					AssertSource(input, suffix->parameters[0], name);
+					AssertSource(input, RequireCppNode<CppVarStatInit>(part->init)->stat, L"{}");
+					AssertSource(input, part->followingEmpty, L";");
+					bodies++;
+				}
+			}
+			TEST_ASSERT(bodies == 1);
+		};
+		traceFile(L"CtorNamedSemi", L"struct Owner { public: Owner(T n) {}; };");
+		WString owner = L"struct Owner { public: Owner(T) {}; };";
+		auto file = traceFile(L"CtorUnnamedSemi", owner);
+		auto section = RequireCppNode<CppClassDeclaration>(file->decls[0])->body->memberParts[0];
+		TEST_ASSERT(section->decls.Count() == 1);
+		checkChoice(owner, section->decls[0], L"T");
+		WString ptr = L"template<class T> class Ptr { public: Ptr(std::nullptr_t) {}; int next; };";
+		auto wrapper = RequireCppNode<CppTemplateDeclaration>(traceFile(L"CtorNullSemi", ptr)->decls[0]);
+		section = RequireCppNode<CppClassDeclaration>(wrapper->decl)->body->memberParts[0];
+		TEST_ASSERT(section->decls.Count() == 2);
+		checkChoice(ptr, section->decls[0], L"std::nullptr_t");
+		AssertSource(ptr, section->decls[1], L"int next;");
+		WString pair = L"struct Pair { int before; Pair(A) {}; Pair(B) {}; int after; };";
+		auto both = traceFile(L"CtorTwoSemis", pair);
+		auto members = RequireCppNode<CppClassDeclaration>(both->decls[0])->body->memberParts[0];
+		TEST_ASSERT(members->decls.Count() == 4);
+		checkChoice(pair, members->decls[1], L"A");
+		checkChoice(pair, members->decls[2], L"B");
+		WString box = L"template<class T> struct Box {}; Box() -> Box<int>; Box (object){}; Box direct{};";
+		auto objects = traceFile(L"DeductionAndParens", box);
+		TEST_ASSERT(objects->decls.Count() == 4);
+		auto guide = FirstPart(RequireCppNode<CppVariablesDeclaration>(objects->decls[1]));
+		auto suffix = RequireCppNode<CppDeclaratorFunctionPartCommon>(AssertPrefix(guide->declarator, {})->funcPart);
+		AssertSource(box, suffix->deferredType, L"Box<int>");
+		checkChoice(box, objects->decls[2], L"object");
+		auto direct = RequireCppNode<CppVariablesDeclaration>(objects->decls[3]);
+		AssertSource(box, direct->type, L"Box");
+		RequireCppNode<CppVarBraceInit>(FirstPart(direct)->init);
+	});
+
```

Compare the new cases with their controls and compare unchanged inputs against their baseline. Inspect peak concurrency, trace allocations and return-stack allocations from [MeasureRecognition](Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp), including paths that die before replay. Inspect trace ID jumps and the corresponding instructions. In particular, compare `CtorControl` and `CtorUnnamed` with their semicolon variants. The two choices in `Pair` should stay independent. A passing recognition count alone cannot establish this.

Follow the [ordered verification sequence](Project.md#projects-for-verification), including regeneration through `BuiltInTest_Compiler`, the prescribed rebuilds and the TypeScript check. Review the generated parser and trace changes separately. Finish with the original `Vlpp.i` under Release x64 as directed below.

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

Run the four declaration fixtures as separate inputs to the original Release x64 experiment. Compare recognition with replay for the unnamed constructor and repeat the full input check with the unchanged 44,113-line file. The original C++ Debug x64 suite must provide the baseline before regenerating anything.

- Check class heads, linkage, statement wrappers and both trailing pragma owners by AST type, order, source range and delimiter. Check the old declaration controls, a missing parenthesis and an unbraced conditional.
- Require one local declaration choice per ambiguous member with matching spans, distinct empty declarations, intact neighbors and both object and function readings. Check named constructors, destructors, conversion functions, a deduction guide and direct initialization.
- Compare peak concurrency, allocated traces and return stacks, including discarded paths. Inspect surviving trace IDs, replay instructions and JSON for the paired cases. Reject unnecessary growth or duplicated member sections.
- Run the ordered Windows builds, all twelve unit projects and TypeScript verification from <VlppParser2 repo>/Project.md. Regenerate the experiment inputs and require the original Vlpp.i hash and exit code 0 in Release x64.

The five concatenated diffs passed `git apply --cached --check --unidiff-zero -`. The original Debug x64 suite passed 1,055 cases with 70 first-phase logs and 45 recognition measurements. Release x64 stopped on `__declspec` at 22911:20 in the original file (SHA-256 `08AB803A171344A636D7BCF2533A995A1BDE4DAE99F76715698E73ADA1A2C03A`). Each new declaration fixture also failed independently. The class head, linkage and statement cases stopped at the first `__declspec`, `[` and `__pragma` respectively. The constructor fixture failed in replay because `cpp_parser::CppClassMemberPart` cannot hold alternatives.

A temporary recognition probe in <VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp also rejected each pragma position alone. It accepted the named and unnamed semicolon forms at 24/92/72 and 23/99/69 (peak concurrent paths, trace allocations, return-stack allocations). The qualified constructor cost 24/190/119, the pair 46/337/250 and the deduction example 23/214/150. The probe was removed after measurement.

# PROPOSALS

- No.1 Keep specifiers, pragmas and the following empty declaration on their local AST owners

## No.1 Keep specifiers, pragmas and the following empty declaration on their local AST owners

Share the balanced specifier rule across prefix and class-head positions. Give the linkage string to a complete linkage declaration and route its unbraced child through the ordinary declaration entry. A leading sequence of pragmas and attributes should wrap one statement. Each simple statement candidate keeps its trailing pragmas and terminator.

The untyped body and the empty declaration currently form two sibling entries while a typed object consumes the same span in one. Prefer taking just the next bare semicolon into a separate empty node on the untyped part. The common span should permit two candidates within one declaration. Check the typed branch survives and the second semicolon remains independent. Compare the proposed syntax with the baseline before deciding whether these rules need further factoring.

### CODE CHANGE
