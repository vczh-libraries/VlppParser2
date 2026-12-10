# BuiltIn-Cpp qualified names in pointer declarators

Use a BuiltIn-Cpp grammar switch to prevent a declarator from starting with global `::` immediately after a type name. Allow it again inside a parenthesized declarator. Require these results for complete type-ids.

| Input | Required result |
| --- | --- |
| `::a::b::c::*` | Reject. |
| `::a::b::c*` | One ordinary pointer to `::a::b::c`. |
| `::a(::b::c::*)` | One pointer to a member of class `::b::c` of type `::a`. |

Prove the rule in a small test parser first. Then add traced and non-traced tests to `BuiltInTest_Cpp`.

## DETAILS

Classify the complete base type before choosing the first declarator. Each complete base-type spelling matches exactly one of these rules.

| Base-type rule | Examples | First declarator |
| --- | --- | --- |
| `_TypeBeforeDeclarator_EndingWithQName` | `T`, `::a::b`, `T<X>`, `typename T::U`, `const T`, `decltype(x)`, `decltype(x)::T` | Set `allow_global` off. A relative owner such as `C::*` is valid. |
| `_TypeBeforeDeclarator_Else` | `int`, `const int`, `auto`, `decltype(auto)`, `T const`, `const T volatile` | Set `allow_global` on. Both `C::*` and `::C::*` are valid, as are ordinary declarators such as `*`. |

After a name, `::` continues the qualification. Cutting the first input after `a` or `b` would reuse that token to start a new global name. Taking the whole name leaves `::*` without a class. In the third input, `(` ends the base type and opens a declarator where global qualification is valid again. Spaces and comments do not create that boundary. [C++ qualified name lookup](https://eel.is/c++draft/basic.lookup.qual.general#1) · [Abstract declarators](https://eel.is/c++draft/dcl.name#1) · [Pointers to members](https://eel.is/c++draft/dcl.mptr#2)

1. In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt`, route a leading `const` or `volatile` by the type it wraps. A trailing qualifier always finishes in `_Else`. Share the base type and cv productions so `T` can finish in the first rule and `T const` can finish in the second at a later token. Keep `_TypeBeforeDeclarator` as their union for type-only callers. At each typed declarator or `firstVarPart`, use the two rules directly. This removes the second completed type for the same span before the parser reads the declarator.
2. In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt`, give `auto` and `decltype(auto)` one placeholder rule each. Keep placeholders out of the name prefix and member owner. In `auto::b::c::*p`, `auto` supplies the base type and `::b::c` supplies the owner. Compiler-checked input uses bare `auto` as a placeholder. In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt`, use `_ExprName` for expression names, add `auto(...)` to `_PostfixUnaryExpr`, and keep the existing brace form for `auto{...}`. Ordinary `decltype(expr)` then uses `_Expr` with its usual precedence. `decltype(auto)` has an `Auto` operand and `decltype(auto(1))` has a call operand.
3. The existing name grammar also accepts conversion-function names. Its conversion target can itself consume a final cv-qualifier. For `C::operator int const` in a base type, the outer `const` finishes in `_Else`. In a member expression, the full conversion-function-id can still own `int const`. The diff factors the target and the abstract declarator by trailing cv to preserve these spellings, including `operator int* const`.
4. In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt`, declare `allow_global` as a permission with a default of on. Test it at the root `::` of the first member owner. Ordinary names, owners after another prefix, nested declarators, and declarators after a comma use the on setting. Thus `T C< ::U>::*`, `T * ::C::*` and `T (::C::*)` keep their ordinary meanings. Apply the pairing in `_Type`, `_TypeWithoutFuncVar`, typed declarations, function/catch/range-for parameters, conditions and typed template parameters. Keep the untyped constructor/destructor path through `_DeclaratorAKCtorDtor`.

Document the type/declarator boundary in `<VlppParser2 repo>/doc/cpp/SyntaxDesign.md`. In `<VlppParser2 repo>/doc/cpp/Cases_Improvement.md`, keep `int ::a::b::c::*` as a positive control because `int` supplies the member type.

### Proposed syntax diff

Apply the diff from `<VlppParser2 repo>/` with `git apply -p1`.

```diff
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt"
@@ -1,3 +1,3 @@
-switch allow_GT;
+switch allow_GT, allow_global;

 //////////////////////////////////////////////////////////////////
@@ -7,6 +7,9 @@
 @public @parser _Type
   ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _DeclaratorWithoutName:declarator as DeclaratorType
-  ::= _DeclaratorKeyword:keywords {_DeclaratorKeyword:keywords} _TypeBeforeDeclarator:type [_DeclaratorWithoutName:declarator] as DeclaratorType
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _DeclaratorWithoutName:declarator) as DeclaratorType
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _DeclaratorWithoutName:declarator) as DeclaratorType
+  ::= _DeclaratorKeyword:keywords {_DeclaratorKeyword:keywords}
+      (_TypeBeforeDeclarator_EndingWithQName:type [!(!allow_global; _DeclaratorWithoutName:declarator)]
+      | _TypeBeforeDeclarator_Else:type [!(allow_global; _DeclaratorWithoutName:declarator)]) as DeclaratorType
   ;

diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt"
@@ -20,5 +20,5 @@
   ;

-@public _PrimitiveType
+_BuiltinType
   ::= "signed" [_PrimitiveTypeLiteral]   as PrimitiveType {kind = Signed}
   ::= "unsigned" [_PrimitiveTypeLiteral] as PrimitiveType {kind = Unsigned}
@@ -29,18 +29,37 @@
   ::= "long":literal1 "double":literal2  as PrimitiveType {kind = Neutral}
   ::= _PrimitiveTypeLiteral              as PrimitiveType {kind = Neutral}
+  ;
+
+_TypenameType
   ::= "typename" !_QualifiedNameAfterTypename
   ;

-_CallConstructibleTypeBeforeDeclarator
-  ::= !_PrimitiveType
-  ::= "const" _ShortTypeBeforeDeclarator:type as ConstType
-  ::= "volatile" _ShortTypeBeforeDeclarator:type as VolatileType
+@public _PrimitiveType
+  ::= !_BuiltinType
+  ::= !_TypenameType
   ;

-_ShortTypeBeforeDeclarator : TypeOrExpr
-  ::= !_QualifiedName
-  ::= !_CallConstructibleTypeBeforeDeclarator
+_LeadingCVQName
+  ::= "const" _TypeBeforeDeclarator_EndingWithQName:type as ConstType
+  ::= "volatile" _TypeBeforeDeclarator_EndingWithQName:type as VolatileType
   ;

+_LeadingCVElse
+  ::= "const" _ShortTypeElse:type as ConstType
+  ::= "volatile" _ShortTypeElse:type as VolatileType
+  ;
+
+_ShortTypeElse : TypeOrExpr
+  ::= !_BuiltinType
+  ::= !_PlaceholderType
+  ::= !_LeadingCVElse
+  ;
+
+_CallConstructibleTypeBeforeDeclarator
+  ::= !_PrimitiveType
+  ::= !_LeadingCVQName
+  ::= !_LeadingCVElse
+  ;
+
 @public _CallConstructibleType
   ::= !_CallConstructibleTypeBeforeDeclarator
@@ -51,12 +70,44 @@
   ;

+@public _TypeBeforeDeclarator_EndingWithQName : TypeOrExpr
+  ::= !_QualifiedTypeName
+  ::= !_TypenameType
+  ::= !_LeadingCVQName
+  ;
+
+_ShortTypeBeforeDeclarator : TypeOrExpr
+  ::= !_TypeBeforeDeclarator_EndingWithQName
+  ::= !_ShortTypeElse
+  ;
+
+_TypeWithTrailingCV : TypeOrExpr
+  ::= (_ShortTypeBeforeDeclarator:type | _TypeWithTrailingCV:type) "const" as ConstType
+  ::= (_ShortTypeBeforeDeclarator:type | _TypeWithTrailingCV:type) "volatile" as VolatileType
+  ;
+
+@public _TypeBeforeDeclarator_Else : TypeOrExpr
+  ::= !_ShortTypeElse
+  ::= !_TypeWithTrailingCV
+  ;
+
 @public _TypeBeforeDeclarator
+  ::= !_TypeBeforeDeclarator_EndingWithQName
+  ::= !_TypeBeforeDeclarator_Else
+  ;
+
+@public _ConversionTargetWithoutTrailingCV
   ::= !_ShortTypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type "const" as ConstType
-  ::= _TypeBeforeDeclarator:type "volatile" as VolatileType
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _ConversionDeclaratorWithoutTrailingCV:declarator) as DeclaratorType
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _ConversionDeclaratorWithoutTrailingCV:declarator) as DeclaratorType
   ;

+@public _ConversionTargetEndingInCV
+  ::= !_TypeWithTrailingCV
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _ConversionDeclaratorEndingInCV:declarator) as DeclaratorType
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _ConversionDeclaratorEndingInCV:declarator) as DeclaratorType
+  ;
+
 @public _TypeWithoutFuncVar
-  ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _DeclaratorWithoutNameAndFuncVar:declarator as DeclaratorType
+  ::= !_ConversionTargetWithoutTrailingCV
+  ::= !_ConversionTargetEndingInCV
   ;
\ No newline at end of file
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt"
@@ -88,28 +88,76 @@
   ;

-_MemberQualifiedNameFragment
-  ::= _DtorIdentifier:id as partial QualifiedName
-  ::= _OperatorTypeIdentifier:id as partial QualifiedName
+@public _AutoName
+  ::= "auto" as QualifiedName {kind = Auto}
   ;

-_SingleLevelQualifiedName
+_DecltypeAuto
+  ::= "decltype" "(" _AutoName:expr ")" as QualifiedName {kind = Decltype}
+  ;
+
+@public _PlaceholderType
+  ::= !_AutoName
+  ::= !_DecltypeAuto
+  ;
+
+_NamedHead
   ::= _QualifiedNameFragment as QualifiedName {kind = Context}
-  ::= "::" _QualifiedNameFragment as QualifiedName {kind = Root}
-  ::= "auto" as QualifiedName {kind = Auto}
+  ::= ?(allow_global: "::" _QualifiedNameFragment) as QualifiedName {kind = Root}
   ::= "decltype" "(" _Expr:expr ")" as QualifiedName {kind = Decltype}
   ;

-_NextLevelQualifiedName
+_NextNameLevel
   ::= "::" _QualifiedNameFragment as partial QualifiedName {kind = Member}
-  ::= "::" _MemberQualifiedNameFragment as partial QualifiedName {kind = Member}
+  ::= "::" _DtorIdentifier:id as partial QualifiedName {kind = Member}
   ;

+_QualifiedNamePrefix
+  ::= !_NamedHead
+  ::= _QualifiedNamePrefix:parent _NextNameLevel as QualifiedName
+  ::= _QualifiedNamePrefix:parent "::" _OperatorTypeIdentifier:id as QualifiedName {kind = Member}
+  ;
+
+_NameTail
+  ::= _QualifiedNamePrefix:parent _NextNameLevel as QualifiedName
+  ;
+
+_CVConversionId
+  ::= "operator" _ConversionTargetEndingInCV:type as OperatorTypeIdentifier
+  ;
+
+_CVConversionTail
+  ::= _QualifiedNamePrefix:parent "::" _CVConversionId:id as QualifiedName {kind = Member}
+  ;
+
+_TypeConversionId
+  ::= "operator" _ConversionTargetWithoutTrailingCV:type as OperatorTypeIdentifier
+  ;
+
+_TypeNameTail
+  ::= !_NameTail
+  ::= _QualifiedNamePrefix:parent "::" _TypeConversionId:id as QualifiedName {kind = Member}
+  ;
+
+@public _DeclaratorOwner
+  ::= !_NamedHead
+  ::= !_TypeNameTail
+  ::= !_CVConversionTail
+  ;
+
+@public _ExprName
+  ::= !(allow_global; !_DeclaratorOwner)
+  ;
+
 @public _QualifiedName
-  ::= !_SingleLevelQualifiedName
-  ::= _QualifiedName:parent _NextLevelQualifiedName as QualifiedName
+  ::= !_ExprName
+  ::= !_PlaceholderType
   ;

 @public _QualifiedNameAfterTypename
-  ::= _SingleLevelQualifiedName:parent _NextLevelQualifiedName as QualifiedName
-  ::= _QualifiedNameAfterTypename:parent _NextLevelQualifiedName as QualifiedName
+  ::= !(allow_global; !_TypeNameTail)
+  ;
+
+@public _QualifiedTypeName
+  ::= !(allow_global; !_NamedHead)
+  ::= !_QualifiedNameAfterTypename
   ;
\ No newline at end of file
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt"
@@ -63,9 +63,10 @@
 _QualifiedName_PrimitiveExpr
   ::= !_PrimitiveExpr
-  ::= !_QualifiedName
+  ::= !_ExprName
   ;

 _PostfixUnaryExpr
   ::= !_QualifiedName_PrimitiveExpr
+  ::= _AutoName:operand "(" {_Expr_Argument:arguments ; ","} ")" as CallExpr {kind = Parenthesis}
   ::= _QualifiedName:operand "{" {_Expr_Argument:arguments ; ","} "}" as CallExpr {kind = Brace}
   ::= _CallConstructibleType:operand "{" {_Expr_Argument:arguments ; ","} "}" as CallExpr {kind = Brace}
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt"
@@ -23,5 +23,5 @@

 _AdvancedTypeMember
-  ::= _QualifiedName:argument "::" as AdvancedType {kind = Member}
+  ::= _DeclaratorOwner:argument "::" as AdvancedType {kind = Member}
   ;

@@ -79,5 +79,5 @@

 @public _DeclaratorAKCtorDtor
-  ::= _AdvancedTypeMember:advancedTypes as partial Declarator
+  ::= !(allow_global; _DeclaratorAKMember) as partial Declarator
   ;

diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt"
@@ -3,8 +3,19 @@
 //////////////////////////////////////////////////////////////////

+_DeclaratorHead
+  ::= _DeclaratorAKFirst [!(allow_global; _DeclaratorAKMember)] as partial Declarator
+  ::= _DeclaratorAKMember as partial Declarator
+  ;
+
 _DeclaratorBeforeInner
-  ::= (_DeclaratorAKFirst [_DeclaratorAKMember] | _DeclaratorAKMember) {_DeclaratorAKFollow [_DeclaratorAKMember]} as partial Declarator
+  ::= _DeclaratorHead {_DeclaratorAKFollow [!(allow_global; _DeclaratorAKMember)]} as partial Declarator
   ;

+_DeclaratorBeforeInnerWithoutTrailingCV
+  ::= _DeclaratorHead as partial Declarator
+  ::= _DeclaratorBeforeInner
+      (_DeclaratorAKFirst [!(allow_global; _DeclaratorAKMember)] | _DeclaratorAKCV !(allow_global; _DeclaratorAKMember)) as partial Declarator
+  ;
+
 //////////////////////////////////////////////////////////////////
 // Declarator After
@@ -20,13 +31,13 @@

 _InnerDeclaratorWithoutName
-  ::= {_DeclaratorAKCV} !_DeclaratorWithoutName
+  ::= {_DeclaratorAKCV} !(allow_global; !_DeclaratorWithoutName)
   ;

 _InnerDeclaratorInnerOptionalName
-  ::= {_DeclaratorAKCV} !_DeclaratorOptionalName
+  ::= {_DeclaratorAKCV} !(allow_global; !_DeclaratorOptionalName)
   ;

 @public _InnerDeclaratorInnerRequiredName
-  ::= {_DeclaratorAKCV} !_DeclaratorRequiredName
+  ::= {_DeclaratorAKCV} !(allow_global; !_DeclaratorRequiredName)
   ;

@@ -61,7 +72,16 @@
 //////////////////////////////////////////////////////////////////

+@public _ConversionDeclaratorWithoutTrailingCV
+  ::= _DeclaratorBeforeInnerWithoutTrailingCV as Declarator
+  ::= [_DeclaratorBeforeInner] _DeclaratorInnerWithoutName as Declarator
+  ;
+
+@public _ConversionDeclaratorEndingInCV
+  ::= _DeclaratorBeforeInner _DeclaratorAKCV as Declarator
+  ;
+
 @public _DeclaratorWithoutNameAndFuncVar
-  ::= _DeclaratorBeforeInner [_DeclaratorInnerWithoutName] as Declarator
-  ::= _DeclaratorInnerWithoutName as Declarator
+  ::= !(allow_global; !_ConversionDeclaratorWithoutTrailingCV)
+  ::= !(allow_global; !_ConversionDeclaratorEndingInCV)
   ;

diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt"
@@ -73,7 +73,9 @@
 @public _FunctionParameter
   ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _FunctionParameterVariablePart:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _FunctionParameterVariablePart:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _FunctionParameterVariablePart:firstVarPart) as VariablesDeclaration
   ::= _DeclaratorKeyword:keywords {_DeclaratorKeyword:keywords}
-      _TypeBeforeDeclarator:type [_FunctionParameterVariablePart:firstVarPart] as VariablesDeclaration
+      (_TypeBeforeDeclarator_EndingWithQName:type [!(!allow_global; _FunctionParameterVariablePart:firstVarPart)]
+      | _TypeBeforeDeclarator_Else:type [!(allow_global; _FunctionParameterVariablePart:firstVarPart)]) as VariablesDeclaration
   ;

@@ -88,14 +90,19 @@
 @public _CatchParameter
   ::= !_TypeBeforeDeclarator
-  ::= {_DeclaratorKeyword:keywords} _TypeBeforeDeclarator:type _CatchParameterVariablePart:firstVarPart as VariablesDeclaration
+  ::= {_DeclaratorKeyword:keywords}
+      (_TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _CatchParameterVariablePart:firstVarPart)
+      | _TypeBeforeDeclarator_Else:type !(allow_global; _CatchParameterVariablePart:firstVarPart)) as VariablesDeclaration
   ;

 @public _ExprOrVarCondition
   ::= !_Expr
-  ::= {_DeclaratorKeyword:keywords} _TypeBeforeDeclarator:type _DeclaratorVariablePartRequiredInit:firstVarPart as VariablesDeclaration
+  ::= {_DeclaratorKeyword:keywords}
+      (_TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _DeclaratorVariablePartRequiredInit:firstVarPart)
+      | _TypeBeforeDeclarator_Else:type !(allow_global; _DeclaratorVariablePartRequiredInit:firstVarPart)) as VariablesDeclaration
   ;

 @public _ForEachParameter
-  ::= _TypeBeforeDeclarator:type _DeclaratorVariablePartWithoutInit:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _DeclaratorVariablePartWithoutInit:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _DeclaratorVariablePartWithoutInit:firstVarPart) as VariablesDeclaration
   ;

@@ -105,9 +112,10 @@

 _MultiTypedefVarDeclVariablePart
-  ::= !_DeclaratorVariablePartWithoutInit ["," _MultiTypedefVarDeclVariablePart:nextVarPart]
+  ::= !_DeclaratorVariablePartWithoutInit ["," !(allow_global; _MultiTypedefVarDeclVariablePart:nextVarPart)]
   ;

 @public _MultiTypedefVarsDeclWithoutKeyword
-  ::= _TypeBeforeDeclarator:type _MultiTypedefVarDeclVariablePart:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _MultiTypedefVarDeclVariablePart:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _MultiTypedefVarDeclVariablePart:firstVarPart) as VariablesDeclaration
   ;

@@ -125,5 +133,6 @@

 _MultiVarsDeclWithoutKeyword
-  ::= _TypeBeforeDeclarator:type _MultiVarsDeclVariablePartFirst:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _MultiVarsDeclVariablePartFirst:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _MultiVarsDeclVariablePartFirst:firstVarPart) as VariablesDeclaration
   ;

@@ -167,5 +176,6 @@

 _MultiVarsOrTypedFuncDeclWithoutKeyword
-  ::= _TypeBeforeDeclarator:type _MultiVarsOrTypedFuncDeclVariablePart:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _MultiVarsOrTypedFuncDeclVariablePart:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _MultiVarsOrTypedFuncDeclVariablePart:firstVarPart) as VariablesDeclaration
   ;

diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt"
@@ -24,5 +24,6 @@
 _TypedGenericParameter
   ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _TypedGenericParameterVariablePart:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _TypedGenericParameterVariablePart:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _TypedGenericParameterVariablePart:firstVarPart) as VariablesDeclaration
   ;

```

## VERIFICATION

### Isolated parser

Add a fixture under `<VlppParser2 repo>/Test/Source/MemberPointerScope` with identifiers, `int`, `const`, `::`, `*`, parentheses and discarded whitespace. Mirror the two disjoint type rules and the `allow_global` permission. Give it a `Module` entry that parses a complete type-id and records the base, pointer kind and owner. Supply the expected switch rewrite in `<VlppParser2 repo>/Test/Source/MemberPointerScope/Syntax/SyntaxRewritten.txt`. Register the fixture in `<VlppParser2 repo>/Test/UnitTest/ParserTest_ParserGen_Compiler/TestParserGen.cpp` and enable it in `<VlppParser2 repo>/Test/UnitTest/ParserTest_ParserGen_Generated/TestParser_Generated.cpp`, including its generated sources in that project.

Give each accepted example from the opening table, plus `int*`, `int ::a::b::c::*`, `T U::*` and `T const ::C::*`, a text file in `<VlppParser2 repo>/Test/Source/MemberPointerScope/Input` and a matching hand-written JSON baseline in `<VlppParser2 repo>/Test/Source/MemberPointerScope/Output`. The file-driven runner expects every input to produce an AST. Add explicit rejection tests in the generated test runner for `::a::b::c::*` and `::a::b::*`. Also reject `const T ::C::*`. The shorter qualified chain has only one possible early split, so rejection catches a fix that merely ranks successful parses.

### Disjointness of the BuiltIn-Cpp type rules

In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp`, derive a test-only helper from `cpp_parser::Parser`. Use its protected `ParseWithString<CppTypeOrExpr, State>(input, this, -1)` with the generated `ParserStates::_TypeBeforeDeclarator_EndingWithQName` and `ParserStates::_TypeBeforeDeclarator_Else`. Parse **each complete input through both states** with a non-throwing error handler. Require an AST from exactly the expected state and a recognition failure from the other. These internal start states exercise the production grammar directly.

| Only `_EndingWithQName` accepts | Only `_Else` accepts |
| --- | --- |
| `T`, `::a::b::c`, `T<X>`, `typename T::U`, `const volatile T` | `int`, `const int`, `auto`, `const auto`, `decltype(auto)`, `decltype(/*gap*/auto)` |
| `decltype(x)`, `decltype((x))`, `decltype(auto(1))`, `decltype(x)::T` | `T const`, `const T volatile`, `T<X> const volatile`, `decltype(x) const` |
| `C::operator int`, `C::operator int*` | `C::operator int const`, `C::operator int* const` |

Check that `decltype(auto)` still has a `Decltype` node with an `Auto` operand. Cover `decltype(x + y)`, `decltype(f(auto(1)))` and `decltype(a > b)` as name-ending types. Check that `Parse_Expr` on `C::operator int const` retains the cv-qualified conversion target.

### Traced BuiltIn-Cpp tests

In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp`, give each of the three opening examples a separate trace name and call `Parse_Type`.

- For `::a::b::c*`, assert a `DeclaratorType` with the qualified-name chain rooted at `a`, followed by `b` and `c`. The declarator has exactly one `Pointer` in `advancedTypes`.
- For `::a(::b::c::*)`, assert base `::a` and an `innerDeclarator` whose `advancedTypes` are `Member` with argument `::b::c`, then `Pointer`. The outer `funcPart` is empty. Both accepted ASTs must be free of `ToResolve` nodes.
- For `::a::b::c::*`, set the trace name before calling the parser directly under `TEST_ERROR`. Check that `OnError` reports a recognition failure and writes the failure trace. Use the existing `runParser` helper for the two accepted cases and inspect their AST and instruction logs in `<VlppParser2 repo>/Test/ParserLog/BuiltIn-Cpp`.
- Trace `Parse_File` on the initialized member pointer `p` and the variable `x` from the declaration fixture below. Require one typed declaration for each. For `p`, assert an `Auto` base and two `advancedTypes` in order, `Member` with owner `::b::c`, then `Pointer`. For `x`, assert a `Decltype` base with an `Auto` operand.
- Trace `int*`, `int ::C::*`, `T C::*` and `T const ::C::*` separately. At the boundary before each declarator, inspect the completed type rule and its token range. `T` in `T const` may finish at a shorter range. The two rules must never finish on the same range at that boundary.
- Compare the current grammar and the revision on identical `Parse_Type` inputs with 8, 16 and 32 qualified components, ending in `*` and in `::*`. Include repeated `int* p;` and `T const ::C::*m;` declarations in a `Parse_File` input. In a test-only measurement, sample `TraceManager::concurrentCount` after each `Input` and count recognition-phase trace and return-stack pool allocations. Record the peak live count and both allocation totals alongside the inputs. The end-of-input trace shows surviving paths and cannot by itself measure discarded work.

### Non-traced BuiltIn-Cpp tests

- Add the two accepted table rows, `::a /*gap*/ ::b::c *`, `::a::b(::c::*)`, `int ::a::b::c::*`, `T U::*`, `T const ::C::*`, `T * ::C::*`, `T C< ::U>::*` and `decltype(x) (::C::*)` to `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Declarators_Anonymous.txt`. Its existing test exercises `Parse_TypeOrExpr`.
- In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp`, check that both `Parse_Type` and `Parse_TypeOrExpr` reject `::a::b::c::*`, `::a /*gap*/ ::b::c::*`, `::a::b::*` and `const T ::C::*`. Also exercise the type-only entry with `T<X> ::C::*`, `typename T::U ::C::*`, `decltype(x) ::C::*` and `decltype(x)::T ::C::*`. Collect the recognition error with a scoped non-throwing handler and assert a null AST for each rejection. Check `Parse_TypeOrExpr("auto")` for a single `Auto` type. With `Parse_Expr`, check `auto(1)` and `auto{1}` for a single `CallExpr` with an `Auto` operand, one argument and the corresponding parenthesized or braced form. Check `auto(1) + auto{2}` for addition with those two call operands.
- Add `::a::b::c* ptr;`, `::a (::b::c::*m);`, `::a first, ::b::c::*q;`, `typedef T First, ::C::*Second;`, `template<T C::*P> struct S;` and `void f(::a (::b::c::*arg));` to a new fixture at `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/QualifiedMemberPointers.txt`. The declaration suite discovers it automatically. In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp`, check the base and owner for the named member pointer and the declarator after the comma. Add direct `Parse_File` rejection cases for `::a::b::c::*p;`, `void f(::a::b::c::*p);` and `template<T ::C::*P> struct S;`.
- Include the following compiler-valid declarations in the same fixture. Assert the base and member owner of `p`, the placeholder in `x`, and a single typed function definition for `::b::c::f` in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp`.

  ```cpp
  namespace b { struct c { int m; decltype(auto) f(); }; }
  auto::b::c::*p = &b::c::m;
  decltype(auto) x = 1;
  decltype(auto) ::b::c::f() { return 1; }
  ```

- In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp`, exercise `Parse_Stat` with `try {} catch (int ::C::*p) {}`, `if (int ::C::*p = v) {}` and `for (int ::C::*p : items) {}`. Substitute `const T` for `int` in each and require a recognition failure. These cases cover the three statement-specific type/declarator joins.

When verifying the implementation, follow the generation and test order in `<VlppParser2 repo>/Project.md`. Review the existing `File_AmbiguousDecl2` through `File_AmbiguousDecl4` traces for the removal of the split typed candidates and preservation of the untyped function parses.

## REVIEW COMMENTS
