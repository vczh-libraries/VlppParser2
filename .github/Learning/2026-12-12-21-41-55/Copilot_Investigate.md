# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

Read `job.experiment-cpp.prompt.md` to understand the context.

Delete `Preprocess.proj` since we no longer need this file.
Make sure `Preprocess.ps1` generated `*.i` files with `# line` information.
Make sure `Preprocess.ps1` is adding include folders correctly. For example, we know `Vlpp` is part of `VlppOS`'s dependency, when preprocessing files in `VlppOS`, we should add `REPO-ROOT/../Vlpp/Release/Release/IncludeOnly` to its include directory, to make sure the generated `*.i` file include sources in `REPO-ROOT/../Vlpp/Source` instead of CodePack-ed files.

For `### Preprocessing Requires a Separate Component`, we should fix it in `Experiment_Cpp`, after a file is `File::ReadAllLines` into a list, find any line that begins with multiple spaces and "#", add "//" at the beginning, at the end `GenerateToStream` to turn the `List<WString>` into a `WString` before parsing.

# Fixing Recognized Unsupported Syntax

Cover the 30 entries in [the Vlpp.i experiment](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-vlppi) together with **every example in each linked case**. The line numbers below identify the original input. Regenerated files with line markers can have different line numbers.

The proposed diffs build on one another in the order shown. Paths in patch headers are relative to `<VlppParser2 repo>`. Some C++ hunks use zero context. Check the concatenated diff blocks with `git apply --check --cached --unidiff-zero -`. The grammar inputs live under `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax`.

Inline short spellings beside their peers, including vendor keywords. Keep **every MSVC-specific rule name prefixed with `_MSVC_`** when a separate rule is warranted. Follow the named alternatives in families such as `_GenericParameter` and `_ShortTypeElse`. Keep a separate rule when it builds a list item, controls precedence or shares syntax across files.

Verify the grammar and the resulting trees together.

- Capture the current `BuiltInTest_Cpp` traces and recognition counts first. Compare the same inputs after regeneration, including peak concurrency, allocated traces and return stacks from `TestTypeExpr.cpp`. Inspect significant changes in trace IDs before accepting a proposal.
- Add focused tests to `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp`. Extend the keyword checks in `TestLexer.cpp` for each new keyword. Exercise the appropriate expression, type, statement or file entry and check the returned AST, source ranges and surviving alternatives.
- Add regression inputs under `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input`.
  - For files, choose a subdirectory of `Declarations` from `Decls`, `Members_Decls`, `Generic_Decls`, `GenericMember_Decls` or `GenericPS_Decls`. `TestDecls.cpp` enumerates these directories.
  - Put individual expressions in `TypeOrExpr_PrimitiveExprs.txt`, `TypeOrExpr_Exprs.txt` or `TypeOrExpr_LambdaExprs.txt` and statements in `Statements_SingleLevel.txt`.
  - Match each file’s AST checks. For `__unaligned`, extend the `TypeOrExpr_Types.txt` check in `TestTypeExpr.cpp` with `CppUnalignedType` and put pointer cases in `TypeOrExpr_Declarators_Anonymous.txt`.
- Add a paired case in `TestTraced.cpp` wherever paths compete, even if one dies before the end of the input. Follow [Requires Expressions](#requires-expressions) for the test and the trace review. Include attribute attachment, dependent names, folds versus parentheses, placement versus parenthesized types in `new`, and all six ambiguity failures.
- For the six ambiguity failures, distinguish successful recognition from successful replay. The last three diffs are hypotheses about execution order. Retest after each change and keep only changes the traces justify. If a failure persists, isolate the smallest grammar and input, then inspect the branch, merge and object boundaries described in [ambiguity and AST execution](doc/AmbiguityAndAstExecution.md). A postpass cannot repair a missing AST. Preserve choices that require lookup.
- Regenerate through `BuiltInTest_Compiler`, follow the ordered builds, tests and TypeScript checks in [Project.md](Project.md), and update [Syntax Design](doc/cpp/SyntaxDesign.md) for changed contracts. Review generated output for unintended changes and rerun the complete, unreduced `Vlpp.i` with `Experiment_Cpp` in Release x64 before marking the cases.

## Preprocessing Requires a Separate Component

`Vlpp.i` lines 29, 3490 · [Cases_Tokenizer.md](doc/cpp/Cases_Tokenizer.md#preprocessing-requires-a-separate-component-wont-fix)

```diff
--- a/Test/UnitTest/Experiment_Cpp/Main.cpp
+++ b/Test/UnitTest/Experiment_Cpp/Main.cpp
@@ -17,4 +17,2 @@
-	WString input;
-	stream::BomEncoder::Encoding encoding;
-	bool containsBom;
-	if (!File(path).ReadAllTextWithEncodingTesting(input, encoding, containsBom))
+	collections::List<WString> lines;
+	if (!File(path).ReadAllLinesByBom(lines))
@@ -26,0 +25,20 @@
+	auto joinLines = [&]()
+	{
+		return stream::GenerateToStream([&](stream::StreamWriter& writer)
+		{
+			for (auto&& line : lines) writer.WriteLine(line);
+		});
+	};
+	{
+		auto source = joinLines();
+		for (auto&& token : parser.Lexer().Parse(source))
+		{
+			if (token.token != (vint)cpp_parser::CppTokens::SHARP) continue;
+			auto&& line = lines[token.rowStart];
+			vint i = 0;
+			while (i < line.Length() && (line[i] == L' ' || line[i] == L'\t')) i++;
+			if (i == token.columnStart) line = L"//" + line;
+		}
+	}
+	auto input = joinLines();
+
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -193,5 +193,5 @@
 ID						:[a-zA-Z_][a-zA-Z0-9_]*
 discard SPACE			:/s+
-discard DOCUMENT		://////([^//][^\r\n]*)?
+discard DOCUMENT		://////([^//\r\n][^\r\n]*)?
 discard COMMENT1		:////[^\r\n]*
 discard COMMENT2		:///*([^*]|/*+[^*//])*/*+//
\ No newline at end of file
```

Keep the preprocessing work above. Use the available `vl::filesystem::File::ReadAllLinesByBom` and `vl::stream::GenerateToStream` APIs from `<VlppParser2 repo>/Import/VlppOS.h`. Inspecting `SHARP` tokens skips hashes inside raw strings. Commenting the whole line keeps physical rows stable for `#pragma`, `#line`, numeric line markers and a lone `#`. The documentation-comment rule must also stop at a bare line ending so it cannot absorb the next row. Keep `SHARP` as a token elsewhere.

Exercise the five tokenizer cases with a compiler preprocessor that supports the required features and has the referenced headers and resources. It owns macro expansion, conditionals, `_Pragma` and `#embed`. The line filter is for residual directives in preprocessed input. Check a multiline raw string containing a line that starts with `#` as a control. The linked raw-source limitation still applies even when this experiment passes.

## Unaligned Type Qualifiers

`Vlpp.i` line 3868 · [Cases_MSVC.md](doc/cpp/Cases_MSVC.md#unaligned-type-qualifiers)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -12,4 +12,5 @@
 CONST                   :const
 VOLATILE                :volatile
+_MSVC_UNALIGNED         :__unaligned
 OVERRIDE                :override
 NOEXCEPT                :noexcept
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
@@ -23,4 +23,9 @@
 }

+class UnalignedType : TypeOnly
+{
+    var type : TypeOrExpr;
+}
+
 class VolatileType : TypeOnly
 {
@@ -39,4 +44,5 @@
     Const,
     Volatile,
+    Unaligned,
     Pointer,
     Pointer32,
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
@@ -43,4 +43,5 @@
   ::= "const" _TypeBeforeDeclarator_EndingWithQName:type as ConstType
   ::= "volatile" _TypeBeforeDeclarator_EndingWithQName:type as VolatileType
+  ::= "__unaligned" _TypeBeforeDeclarator_EndingWithQName:type as UnalignedType
   ;

@@ -48,4 +49,5 @@
   ::= "const" _ShortTypeElse:type as ConstType
   ::= "volatile" _ShortTypeElse:type as VolatileType
+  ::= "__unaligned" _ShortTypeElse:type as UnalignedType
   ;

@@ -70,4 +72,5 @@
   ::= (_ShortTypeBeforeDeclarator:type | _TypeWithTrailingCV:type) "const" as ConstType
   ::= (_ShortTypeBeforeDeclarator:type | _TypeWithTrailingCV:type) "volatile" as VolatileType
+  ::= (_ShortTypeBeforeDeclarator:type | _TypeWithTrailingCV:type) "__unaligned" as UnalignedType
   ;

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -15,4 +15,5 @@
   ::= "const" as AdvancedType {kind = Const}
   ::= "volatile" as AdvancedType {kind = Volatile}
+  ::= "__unaligned" as AdvancedType {kind = Unaligned}
   ;

```

Treat `__unaligned` like the other qualifiers at each binding level. The leading forms keep the existing distinction between a name and a builtin. Check `__unaligned T (&items)[N]`, `__unaligned int`, `T __unaligned` and `T* __unaligned p`. The first example must retain both the nested reference and the array bound.

## Compiler Intrinsics with Type Operands

`Vlpp.i` line 19280 · [Cases_MSVC.md](doc/cpp/Cases_MSVC.md#compiler-intrinsics-with-type-operands)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -93,4 +93,5 @@
 EXPR___ALIGNOF          :__alignof
 EXPR___UUIDOF           :__uuidof
+_MSVC_TYPE_TRAIT        :__is_convertible_to
 EXPR_SIZEOF             :sizeof
 EXPR_DYNAMIC_CAST       :dynamic_cast
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
@@ -106,4 +106,10 @@
 }

+class TypeTraitExpr : ExprOnly
+{
+    var keyword : token;
+    var types : TypeOrExpr[];
+}
+
 class SysFuncExpr : ExprOnly
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -49,4 +49,5 @@
   ::= "reinterpret_cast":keyword "<" _Type:type ">" "(" _Expr:expr ")"    as CastExpr
   ::= "safe_cast":keyword "<" _Type:type ">" "(" _Expr:expr ")"           as CastExpr
+  ::= "__is_convertible_to":keyword "(" _Type:types {"," _Type:types} ")" as TypeTraitExpr
   ::= "typeid":keyword "(" _TypeOrExpr:argument ")"                       as SysFuncExpr
   ::= "alignof":keyword "(" _TypeOrExpr:argument ")"                      as SysFuncExpr
```

Reserve the exact type-trait spelling ahead of `ID`. This makes `__is_convertible_to(const volatile T*, const volatile U*)` two complete type-ids, even when either operand is a bare name. Keep ordinary calls such as `convertible(x, y)` on the expression-only argument path. Add any other confirmed type-only intrinsics beside the existing `typeid` and `alignof` alternatives.

## Consteval Declarations and Lambdas

`Vlpp.i` line 19909 · [Cases_20.md](doc/cpp/Cases_20.md#consteval-declarations-and-lambdas)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -10,4 +10,5 @@
 DELETE                  :delete
 CONSTEXPR               :constexpr
+CONSTEVAL               :consteval
 CONST                   :const
 VOLATILE                :volatile
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -39,4 +39,5 @@
   ::= !_DeclarationKeyword
   ::= "constexpr":keyword as DeclaratorKeyword
+  ::= "consteval":keyword as DeclaratorKeyword
   ::= "static":keyword as DeclaratorKeyword
   ::= "mutable":keyword as DeclaratorKeyword
@@ -94,4 +95,5 @@
 _FunctionKeyword
   ::= "constexpr":keyword as FunctionKeyword
+  ::= "consteval":keyword as FunctionKeyword
   ::= "&":keyword as FunctionKeyword
   ::= "&&":keyword as FunctionKeyword
```

The declaration prefix reaches immediate free functions, static members and constructors. The suffix already serves lambdas with or without a written parameter list. Check that `static consteval` retains both keywords and `[]() consteval { return 1; }` records the specifier on the lambda header.

## Concepts, Constraints, and Constrained Placeholders

`Vlpp.i` lines 17575, 30079 · [Cases_20.md](doc/cpp/Cases_20.md#concepts-constraints-and-constrained-placeholders)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -10,4 +10,6 @@
 DELETE                  :delete
 CONSTEXPR               :constexpr
+CONCEPT                 :concept
+REQUIRES                :requires
 CONSTEVAL               :consteval
 CONST                   :const
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
@@ -41,7 +41,16 @@
 }

+class ConstrainedGenericParameter : TypeOrExprOrOthers
+{
+    var constraint : QualifiedName;
+    var variadic : token;
+    var id : Identifier;
+    var init : TypeOrExpr;
+}
+
 @public @sealed class GenericHeader
 {
     var parameters : TypeOrExprOrOthers[];
+    var constraint : TypeOrExpr;
 }

--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -13,4 +13,10 @@
 //////////////////////////////////////////////////////////////////

+class ConceptDeclaration : Declaration
+{
+    var name : token;
+    var constraint : TypeOrExpr;
+}
+
 class StaticAssertDeclaration : Declaration
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
@@ -17,4 +17,10 @@
 }

+class ConstrainedPlaceholder : TypeOnly
+{
+    var constraint : QualifiedName;
+    var placeholder : QualifiedName;
+}
+
 class ConstType : TypeOnly
 {
@@ -75,4 +81,5 @@
     var keywords : FunctionKeyword[];
     var deferredType : TypeOrExpr;
+    var constraint : TypeOrExpr;
 }

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt
@@ -28,11 +28,16 @@
   ;

+_ConstrainedGenericParameter
+  ::= _TypeConstraint:constraint ["...":variadic] [_NameIdentifier:id] ["=" _TypeOrExpr_NoComma_NoGT:init] as ConstrainedGenericParameter
+  ;
+
 _GenericParameter
   ::= !_OrdinaryGenericParameter
   ::= !_TypedGenericParameter
+  ::= !_ConstrainedGenericParameter
   ;

 @public _GenericHeader
-  ::= "<" {_GenericParameter:parameters ; ","} ">" as GenericHeader
+  ::= "<" {_GenericParameter:parameters ; ","} ">" ["requires" _ConstraintExpr:constraint] as GenericHeader
   ;

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
@@ -52,7 +52,12 @@
   ;

+_ConstrainedPlaceholder
+  ::= _TypeConstraint:constraint _PlaceholderType:placeholder as ConstrainedPlaceholder
+  ;
+
 _ShortTypeElse : TypeOrExpr
   ::= !_BuiltinType
   ::= !_PlaceholderType
+  ::= !_ConstrainedPlaceholder
   ::= !_LeadingCVElse
   ;
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -67,4 +67,14 @@
   ;

+_ConstraintAnd : TypeOrExpr
+  ::= !_QualifiedName_PrimitiveExpr
+  ::= _ConstraintAnd:left "&&" _QualifiedName_PrimitiveExpr:right as BinaryExpr {op = And}
+  ;
+
+@public _ConstraintExpr : TypeOrExpr
+  ::= !_ConstraintAnd
+  ::= _ConstraintExpr:left "||" _ConstraintAnd:right as BinaryExpr {op = Or}
+  ;
+
 _PostfixUnaryExpr
   ::= !_QualifiedName_PrimitiveExpr
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -111,11 +111,11 @@

 @public _DeclaratorFunctionPart
-  ::= _DeclaratorFunctionParameters {_FunctionKeyword:keywords} ["->" _Type:deferredType] as DeclaratorFunctionPart
+  ::= _DeclaratorFunctionParameters {_FunctionKeyword:keywords} ["->" _Type:deferredType] ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
   ;

 @public _DeclaratorFunctionPartOptionalParameters
   ::= !_DeclaratorFunctionPart
-  ::= _FunctionKeyword:keywords {_FunctionKeyword:keywords} ["->" _Type:deferredType] as DeclaratorFunctionPart
-  ::= "->" _Type:deferredType as DeclaratorFunctionPart
+  ::= _FunctionKeyword:keywords {_FunctionKeyword:keywords} ["->" _Type:deferredType] ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
+  ::= "->" _Type:deferredType ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
   ;

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -4,4 +4,5 @@

 _DeclSharedWithoutSemicolonAcceptKeyword
+  ::= !_ConceptDecl
   ::= !_StaticAssertDecl
   ::= !_TypedefDecl
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -1,6 +1,10 @@
 //////////////////////////////////////////////////////////////////
-// Static Assert Declaration
+// Concept and Static Assert Declarations
 //////////////////////////////////////////////////////////////////

+@public _ConceptDecl
+  ::= "concept" ID:name "=" _Expr_NoComma:constraint as ConceptDeclaration
+  ;
+
 @public _StaticAssertDecl
   ::= "static_assert" "(" _Expr_NoComma:expr ["," _Expr_NoComma:message] ")" as StaticAssertDeclaration
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
@@ -122,4 +122,10 @@
   ;

+@public _TypeConstraint
+  ::= _NameIdentifier:id [_GenericArguments:arguments] as QualifiedName {kind = Context}
+  ::= "::" _NameIdentifier:id [_GenericArguments:arguments] as QualifiedName {kind = Root}
+  ::= _QualifiedTypeName:parent "::" _NameIdentifier:id [_GenericArguments:arguments] as QualifiedName {kind = Member}
+  ;
+
 @public _QualifiedNameAfterTypename
   ::= _QualifiedTypeName:parent _NextLevelQualifiedName as QualifiedName
```

Let the existing template wrapper own the header and let its child own the concept definition. The constraint ladder accepts primaries, conjunctions and disjunctions, so `requires true` ends before the declaration and `requires (!is_const_v<_Ty>)` can follow `noexcept` or a trailing result. Parentheses re-enter the ordinary expression grammar.

Keep `_TypeConstraint` with the other qualified names. Its last component must be an ordinary identifier. This avoids adding a concept interpretation to `template<class T>`. Check the named, unnamed and pack forms of `template<Any T>` against the existing typed-parameter path. Keep both readings at the parameter’s `TypeOrExprOrOthers` boundary until lookup. Check `Any auto` in a parameter and variable and `Any decltype(auto)` as a result.

## Requires Expressions

`Vlpp.i` lines 17575, 19401 · [Cases_20.md](doc/cpp/Cases_20.md#requires-expressions)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
@@ -89,4 +89,37 @@
 //////////////////////////////////////////////////////////////////

+class Requirement
+{
+}
+
+class SimpleRequirement : Requirement
+{
+    var expr : TypeOrExpr;
+}
+
+class TypeRequirement : Requirement
+{
+    var name : QualifiedName;
+}
+
+class CompoundRequirement : Requirement
+{
+    var expr : TypeOrExpr;
+    var noexceptKeyword : token;
+    var constraint : QualifiedName;
+}
+
+class NestedRequirement : Requirement
+{
+    var constraint : TypeOrExpr;
+}
+
+class RequiresExpr : ExprOnly
+{
+    var open : token;
+    var parameters : TypeOrExprOrOthers[];
+    var requirements : Requirement[];
+}
+
 class ParenthesisExpr : ExprOnly
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
@@ -1,3 +1,3 @@
-switch allow_GT, allow_global;
+switch allow_GT, allow_global, allow_brace;

 //////////////////////////////////////////////////////////////////
@@ -18,6 +18,6 @@
 //////////////////////////////////////////////////////////////////

-@public _Expr_NoComma            ::= !( allow_GT; !_Expr_NoComma_Raw);
-@public @parser _Expr            ::= !( allow_GT; !_Expr_Raw);
+@public _Expr_NoComma            ::= !( allow_GT, allow_brace; !_Expr_NoComma_Raw);
+@public @parser _Expr            ::= !( allow_GT, allow_brace; !_Expr_Raw);

 @public _Expr_Argument
@@ -40,6 +40,6 @@
   ;

-@public _TypeOrExpr_NoComma_NoGT ::= !(!allow_GT; !_TypeOrExpr_NoComma_Raw);
-@public @parser _TypeOrExpr      ::= !( allow_GT; !_TypeOrExpr_Raw);
+@public _TypeOrExpr_NoComma_NoGT ::= !(!allow_GT, allow_brace; !_TypeOrExpr_NoComma_Raw);
+@public @parser _TypeOrExpr      ::= !( allow_GT, allow_brace; !_TypeOrExpr_Raw);

 //////////////////////////////////////////////////////////////////
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -29,4 +29,11 @@
   ;

+_Requirement
+  ::= !(allow_GT, !allow_brace; _BExpr:expr) ";" as SimpleRequirement
+  ::= "typename" _QualifiedTypeName:name ";" as TypeRequirement
+  ::= "{" _Expr:expr "}" ["noexcept":noexceptKeyword] ["->" _TypeConstraint:constraint] ";" as CompoundRequirement
+  ::= "requires" _ConstraintExpr:constraint ";" as NestedRequirement
+  ;
+
 @public _PrimitiveExpr : TypeOrExpr
   ::= "true"                                                              as PrimitiveExprLiteral {kind = True}
@@ -43,5 +50,5 @@
   ::= _StringLiteralFragment:fragments {_StringLiteralFragment:fragments} as StringLiteral
   ::= "(" _Expr:expr ")"                                                  as ParenthesisExpr
-  ::= "{" {_Expr_Argument:arguments ; ","} "}"                            as BraceExpr
+  ::= ?(allow_brace: "{" {_Expr_Argument:arguments ; ","} "}")            as BraceExpr
   ::= "dynamic_cast":keyword "<" _Type:type ">" "(" _Expr:expr ")"        as CastExpr
   ::= "static_cast":keyword "<" _Type:type ">" "(" _Expr:expr ")"         as CastExpr
@@ -55,4 +62,6 @@
   ::= "__uuidof":keyword "(" _TypeOrExpr:argument ")"                     as SysFuncExpr
   ::= "noexcept":keyword "(" _TypeOrExpr:argument ")"                     as SysFuncExpr
+  ::= "requires" ["(":open {_FunctionParameter:parameters ; ","} ")"]
+      "{" _Requirement:requirements {_Requirement:requirements} "}"       as RequiresExpr
   ::= !_LambdaExpr
   ;
@@ -68,6 +77,6 @@

 _ConstraintAnd : TypeOrExpr
-  ::= !_QualifiedName_PrimitiveExpr
-  ::= _ConstraintAnd:left "&&" _QualifiedName_PrimitiveExpr:right as BinaryExpr {op = And}
+  ::= !(!allow_brace; !_QualifiedName_PrimitiveExpr)
+  ::= _ConstraintAnd:left "&&" !(!allow_brace; _QualifiedName_PrimitiveExpr:right) as BinaryExpr {op = And}
   ;

--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/Function_Requires.txt
@@ -0,0 +1,9 @@
+template<std::regular T, typename U>
+    requires requires(T& x, U& y)
+    {
+        typename T::template Rebind<U, T>;
+        x.reset(y);
+        { x.get(y) } noexcept -> std::same_as<U>;
+        requires std::regular<T> && std::regular<U>;
+    }
+void inspect(T& x, U& y) noexcept requires std::swappable<T>;
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -361,1 +361,49 @@

+	TestDeclParser(L"Generic_Decls", L"Function_Requires.txt", [&](cpp_parser::Parser& parser, const WString& lines)
+	{
+		auto traceTemplate = [&](const wchar_t* label, const WString& input)
+		{
+			TEST_ASSERT(GetCppParser().MeasureRecognition(ParserStates::_File, input, L"File_" + WString::Unmanaged(label)));
+			errors.Clear();
+			traced = false;
+			ready = false;
+			auto file = runParser.operator()<CppFile>(L"File", label, [&]() { return parser.Parse_File(input); });
+			TEST_ASSERT(traced && ready && errors.Count() == 0);
+			TEST_ASSERT(file->decls.Count() == 1);
+			auto generic = RequireCppNode<CppTemplateDeclaration>(file->decls[0]);
+			auto header = generic->genericHeader;
+			TEST_ASSERT(header && header->parameters.Count() == 2);
+			RequireCppNode<CppOrdinaryGenericParameter>(header->parameters[1]);
+
+			auto body = RequireCppNode<CppRequiresExpr>(header->constraint);
+			TEST_ASSERT(body->parameters.Count() == 2 && body->requirements.Count() == 4);
+			auto type = RequireCppNode<CppTypeRequirement>(body->requirements[0]);
+			auto name = AssertName(type->name, CppQualifiedNameKinds::Context, { L"T", L"Rebind" });
+			TEST_ASSERT(name->arguments && name->arguments->arguments.Count() == 2);
+			auto simple = RequireCppNode<CppSimpleRequirement>(body->requirements[1]);
+			RequireCppNode<CppCallExpr>(simple->expr);
+			auto compound = RequireCppNode<CppCompoundRequirement>(body->requirements[2]);
+			RequireCppNode<CppCallExpr>(compound->expr);
+			TEST_ASSERT(compound->noexceptKeyword.value == L"noexcept");
+			AssertName(compound->constraint, CppQualifiedNameKinds::Context, { L"std", L"same_as" });
+			auto nested = RequireCppNode<CppNestedRequirement>(body->requirements[3]);
+			auto both = RequireCppNode<CppBinaryExpr>(nested->constraint);
+			TEST_ASSERT(both->op == CppOperators::And);
+
+			auto vars = RequireCppNode<CppVariablesDeclaration>(generic->decl);
+			auto decl = AssertPrefix(FirstPart(vars)->declarator, {});
+			auto suffix = RequireCppNode<CppDeclaratorFunctionPartCommon>(decl->funcPart);
+			AssertName(suffix->constraint, CppQualifiedNameKinds::Context, { L"std", L"swappable" });
+			return header->parameters[0];
+		};
+
+		WString prefix = L"template<std::regular T,";
+		TEST_ASSERT(lines.Length() >= prefix.Length() && lines.Left(prefix.Length()) == prefix);
+		auto control = L"template<typename T," + lines.Right(lines.Length() - prefix.Length());
+		RequireCppNode<CppOrdinaryGenericParameter>(traceTemplate(L"TemplateRequiresControl", control));
+		auto first = traceTemplate(L"TemplateRequires", lines);
+		auto choice = RequireCppNode<CppTypeOrExprOrOthersToResolve>(first);
+		TEST_ASSERT(choice->candidates.Count() == 2);
+		AssertAmbiguousBranches<CppConstrainedGenericParameter, CppVariablesDeclaration>::AssertCandidates(choice->candidates);
+	});
+
```

A type requirement can name an unqualified template-id as well as `T::value_type`. Keep the parameter opener so `requires { expression; }` and `requires() { expression; }` are distinguishable. Reuse the constraint rules above for a nested requirement and for the concept after `->`.

The brace switch keeps `{ value.function() };` from also becoming a simple requirement containing a braced initializer. Normal expression entry points restore braces. Exercise a simple sum, both type names, all four combinations of `noexcept` and a result constraint, and `requires Any<T>;` inside one body.

`TestDecls.cpp` picks up the new file automatically. The traced test changes only the first template parameter for its control. The first slot must hold one ordinary parameter in the control and exactly two candidates for `std::regular T` in the original. Lookup distinguishes a constrained type parameter from a typed value parameter. Both parses must reach replay, round-trip through JSON and keep all four requirements separate from the trailing clause.

Review the two runs under `<VlppParser2 repo>/Test/ParserLog/BuiltIn-Cpp` after regeneration.

1. Record `peak`, `traces` and `stacks` for `File_TemplateRequiresControl` and `File_TemplateRequires`. In each `Trace-1[...].txt`, compare trace ID gaps between the same tokens around `requires requires`, the comma in `Rebind<U, T>`, the compound braces, `->` and the nested `&&`. Discount any fixed offset from the different headers. Look for renewed growth through the identical body.
2. Follow suspect branches through `Trace-2[...].txt` and `Trace-3[...].txt` when the parser prepares and resolves ambiguous routes. Compare `Instructions[...].txt` and `Output[...].json` for both runs. Check for redundant work in **both** traces, including branches that disappear before replay.
3. For a large jump, omit the suspect requirement in both inputs, then repeat it several times in both. Compare the same inputs before and after simplifying that choice. Keep the two lookup candidates and verify that the extra work falls without losing a requirement or changing its range.

Save both logs before applying [Nested Template-Ids in Qualified Names](#nested-template-ids-in-qualified-names). Six bare template arguments in this fixture can each take the type and expression paths to the same name. Compare both runs again after that change, even if the earlier output already showed just one name per argument.

## Inline MSVC Pragmas

`Vlpp.i` lines 3716, 4022 · [Cases_MSVC.md](doc/cpp/Cases_MSVC.md#inline-msvc-pragmas)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
@@ -3,4 +3,11 @@
 //////////////////////////////////////////////////////////////////

+@public @sealed class BalancedToken
+{
+    var first : token;
+    var children : BalancedToken[];
+    var last : token;
+}
+
 @public @ambiguous class TypeOrExprOrOthers
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -30,4 +30,9 @@
 }

+class PragmaDeclaration : Declaration
+{
+    var payload : BalancedToken;
+}
+
 class ExternDeclaration : Declaration
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -1,3 +1,54 @@
 //////////////////////////////////////////////////////////////////
+// Balanced Tokens
+//////////////////////////////////////////////////////////////////
+
+_WordToken
+  ::= (ID:first | ALIGNAS:first | __PTR32:first | __PTR64:first | OPERATOR:first | NEW:first
+      | DELETE:first | CONSTEXPR:first | CONCEPT:first | REQUIRES:first | CONSTEVAL:first
+      | CONST:first | VOLATILE:first | _MSVC_UNALIGNED:first | OVERRIDE:first | NOEXCEPT:first
+      | THROW:first | DECLTYPE:first | __CDECL:first | __CLRCALL:first | __STDCALL:first
+      | __FASTCALL:first | __THISCALL:first | __VECTORCALL:first | TYPE_AUTO:first | TYPE_VOID:first
+      | TYPE_BOOL:first | TYPE_CHAR:first | TYPE_WCHAR_T:first | TYPE_CHAR8_T:first
+      | TYPE_CHAR16_T:first | TYPE_CHAR32_T:first | TYPE_SHORT:first | TYPE_INT:first
+      | TYPE___INT8:first | TYPE___INT16:first | TYPE___INT32:first | TYPE___INT64:first
+      | TYPE_LONG:first | TYPE_FLOAT:first | TYPE_DOUBLE:first | SIGNED:first | UNSIGNED:first
+      | STATIC:first | VIRTUAL:first | EXPLICIT:first | INLINE:first | __INLINE:first
+      | __FORCEINLINE:first | REGISTER:first | MUTABLE:first | THREAD_LOCAL:first
+      | DECL_ABSTRACT:first | DECL_FINAL:first | DECL_CLASS:first | DECL_STRUCT:first
+      | DECL_ENUM:first | DECL_UNION:first | DECL_NAMESPACE:first | DECL_TYPEDEF:first
+      | DECL_USING:first | DECL_FRIEND:first | DECL_EXTERN:first | DECL_TEMPLATE:first
+      | STAT_ASM:first | STAT_RETURN:first | STAT_BREAK:first | STAT_CONTINUE:first | STAT_GOTO:first
+      | STAT_IF:first | STAT_ELSE:first | STAT_WHILE:first | STAT_DO:first | STAT_FOR:first
+      | STAT_SWITCH:first | STAT_CASE:first | STAT_DEFAULT:first | STAT_TRY:first | STAT_CATCH:first
+      | STAT___TRY:first | STAT___EXCEPT:first | STAT___FINALLY:first | STAT___LEAVE:first
+      | STAT___IF_EXISTS:first | STAT___IF_NOT_EXISTS:first | EXPR_TRUE:first | EXPR_FALSE:first
+      | EXPR_THIS:first | EXPR_NULLPTR:first | EXPR___NULLPTR:first | EXPR_TYPEID:first
+      | EXPR_ALIGNOF:first | EXPR___ALIGNOF:first | EXPR___UUIDOF:first | _MSVC_TYPE_TRAIT:first
+      | EXPR_SIZEOF:first | EXPR_DYNAMIC_CAST:first | EXPR_STATIC_CAST:first | EXPR_CONST_CAST:first
+      | EXPR_REINTERPRET_CAST:first | EXPR_SAFE_CAST:first | TYPENAME:first | PUBLIC:first
+      | PROTECTED:first | PRIVATE:first | __PRAGMA:first | __DECLSPEC:first | STATIC_ASSERT:first) as BalancedToken
+  ;
+
+@public _ParenthesizedTokens
+  ::= "(":first {_BalancedToken:children} ")":last as BalancedToken
+  ;
+
+_BalancedToken
+  ::= !_WordToken
+  ::= !_ParenthesizedTokens
+  ::= "[":first {_BalancedToken:children} "]":last as BalancedToken
+  ::= "{":first {_BalancedToken:children} "}":last as BalancedToken
+  ::= (VARIADIC:first | SCOPE:first | LT:first | GT:first | EQ:first | NE:first | COMPARE:first
+      | ASSIGN:first | NOT:first | MOD_ASSIGN:first | MOD:first | COLON:first | SEMICOLON:first
+      | MEMBER_DEREF:first | MEMBER:first | QUESTIONMARK:first | COMMA:first | MUL_ASSIGN:first
+      | MUL:first | INCREASE:first | PLUS_ASSIGN:first | PLUS:first | POINTER_DEREF:first
+      | POINTER:first | DECREASE:first | MINUS_ASSIGN:first | MINUS:first | DIV_ASSIGN:first
+      | DIV:first | XOR_ASSIGN:first | XOR:first | AND_ASSIGN:first | AND_AND:first | AND:first
+      | OR_ASSIGN:first | OR_OR:first | OR:first | REVERT_ASSIGN:first | REVERT:first | SHARP:first
+      | INT:first | HEX:first | BIN:first | FLOAT:first | FLOATHEX:first | MACRO_LPREFIX:first
+      | STRING:first | CHAR:first | RAWSTRING:first) as BalancedToken
+  ;
+
+//////////////////////////////////////////////////////////////////
 // Concept and Static Assert Declarations
 //////////////////////////////////////////////////////////////////
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -33,4 +33,5 @@
 @public _DeclRejectSemicolon
   ::= !_DeclSharedWithoutSemicolon ";"
+  ::= "__pragma" _ParenthesizedTokens:payload as PragmaDeclaration
   ::= !_ExternDeclRejectSemicolon
   ::= !_MultiVarsOrFuncDecl
```

A pragma consumes its own balanced parentheses, so a following `extern "C"` or preceding closing brace stays with the linkage block. Check both pragmas around the linked example, including the nested `pack(push, 8)` and `pack(pop)`.

The grammar has no wildcard terminal. Share one token tree with declaration specifiers and attributes. Each non-discarded token kind has one leaf route except the six paired delimiters, which enter matching groups. Keep this list in sync with the lexer. Retain the source range to recover exact whitespace and comments.

## MSVC Declaration Specifiers

`Vlpp.i` lines 4010, 4389 · [Cases_MSVC.md](doc/cpp/Cases_MSVC.md#msvc-declaration-specifiers)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
@@ -67,4 +67,5 @@
 {
     var keyword : token;
+    var payload : BalancedToken;
 }

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -29,4 +29,5 @@
 @public _DeclarationKeywordWithoutFriend
   ::= "extern":keyword [STRING] as DeclaratorKeyword
+  ::= "__declspec":keyword _ParenthesizedTokens:payload as DeclaratorKeyword
   ;

```

The keyword list already preserves order and repetition and reaches typed declarations as well as forward declarations. Check that `__declspec(dllimport) __declspec(noreturn) void fail();` has two separate payloads. Nested arguments such as `__declspec(align(16))` use the same delimiter matching.

## Inline Namespaces

`Vlpp.i` line 19395 · [Cases_17.md](doc/cpp/Cases_17.md#inline-namespaces)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -42,4 +42,5 @@
 class NamespaceName
 {
+    var inlineKeyword : token;
     var name : token;
 }
@@ -47,4 +48,5 @@
 class NamespaceDeclaration : Declaration
 {
+    var inlineKeyword : token;
     var names : NamespaceName[];
     var decls : Declaration[];
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -89,8 +89,9 @@

 _NsName
-  ::= ID:name as NamespaceName
+  ::= ["inline":inlineKeyword] ID:name as NamespaceName
   ;

 @public _NsDecl
-  ::= "namespace" {_NsName:names ; "::"} "{" {_DeclRejectSemicolon:decls} "}" as NamespaceDeclaration
+  ::= ["inline":inlineKeyword] "namespace" {_NsName:names ; "::"}
+      "{" {_DeclRejectSemicolon:decls} "}" as NamespaceDeclaration
   ;
```

Keep the leading marker on the definition so anonymous namespaces still work. An inner component owns its own marker in `namespace A::inline B {}`. Verify both this spelling and `inline namespace _Cpos {}`. Reuse `_NsName` for each component and verify that neither component of `using namespace A::B;` has a marker. The compiler already checks which positions permit `inline`.

## Empty Translation Units and Empty Declarations

`Vlpp.i` lines 29938–29939 · [Cases_17.md](doc/cpp/Cases_17.md#empty-translation-units-and-empty-declarations)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -30,4 +30,8 @@
 }

+class EmptyDeclaration : Declaration
+{
+}
+
 class PragmaDeclaration : Declaration
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -33,4 +33,5 @@
 @public _DeclRejectSemicolon
   ::= !_DeclSharedWithoutSemicolon ";"
+  ::= ";" as EmptyDeclaration
   ::= "__pragma" _ParenthesizedTokens:payload as PragmaDeclaration
   ::= !_ExternDeclRejectSemicolon
--- a/Test/UnitTest/Experiment_Cpp/Main.cpp
+++ b/Test/UnitTest/Experiment_Cpp/Main.cpp
@@ -62,1 +62,7 @@
-		if (parser.Parse_File(input) && !firstError) return 0;
+		collections::List<regex::RegexToken> tokens;
+		parser.Tokenize(input, tokens);
+		if (!firstError)
+		{
+			auto file = tokens.Count() == 0 ? Ptr(new cpp_parser::CppFile) : parser.Parse_File(tokens);
+			if (file && !firstError) return 0;
+		}
```

This route consumes exactly one semicolon per declaration at file, namespace and class scope. Keep the block’s `EmptyStat` and the nonempty `_File` contract. Verify two separate members for `struct S { ;; };` and an empty declaration in `namespace N { ; }`.

Use the same zero-token check in the file entry used by `BuiltInTest_Cpp`. After the line filter, tokenize once, reject lexical errors first and construct an empty `cpp_parser::CppFile` (defined in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Generated/CppAst.h`) only for a clean empty list. Exercise empty, trivia-only, directive-only and lexically invalid input. A nullable complete clause would fail parser generation.

## Standard Attributes

`Vlpp.i` lines 15633, 15643 · [Cases_17.md](doc/cpp/Cases_17.md#standard-attributes)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
@@ -10,4 +10,18 @@
 }

+class Attribute
+{
+    var qualifier : BalancedToken;
+    var name : BalancedToken;
+    var payload : BalancedToken;
+    var variadic : token;
+}
+
+@public @sealed class AttributeSpecifier
+{
+    var usingNamespace : BalancedToken;
+    var items : Attribute[];
+}
+
 @public @ambiguous class TypeOrExprOrOthers
 {
@@ -16,4 +30,5 @@
 @public @ambiguous class Declaration : TypeOrExprOrOthers
 {
+    var attributes : AttributeSpecifier[];
     var keywords : DeclaratorKeyword[];
 }
@@ -33,4 +48,5 @@
 @public @ambiguous class Statement
 {
+    var attributes : AttributeSpecifier[];
 }

--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -52,4 +52,5 @@
 class NamespaceDeclaration : Declaration
 {
+    var headAttributes : AttributeSpecifier[];
     var inlineKeyword : token;
     var names : NamespaceName[];
@@ -70,4 +71,5 @@
 class UsingTypeDeclaration : Declaration
 {
+    var nameAttributes : AttributeSpecifier[];
     var name : token;
     var type : TypeOrExpr;
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
@@ -20,4 +20,5 @@
 class ClassInheritance
 {
+    var attributes : AttributeSpecifier[];
     var accessor : ClassAccessor;
     var variadic : token;
@@ -40,4 +41,5 @@
 class ClassDeclaration : Declaration
 {
+    var headAttributes : AttributeSpecifier[];
     var kind : ClassKind;
     var name : token;
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsEnum.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsEnum.txt
@@ -11,4 +11,5 @@
 class EnumItem
 {
+    var attributes : AttributeSpecifier[];
     var name : token;
     var expr : TypeOrExpr;
@@ -23,4 +24,5 @@
 class EnumDeclaration : Declaration
 {
+    var headAttributes : AttributeSpecifier[];
     var kind : EnumKind;
     var name : token;
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
@@ -23,4 +23,10 @@
 }

+class AttributedType : TypeOnly
+{
+    var type : TypeOrExpr;
+    var attribute : AttributeSpecifier;
+}
+
 class ConstType : TypeOnly
 {
@@ -60,4 +66,5 @@
 class AdvancedType
 {
+    var attributes : AttributeSpecifier[];
     var kind : AdvancedTypeKinds;
     var argument : TypeOrExpr;
@@ -81,4 +88,5 @@
     var variadic : token;
     var keywords : FunctionKeyword[];
+    var attributes : AttributeSpecifier[];
     var deferredType : TypeOrExpr;
     var constraint : TypeOrExpr;
@@ -87,4 +95,5 @@
 class DeclaratorArrayPart
 {
+    var attributes : AttributeSpecifier[];
     var argument : TypeOrExpr;
 }
@@ -96,4 +105,5 @@
     var variadic : token;
     var id : Identifier;
+    var nameAttributes : AttributeSpecifier[];
     var arguments : GenericArguments;
     var bitfield : TypeOrExpr;
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -50,4 +50,13 @@
   ;

+_Attribute
+  ::= [_WordToken:qualifier "::"] _WordToken:name [_ParenthesizedTokens:payload] ["...":variadic] as Attribute
+  ;
+
+@public _AttributeSpecifier
+  ::= "[" "[" ["using" _WordToken:usingNamespace ":"]
+      [_Attribute:items {"," _Attribute:items} [","]] "]" "]" as AttributeSpecifier
+  ;
+
 //////////////////////////////////////////////////////////////////
 // Concept and Static Assert Declarations
@@ -93,5 +102,5 @@

 @public _NsDecl
-  ::= ["inline":inlineKeyword] "namespace" {_NsName:names ; "::"}
+  ::= ["inline":inlineKeyword] "namespace" {_AttributeSpecifier:headAttributes} {_NsName:names ; "::"}
       "{" {_DeclRejectSemicolon:decls} "}" as NamespaceDeclaration
   ;
@@ -110,4 +119,4 @@

 @public _UsingTypeDecl
-  ::= "using" ID:name "=" _Type:type as UsingTypeDeclaration
+  ::= "using" ID:name {_AttributeSpecifier:nameAttributes} "=" _Type:type as UsingTypeDeclaration
   ;
@@ -126,5 +135,5 @@

 _EnumItem
-  ::= ID:name ["=" _Expr:expr] as EnumItem
+  ::= ID:name {_AttributeSpecifier:attributes} ["=" _Expr:expr] as EnumItem
   ;

@@ -134,10 +143,10 @@

 @public _EnumDecl
-  ::= "enum" [ID:name] [":" _Type:type] _EnumBody:body as EnumDeclaration {kind = Enum}
-  ::= "enum" "class" ID:name [":" _Type:type] _EnumBody:body as EnumDeclaration {kind = EnumClass}
+  ::= "enum" {_AttributeSpecifier:headAttributes} [ID:name] [":" _Type:type] _EnumBody:body as EnumDeclaration {kind = Enum}
+  ::= "enum" "class" {_AttributeSpecifier:headAttributes} ID:name [":" _Type:type] _EnumBody:body as EnumDeclaration {kind = EnumClass}
   ;

 @public _EnumForwardDecl
-  ::= "enum" ID:name [":" _Type:type] as EnumDeclaration {kind = Enum}
-  ::= "enum" "class" ID:name [":" _Type:type] as EnumDeclaration {kind = EnumClass}
+  ::= "enum" {_AttributeSpecifier:headAttributes} ID:name [":" _Type:type] as EnumDeclaration {kind = Enum}
+  ::= "enum" "class" {_AttributeSpecifier:headAttributes} ID:name [":" _Type:type] as EnumDeclaration {kind = EnumClass}
   ;
\ No newline at end of file
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -32,4 +32,8 @@

 @public _DeclRejectSemicolon
+  ::= {_AttributeSpecifier:attributes} !_CompleteDecl
+  ;
+
+_CompleteDecl
   ::= !_DeclSharedWithoutSemicolon ";"
   ::= ";" as EmptyDeclaration
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
@@ -20,5 +20,5 @@
   ;

-___TryStat
+_MSVC_TryStat
   ::= "__try" _Stat:tryStat ( "__except" "(" _Expr:filter ")" _Stat:exceptStat | "__finally" _Stat:finallyStat ) as __TryStat
   ;
@@ -60,8 +60,12 @@

 @parser _Stat
+  ::= {_AttributeSpecifier:attributes} !_StatementCore
+  ;
+
+_StatementCore
   ::= !_ExprStat
   ::= !_BlockStat
   ::= !_TryStat
-  ::= !___TryStat
+  ::= !_MSVC_TryStat
   ::= !_IfStat
   ::= !_ForStat
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
@@ -3,16 +3,9 @@
 //////////////////////////////////////////////////////////////////

-_ClassInheritanceFirst
-  ::= ":"             _Type:type ["...":variadic] as ClassInheritance {accessor = Default}
-  ::= ":" "private"   _Type:type ["...":variadic] as ClassInheritance {accessor = Private}
-  ::= ":" "protected" _Type:type ["...":variadic] as ClassInheritance {accessor = Protected}
-  ::= ":" "public"    _Type:type ["...":variadic] as ClassInheritance {accessor = Public}
-  ;
-
-_ClassInheritanceSecond
-  ::= ","             _Type:type ["...":variadic] as ClassInheritance {accessor = Default}
-  ::= "," "private"   _Type:type ["...":variadic] as ClassInheritance {accessor = Private}
-  ::= "," "protected" _Type:type ["...":variadic] as ClassInheritance {accessor = Protected}
-  ::= "," "public"    _Type:type ["...":variadic] as ClassInheritance {accessor = Public}
+_ClassInheritance
+  ::= {_AttributeSpecifier:attributes}             _Type:type ["...":variadic] as ClassInheritance {accessor = Default}
+  ::= {_AttributeSpecifier:attributes} "private"   _Type:type ["...":variadic] as ClassInheritance {accessor = Private}
+  ::= {_AttributeSpecifier:attributes} "protected" _Type:type ["...":variadic] as ClassInheritance {accessor = Protected}
+  ::= {_AttributeSpecifier:attributes} "public"    _Type:type ["...":variadic] as ClassInheritance {accessor = Public}
   ;

@@ -28,5 +21,5 @@

 _ClassBody
-  ::= [_ClassInheritanceFirst:inheritances] {_ClassInheritanceSecond:inheritances}
+  ::= [":" _ClassInheritance:inheritances {"," _ClassInheritance:inheritances}]
       "{" [_ClassMemberPartFirst:memberParts] {_ClassMemberPartSecond:memberParts} "}"
       [_MultiVarsDeclVariablePartSecond:firstVarPart]
@@ -45,8 +38,8 @@

 @public _ClassDecl
-  ::= _ClassDeclPrefix [ID:name [_GenericArguments:arguments]] _ClassBody:body as ClassDeclaration
+  ::= _ClassDeclPrefix {_AttributeSpecifier:headAttributes} [ID:name [_GenericArguments:arguments]] _ClassBody:body as ClassDeclaration
   ;

 @public _ClassForwardDecl
-  ::= _ClassDeclPrefix ID:name [_GenericArguments:arguments] as ClassDeclaration
+  ::= _ClassDeclPrefix {_AttributeSpecifier:headAttributes} ID:name [_GenericArguments:arguments] as ClassDeclaration
   ;
\ No newline at end of file
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
@@ -75,5 +75,6 @@
   ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _FunctionParameterVariablePart:firstVarPart) as VariablesDeclaration
   ::= _TypeBeforeDeclarator_Else:type !(allow_global; _FunctionParameterVariablePart:firstVarPart) as VariablesDeclaration
-  ::= _DeclaratorKeyword:keywords {_DeclaratorKeyword:keywords}
+  ::= (_DeclaratorKeyword:keywords | _AttributeSpecifier:attributes {_AttributeSpecifier:attributes})
+      {_DeclaratorKeyword:keywords}
       (_TypeBeforeDeclarator_EndingWithQName:type [!(!allow_global; _FunctionParameterVariablePart:firstVarPart)]
       | _TypeBeforeDeclarator_Else:type [!(allow_global; _FunctionParameterVariablePart:firstVarPart)]) as VariablesDeclaration
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
@@ -75,4 +75,5 @@

 _TypeWithTrailingCV : TypeOrExpr
+  ::= (_ShortTypeBeforeDeclarator:type | _TypeWithTrailingCV:type) _AttributeSpecifier:attribute as AttributedType
   ::= (_ShortTypeBeforeDeclarator:type | _TypeWithTrailingCV:type) "const" as ConstType
   ::= (_ShortTypeBeforeDeclarator:type | _TypeWithTrailingCV:type) "volatile" as VolatileType
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -4,9 +4,9 @@

 _AdvancedTypeNoCVNoMember
-  ::= "&" as AdvancedType {kind = LRef}
-  ::= "&&" as AdvancedType {kind = RRef}
-  ::= "*" as AdvancedType {kind = Pointer}
-  ::= "*" "__ptr32" as AdvancedType {kind = Pointer32}
-  ::= "*" "__ptr64" as AdvancedType {kind = Pointer64}
+  ::= "&" {_AttributeSpecifier:attributes} as AdvancedType {kind = LRef}
+  ::= "&&" {_AttributeSpecifier:attributes} as AdvancedType {kind = RRef}
+  ::= "*" {_AttributeSpecifier:attributes} as AdvancedType {kind = Pointer}
+  ::= "*" "__ptr32" {_AttributeSpecifier:attributes} as AdvancedType {kind = Pointer32}
+  ::= "*" "__ptr64" {_AttributeSpecifier:attributes} as AdvancedType {kind = Pointer64}
   ::= "alignas" "(" _Expr:argument ")" as AdvancedType {kind = AlignAs}
   ;
@@ -112,15 +112,15 @@

 @public _DeclaratorFunctionPart
-  ::= _DeclaratorFunctionParameters {_FunctionKeyword:keywords} ["->" _Type:deferredType] ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
+  ::= _DeclaratorFunctionParameters {_FunctionKeyword:keywords} {_AttributeSpecifier:attributes} ["->" _Type:deferredType] ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
   ;

 @public _DeclaratorFunctionPartOptionalParameters
   ::= !_DeclaratorFunctionPart
-  ::= _FunctionKeyword:keywords {_FunctionKeyword:keywords} ["->" _Type:deferredType] ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
+  ::= _FunctionKeyword:keywords {_FunctionKeyword:keywords} {_AttributeSpecifier:attributes} ["->" _Type:deferredType] ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
   ::= "->" _Type:deferredType ["requires" _ConstraintExpr:constraint] as DeclaratorFunctionPart
   ;

 @public _DeclaratorArrayPart
-  ::= "[" [_Expr:argument] "]" as DeclaratorArrayPart
+  ::= "[" [_Expr:argument] "]" {_AttributeSpecifier:attributes} as DeclaratorArrayPart
   ;

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
@@ -41,7 +41,5 @@

 _DeclaratorName
-  ::= _DeclaratorId:id as partial Declarator
-  ::= _DeclaratorId:id ":" _Expr:bitfield as partial Declarator
-  ::= _DeclaratorId:id _GenericArguments:arguments as partial Declarator
+  ::= _DeclaratorId:id [_GenericArguments:arguments] {_AttributeSpecifier:nameAttributes} [":" _Expr:bitfield] as partial Declarator
   ;

@@ -81,4 +79,4 @@

 @public _DeclaratorUntypedFuncWithoutKeyword
-  ::= [_DeclaratorAKCtorDtor] _DeclaratorUntypedFuncId:id _DeclaratorFunctionPart:funcPart as Declarator
+  ::= [_DeclaratorAKCtorDtor] _DeclaratorUntypedFuncId:id {_AttributeSpecifier:nameAttributes} _DeclaratorFunctionPart:funcPart as Declarator
   ;
```

One specifier owns the brackets, optional `using` namespace and ordered items. Each item keeps its qualifier, name, balanced argument tokens and pack marker. The declaration and statement wrappers consume a leading sequence once. This lets `[[indexer::marker]];` decorate an empty declaration and `[[fallthrough]];` decorate an empty statement. In a block, the statement owns the leading sequence, including on a declaration statement.

Check all eight linked cases. Distinguish a prefix from a class, namespace or enum head and from an alias, enumerator, base, parameter, type, pointer, name, bit-field, array or function attachment. Inspect the lambda’s post-parameter payload, the grouped namespace, the expanded item and all three label kinds. Keep consecutive specifiers in source order. Trace a base with and without attributes to check that the four access alternatives do not multiply work on a long attribute list.

While updating the statement router, rename the existing MSVC structured-exception rule and its call together. Its syntax stays the same.

## Alignment Specifiers

`Vlpp.i` lines 28592, 28701 · [Cases_17.md](doc/cpp/Cases_17.md#alignment-specifiers)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt
@@ -22,4 +22,6 @@
     var usingNamespace : BalancedToken;
     var items : Attribute[];
+    var alignment : TypeOrExpr;
+    var variadic : token;
 }

--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
@@ -61,5 +61,4 @@
     Pointer64,
     Member,
-    AlignAs,
 }

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -55,4 +55,5 @@

 @public _AttributeSpecifier
+  ::= "alignas" "(" _TypeOrExpr:alignment ["...":variadic] ")" as AttributeSpecifier
   ::= "[" "[" ["using" _WordToken:usingNamespace ":"]
       [_Attribute:items {"," _Attribute:items} [","]] "]" "]" as AttributeSpecifier
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -9,5 +9,4 @@
   ::= "*" "__ptr32" {_AttributeSpecifier:attributes} as AdvancedType {kind = Pointer32}
   ::= "*" "__ptr64" {_AttributeSpecifier:attributes} as AdvancedType {kind = Pointer64}
-  ::= "alignas" "(" _Expr:argument ")" as AdvancedType {kind = AlignAs}
   ;

```

Repeated alignment specifiers now use the same attachment points as attributes, including the position before `mutable` and a class head after `struct`. Keeping the type-or-expression operand preserves `alignas(double)`, `alignas(_Ty)`, `alignas(sizeof(_Ty))` and constant alignments. Check both entries on `alignas(8) alignas(16)` and the ellipsis inside `alignas(Types...)`. Remove the old competing declarator route.

## Abstract Class Heads

`Vlpp.i` lines 33278, 40034 · [Cases_MSVC.md](doc/cpp/Cases_MSVC.md#abstract-class-heads)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsClass.txt
@@ -45,4 +45,5 @@
     var name : token;
     var arguments : GenericArguments;
+    var abstractKeyword : token;
     var body : ClassBody;
 }
\ No newline at end of file
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
@@ -38,5 +38,6 @@

 @public _ClassDecl
-  ::= _ClassDeclPrefix {_AttributeSpecifier:headAttributes} [ID:name [_GenericArguments:arguments]] _ClassBody:body as ClassDeclaration
+  ::= _ClassDeclPrefix {_AttributeSpecifier:headAttributes} [ID:name [_GenericArguments:arguments] ["abstract":abstractKeyword]]
+      _ClassBody:body as ClassDeclaration
   ;

```

The class definition consumes its modifier immediately after the complete name. Check the base lists on `ArrayBase` and the linked `Derived` example, then check `class Console abstract {}` with no base list. Keep the existing declarator keyword available for its other uses.

## Digit Separators in Numeric Literals

`Vlpp.i` line 28347 · [Cases_Tokenizer.md](doc/cpp/Cases_Tokenizer.md#digit-separators-in-numeric-literals)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -167,12 +167,15 @@

 $CPP_NUMBER_POSTFIX		:[uU]|[lL]|[uU][lL]|[lL][uU]|[lL][lL]|[uU][lL][lL]|[lL][uU][lL]|[lL][lL][uU]|i8|ui8|i16|ui16|i32|ui32|i64|ui64
-$CPP_FLOAT_DIGITS		:(/d+|/d+.|./d+|/d+./d+)
-$CPP_FLOAT_POSTFIX		:([eE][+/-]?/d+)?[fFlL]?
-$CPP_FLOATHEX_DIGITS	:([0-9a-fA-F]+|[0-9a-fA-F]+.|.[0-9a-fA-F]+|[0-9a-fA-F]+.[0-9a-fA-F]+)
-$CPP_FLOATHEX_POSTFIX	:[pP][+/-]?/d+[fFlL]?
+$CPP_DEC_DIGITS			:(/d+('/d+)*)
+$CPP_HEX_DIGITS			:([0-9a-fA-F]+('[0-9a-fA-F]+)*)
+$CPP_BIN_DIGITS			:([01]+('[01]+)*)
+$CPP_FLOAT_DIGITS		:({$CPP_DEC_DIGITS}(.{$CPP_DEC_DIGITS}?)?|.{$CPP_DEC_DIGITS})
+$CPP_FLOAT_POSTFIX		:([eE][+/-]?{$CPP_DEC_DIGITS})?[fFlL]?
+$CPP_FLOATHEX_DIGITS	:({$CPP_HEX_DIGITS}(.{$CPP_HEX_DIGITS}?)?|.{$CPP_HEX_DIGITS})
+$CPP_FLOATHEX_POSTFIX	:[pP][+/-]?{$CPP_DEC_DIGITS}[fFlL]?

-INT                     :(/d+('/d+)*)({$CPP_NUMBER_POSTFIX})?
-HEX                     :0[xX][0-9a-fA-F]+({$CPP_NUMBER_POSTFIX})?
-BIN                     :0[bB][01]+({$CPP_NUMBER_POSTFIX})?
+INT                     :{$CPP_DEC_DIGITS}({$CPP_NUMBER_POSTFIX})?
+HEX                     :0[xX]{$CPP_HEX_DIGITS}({$CPP_NUMBER_POSTFIX})?
+BIN                     :0[bB]{$CPP_BIN_DIGITS}({$CPP_NUMBER_POSTFIX})?
 FLOAT					:{$CPP_FLOAT_DIGITS}{$CPP_FLOAT_POSTFIX}
 FLOATHEX				:0[xX]{$CPP_FLOATHEX_DIGITS}{$CPP_FLOATHEX_POSTFIX}
```

A separator always has another digit group on each side. The decimal fragment also covers the existing octal spellings and the exponents of both float forms. Preserve integer precedence on equal-length matches and the original suffix patterns. Verify one complete token per literal, including `0xFFFF'FFFF`, `0xDEAD'BEEF`, `0b1010'0101`, `1'234.5'67e8'9` and `0x1'2.3'4p5'6`. Update the digit walkers in `TestLexer.cpp` to handle separators and the hexadecimal `p/P` exponent.

## Dependent Template Names as Template Arguments

`Vlpp.i` line 17707 · [Cases_17.md](doc/cpp/Cases_17.md#dependent-template-names-as-template-arguments)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
@@ -110,4 +110,5 @@
     var expr : TypeOrExpr;
     var parent : QualifiedName;
+    var templateKeyword : token;
     var id : Identifier;
     var arguments : GenericArguments;
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
@@ -85,5 +85,5 @@
 _QualifiedNameFragment
   ::= _Identifier:id [_GenericArguments:arguments] as partial QualifiedName
-  ::= "template" _Identifier:id _GenericArguments:arguments as partial QualifiedName
+  ::= "template":templateKeyword _Identifier:id _GenericArguments:arguments as partial QualifiedName
   ;

@@ -122,4 +122,8 @@
   ;

+@public _BareTemplateArgument
+  ::= _QualifiedTypeName:parent "::" "template":templateKeyword _NameIdentifier:id as QualifiedName {kind = Member}
+  ;
+
 @public _TypeConstraint
   ::= _NameIdentifier:id [_GenericArguments:arguments] as QualifiedName {kind = Context}
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt
@@ -46,9 +46,14 @@
 //////////////////////////////////////////////////////////////////

-_GenericArgument
+_GenericArgumentCore
   ::= !_TypeOrExpr_NoComma_NoGT
-  ::= _TypeOrExpr_NoComma_NoGT:argument "...":variadic as GenericArgument
+  ::= !_BareTemplateArgument
   ;

+_GenericArgument
+  ::= !_GenericArgumentCore
+  ::= _GenericArgumentCore:argument "...":variadic as GenericArgument
+  ;
+
 @public _GenericArguments
   ::= "<" {_GenericArgument:arguments ; ","} ">" as GenericArguments
```

Keep the member-name construction in `QualifiedName.txt` and expose the bare dependent terminal only to the template argument alternatives in `Generic.txt`. Its caller can consume a comma, closing angle or pack marker immediately after `T::template Rebind`. Check both `_Add_qualifiers` arguments and `Apply<T::template Rebind, int>`. The regular qualified-name fragment still owns `T::template Rebind<U>`.

## If-Constexpr Statements

`Vlpp.i` lines 17975, 17977 · [Cases_17.md](doc/cpp/Cases_17.md#if-constexpr-statements)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt
@@ -75,4 +75,5 @@
 class IfElseStat : Statement
 {
+    var constexprKeyword : token;
     var varsDecl : VariablesDeclaration;
     var condition : TypeOrExprOrOthers;
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
@@ -30,5 +30,5 @@

 _IfStat
-  ::= "if" "(" !_IfStatConditionPart _Stat:trueStat +["else" _Stat:falseStat]
+  ::= "if" ["constexpr":constexprKeyword] "(" !_IfStatConditionPart _Stat:trueStat +["else" _Stat:falseStat]
   ;

```

Both existing condition forms and every nested `else if` enter the same prefix. Check the keyword on each selected node, its absence on an ordinary `if`, and the existing nearest-`else` preference.

## Three-Way Comparison Operator Declarations

`Vlpp.i` line 19606 · [Cases_20.md](doc/cpp/Cases_20.md#three-way-comparison-operator-declarations)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
@@ -62,4 +62,5 @@
   ::= "operator" "--"               as OperatorIdentifier {op = Decrease}
   ::= "operator" "-"                as OperatorIdentifier {op = Minus}
+  ::= "operator" COMPARE            as OperatorIdentifier {op = Compare}
   ::= "operator" "<" "=" ">"        as OperatorIdentifier {op = Compare}
   ::= "operator" "<" "<" "="        as OperatorIdentifier {op = LeftShiftAssign}
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -196,5 +196,5 @@
 _BExpr4
   ::= !_BExpr3
-  ::= _BExpr4:left "<=>" _BExpr3:right as BinaryExpr {op = Compare}
+  ::= _BExpr4:left COMPARE _BExpr3:right as BinaryExpr {op = Compare}
   ;

```

Use the same lexer token and `Operators::Compare` value at both sites. Keep the existing split spelling for compatibility. Verify the friend, ordinary and `= default` declarations, plus an expression at the original precedence.

## Conditional Explicit Specifiers

`Vlpp.i` lines 20614–20615 · [Cases_20.md](doc/cpp/Cases_20.md#conditional-explicit-specifiers)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt
@@ -74,4 +74,5 @@
     var keyword : token;
     var payload : BalancedToken;
+    var explicitCondition : TypeOrExpr;
 }

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -45,5 +45,5 @@
   ::= "register":keyword as DeclaratorKeyword
   ::= "virtual":keyword as DeclaratorKeyword
-  ::= "explicit":keyword as DeclaratorKeyword
+  ::= "explicit":keyword ["(" _Expr_NoComma:explicitCondition ")"] as DeclaratorKeyword
   ::= "abstract":keyword as DeclaratorKeyword
   ::= "inline":keyword as DeclaratorKeyword
```

Keep the condition with the keyword so the shared untyped function path handles constructors, conversion functions and deduction guides. Check bare `explicit`, the negated conjunction in the experiment, and all three `sizeof(T)` conditions in the linked cases. A missing condition leaves the field empty.

## Unqualified Conversion-Function and Pseudo-Destructor Names

`Vlpp.i` line 32163 · [Cases_17.md](doc/cpp/Cases_17.md#unqualified-conversion-function-and-pseudo-destructor-names)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt
@@ -80,4 +80,9 @@
 }

+class DecltypeDtorIdentifier : Identifier
+{
+    var expr : TypeOrExpr;
+}
+
 class OperatorTypeIdentifier : Identifier
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt
@@ -9,4 +9,5 @@
 @public _DtorIdentifier
   ::= "~" ID:name                   as NameIdentifier {kind = Dtor}
+  ::= "~" "decltype" "(" _Expr:expr ")" as DecltypeDtorIdentifier
   ;

@@ -123,4 +124,9 @@
   ;

+@public _AccessName
+  ::= !_QualifiedName
+  ::= _MemberQualifiedNameFragment as QualifiedName {kind = Context}
+  ;
+
 @public _BareTemplateArgument
   ::= _QualifiedTypeName:parent "::" "template":templateKeyword _NameIdentifier:id as QualifiedName {kind = Member}
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -90,6 +90,6 @@
   ::= _TypeBeforeDeclarator:operand "{" {_Expr_Argument:arguments ; ","} "}" as CallExpr {kind = Brace}
   ::= _CallConstructibleType:operand "(" {_Expr_Argument:arguments ; ","} ")" as CallExpr {kind = Parenthesis}
-  ::= _PostfixUnaryExpr:left "." _QualifiedName:right as BinaryExpr {op = Member}
-  ::= _PostfixUnaryExpr:left "->" _QualifiedName:right as BinaryExpr {op = Pointer}
+  ::= _PostfixUnaryExpr:left "." _AccessName:right as BinaryExpr {op = Member}
+  ::= _PostfixUnaryExpr:left "->" _AccessName:right as BinaryExpr {op = Pointer}
   ::= _PostfixUnaryExpr:operand "++" as PostfixUnaryExpr {op = Increase}
   ::= _PostfixUnaryExpr:operand "--" as PostfixUnaryExpr {op = Decrease}
```

The right side of member access can now start with a terminal conversion or destructor. Leave `~x` as a prefix expression elsewhere. Check `object.operator int()`, `object.~Type()`, `pointer->~Type()` and `object.~decltype(value)()`, with the final call outside the name. Verify that a terminal destructor cannot become an intermediate scope.

## Complete Mem-Initializer-Ids and Pack Expansion

`Vlpp.i` lines 33620, 37203, 40364 · [Cases_17.md](doc/cpp/Cases_17.md#complete-mem-initializer-ids-and-pack-expansion)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
@@ -24,6 +24,7 @@
 class VarStatInitItem
 {
-    var name : token;
+    var name : QualifiedName;
     var init : VarInit;
+    var variadic : token;
 }

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
@@ -30,14 +30,10 @@
 //////////////////////////////////////////////////////////////////

-_VarStatInitItemFirst
-  ::= ":" ID:name _VarCtorInit:init as VarStatInitItem
-  ;
-
-_VarStatInitItemSecond
-  ::= "," ID:name _VarCtorInit:init as VarStatInitItem
+_MemInitializer
+  ::= _QualifiedTypeName:name _VarCtorInit:init ["...":variadic] as VarStatInitItem
   ;

 _VarStatInit
-  ::= [_VarStatInitItemFirst:initItems {_VarStatInitItemSecond:initItems}] _BlockStat:stat as VarStatInit
+  ::= [":" _MemInitializer:initItems {"," _MemInitializer:initItems}] _BlockStat:stat as VarStatInit
   ;

```

The list owns the colon and commas. A single item consumes the full name, then its initializer, then any expansion marker. Check `Library::Base(0)`, `decltype(base)()`, `Bases()...`, a braced member and both templated bases from the experiment. A comma inside `TupleElement<Is, TArgs>` belongs to the name.

## Using-Declarator Lists and Pack Expansion

`Vlpp.i` lines 37704, 37875 · [Cases_17.md](doc/cpp/Cases_17.md#using-declarator-lists-and-pack-expansion)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -63,10 +63,16 @@
 }

-class UsingValueDeclaration : Declaration
+class UsingDeclarator
 {
     var typenameKeyword : token;
     var name : QualifiedName;
+    var variadic : token;
 }

+class UsingValueDeclaration : Declaration
+{
+    var items : UsingDeclarator[];
+}
+
 class UsingTypeDeclaration : Declaration
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -115,6 +115,10 @@
   ;

+_UsingDeclarator
+  ::= ["typename":typenameKeyword] _QualifiedName:name ["...":variadic] as UsingDeclarator
+  ;
+
 @public _UsingValueDecl
-  ::= "using" ["typename":typenameKeyword] _QualifiedName:name as UsingValueDeclaration
+  ::= "using" _UsingDeclarator:items {"," _UsingDeclarator:items} as UsingValueDeclaration
   ;

```

Each target retains its own `typename` and ellipsis. Confirm that `using First::function, Second::value;` gives two items, and that `Bases::function...`, `TCallbacks::operator()...` and `VariantElement<Is, TElements>::IndexOf...` each give one. Alias declarations and using-directives keep their own routes.

## Explicit Template Instantiations

`Vlpp.i` lines 38718, 40707, 42129 · [Cases_17.md](doc/cpp/Cases_17.md#explicit-template-instantiations)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt
@@ -3,4 +3,10 @@
 //////////////////////////////////////////////////////////////////

+class ExplicitInstantiationDeclaration : Declaration
+{
+    var externKeyword : token;
+    var decl : Declaration;
+}
+
 class TemplateDeclaration : Declaration
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -20,4 +20,6 @@

 _DeclSharedWithoutSemicolon
+  ::= ["extern":externKeyword] "template" (_ClassForwardDecl:decl | _MultiVarsOrFuncForwardDecl:decl)
+      as ExplicitInstantiationDeclaration
   ::= {_DeclarationKeyword:keywords} !_DeclSharedWithoutSemicolonAcceptKeyword
   ::= [_DeclarationKeywordWithoutFriend:keywords {_DeclarationKeyword:keywords}] !_DeclSharedWithoutSemicolonAcceptKeywordButFriend
```

Both semicolon policies already call the shared core. Its instantiation branch uses the ordinary forward class or variable/function machinery and leaves the semicolon outside. Check definitions and `extern` declarations for `Box`, `identity`, `ObjectString` and `_utftoutf`. Verify that `template<>` still builds a specialization with an empty header.

## Fold Expressions

`Vlpp.i` lines 15779, 19796 · [Cases_17.md](doc/cpp/Cases_17.md#fold-expressions)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
@@ -122,4 +122,18 @@
 }

+class FoldOperator
+{
+    var op : Operators;
+}
+
+class FoldExpr : ExprOnly
+{
+    var left : TypeOrExpr;
+    var leftOp : FoldOperator;
+    var variadic : token;
+    var rightOp : FoldOperator;
+    var right : TypeOrExpr;
+}
+
 class ParenthesisExpr : ExprOnly
 {
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -36,4 +36,39 @@
   ;

+_FoldOperator
+  ::= ".*"        as FoldOperator {op = MemberDeref}
+  ::= "->*"       as FoldOperator {op = PointerDeref}
+  ::= "*"         as FoldOperator {op = Mul}
+  ::= "/"         as FoldOperator {op = Div}
+  ::= "%"         as FoldOperator {op = Mod}
+  ::= "+"         as FoldOperator {op = Plus}
+  ::= "-"         as FoldOperator {op = Minus}
+  ::= "<" "<"     as FoldOperator {op = LeftShift}
+  ::= ">" ">"     as FoldOperator {op = RightShift}
+  ::= "<"         as FoldOperator {op = LT}
+  ::= ">"         as FoldOperator {op = GT}
+  ::= "<" "="     as FoldOperator {op = LE}
+  ::= ">" "="     as FoldOperator {op = GE}
+  ::= "=="        as FoldOperator {op = EQ}
+  ::= "!="        as FoldOperator {op = NE}
+  ::= "&"         as FoldOperator {op = BitwiseAnd}
+  ::= "^"         as FoldOperator {op = Xor}
+  ::= "|"         as FoldOperator {op = BitwiseOr}
+  ::= "&&"        as FoldOperator {op = And}
+  ::= "||"        as FoldOperator {op = Or}
+  ::= "="         as FoldOperator {op = Assign}
+  ::= "*="        as FoldOperator {op = MulAssign}
+  ::= "/="        as FoldOperator {op = DivAssign}
+  ::= "%="        as FoldOperator {op = ModAssign}
+  ::= "+="        as FoldOperator {op = PlusAssign}
+  ::= "-="        as FoldOperator {op = MinusAssign}
+  ::= "<" "<" "=" as FoldOperator {op = LeftShiftAssign}
+  ::= ">" ">" "=" as FoldOperator {op = RightShiftAssign}
+  ::= "&="        as FoldOperator {op = AndAssign}
+  ::= "|="        as FoldOperator {op = OrAssign}
+  ::= "^="        as FoldOperator {op = XorAssign}
+  ::= ","         as FoldOperator {op = Comma}
+  ;
+
 @public _PrimitiveExpr : TypeOrExpr
   ::= "true"                                                              as PrimitiveExprLiteral {kind = True}
@@ -50,4 +85,7 @@
   ::= _StringLiteralFragment:fragments {_StringLiteralFragment:fragments} as StringLiteral
   ::= "(" _Expr:expr ")"                                                  as ParenthesisExpr
+  ::= "(" "...":variadic _FoldOperator:rightOp _PrefixUnaryExpr:right ")" as FoldExpr
+  ::= "(" _PrefixUnaryExpr:left _FoldOperator:leftOp "...":variadic
+      [_FoldOperator:rightOp _PrefixUnaryExpr:right] ")"                  as FoldExpr
   ::= ?(allow_brace: "{" {_Expr_Argument:arguments ; ","} "}")            as BraceExpr
   ::= "dynamic_cast":keyword "<" _Type:type ">" "(" _Expr:expr ")"        as CastExpr
```

The missing operand distinguishes the two unary forms. Keeping both operands in source order also covers both binary directions without deciding which side contains the pack. Reuse the prefix/cast layer and the existing split shift and assignment spellings. Check `(is_same_v<_Ty, _Types> || ...)`, the binary bitwise-or fold and all 32 operators in the linked cases. The compiler validates matching operators on a binary fold.

## Complete New-Expression Type Syntax

`Vlpp.i` line 42008 · [Cases_17.md](doc/cpp/Cases_17.md#complete-new-expression-type-syntax)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt
@@ -196,5 +196,5 @@
     var type : TypeOrExpr[];
     var placementArguments : TypeOrExpr[];
-    var arrayArguments : TypeOrExpr[];
+    var typeOpen : token;
     var init : VarInit;
 }
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt
@@ -6,4 +6,8 @@
   ::= "&" {_AttributeSpecifier:attributes} as AdvancedType {kind = LRef}
   ::= "&&" {_AttributeSpecifier:attributes} as AdvancedType {kind = RRef}
+  ::= !_PointerType
+  ;
+
+_PointerType
   ::= "*" {_AttributeSpecifier:attributes} as AdvancedType {kind = Pointer}
   ::= "*" "__ptr32" {_AttributeSpecifier:attributes} as AdvancedType {kind = Pointer32}
@@ -80,4 +84,8 @@
   ;

+@public _NewPointer
+  ::= [_DeclaratorAKMember] _PointerType:advancedTypes {_DeclaratorAKCV} as partial Declarator
+  ;
+
 @public _DeclaratorAKCtorDtor
   ::= !(allow_global; _DeclaratorAKMember) as partial Declarator
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
@@ -60,4 +60,9 @@
 //////////////////////////////////////////////////////////////////

+@public _NewDeclarator
+  ::= _NewPointer {!(allow_global; _NewPointer)} {_DeclaratorArrayPart:arrayParts} as Declarator
+  ::= _DeclaratorArrayPart:arrayParts {_DeclaratorArrayPart:arrayParts} as Declarator
+  ;
+
 @public _DeclaratorWithoutNameAndFuncVar
   ::= _DeclaratorBeforeInner [_DeclaratorInnerWithoutName] | _DeclaratorInnerWithoutName as Declarator
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -145,9 +145,14 @@
   ;

+_NewType
+  ::= !_TypeBeforeDeclarator
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _NewDeclarator:declarator) as DeclaratorType
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _NewDeclarator:declarator) as DeclaratorType
+  ;
+
 _NewExpr
   ::= _NewPrefix
-      ["(" {_Expr_Argument:placementArguments ; ","} ")"]
-      (_QualifiedTypeName:type | _PlaceholderType:type)
-      {"[" _Expr:arrayArguments "]"}
+      ["(" _Expr_Argument:placementArguments {"," _Expr_Argument:placementArguments} ")"]
+      (_NewType:type | "(":typeOpen _Type:type ")")
       [_VarCtorInit:init] as NewExpr
   ;
```

The unparenthesized type uses the existing base-type split and a pointer-only prefix. Share the three `*` forms with ordinary declarators. Keeping `&` and `&&` out of the allocation prefix leaves `new T && (p)` with a logical operator. The usual array suffix handles bounds. Only the parenthesized alternative takes a complete `_Type`, so `new T(n)` keeps its initializer. The placement list must contain an argument. The existing one-element `NewExpr.type` list keeps the `new auto(1)` assertion intact.

Check `new wchar_t[bufferLength + 1]` and all seven linked variants, including a CV-qualified name, `new Type*[count]`, `new (Type[count])` and `new (storage) unsigned long[count]`. Also check global scope, multiple dimensions and braced initialization.

## Commas After Enumerator Initializers

`Vlpp.i` lines 19552, 19788–19791 · [Cases_Improvement.md](doc/cpp/Cases_Improvement.md#commas-after-enumerator-initializers)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -140,5 +140,5 @@

 _EnumItem
-  ::= ID:name {_AttributeSpecifier:attributes} ["=" _Expr:expr] as EnumItem
+  ::= ID:name {_AttributeSpecifier:attributes} ["=" _Expr_NoComma:expr] as EnumItem
   ;

```

The enum body now owns every top-level separator, including the trailing comma. Check two, three and four initialized items with the expected names and values, then repeat with uninitialized items. Parentheses still enter the full expression grammar, so `enum E { A = (1, 2), B = 3 };` has two items.

## Constructors with One Unnamed Parameter of a Named Type

`Vlpp.i` line 32683 · [Cases_Improvement.md](doc/cpp/Cases_Improvement.md#constructors-with-one-unnamed-parameter-of-a-named-type)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
@@ -83,4 +83,13 @@
   ;

+_NestedDefinitionDeclarator
+  ::= {_DeclaratorAKCV} !(allow_global; !_DefinitionDeclarator)
+  ;
+
+@public _DefinitionDeclarator
+  ::= [_DeclaratorBeforeInner] _DeclaratorInnerRequiredName _DeclaratorFunctionPart:funcPart as Declarator
+  ::= [_DeclaratorBeforeInner] "(" _NestedDefinitionDeclarator:innerDeclarator ")" {_DeclaratorArrayPart:arrayParts} as Declarator
+  ;
+
 @public _DeclaratorUntypedFuncWithoutKeyword
   ::= [_DeclaratorAKCtorDtor] _DeclaratorUntypedFuncId:id {_AttributeSpecifier:nameAttributes} _DeclaratorFunctionPart:funcPart as Declarator
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
@@ -163,11 +163,7 @@
 //////////////////////////////////////////////////////////////////

-_MultiVarsOrTypedFuncDeclVariablePartFollowing
-  ::= [_VarInit:init] ["," _MultiVarsDeclVariablePartSecond:nextVarPart] ";" as partial DeclaratorVariablePart
-  ::= _VarStatInit:init as partial DeclaratorVariablePart
-  ;
-
 _MultiVarsOrTypedFuncDeclVariablePart
-  ::= !_DeclaratorVariablePartWithoutInit _MultiVarsOrTypedFuncDeclVariablePartFollowing
+  ::= !_DeclaratorVariablePartWithoutInit [_VarInit:init] ["," _MultiVarsDeclVariablePartSecond:nextVarPart] ";"
+  ::= _DefinitionDeclarator:declarator _VarStatInit:init as DeclaratorVariablePart
   ;

```

A typed definition previously admitted any named declarator before a body. That lets `Owner(T) {}` treat `Owner` as a return type and `(T)` as a parenthesized object name. Require a function suffix at some declarator depth on this path. As in `_InnerDeclaratorInnerRequiredName`, bind CV qualifiers inside parentheses to the inner declarator. Keep ordinary semicolon declarations and the untyped constructor route unchanged.

Assert a single member section, no return type and one unnamed parameter for both `Owner(T) {}` and `ComPtr(std::nullptr_t) {}`. Retest named and builtin parameters, `int (x);`, `int (f()) {}` and a function returning a pointer to a function. Compare trace counts on ordinary declarations before keeping the split.

## Template Argument Commas in Constructor Member Initializers

`Vlpp.i` line 39256 · [Cases_Improvement.md](doc/cpp/Cases_Improvement.md#template-argument-commas-in-constructor-member-initializers)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt
@@ -12,5 +12,5 @@
 }

-class VarParanthesisInit : VarInit
+@ambiguous class VarParanthesisInit : VarInit
 {
     var arguments : TypeOrExpr[];
```

The receiver needs an ambiguity owner for two complete parenthesized argument lists with different lengths. Put it on the initializer itself. For both `member(new Pair<T, U>(n))` and `enumeratorPrototype(new ContainerEnumerator<T, TContainer>(container))`, require the candidate with one allocation and two template arguments. If the relational reading survives, keep it as a separate whole list. Lookup would be needed to discard it. Check that extra parentheses around the allocation yield one argument and that `member(x, y)` still has two.

## Nested Template-Ids in Qualified Names

`Vlpp.i` lines 16726, 16786, 17559 · [Cases_Improvement.md](doc/cpp/Cases_Improvement.md#nested-template-ids-in-qualified-names)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt
@@ -94,4 +94,10 @@
   ;

+@public _BaseExceptSharedName
+  ::= !_TypenameType
+  ::= !_LeadingCVQName
+  ::= !_TypeBeforeDeclarator_Else
+  ;
+
 @public _TypeBeforeDeclarator
   ::= !_TypeBeforeDeclarator_EndingWithQName
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
@@ -6,5 +6,10 @@

 @public @parser _Type
-  ::= !_TypeBeforeDeclarator
+  ::= !_QualifiedTypeName
+  ::= !_TypeExceptSharedName
+  ;
+
+_TypeExceptSharedName
+  ::= !_BaseExceptSharedName
   ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _DeclaratorWithoutName:declarator) as DeclaratorType
   ::= _TypeBeforeDeclarator_Else:type !(allow_global; _DeclaratorWithoutName:declarator) as DeclaratorType
@@ -32,10 +37,10 @@
 @public _TypeOrExpr_NoComma_Raw
   ::= !_BExpr_NoComma
-  ::= !_Type
+  ::= !_TypeExceptSharedName
   ;

 @public _TypeOrExpr_Raw
   ::= !_BExpr
-  ::= !_Type
+  ::= !_TypeExceptSharedName
   ;

--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -234,5 +234,5 @@
   ::= !_BExpr2
   ::= _BExpr3:left "<" "<" _BExpr2:right as BinaryExpr {op = LeftShift}
-  ::= _BExpr3:left ">" ">" _BExpr2:right as BinaryExpr {op = RightShift}
+  ::= _BExpr3:left ?(allow_GT: ">" ">" _BExpr2:right) as BinaryExpr {op = RightShift}
   ;

--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -382,1 +382,10 @@
-			TEST_ASSERT(name->arguments && name->arguments->arguments.Count() == 2);
+			auto checkArgs = [](Ptr<CppQualifiedName> target, std::initializer_list<const wchar_t*> ids)
+			{
+				TEST_ASSERT(target->arguments && target->arguments->arguments.Count() == (vint)ids.size());
+				vint index = 0;
+				for (auto id : ids)
+				{
+					AssertName(target->arguments->arguments[index++], CppQualifiedNameKinds::Context, { id });
+				}
+			};
+			checkArgs(name, { L"U", L"T" });
@@ -388,1 +397,1 @@
-			AssertName(compound->constraint, CppQualifiedNameKinds::Context, { L"std", L"same_as" });
+			checkArgs(AssertName(compound->constraint, CppQualifiedNameKinds::Context, { L"std", L"same_as" }), { L"U" });
@@ -392,1 +401,3 @@
+			checkArgs(AssertName(both->left, CppQualifiedNameKinds::Context, { L"std", L"regular" }), { L"T" });
+			checkArgs(AssertName(both->right, CppQualifiedNameKinds::Context, { L"std", L"regular" }), { L"U" });

@@ -396,1 +407,1 @@
-			AssertName(suffix->constraint, CppQualifiedNameKinds::Context, { L"std", L"swappable" });
+			checkArgs(AssertName(suffix->constraint, CppQualifiedNameKinds::Context, { L"std", L"swappable" }), { L"T" });
```

A bare qualified name already reaches the type-or-expression union through the expression path. Remove the second path to the same object while retaining forced types and every decorated type. Within an unparenthesized template argument, leave adjacent closing angles to the nested lists. Parentheses restore shifts. Keep the ordinary expression path for `A<B>::C` and both alternatives for `Name<a < b>`.

Trace both `A<B<T>>::value` and `typename A<B<T>>::template C<D<E<T>>, T>::type` through execution order and replay. Check the longer member chain, the simpler `A<T>::value` control and `X<(n >> 1)>`. The first reported failure was an unclaimed branch, the second an ordering error. Check both independently.

Rerun the two [requires traces](#requires-expressions). Check that the six argument slots each hold one `QualifiedName` and that `std::regular T` still has exactly two candidates. Compare the saved and new trace IDs around each argument, along with peak concurrency and allocation counts. Check the instructions for repeated construction of the same name.

## Three-Way Comparison Between Template Calls

`Vlpp.i` line 19855 · [Cases_Improvement.md](doc/cpp/Cases_Improvement.md#three-way-comparison-between-template-calls)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt
@@ -237,7 +237,12 @@
   ;

+_CompareChain
+  ::= _BExpr3:left COMPARE _BExpr3:right as BinaryExpr {op = Compare}
+  ::= _CompareChain:left COMPARE _BExpr3:right as BinaryExpr {op = Compare}
+  ;
+
 _BExpr4
   ::= !_BExpr3
-  ::= _BExpr4:left COMPARE _BExpr3:right as BinaryExpr {op = Compare}
+  ::= !_CompareChain
   ;

```

Separate a nonempty comparison chain from the pass-through operand. The first comparison now has the same shift-expression rule on both sides, so the left call need not first reduce through the comparison rule. Subsequent comparisons remain left-associative. The relational level still consumes the whole comparison, and template and relational interpretations stay available.

Check the unparenthesized `f<T>(a) <=> f<T>(b)` and the two globally qualified `std::forward` calls through replay. Require a comparison candidate with **two call operands**. Compare each one-sided control, the fully parenthesized control and the precedence of `a < b <=> c`.

## Local Declarations with a Function Type as a Template Argument

`Vlpp.i` line 39333 · [Cases_Improvement.md](doc/cpp/Cases_Improvement.md#local-declarations-with-a-function-type-as-a-template-argument)

```diff
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt
@@ -3,7 +3,11 @@
 //////////////////////////////////////////////////////////////////

+_ExprStatCore
+  ::= _Expr:expr as ExprStat
+  ::= _DeclNeedSemicolon:decl as DeclStat
+  ;
+
 _ExprStat
-  ::= _Expr:expr ";" as ExprStat
-  ::= _DeclNeedSemicolon:decl ";" as DeclStat
+  ::= !_ExprStatCore ";"
   ;

```

Complete each statement candidate before consuming their shared terminator. This gives the outer declaration/expression choice a common `Statement` boundary while the inner call/function-type choice remains in the template argument. Keep `_DeclNeedSemicolon` on the declaration path so the block cannot swallow a definition.

Check `Func<Ptr<U>(T)> value;` inside a block and at namespace scope, with a return-type alias and with the original lambda initializer restored. Require a declaration candidate whose argument retains the function type returning `Ptr<U>`. Keep both readings of `A<B>C;` and all three readings of `A<B>(C)` in the type-or-expression entry.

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

1. Capture the original 37 first-phase traces and the 12 recognition probes. Compare the same inputs, live paths and allocations after regeneration. Require stable recognition costs and inspect trace gaps in paired cases.
2. Exercise every linked example and the original failures. Check recognition separately from execution, tree shape, terminal ranges, surviving choices, and JSON round trips. Compare both requires headers before and after changing name handling.
3. Check the seven repositories' line markers and include origins, residual directives, literals, empty and invalid inputs. Run the unmodified first translation unit in Release x64. Keep any newly discovered limitation in the experiment inventory.
4. Follow the full ordered Windows bootstrap in <VlppParser2 repo>/Project.md and verify the TypeScript schemas.

The original Release x64 experiment stopped at line 29, column 1 on the hash in the first pragma. All 929 original Debug x64 cases passed. With 32 repetitions the peak, trace and stack counts were 8/200/69 for the qualified pointer, 5/194/67 for the rejected qualified member pointer, 7/641/448 for plain pointer declarations and 8/1217/768 for the qualified member declarations.

The diagnostic test recognized all nine reduced files. Two initialized enumerators and the constructor allocation failed in the receiver. The three-enumerator, nested-name, comparison and local examples reached an unclaimed branch. The dependent alias failed an index check. Both unnamed constructors already returned a tree in this checkout, so inspect the member alternatives before deciding whether to split definitions.

# PROPOSALS

- No.1 Share grammar components and preserve complete choices at their owning nodes [CONFIRMED]

## No.1 Share grammar components and preserve complete choices at their owning nodes

Use the 30 proposed diffs as a single design. They pass the concatenated cached patch check with zero context. Keep preprocessing outside the parser, share qualified names and declarator components, and give balanced payloads one token tree. Let scope and delimiter ownership remove spurious paths while preserving choices that need lookup. Test the last three hypotheses individually. If two branches overlap in the executor, investigate the actual merge before changing the grammar.

### CODE CHANGE


Start with the shared grammar, token and AST changes through the initializer ambiguity. Collect the requires traces before specializing the name path. Preprocess with MSVC line information, using each preceding dependency's Release/IncludeOnly directory before imports. Filter directive rows in the experiment, with the same zero-token decision for test files.

The lexer compiler expands fragments once when reading tokens. Place the digit fragments directly in the two floating token expressions so a nested reference cannot survive expansion.

The first nested expression grew from 132 to 30,254 concurrent paths. Test sharing the complete qualified name before a placeholder, whose following auto or decltype(auto) distinguishes it. Keep the ordinary final identifier restriction in the constrained parameter and compound requirement, where it prevents an extra interpretation of class parameters. Check the cost again before trying the three execution-order hypotheses.

Sharing the placeholder name reduced the peak to 135. A field directly on Statement made the inferred public entry return CppStatementCommon, excluding the sibling CppStatementToResolve. Put the attribute list and the complete statement in an AttributedStat wrapper. An ambiguous child then keeps its two readings under one attachment.

Share the line filter and clean-empty file entry between Experiment_Cpp and BuiltInTest_Cpp. Test physical rows, a hash inside a raw string, an unrecognized token on its own and one after a valid declaration. Use the prepared-token overload after the lexical check.

The first requires control and constrained header cost 41/773/762 and 58/884/848. Saved both logs and trees. Try the shared-name and angle changes alone. Trace an unqualified constrained parameter after an ordinary parameter to identify the GenericHeader replay error. Move the existing int alignas(0) case to the attributed base tests.

The nested alias now replays at 152/623/554. The expression still stops at an unclaimed branch. The requires controls dropped to 41/755/645 and 58/866/731. Test the nonempty comparison chain in isolation next. The T Value trace constructs the same header twice, even duplicating the unrelated first parameter before calling ResolveAmbiguity on GenericHeader. Inspect the earlier synchronized closings in the resolver.

The separate comparison chain still failed at traces 35 and 37. It increased the local declaration peak from 261 to 313 and saved no replay. Restore the original left-recursive comparison. Test the shared statement terminator in isolation.

In ParameterChoice both names depend on stack 6 at trace 20. One branch reports a subtree starting at 20, the other at 65, although its field is the same stack 6. Reversing a breadth-first list does not order dependencies when the paths to a shared child have different lengths. Use iterative depth-first postorder for the two stack summary passes. Keep a cursor per active stack and visit each edge once. Verify the parameter resolves locally and rerun the reduced files before keeping any additional syntax changes.

Postorder fixed every GenericHeader error. Sharing the statement terminator alone did not fix the local example. CDB stopped in the shared-prefix walk with branch 18 before the selected owner 49 for the nested expression, 37 before 211 for the comparison and 121 before 362 for the local. When both arms fork again, the earliest of the nearest forks can miss their common ancestor. Use the fork at the end of the merge's existing commonForwardBranch segment, following critical links. Test with the original comparison and restore the original statement rule for the next cost comparison.

With 32 declarations the split starts two independent declarators before every pointer. Try returning one named declarator prefix and sharing the inner name across the function and ordinary suffixes. For local Func<Ptr<U>(T)> value the outer alternatives fork at 61. The argument begins at 119, has a relational exit at 121, then a call/type fork at 362. The competing expression begins at the same trace 59 as the outer statement. Check the execution plan when several nested starts share a prefix.

Returning a separate named prefix increased pointers to 25/1441/1152. With the original declarator the counts are 8/673/480 for pointers and 8/1281/864 for members. Localize the split to the competing parenthesized form. In the smaller local reproduction, 24 begins both the statement and an expression, 26 separates their routes. Trace 74 in the other arm can exit the argument before its own choice at 320. Keep both starts at 24, and route the side exit to the statement while selecting the continuation for the argument.

The narrow split restores 32 pointer declarations to 8/641/448 and 32 member declarations to 8/1249/832 and all six isolated ambiguity tests pass. The unreduced Release run stops at a new class-head declspec. A separate copy reveals attributes after the linkage string and pragmas around statements. After removing only those placements, CDB shows two ClassMemberPart candidates for private: _Ty* _Ptr{}; at 18385. The newly accepted empty declaration can follow an invalid body. Enforce the function suffix on every definition, including direct names, while sharing the suffix-free named declarator. Add this interaction to the tests.

The generated start state of the shared named declarator inherits a prefix merge between _DeclaratorId and the first member qualifier. This forces the outer definition decision to split as early as the first pointer. Keep the keyword operator beside the two callers and let the declarator consume an ID directly, like the untyped name. Test the resulting common prefix and the full set of operator names.

Factoring operator at the two name sites moved the generated prefix back to _NamedDeclarator. The isolated constructor, initializer, local and comparison tests now replay, and 32 pointers cost 10/769/544. The new exact range test for explicit(sizeof(T) > 1) found the resolver includes the preceding opening parenthesis. If the first instruction is in the successors, begin the synthetic frame there. Check other range baselines and try sharing the pointer prefix separately for nested definitions.

The fast plain-name route alone would drop prefixed definitions like int *(f()) {}. Share the pointer or qualifier prefix once, then use the two suffix policies. Inline the three one-use variable declaration routers. The first name can now depart through the shared _DeclaratorId or the nested declarator after a prefix. Keep the semicolon branch available without an initializer.

The fully inline keyword route did not recognize the constructor controls. Keep the keyword loop on its own and fold only the two immediate declaration wrappers. Recheck both nested and outer pointer prefixes, and avoid an extra _NameIdentifier return for ordinary unqualified names in _Identifier.

The two independent partial suffixes lost the parenthesized definition control even with the old keyword loop. Keep a common named declarator up to the suffix, with a dedicated nested function rule for definitions. Recheck the resulting code and allocation counts and run the whole input.

The ordered generated suite caught a duplicate fork in Feature_BO on branched_optional+. Several reductions start together and use the same fork. Only a different fork can require a nested successor selection. Leave the common fork to its outer resolution. Check the generated AST baselines and every subsequent project.

The next baseline, Generic_Ambiguous4, shares both start and fork at trace 1. While assembling the nested object with its fork at 36, the prefix saw the outer start and entered it again. Give an explicitly selected successor precedence over starts at that fork. Validate the original JSON ordering.

The selected successor correctly reached the nested path, exposing an earlier independent fork at 22. Generic_Ambiguous4 starts right at its outer fork. There is no shared interval in which to collect a nested start, and its baseline has four whole alternatives. Keep the original branch traversal for that case and limit additional starts to the shared interval before the fork.

The original constructor and factory tests now pass. Include an additional outer pointer in int *(f()) {} to check both positions. Let ordinary declarations and definitions return the same prefix or unprefixed name, using the required inner name only after a pointer. Keep a suffix on either the outside or the nested function, and measure both common paths.

Both pointer placements pass, but dispatching the prefixed inner name twice takes 833 traces for 32 plain pointers. Reuse the name after the shared prefix as well, now that the downstream identifier and variable wrappers have been simplified. Compare these linear allocation slopes and keep the smaller common route.

The extra name return raised the two counts to 897 and 1441, with a peak of 11 on each. Keep the version sharing either the prefix or an unprefixed name. It bounded those peaks at 9, has no additional completed alternatives, and covers both the outer and inner pointer positions. Confirm with the ordered tests and compare surviving traces to the baseline.

The declaration fixture now covers a truly zero-byte file, alongside the direct empty string and comment-only controls. Check it again through the fixture runner. The release experiment still uses the untouched translation unit and a separate reduction of newly identified cases only.

### CONFIRMED

The 30 original entries now have passing tests. The changes cover the lexer, shared token groups and attachment sites, expressions, statements, declarations, and template syntax. The five raw preprocessing examples went through a compiler preprocessor with their headers and data present. Zig's Clang driver handled the C++26 embed example. The experiment uses MSVC for the release sources. It comments out leading directive tokens, preserves the physical row and leaves a hash inside a multiline raw string alone. Empty, trivia-only and directive-only inputs give an empty file. Lexical errors still fail. All 163 retained token kinds are accounted for in balanced groups, including the six paired delimiters.

Each of the six ambiguity cases now replays to a tree. An enumerator stops before its separator, while a parenthesized comma stays in its value. Constructor parameters stay unnamed and the typed definition route requires a function suffix. Both pointer placements and the braced object control pass. Member initializer alternatives own complete argument lists. Nested template names, spaceship comparisons with two calls and the local function-type template argument retain their lookup-dependent candidates. A shared field is summarized before its owner, the merge uses its common fork and the execution plan distinguishes an inner continuation from exits belonging to the enclosing choice. The Feature_BO and Generic_Ambiguous4 controls verified same-fork traversal and candidate order. No new ParserGen crash remains.

The original 37 first-phase logs contain 1,406 surviving nodes compared with 1,447 before the change. Their maximum IDs sum to 2,097 compared with 2,106. For A X() the two semicolon IDs moved from 27/34 to 35/42. The extra work occurs in the declaration and definition split. The declaration still has 31 surviving nodes and one resolution. In the enclosing function the opening brace moved from 23 to 32 and the closing brace from 87 to 97. For (T)(a) the first pair of closing parentheses moved from 36/40 to 41/46 and the second from 102/122 to 112/132. The call and cast still resolve once. The larger nested name control ends at 174 instead of 185. All 70 final first-phase logs have matching counts and maximum IDs in Debug and Release.

Peak concurrency, allocated traces and return stacks were measured separately from surviving nodes.

| Probe | Original | Final |
| --- | --- | --- |
| Qualified pointer, 32 components | 8/200/69 | 7/170/37 |
| Rejected qualified pointer, 32 components | 5/194/67 | 4/162/34 |
| 32 ordinary pointers | 7/641/448 | 9/833/512 |
| 32 qualified member pointers | 8/1217/768 | 9/1377/896 |
| Requires control, before and after name sharing | 41/773/762 | 42/715/604 |
| Constrained header, before and after name sharing | 58/884/848 | 42/745/616 |

The two repeated declaration probes now add 26 and 43 traces and 16 and 28 return stacks per declaration. Peak concurrency stays at 9 for 8, 16 and 32 repetitions. This costs six additional traces per plain declaration and five per member declaration, while avoiding the initial duplicated prefix and preserving prefixed nested definitions. The pre-existing trace corpus does not show a general increase. Both base-specifier controls peak at 11. The longer attribute payload adds 42 traces and 16 stacks. The parenthesized expression and the fold both peak at 32. The two-call comparison peaks at 122 and each one-sided control at 61.

Before sharing, the six argument IDs were 113/140/360/404/444/712 in the plain header and 224/251/471/515/555/823 in the constrained one. They are now 104/128/331/369/404/660 and 134/158/361/399/434/690. The header offset fell from 111 to 30 and stays constant through the closing semicolon. Each slot has a single QualifiedName. The instruction streams still have 26 and 30 QualifiedName creations. Only the constrained header resolves a TypeOrExprOrOthers, with exactly two candidates for std::regular T.

The ordered Windows Debug x64 builds and all 12 projects passed 3,027 cases, including 1,055 BuiltInTest_Cpp cases. The TypeScript preparation and type check passed. Release x64 built with zero errors and warnings and passed all 1,055 C++ cases with matching recognition metrics. Only the C++ generated files and parser logs changed among the generated outputs. The zero-byte file also passed the 317 declaration tests in both configurations.

All 25 MSVC translation units have line markers. The VlppOS markers show the header in <Vlpp repo>/Release/IncludeOnly and source under <Vlpp repo>/Source. The regenerated 44,113-line Vlpp.i stops at line 22911, column 20 in Release x64. Four isolated reductions each fail with their own control passing. A scratch copy removing only these new forms on 18 lines runs through replay with exit code 0. The original file is unchanged and remains unchecked. The experiment inventory records the four open cases separately from the 30 verified ones.
