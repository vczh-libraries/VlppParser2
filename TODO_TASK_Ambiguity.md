# BuiltIn-Cpp qualified names in pointer declarators

Use a BuiltIn-Cpp grammar switch to prevent a declarator from starting with global `::` immediately after a type name. Allow it again inside a parenthesized declarator. Require these results for complete type-ids.

| Input | Required result |
| --- | --- |
| `::a::b::c::*` | Reject. |
| `::a::b::c*` | One ordinary pointer to `::a::b::c`. |
| `::a(::b::c::*)` | One pointer to a member of class `::b::c` of type `::a`. |

Prove the rule in a small test parser first. Then add traced and non-traced tests to `BuiltInTest_Cpp`.

## DETAILS

Keep the result syntactic. The labels in the opening table describe the intended readings. Build the existing `DeclaratorType` and `Declarator` nodes and leave type classification to the later processing step. In particular, `Member` records a name followed by `::`, and `Pointer` records a separate `*`. The same `Member` fragment also occurs before the name in `T C::f() {}`. Preserve `innerDeclarator` and `funcPart` independently. A spelling such as `T (::C::*)() const` uses both.

The switch controls **only the first token of the first declarator after a base type**. In `::a::b::c::*`, stopping the base after `a` or `b` would start a second global name at the next `::`. Taking the whole name leaves `::*` without a class name. Spaces and comments change neither fact. The `(` in `::a(::b::c::*)` opens a new declarator context. Keep the parameter-list alternative available too. Its parameter must independently obey the same rule. [Qualified name lookup](https://eel.is/c++draft/basic.lookup.qual.general#1) · [Abstract declarators](https://eel.is/c++draft/dcl.name#1) · [Pointers to members](https://eel.is/c++draft/dcl.mptr#2)

| Base-type rule | Examples | First declarator |
| --- | --- | --- |
| `_TypeBeforeDeclarator_EndingWithQName` | `T`, `::a::b`, `T<X>`, `typename T::U`, `const T`, `decltype(x)`, `decltype(x)::T` | Set `allow_global` off. A relative name can still start `C::*` or `C::f`. |
| `_TypeBeforeDeclarator_Else` | `int`, `const int`, `auto`, `decltype(auto)`, `T const`, `const T volatile` | Set `allow_global` on. Allow `C::*`, `::C::*` and `*`. |

1. In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt`, partition complete base-type spellings by their last component. Leading cv-qualifiers preserve the group of the type they wrap. A trailing cv-qualifier always finishes in `_Else`. The two rules can finish at different positions in `T const`, but never on the same span. Keep `_TypeBeforeDeclarator` as their union. Pair each group directly with the appropriate switch setting wherever a declarator or `firstVarPart` follows.
2. In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt`, share one recursive `_QualifiedName_Raw`. Test `allow_global` only on its root `"::"` clause. Only `_AdvancedTypeMember` inherits the declarator's setting when it enters this rule. Ordinary uses enter through `_QualifiedTypeName` with the switch on. In `T C< ::U>::*`, `C` is relative while the template argument starts globally. Keep `allow_GT` independent.
3. Keep `_MemberQualifiedNameFragment` as a final component of `_QualifiedName` for expressions and using-declarations. A conversion-function-id cannot supply a base type or an intermediate scope. Otherwise `C::operator int*` admits both a conversion target `int*` and a spurious outer `*` after `C::operator int`. Likewise, the `::T` in `C::operator N::T` belongs to the target. Use the existing `_OperatorTypeIdentifier` and apply the same two-way boundary inside `_TypeWithoutFuncVar`. This keeps the target's cv-qualifiers in one place and avoids separate conversion declarators for each ending. [Simple type specifiers](https://eel.is/c++draft/dcl.type.simple#1) · [Qualified names](https://eel.is/c++draft/expr.prim.id.qual) · [Conversion functions](https://eel.is/c++draft/class.conv.fct#5)
4. Keep `auto` and `decltype(auto)` in `_PlaceholderType`, outside the recursive name and bare expression rules. In `auto::b::c::*p`, `auto` supplies the base and `::b::c` starts a new name. In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt`, use `_TypeBeforeDeclarator` for braced construction and `_CallConstructibleType` for types that need a separate parenthesized call rule. Ordinary names already reach the postfix call rule. Keep placeholders available to `new`. The operand of `decltype(auto)` is `Auto`, while the operand of `decltype(auto(1))` comes from `_Expr`. [Placeholder type specifiers](https://eel.is/c++draft/dcl.spec.auto.general)
5. Declare `allow_global` on by default in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt`. Restore it after another prefix component, inside a nested declarator, at a comma continuing a declarator list, and on the untyped `_DeclaratorAKCtorDtor` path. Each new parameter starts its own base/declarator pair. Cover `_Type`, conversion targets, typed declarations, function/catch/range-for parameters, conditions and typed template parameters. Leave existing lookup-dependent alternatives intact.

Update the switch, public rule and declarator sections of `<VlppParser2 repo>/doc/cpp/SyntaxDesign.md`. In `<VlppParser2 repo>/doc/cpp/Cases_Improvement.md`, distinguish the rejected spelling from the positive control `int ::a::b::c::*`. Update the reference to `_NextLevelQualifiedName` in the conversion-function case in `<VlppParser2 repo>/doc/cpp/Cases_17.md` to reflect where the terminal fragment lives.

### Proposed syntax diff

After the small parser passes, extract the fenced diff with LF line endings. From `<VlppParser2 repo>/`, check it with `git apply --check -p1` before applying it with `git apply -p1`.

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
@@ -21,4 +21,9 @@

 @public _PrimitiveType
+  ::= !_BuiltinType
+  ::= !_TypenameType
+  ;
+
+_BuiltinType
   ::= "signed" [_PrimitiveTypeLiteral]   as PrimitiveType {kind = Signed}
   ::= "unsigned" [_PrimitiveTypeLiteral] as PrimitiveType {kind = Unsigned}
@@ -29,34 +34,63 @@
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
+@public _TypeBeforeDeclarator_EndingWithQName : TypeOrExpr
+  ::= !_QualifiedTypeName
+  ::= !_TypenameType
+  ::= !_LeadingCVQName
+  ;
+
 _ShortTypeBeforeDeclarator : TypeOrExpr
-  ::= !_QualifiedName
-  ::= !_CallConstructibleTypeBeforeDeclarator
+  ::= !_TypeBeforeDeclarator_EndingWithQName
+  ::= !_ShortTypeElse
   ;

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
 @public _CallConstructibleType
-  ::= !_CallConstructibleTypeBeforeDeclarator
-  ::= _QualifiedName:type "const" as ConstType
-  ::= _QualifiedName:type "volatile" as VolatileType
-  ::= _CallConstructibleType:type "const" as ConstType
-  ::= _CallConstructibleType:type "volatile" as VolatileType
+  ::= !_PrimitiveType
+  ::= !_PlaceholderType
+  ::= !_LeadingCVQName
+  ::= !_LeadingCVElse
+  ::= !_TypeWithTrailingCV
   ;

 @public _TypeBeforeDeclarator
-  ::= !_ShortTypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type "const" as ConstType
-  ::= _TypeBeforeDeclarator:type "volatile" as VolatileType
+  ::= !_TypeBeforeDeclarator_EndingWithQName
+  ::= !_TypeBeforeDeclarator_Else
   ;

 @public _TypeWithoutFuncVar
   ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _DeclaratorWithoutNameAndFuncVar:declarator as DeclaratorType
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _DeclaratorWithoutNameAndFuncVar:declarator) as DeclaratorType
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _DeclaratorWithoutNameAndFuncVar:declarator) as DeclaratorType
   ;
\ No newline at end of file
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt"
@@ -92,24 +92,35 @@
   ::= _OperatorTypeIdentifier:id as partial QualifiedName
   ;
+
+_AutoName
+  ::= "auto" as QualifiedName {kind = Auto}
+  ;
+
+@public _PlaceholderType
+  ::= !_AutoName
+  ::= "decltype" "(" _AutoName:expr ")" as QualifiedName {kind = Decltype}
+  ;

-_SingleLevelQualifiedName
+@public _QualifiedName_Raw
   ::= _QualifiedNameFragment as QualifiedName {kind = Context}
-  ::= "::" _QualifiedNameFragment as QualifiedName {kind = Root}
-  ::= "auto" as QualifiedName {kind = Auto}
+  ::= ?(allow_global: "::" _QualifiedNameFragment) as QualifiedName {kind = Root}
   ::= "decltype" "(" _Expr:expr ")" as QualifiedName {kind = Decltype}
+  ::= _QualifiedName_Raw:parent _NextLevelQualifiedName as QualifiedName
   ;

 _NextLevelQualifiedName
   ::= "::" _QualifiedNameFragment as partial QualifiedName {kind = Member}
-  ::= "::" _MemberQualifiedNameFragment as partial QualifiedName {kind = Member}
   ;

+@public _QualifiedTypeName
+  ::= !(allow_global; !_QualifiedName_Raw)
+  ;
+
 @public _QualifiedName
-  ::= !_SingleLevelQualifiedName
-  ::= _QualifiedName:parent _NextLevelQualifiedName as QualifiedName
+  ::= !_QualifiedTypeName
+  ::= _QualifiedTypeName:parent "::" _MemberQualifiedNameFragment as QualifiedName {kind = Member}
   ;

 @public _QualifiedNameAfterTypename
-  ::= _SingleLevelQualifiedName:parent _NextLevelQualifiedName as QualifiedName
-  ::= _QualifiedNameAfterTypename:parent _NextLevelQualifiedName as QualifiedName
+  ::= _QualifiedTypeName:parent _NextLevelQualifiedName as QualifiedName
   ;
\ No newline at end of file
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt"
@@ -68,6 +68,5 @@
 _PostfixUnaryExpr
   ::= !_QualifiedName_PrimitiveExpr
-  ::= _QualifiedName:operand "{" {_Expr_Argument:arguments ; ","} "}" as CallExpr {kind = Brace}
-  ::= _CallConstructibleType:operand "{" {_Expr_Argument:arguments ; ","} "}" as CallExpr {kind = Brace}
+  ::= _TypeBeforeDeclarator:operand "{" {_Expr_Argument:arguments ; ","} "}" as CallExpr {kind = Brace}
   ::= _CallConstructibleType:operand "(" {_Expr_Argument:arguments ; ","} ")" as CallExpr {kind = Parenthesis}
   ::= _PostfixUnaryExpr:left "." _QualifiedName:right as BinaryExpr {op = Member}
@@ -91,5 +90,5 @@
   ::= _NewPrefix
       ["(" {_Expr_Argument:placementArguments ; ","} ")"]
-      _QualifiedName:type
+      (_QualifiedTypeName:type | _PlaceholderType:type)
       {"[" _Expr:arrayArguments "]"}
       [_VarCtorInit:init] as NewExpr
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt"
@@ -23,5 +23,5 @@

 _AdvancedTypeMember
-  ::= _QualifiedName:argument "::" as AdvancedType {kind = Member}
+  ::= _QualifiedName_Raw:argument "::" as AdvancedType {kind = Member}
   ;

@@ -79,5 +79,5 @@

 @public _DeclaratorAKCtorDtor
-  ::= _AdvancedTypeMember:advancedTypes as partial Declarator
+  ::= !(allow_global; _DeclaratorAKMember) as partial Declarator
   ;

diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt"
@@ -4,5 +4,6 @@

 _DeclaratorBeforeInner
-  ::= (_DeclaratorAKFirst [_DeclaratorAKMember] | _DeclaratorAKMember) {_DeclaratorAKFollow [_DeclaratorAKMember]} as partial Declarator
+  ::= (_DeclaratorAKFirst [!(allow_global; _DeclaratorAKMember)] | _DeclaratorAKMember)
+      {_DeclaratorAKFollow [!(allow_global; _DeclaratorAKMember)]} as partial Declarator
   ;

@@ -20,13 +21,13 @@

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
@@ -24,6 +24,7 @@
 _TypedGenericParameter
   ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _TypedGenericParameterVariablePart:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_EndingWithQName:type !(!allow_global; _TypedGenericParameterVariablePart:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeDeclarator_Else:type !(allow_global; _TypedGenericParameterVariablePart:firstVarPart) as VariablesDeclaration
   ;

 _GenericParameter
```

## VERIFICATION

### Isolated parser

Prove the switch under `<VlppParser2 repo>/Test/Source/MemberPointerScope` before changing BuiltIn-Cpp. Use identifiers, `int`, `const`, `::`, `*`, parentheses and discarded whitespace. Mirror the two disjoint base rules. Have `@parser Module` consume a complete type-id and record the base, ordered prefix components, nesting and parameter syntax. Keep the two parenthesized productions available together. One wraps a declarator with `allow_global` restored. The other contains a complete parameter type-id that applies the switch afresh after its own base.

| Input | Required syntax |
| --- | --- |
| `::a::b::c*` | Base `::a::b::c`, then `Pointer`. |
| `::a::b::c::*` | Reject every split of the chain. |
| `::a(::b::c*)` | Base `::a`, then a parameter list containing base `::b::c` and `Pointer`. |
| `::a(::b::c::*)` | Base `::a`, then a nested declarator containing `Member(::b::c)` and `Pointer`. The parameter route fails because `::b::c::*` cannot stand alone. |
| `::a(int ::b::c::*)` | Base `::a`, then a parameter list containing base `int`, `Member(::b::c)` and `Pointer`. |

Here `Member(name)` abbreviates the recorded qualification fragment. Require one syntax tree for each accepted row. Include `int*`, `int ::a::b::c::*`, `T U::*` and `T const ::C::*` as controls.

- Register the fixture in `<VlppParser2 repo>/Test/UnitTest/ParserTest_ParserGen_Compiler/TestParserGen.cpp`. Supply the expected rewrite in `<VlppParser2 repo>/Test/Source/MemberPointerScope/Syntax/SyntaxRewritten.txt`. Verify that the off variant still accepts relative names and subsequent `::` components.
- Enable it in `<VlppParser2 repo>/Test/UnitTest/ParserTest_ParserGen_Generated/TestParser_Generated.cpp`. Add the generated files to that project's `.vcxproj` and `.vcxproj.filters` after generation. Give each accepted input a text file in `<VlppParser2 repo>/Test/Source/MemberPointerScope/Input` and a matching hand-written JSON baseline in `<VlppParser2 repo>/Test/Source/MemberPointerScope/Output`.
- The file-driven runner expects an AST. Test rejection separately with `ParseModule` on `::a::b::c::*`, `::b::c::*` and `const T ::C::*`. The short chain has just one possible early split, so a parser that only ranks successful parses will still fail this test.

For every non-throwing rejection test, reset the error record for each call and require both a null AST and exactly one `InvalidToken` or `InputIncomplete` error. A lexer error or `UnexpectedAstType` fails the test. Remove scoped handlers after use. See `vl::glr::ParserBase` in `<VlppParser2 repo>/Source/SyntaxBase.h`.

### Disjointness of the BuiltIn-Cpp type rules

In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp`, reuse one test-only subclass instance of `cpp_parser::Parser` for the following checks. Use its protected `ParseWithString<CppTypeOrExpr, State>(input, this, -1)` with the generated `ParserStates::_TypeBeforeDeclarator_EndingWithQName` and `ParserStates::_TypeBeforeDeclarator_Else` from `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Generated/CppParser.h`. Parse **each complete input through both states**. Require an AST and no errors from the expected state and a recognition failure from the other.

| Only `_EndingWithQName` accepts | Only `_Else` accepts |
| --- | --- |
| `T`, `::a::b::c`, `T<X>`, `typename T::U`, `const volatile T` | `int`, `const int`, `auto`, `const auto`, `decltype(auto)`, `decltype(/*gap*/auto)` |
| `decltype(x)`, `decltype((x))`, `decltype(auto(1))`, `decltype(x)::T` | `T const`, `const T volatile`, `T<X> const volatile`, `decltype(x) const` |
| `decltype(x + y)`, `decltype(f(auto(1)))`, `decltype(a > b)` | `typename T::U const`, `volatile T const`, `decltype(auto(1)) volatile` |

Check the operand of `decltype(auto)` for `Auto` and that of `decltype(auto(1))` for a call. Inspect `<VlppParser2 repo>/Test/ParserLog/ParserGen/SyntaxRewrittenActual[BuiltIn-Cpp].txt`. The two base rules and parser entries must stay independent of `allow_global`. No rule should need both `allow_GT` and `allow_global`.

### Traced BuiltIn-Cpp tests

In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp`, give each row of the isolated parser table a separate trace name and call `Parse_Type`. Use `runParser` for the accepted rows. Check the AST and instruction logs in `<VlppParser2 repo>/Test/ParserLog/BuiltIn-Cpp`.

- Walk the `parent` links of each name and verify the identifiers in order. The head is `Root` for `::a` and `::b`, and `Context` for relative names such as `T` and `C`. Check the exact order and count of `advancedTypes`, including the `argument` of every `Member`. Require no `ToResolve` at any level of these accepted examples.
- For `::a(::b::c::*)`, check the two components on `innerDeclarator` and a null outer `funcPart`. For `::a(::b::c*)` and `::a(int ::b::c::*)`, check a null `innerDeclarator` and one entry in `funcPart.parameters`. Inspect the parameter's own `type` and `firstVarPart.declarator`.
- Also trace `T (::C::*)() const`. Check the nested `Member` and `Pointer` alongside an outer `funcPart` with zero parameters and a `const` keyword. This covers a spelling with both fields populated.
- For `::a::b::c::*`, set both trace labels before calling the parser directly under `TEST_ERROR`. Record the recognition error in the existing throwing `OnError` handler. Require a failure trace and no `OnReadyToExecute` callback for this call.
- Trace `Parse_File` separately on the declarations of `p` and `x` from the fixture below. Require a single `VariablesDeclaration` with a populated `type` for each. For `p`, assert an `Auto` base and two `advancedTypes` in order, `Member` with argument `::b::c`, then `Pointer`. For `x`, assert a `Decltype` base with an `Auto` operand.
- Trace `int*`, `int ::C::*`, `T C::*` and `T const ::C::*` separately. Inspect the selected base and its token range. `T` in `T const` may finish at a shorter range. The two rules must never finish on the same range at that boundary.

### Non-traced BuiltIn-Cpp tests

- Add the accepted rows of the isolated parser table, `T (::C::*)() const`, `::a /*gap*/ ::b::c *`, `::a::b(::c::*)`, `int ::a::b::c::*`, `T U::*`, `T const ::C::*`, `T * ::C::*`, `T C< ::U>::*` and `decltype(x) (::C::*)` to `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Declarators_Anonymous.txt`. Its existing test exercises `Parse_TypeOrExpr`.
- In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp`, require both `Parse_Type` and `Parse_TypeOrExpr` to reject `::a::b::c::*`, `::a /*gap*/ ::b::c::*`, `::a::b::*` and `const T ::C::*`. Require `Parse_Type` to reject `T<X> ::C::*`, `typename T::U ::C::*`, `decltype(x) ::C::*` and `decltype(x)::T ::C::*`. Check that `T C< ::U>::*` has a relative `C` with a globally rooted argument `U`.
- Require both base states and `Parse_Type` to reject `C::operator int`, `C::operator int const`, `C::operator int*`, `C::operator int* const` and `C::operator N::T`. Through `Parse_Expr` and `Parse_TypeOrExpr`, require a single `QualifiedName` ending in an `OperatorTypeIdentifier`. Inspect its target. In particular, the `*` and following `const` belong to the target declarator, and `N::T` stays intact. Keep `Name::operator bool` and `Name::~Name` in the existing name suite.
- Check `Parse_TypeOrExpr("auto")` for a single `Auto` node. With `Parse_Expr`, check `auto(1)` and `auto{1}` for a single `CallExpr` with an `Auto` operand, one argument and the corresponding parenthesized or braced form. Check `auto(1) + auto{2}` for addition with those two operands and `new auto(1)` for a `NewExpr` with the placeholder in its type list.
- Add `::a::b::c* ptr;`, `::a (::b::c::*m);`, `::a first, ::b::c::*q;`, `typedef T First, ::C::*Second;`, `template<T C::*P> struct S;`, `void f(::a (::b::c::*arg));` and `T C::f() {}` to `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/QualifiedMemberPointers.txt`. The declaration suite discovers it automatically. In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp`, check the base and ordered components for `m`, `q` and `Second`. For `T C::f() {}`, require just `Member(C)` before `f`, with no `Pointer`.
- Require `Parse_File` to reject `::a::b::c::*p;`, `void f(::a::b::c::*p);`, `void f(int, T ::C::*p);` and `template<T ::C::*P> struct S;`. A comma before a new parameter differs from the comma before `q`. Also exercise the conversion target through the untyped declaration path. Accept `C::operator int ::D::*() const;` and reject `C::operator T ::D::*() const;`.
- Include this block in the same fixture. Assert the base and qualification of `p`, the placeholder in `x`, and a single declaration for `::b::c::f` with a `Decltype` base, `Member(::b::c)`, identifier `f`, `funcPart` and a body in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp`.

  ```cpp
  namespace b { struct c { int m; decltype(auto) f(); }; }
  auto::b::c::*p = &b::c::m;
  decltype(auto) x = 1;
  decltype(auto) ::b::c::f() { return 1; }
  ```

- In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp`, exercise `Parse_Stat` with `try {} catch (int ::C::*p) {}`, `if (int ::C::*p = v) {}` and `for (int ::C::*p : items) {}`. Substitute `const T` for `int` in each and require a recognition failure. These cases cover the three statement-specific type/declarator joins.

In the existing `File_AmbiguousDecl2` through `File_AmbiguousDecl4` cases, assert that each declarator retains its full qualification and the enclosing `VariablesDeclaration.type` is null. Check the traces for the disappearance of candidates that split off a base type. Keep both the qualified-name and relational-expression alternatives for `A<B>::C` in `Parse_TypeOrExpr`. A global preference for extending a name would lose a legitimate expression path.

### Recognition cost and full verification

Capture the current grammar's counts before regenerating BuiltIn-Cpp. Repeat on identical `Parse_Type` inputs with 8, 16 and 32 qualified components ending in `*` and in `::*`, and on `Parse_File` inputs repeating `int* p;` and `T const ::C::*m;`. Record the recognition result, peak live trace count and total trace and return-stack allocations per input. Inspect growth across lengths, including discarded work. Final traces alone show only surviving paths.

For a test-only measurement, use a fresh `vl::glr::automaton::TraceManager` from `<VlppParser2 repo>/Source/TraceManager/TraceManager.h`. Follow the token and lookahead loop in `ParserBase::ParseInternal`, sampling `concurrentCount` after each `Input`. Stop on failure or call `EndOfInput` once all tokens succeed. On this disposable manager only, the first extra `AllocateTrace()` and `AllocateReturnStack()` return objects whose zero-based `allocatedIndex` values give the preceding allocation totals. Read them once after recognition, then discard the manager. This requires no changes to the runtime.

Follow the generation, rebuild and test order in `<VlppParser2 repo>/Project.md`, including the final TypeScript check. Review the generated parser and log changes against these syntax expectations.

## REVIEW COMMENTS
