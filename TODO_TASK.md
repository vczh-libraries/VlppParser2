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
