# BuiltIn-Cpp qualified names in pointer declarators

Use a BuiltIn-Cpp grammar switch to prevent a declarator from starting with global `::` immediately after a type name. Allow it again inside a parenthesized declarator. Require these results for complete type-ids.

| Input | Required result |
| --- | --- |
| `::a::b::c::*` | Reject. |
| `::a::b::c*` | One ordinary pointer to `::a::b::c`. |
| `::a(::b::c::*)` | One pointer to a member of class `::b::c` of type `::a`. |

Prove the rule in a small test parser first. Then add traced and non-traced tests to `BuiltInTest_Cpp`.

## DETAILS

After a name, `::` continues the qualification. Cutting the first input after `a` or `b` would reuse that token to start a new global name. Taking the whole name leaves `::*` without a class. In the third input, `(` ends the base type and opens a declarator where global qualification is valid again. Spaces and comments do not create that boundary. [C++ qualified name lookup](https://eel.is/c++draft/basic.lookup.qual.general#1) · [Abstract declarators](https://eel.is/c++draft/dcl.name#1) · [Pointers to members](https://eel.is/c++draft/dcl.mptr#2)

1. In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt`, split `_TypeBeforeDeclarator` into two disjoint forms by the end of the spelling. A name, template-id or `decltype(expr)` selects a first declarator that excludes leading `::`. This includes `const T` and `typename T::U`. A built-in type, a placeholder such as `auto`, or a trailing `const` or `volatile` allows the ordinary first declarator. Keep the combined rule for callers that consume only a type.
2. Declare a switch such as `allow_initial_global_scope` in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt`. In `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt`, specialize only the standalone first `_DeclaratorAKMember` in `_DeclaratorBeforeInner`. Its restricted form accepts relative owners such as `U::` and `ns::U::`. Reuse the member component in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt` and the name fragments in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt`. Only the owner's initial `::` is conditional. Use ordinary qualification inside template arguments, in a parenthesized declarator, after another prefix such as `*`, and after a declarator-list comma. The untyped constructor and destructor path uses its own `_DeclaratorAKCtorDtor`.
3. Set the switch explicitly at each `_TypeBeforeDeclarator:type` followed by a declarator or `firstVarPart`. Cover `_Type`, `_TypeWithoutFuncVar`, typed declarations and parameters in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt`, and typed template parameters in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt`. The parameter rule also prevents a second reading of `::a(::b::c::*)` as a function returning `::a` with a parameter split after `::b`.

Document the boundary in `<VlppParser2 repo>/doc/cpp/SyntaxDesign.md`. In `<VlppParser2 repo>/doc/cpp/Cases_Improvement.md`, identify `int ::a::b::c::*` as a valid control because `int` supplies the member type.

### Proposed syntax diff

The two branches are disjoint at the first token of the declarator. With `rooted_declarator` on, the declarator must start with `::`, so only a built-in type, a placeholder, or a type ending in a cv-qualifier can precede it. With the switch off, any base type can precede the other declarator starts. This factoring preserves the existing AST for `decltype(auto)`, whose operand the expression grammar can also parse. The public name and declarator rules admit both starts when called inside parentheses or after a comma.

The diff uses paths relative to `<VlppParser2 repo>/` and can be applied with `git apply -p1`.

```diff
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt"
@@ -1,3 +1,3 @@
-switch allow_GT;
+switch allow_GT, !rooted_declarator;

 //////////////////////////////////////////////////////////////////
@@ -7,6 +7,9 @@
 @public @parser _Type
   ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _DeclaratorWithoutName:declarator as DeclaratorType
-  ::= _DeclaratorKeyword:keywords {_DeclaratorKeyword:keywords} _TypeBeforeDeclarator:type [_DeclaratorWithoutName:declarator] as DeclaratorType
+  ::= _TypeBeforeDeclarator:type !(!rooted_declarator; _DeclaratorWithoutNameByStart:declarator) as DeclaratorType
+  ::= _TypeBeforeRootedDeclarator:type !(rooted_declarator; _DeclaratorWithoutNameByStart:declarator) as DeclaratorType
+  ::= _DeclaratorKeyword:keywords {_DeclaratorKeyword:keywords}
+      (_TypeBeforeDeclarator:type [!(!rooted_declarator; _DeclaratorWithoutNameByStart:declarator)]
+      | _TypeBeforeRootedDeclarator:type !(rooted_declarator; _DeclaratorWithoutNameByStart:declarator)) as DeclaratorType
   ;

diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt"
@@ -93,8 +93,16 @@
   ;

-_SingleLevelQualifiedName
-  ::= _QualifiedNameFragment as QualifiedName {kind = Context}
-  ::= "::" _QualifiedNameFragment as QualifiedName {kind = Root}
+_AutoName
   ::= "auto" as QualifiedName {kind = Auto}
+  ;
+
+@public _PlaceholderType
+  ::= !_AutoName
+  ::= "decltype" "(" _AutoName:expr ")" as QualifiedName {kind = Decltype}
+  ;
+
+_RelativeSingleLevelQualifiedName
+  ::= _QualifiedNameFragment as QualifiedName {kind = Context}
+  ::= !_AutoName
   ::= "decltype" "(" _Expr:expr ")" as QualifiedName {kind = Decltype}
   ;
@@ -105,11 +113,16 @@
   ;

+@public _QualifiedNameByStart
+  ::= ?(rooted_declarator: "::" _QualifiedNameFragment) as QualifiedName {kind = Root}
+  ::= ?(!rooted_declarator: !_RelativeSingleLevelQualifiedName)
+  ::= _QualifiedNameByStart:parent _NextLevelQualifiedName as QualifiedName
+  ;
+
 @public _QualifiedName
-  ::= !_SingleLevelQualifiedName
-  ::= _QualifiedName:parent _NextLevelQualifiedName as QualifiedName
+  ::= !(rooted_declarator; !_QualifiedNameByStart)
+  ::= !(!rooted_declarator; !_QualifiedNameByStart)
   ;

 @public _QualifiedNameAfterTypename
-  ::= _SingleLevelQualifiedName:parent _NextLevelQualifiedName as QualifiedName
-  ::= _QualifiedNameAfterTypename:parent _NextLevelQualifiedName as QualifiedName
+  ::= _QualifiedName:parent _NextLevelQualifiedName as QualifiedName
   ;
\ No newline at end of file
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt"
@@ -20,5 +20,5 @@
   ;

-@public _PrimitiveType
+_BuiltinType
   ::= "signed" [_PrimitiveTypeLiteral]   as PrimitiveType {kind = Signed}
   ::= "unsigned" [_PrimitiveTypeLiteral] as PrimitiveType {kind = Unsigned}
@@ -29,4 +29,8 @@
   ::= "long":literal1 "double":literal2  as PrimitiveType {kind = Neutral}
   ::= _PrimitiveTypeLiteral              as PrimitiveType {kind = Neutral}
+  ;
+
+@public _PrimitiveType
+  ::= !_BuiltinType
   ::= "typename" !_QualifiedNameAfterTypename
   ;
@@ -51,12 +55,31 @@
   ;

+_TypeWithTrailingCV
+  ::= _ShortTypeBeforeDeclarator:type "const" as ConstType
+  ::= _ShortTypeBeforeDeclarator:type "volatile" as VolatileType
+  ::= _TypeWithTrailingCV:type "const" as ConstType
+  ::= _TypeWithTrailingCV:type "volatile" as VolatileType
+  ;
+
 @public _TypeBeforeDeclarator
   ::= !_ShortTypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type "const" as ConstType
-  ::= _TypeBeforeDeclarator:type "volatile" as VolatileType
+  ::= !_TypeWithTrailingCV
   ;

+_ShortTypeBeforeRootedDeclarator
+  ::= !_BuiltinType
+  ::= !_PlaceholderType
+  ::= "const" _ShortTypeBeforeRootedDeclarator:type as ConstType
+  ::= "volatile" _ShortTypeBeforeRootedDeclarator:type as VolatileType
+  ;
+
+@public _TypeBeforeRootedDeclarator
+  ::= !_ShortTypeBeforeRootedDeclarator
+  ::= !_TypeWithTrailingCV
+  ;
+
 @public _TypeWithoutFuncVar
   ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _DeclaratorWithoutNameAndFuncVar:declarator as DeclaratorType
+  ::= _TypeBeforeDeclarator:type !(!rooted_declarator; _DeclaratorWithoutNameAndFuncVarByStart:declarator) as DeclaratorType
+  ::= _TypeBeforeRootedDeclarator:type !(rooted_declarator; _DeclaratorWithoutNameAndFuncVarByStart:declarator) as DeclaratorType
   ;
\ No newline at end of file
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt"
@@ -23,5 +23,5 @@

 _AdvancedTypeMember
-  ::= _QualifiedName:argument "::" as AdvancedType {kind = Member}
+  ::= _QualifiedNameByStart:argument "::" as AdvancedType {kind = Member}
   ;

@@ -74,10 +74,15 @@
   ;

-@public _DeclaratorAKMember
+@public _DeclaratorAKMemberByStart
   ::= _AdvancedTypeMember:advancedTypes as partial Declarator
   ;

+@public _DeclaratorAKMember
+  ::= !(rooted_declarator; _DeclaratorAKMemberByStart) as partial Declarator
+  ::= !(!rooted_declarator; _DeclaratorAKMemberByStart) as partial Declarator
+  ;
+
 @public _DeclaratorAKCtorDtor
-  ::= _AdvancedTypeMember:advancedTypes as partial Declarator
+  ::= _DeclaratorAKMember as partial Declarator
   ;

diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt"
@@ -4,5 +4,6 @@

 _DeclaratorBeforeInner
-  ::= (_DeclaratorAKFirst [_DeclaratorAKMember] | _DeclaratorAKMember) {_DeclaratorAKFollow [_DeclaratorAKMember]} as partial Declarator
+  ::= (?(!rooted_declarator: _DeclaratorAKFirst [_DeclaratorAKMember]) | _DeclaratorAKMemberByStart)
+      {_DeclaratorAKFollow [_DeclaratorAKMember]} as partial Declarator
   ;

@@ -61,26 +62,46 @@
 //////////////////////////////////////////////////////////////////

-@public _DeclaratorWithoutNameAndFuncVar
+@public _DeclaratorWithoutNameAndFuncVarByStart
   ::= _DeclaratorBeforeInner [_DeclaratorInnerWithoutName] as Declarator
-  ::= _DeclaratorInnerWithoutName as Declarator
+  ::= ?(!rooted_declarator: _DeclaratorInnerWithoutName) as Declarator
   ;

-@public _DeclaratorWithoutName
+@public _DeclaratorWithoutNameAndFuncVar
+  ::= !(rooted_declarator; !_DeclaratorWithoutNameAndFuncVarByStart)
+  ::= !(!rooted_declarator; !_DeclaratorWithoutNameAndFuncVarByStart)
+  ;
+
+@public _DeclaratorWithoutNameByStart
   ::= _DeclaratorBeforeInner [_DeclaratorInnerWithoutName] [_DeclaratorAfterInner] as Declarator
-  ::= _DeclaratorInnerWithoutName [_DeclaratorAfterInner] as Declarator
-  ::= _DeclaratorAfterInner as Declarator
+  ::= ?(!rooted_declarator: _DeclaratorInnerWithoutName [_DeclaratorAfterInner]) as Declarator
+  ::= ?(!rooted_declarator: _DeclaratorAfterInner) as Declarator
   ;

-@public _DeclaratorOptionalName
+@public _DeclaratorWithoutName
+  ::= !(rooted_declarator; !_DeclaratorWithoutNameByStart)
+  ::= !(!rooted_declarator; !_DeclaratorWithoutNameByStart)
+  ;
+
+@public _DeclaratorOptionalNameByStart
   ::= _DeclaratorBeforeInner [_DeclaratorInnerOptionalName] [_DeclaratorAfterInner] as Declarator
-  ::= _DeclaratorInnerOptionalName [_DeclaratorAfterInner] as Declarator
-  ::= _DeclaratorAfterInner as Declarator
+  ::= ?(!rooted_declarator: _DeclaratorInnerOptionalName [_DeclaratorAfterInner]) as Declarator
+  ::= ?(!rooted_declarator: _DeclaratorAfterInner) as Declarator
   ;

-@public _DeclaratorRequiredName
+@public _DeclaratorOptionalName
+  ::= !(rooted_declarator; !_DeclaratorOptionalNameByStart)
+  ::= !(!rooted_declarator; !_DeclaratorOptionalNameByStart)
+  ;
+
+@public _DeclaratorRequiredNameByStart
   ::= _DeclaratorBeforeInner _DeclaratorInnerRequiredName [_DeclaratorAfterInner] as Declarator
-  ::= _DeclaratorInnerRequiredName [_DeclaratorAfterInner] as Declarator
+  ::= ?(!rooted_declarator: _DeclaratorInnerRequiredName [_DeclaratorAfterInner]) as Declarator
   ;

+@public _DeclaratorRequiredName
+  ::= !(rooted_declarator; !_DeclaratorRequiredNameByStart)
+  ::= !(!rooted_declarator; !_DeclaratorRequiredNameByStart)
+  ;
+
 @public _DeclaratorUntypedFuncWithoutKeyword
   ::= [_DeclaratorAKCtorDtor] _DeclaratorUntypedFuncId:id _DeclaratorFunctionPart:funcPart as Declarator
diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt"
@@ -47,9 +47,9 @@

 _DeclaratorVariablePartWithoutInit
-  ::= _DeclaratorRequiredName:declarator as DeclaratorVariablePart
+  ::= _DeclaratorRequiredNameByStart:declarator as DeclaratorVariablePart
   ;

 _DeclaratorVariablePartOptionalInitFirst
-  ::= _DeclaratorRequiredName:declarator [_VarInit:init] as DeclaratorVariablePart
+  ::= _DeclaratorRequiredNameByStart:declarator [_VarInit:init] as DeclaratorVariablePart
   ;

@@ -59,5 +59,5 @@

 _DeclaratorVariablePartRequiredInit
-  ::= _DeclaratorRequiredName:declarator _VarInit:init as DeclaratorVariablePart
+  ::= _DeclaratorRequiredNameByStart:declarator _VarInit:init as DeclaratorVariablePart
   ;

@@ -67,13 +67,15 @@

 _FunctionParameterVariablePart
-  ::= _VarValueInit:init as DeclaratorVariablePart
-  ::= _DeclaratorOptionalName:declarator [_VarValueInit:init] as DeclaratorVariablePart
+  ::= ?(!rooted_declarator: _VarValueInit:init) as DeclaratorVariablePart
+  ::= _DeclaratorOptionalNameByStart:declarator [_VarValueInit:init] as DeclaratorVariablePart
   ;

 @public _FunctionParameter
   ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _FunctionParameterVariablePart:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator:type !(!rooted_declarator; _FunctionParameterVariablePart:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeRootedDeclarator:type !(rooted_declarator; _FunctionParameterVariablePart:firstVarPart) as VariablesDeclaration
   ::= _DeclaratorKeyword:keywords {_DeclaratorKeyword:keywords}
-      _TypeBeforeDeclarator:type [_FunctionParameterVariablePart:firstVarPart] as VariablesDeclaration
+      (_TypeBeforeDeclarator:type [!(!rooted_declarator; _FunctionParameterVariablePart:firstVarPart)]
+      | _TypeBeforeRootedDeclarator:type !(rooted_declarator; _FunctionParameterVariablePart:firstVarPart)) as VariablesDeclaration
   ;

@@ -83,19 +85,24 @@

 _CatchParameterVariablePart
-  ::= _DeclaratorOptionalName:declarator as DeclaratorVariablePart
+  ::= _DeclaratorOptionalNameByStart:declarator as DeclaratorVariablePart
   ;

 @public _CatchParameter
   ::= !_TypeBeforeDeclarator
-  ::= {_DeclaratorKeyword:keywords} _TypeBeforeDeclarator:type _CatchParameterVariablePart:firstVarPart as VariablesDeclaration
+  ::= {_DeclaratorKeyword:keywords}
+      (_TypeBeforeDeclarator:type !(!rooted_declarator; _CatchParameterVariablePart:firstVarPart)
+      | _TypeBeforeRootedDeclarator:type !(rooted_declarator; _CatchParameterVariablePart:firstVarPart)) as VariablesDeclaration
   ;

 @public _ExprOrVarCondition
   ::= !_Expr
-  ::= {_DeclaratorKeyword:keywords} _TypeBeforeDeclarator:type _DeclaratorVariablePartRequiredInit:firstVarPart as VariablesDeclaration
+  ::= {_DeclaratorKeyword:keywords}
+      (_TypeBeforeDeclarator:type !(!rooted_declarator; _DeclaratorVariablePartRequiredInit:firstVarPart)
+      | _TypeBeforeRootedDeclarator:type !(rooted_declarator; _DeclaratorVariablePartRequiredInit:firstVarPart)) as VariablesDeclaration
   ;

 @public _ForEachParameter
-  ::= _TypeBeforeDeclarator:type _DeclaratorVariablePartWithoutInit:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator:type !(!rooted_declarator; _DeclaratorVariablePartWithoutInit:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeRootedDeclarator:type !(rooted_declarator; _DeclaratorVariablePartWithoutInit:firstVarPart) as VariablesDeclaration
   ;

@@ -105,9 +112,12 @@

 _MultiTypedefVarDeclVariablePart
-  ::= !_DeclaratorVariablePartWithoutInit ["," _MultiTypedefVarDeclVariablePart:nextVarPart]
+  ::= !_DeclaratorVariablePartWithoutInit
+      ["," (!(!rooted_declarator; _MultiTypedefVarDeclVariablePart:nextVarPart)
+          | !(rooted_declarator; _MultiTypedefVarDeclVariablePart:nextVarPart))]
   ;

 @public _MultiTypedefVarsDeclWithoutKeyword
-  ::= _TypeBeforeDeclarator:type _MultiTypedefVarDeclVariablePart:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator:type !(!rooted_declarator; _MultiTypedefVarDeclVariablePart:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeRootedDeclarator:type !(rooted_declarator; _MultiTypedefVarDeclVariablePart:firstVarPart) as VariablesDeclaration
   ;

@@ -125,5 +135,6 @@

 _MultiVarsDeclWithoutKeyword
-  ::= _TypeBeforeDeclarator:type _MultiVarsDeclVariablePartFirst:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator:type !(!rooted_declarator; _MultiVarsDeclVariablePartFirst:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeRootedDeclarator:type !(rooted_declarator; _MultiVarsDeclVariablePartFirst:firstVarPart) as VariablesDeclaration
   ;

@@ -167,5 +178,6 @@

 _MultiVarsOrTypedFuncDeclWithoutKeyword
-  ::= _TypeBeforeDeclarator:type _MultiVarsOrTypedFuncDeclVariablePart:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator:type !(!rooted_declarator; _MultiVarsOrTypedFuncDeclVariablePart:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeRootedDeclarator:type !(rooted_declarator; _MultiVarsOrTypedFuncDeclVariablePart:firstVarPart) as VariablesDeclaration
   ;

diff --git "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt" "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt"
--- "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt"
+++ "<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt"
@@ -18,11 +18,12 @@

 _TypedGenericParameterVariablePart
-  ::= _TypedGenericParameterInit:init as DeclaratorVariablePart
-  ::= _DeclaratorOptionalName:declarator [_TypedGenericParameterInit:init] as DeclaratorVariablePart
+  ::= ?(!rooted_declarator: _TypedGenericParameterInit:init) as DeclaratorVariablePart
+  ::= _DeclaratorOptionalNameByStart:declarator [_TypedGenericParameterInit:init] as DeclaratorVariablePart
   ;

 _TypedGenericParameter
   ::= !_TypeBeforeDeclarator
-  ::= _TypeBeforeDeclarator:type _TypedGenericParameterVariablePart:firstVarPart as VariablesDeclaration
+  ::= _TypeBeforeDeclarator:type !(!rooted_declarator; _TypedGenericParameterVariablePart:firstVarPart) as VariablesDeclaration
+  ::= _TypeBeforeRootedDeclarator:type !(rooted_declarator; _TypedGenericParameterVariablePart:firstVarPart) as VariablesDeclaration
   ;

```

## VERIFICATION

### Isolated parser

Add a fixture under `<VlppParser2 repo>/Test/Source/MemberPointerScope` with identifiers, `int`, `::`, `*`, parentheses and discarded whitespace. Give it a `Module` entry that parses one complete type-id and records the base, pointer kind and owner. Supply the expected switch rewrite in `<VlppParser2 repo>/Test/Source/MemberPointerScope/Syntax/SyntaxRewritten.txt`. Register the fixture in `<VlppParser2 repo>/Test/UnitTest/ParserTest_ParserGen_Compiler/TestParserGen.cpp` and enable it in `<VlppParser2 repo>/Test/UnitTest/ParserTest_ParserGen_Generated/TestParser_Generated.cpp`, including its generated sources in that project.

Give each accepted example from the table, plus `int ::a::b::c::*` and `T U::*`, a text file in `<VlppParser2 repo>/Test/Source/MemberPointerScope/Input` and a matching hand-written JSON baseline in `<VlppParser2 repo>/Test/Source/MemberPointerScope/Output`. The file-driven runner expects every input to produce an AST. Add explicit rejection tests in the generated test runner for `::a::b::c::*` and `::a::b::*`. The shorter input catches a fix that merely ranks successful parses, since it has just one possible early split.

### Traced BuiltIn-Cpp tests

In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp`, give each of the three table rows a separate trace name and call `Parse_Type`.

- For `::a::b::c*`, assert a `DeclaratorType` with the qualified-name chain rooted at `a`, followed by `b` and `c`. The declarator has exactly one `Pointer` in `advancedTypes`.
- For `::a(::b::c::*)`, assert base `::a` and an `innerDeclarator` whose `advancedTypes` are `Member` with argument `::b::c`, then `Pointer`. The outer `funcPart` is empty. Both accepted ASTs must be free of `ToResolve` nodes.
- For `::a::b::c::*`, set the trace name before calling the parser directly under `TEST_ERROR`. Check that `OnError` reports a recognition failure and writes the failure trace. Use the existing `runParser` helper for the two accepted cases and inspect their AST and instruction logs in `<VlppParser2 repo>/Test/ParserLog/BuiltIn-Cpp`.

### Non-traced BuiltIn-Cpp tests

- Add the two accepted table rows, `::a /*gap*/ ::b::c *`, `::a::b(::c::*)`, `int ::a::b::c::*`, `T U::*`, `T const ::C::*`, `T * ::C::*` and `T C< ::U>::*` to `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Declarators_Anonymous.txt`. Its existing test exercises `Parse_TypeOrExpr`.
- In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp`, check that both `Parse_Type` and `Parse_TypeOrExpr` reject `::a::b::c::*`, `::a /*gap*/ ::b::c::*`, `::a::b::*` and `const T ::C::*`. Also exercise the type-only entry with `T<X> ::C::*`, `typename T::U ::C::*` and `decltype(x) ::C::*`. Collect the recognition error with a scoped non-throwing handler and assert a null AST for each rejection.
- Add `::a::b::c* p;`, `::a (::b::c::*m);`, `::a x, ::b::c::*q;` and `void f(::a (::b::c::*arg));` to a new fixture at `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/QualifiedMemberPointers.txt`. The declaration suite discovers it automatically. In `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp`, check the base and owner for the named member pointer and the declarator after the comma. Add direct `Parse_File` rejection cases for `::a::b::c::*p;` and `void f(::a::b::c::*p);`.

When verifying the implementation, follow the generation and test order in `<VlppParser2 repo>/Project.md`. Review the existing `File_AmbiguousDecl2` through `File_AmbiguousDecl4` traces for the removal of the split typed candidates and preservation of the untyped function parses.

## REVIEW COMMENTS
