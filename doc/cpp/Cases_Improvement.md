# BuiltIn-Cpp De-ambiguation Improvements

## Feature and Case Index

- Qualified-Name Normalization
  - Case No.1 — Whitespace Around Scope Operators
  - Case No.2 — Complete Member-Pointer Qualifiers
  - Case No.3 — Elaborated and Dependent Disambiguators
- Standard Declaration Ambiguity
  - Case No.1 — Function Declarations
  - Case No.2 — Object Declarations
  - Case No.3 — Lookup-Dependent Trailing Return Type
  - Case No.4 — Parenthesized Parameter Types
- Statement Ambiguity
  - Case No.1 — Declaration Statements Forced by a Built-In Type
  - Case No.2 — Expression Statements
  - Case No.3 — Trailing Return Type Requiring Lookup
- Conditions Forced to Declarations
  - Case No.1
- Type-Id and Expression Ambiguity
  - Case No.1 — Template Arguments
  - Case No.2 — `sizeof` Operands
  - Case No.3 — Cast or Parenthesized Expression
  - Case No.4 — Structurally Shared Qualified Names
- Lookup-Dependent Ambiguities That Must Remain
  - Case No.1 — Declaration or Expression
  - Case No.2 — Template-Id or Relational Operators
  - Case No.3 — Call, Binary Expression, or Function Type
- AST Reclassification Without Lookup
  - Case No.1 — Deduction Guide
  - Case No.2 — Using-Enum Declaration
  - Case No.3 — Shared Template Parameter Syntax [Lookup required]
  - ~~Case No.4 — Comma-Less Ellipsis Classification [WON'T FIX]~~
- Language-Version Preference
  - Case No.1 — Multidimensional Subscript or Comma Expression
- Deliberate Practical Over-Acceptance
  - Case No.1 — Split Shift Punctuators
  - Case No.2 — Split Operator Names
  - ~~Case No.3 — Longest New-Type-Id Boundary [WON'T FIX]~~
  - Case No.4 — Declarator Keywords as Orthogonal Components
- C++26 Reflection Boundary

This document describes improvements around the C++ syntax and AST produced by [`Test/Source/BuiltIn-Cpp`](../../Test/Source/BuiltIn-Cpp). It does not propose changes to the parser generator. The examples are proposals for a future pass. [Ambiguity in BuiltIn-Cpp](Ambiguity.md) describes the current parser output, including the cases where there is only one spelling tree.

This audit applies the priorities in [C++ Syntax Implementation Philosophy](Philosophy.md). Some names are deliberately undeclared. BuiltIn-Cpp preserves ambiguity instead of performing symbol resolution, so a case does not need to be a complete compiler test. The input reaching the indexer is assumed to have already been accepted by a compiler.

Implementation notes use two categories:

- **Additive** means the required normalization, classification, or AST identity is absent and can be added at its owning post-parse layer without reorganizing the grammar.
- **Structural** means the shared AST or grammar contract must change. The recommendation generalizes the owning rule family so every context benefits instead of patching one spelling.

Both categories may use bounded practical over-acceptance: accept a small, documented invalid superset when that choice substantially improves orthogonality and cannot misinterpret compiler-verified valid input.

## Expected Outcomes

| Outcome | Required behavior |
| --- | --- |
| **One interpretation** | A syntax-only postpass can retain one AST candidate without name lookup. |
| **Reclassify** | The current grammar accepts the tokens through an older or more general node; a postpass gives the construct its standard identity. |
| **Preserve ambiguity** | The choice requires name, type, template, or pack information. Keep an ambiguity node or an equivalently lossless representation. |
| **Practical over-acceptance** | The spelling is not a well-formed standard program, but accepting one useful interpretation cannot misread any valid compiler-verified input. |

## Recommended Pass Order

1. Normalize token chains whose shape is independent of lookup, especially qualified names and deliberately split punctuators.
2. Apply the standard's syntax-only declaration and type-id ambiguity rules.
3. Reclassify generic nodes whose token shape identifies a newer standard construct.
4. Preserve every choice that still depends on lookup or pack binding; for identical cross-version spellings, prefer the new-standard representation.
5. Retain unresolved candidates and unclassified roles on shared nodes. A later consumer may have the missing facts.

This order prevents an early semantic guess from destroying a valid parse candidate.

## Qualified-Name Normalization

Whitespace and comments do not break a `::` chain. Qualified-name assembly should operate on tokens and source ranges rather than textual adjacency.

### Case No.1 — Whitespace Around Scope Operators

**Expected:** One interpretation. Each statement contains one qualified name.

```C++
A ::B;
qname_fixture::A ::B;
qname_fixture::A:: B;
qname_fixture /* comment */ :: A /* comment */ :: B;
::qname_fixture::A::B;
```

The first line is the exact `A ::B` regression shape. Treating whitespace as a name boundary would incorrectly split every form in this case.

The current chain already has this structure. The [base-type boundary](SyntaxDesign.md#why-base-types-and-declarators-are-separate) also prevents an initial `::` from starting a second global name immediately after a name-ending base. Preserve the individual occurrence's range when normalizing.

### Case No.2 — Complete Member-Pointer Qualifiers

The following declarations each have one syntax tree.

```C++
int ::qname_fixture::A::b::c::* canonical_member_pointer;
int ::a::b::c::* global_member_pointer;
```

The second declaration is a positive control. After `int`, `_AdvancedTypeMember` consumes the complete name `::a::b::c` and its final `::`. The next component records `*`. Later processing determines what the names denote.

As a complete type-id, `::a::b::c::*` must fail. Stopping after `a` or `b` would start the first declarator with a global qualifier immediately after a name. Consuming the entire base leaves `::*` without a name. Whitespace and comments have no effect. The [declarator rules](SyntaxDesign.md#why-base-types-and-declarators-are-separate) still accept `::a::b::c*` and `::a(::b::c::*)` with distinct nesting.

### Case No.3 — Elaborated and Dependent Disambiguators

**Expected:** One interpretation. The keywords already state how the following qualified name is used.

```C++
class qname_fixture::A::b::c* elaborated_type_pointer;

template<typename T>
void explicit_disambiguators(T& object)
{
    typename T::value_type* value;
    typename T::template rebind<int>* rebound;
    object.template call<int>();
}
```

Here `typename` introduces a type. `template` marks the following name as a template. The current `QualifiedName.templateKeyword` retains the latter token. `_TypenameType` returns the name directly, so recovering the former can require the source. A `using` target has a separate `typenameKeyword`.

**Implementation suggestion — Additive:** Keep the current shared identifier and `_QualifiedName` component chain. `_ElaboratedClassName`, `_QualifiedNameAfterTypename`, and the `template` qualified-name fragment already apply the three syntactic restrictions without symbol lookup. Add regression coverage and, only if the index needs the written disambiguator, retain its token or source range on the existing name/type node. Do not add context-specific copies or wrappers around qualified-name recursion.

## Standard Declaration Ambiguity

C++ contains declaration/expression ambiguities with rules defined in `[dcl.ambig.res]`. These rules should be applied by a focused AST pass rather than scattered through grammar productions.

### Case No.1 — Function Declarations

**Expected:** One interpretation: both are function declarations.

```C++
S v(int(a));
S w(int());
```

**Implementation suggestion — Additive:** Add a declarator-ambiguity pass over `VariablesDeclaration` candidates. Normalize each `Declarator` into a binding tree and apply `[dcl.ambig.res]` to select the function-declaration candidate when a parameter-shaped reading is available. Keep this policy in one pass shared by namespace, class, and block declarations.

### Case No.2 — Object Declarations

**Expected:** One interpretation: each declaration introduces an object.

```C++
S x((int(a)));
S y((int)a);
S z = int(a);
S object_case(B()->C);
```

The extra parentheses or initializer form prevent the first three from being function declarations. The potential parameter declaration in the last line has a trailing return type but does not begin with `auto`, so it remains an object initializer independently of lookup.

**Implementation suggestion — Additive:** Extend the same declarator-ambiguity pass with syntax-only object predicates: extra grouping, explicit initializer form, and a trailing-return-shaped expression without leading `auto`. The pass should select among already built candidates; it should not add special alternatives to `_MultiVarsOrFuncDecl` for each example.

### Case No.3 — Lookup-Dependent Trailing Return Type

**Expected:** Preserve ambiguity because deciding whether `C` is a type requires lookup, which BuiltIn-Cpp does not perform.

```C++
S function_case(auto()->C);
```

Leading `auto` enables the function-declaration candidate, but it does not establish that `C` is a type.

**Implementation suggestion — Additive:** Let the declarator-ambiguity pass tag this node with a focused unresolved reason such as `TrailingReturnTypeNeedsLookup` and retain both candidates as the final index representation. This is post-parse metadata, not a grammar or symbol-resolution decision.

### Case No.4 — Parenthesized Parameter Types

```C++
namespace nested_parameter_fixture
{
    class C
    {
    };

    void nested_type_parameter(int(C));
    void nested_type_parameter_control(int(*fp)(C));
    void nested_array_parameter(int *(C[10]));
}
```

The expected outcomes are:

- `nested_type_parameter` preserves ambiguity because the standard's pointer-to-function interpretation depends on lookup establishing that `C` is a type. BuiltIn-Cpp does not perform that lookup.
- `nested_type_parameter_control` has one syntactic interpretation and explicitly spells the selected function-pointer declarator.
- `nested_array_parameter` preserves ambiguity because treating and adjusting `C[10]` as a function parameter depends on `C` being a type.

**Implementation suggestion — Additive:** Add a canonical declarator binding-tree view that represents prefix operators, nested declarators, and function/array suffixes in binding order. Build it from the existing `Declarator` AST once, then run parameter adjustment and `[dcl.ambig.res]` against that view. This avoids teaching individual declaration rules how to reinterpret `int(C)`, `int(*fp)(C)`, and `int *(C[10])` separately without reorganizing the parsed AST.

## Statement Ambiguity

Statement-level declaration preference is not a blanket rule. Built-in type tokens and the trailing-return-type exception make several choices syntax-only, while other choices still require lookup.

### Case No.1 — Declaration Statements Forced by a Built-In Type

**Expected:** One interpretation for every line.

```C++
int(a);
int(*b)();
int(c) = 7;
int(d), e, f = 3;
int(g)(h, 2);
int(indexed)[5];
```

**Implementation suggestion — Additive:** Add a statement-ambiguity pass that recognizes declarations whose base begins with `_PrimitiveType` and selects the declaration candidate before any lookup. Reuse the same normalized declarator binding tree as declaration ambiguity; do not encode built-in-type preferences in each statement production.

### Case No.2 — Expression Statements

**Expected:** One interpretation for every line.

```C++
int(expression1)->member = 7;
int(expression2)++;
int(expression3, 5) << value;
S(s)()->M;
```

The final line is an expression even if `M` denotes a type, because its outermost declarator candidate does not begin with `auto`.

**Implementation suggestion — Additive:** Add the complementary syntax-only filters to the statement-ambiguity pass: member access, postfix operators, comma-expression arguments, and a trailing-return-shaped suffix without leading `auto` eliminate the declaration candidate. Keep the original source/candidate record for diagnostics, but return the one surviving expression statement.

### Case No.3 — Trailing Return Type Requiring Lookup

**Expected:** Preserve ambiguity because determining whether `M` is a type requires lookup, which BuiltIn-Cpp does not perform.

```C++
auto(s)()->M;
```

**Implementation suggestion — Additive:** Preserve this `StatementToResolve` in the final index and attach the same trailing-return lookup reason used for declarations. BuiltIn-Cpp does not collapse it by deciding whether `M` is a type; the statement grammar already owns the correct declaration/expression union.

## Conditions Forced to Declarations

The built-in type makes these condition-declarations syntax-only choices.

### Case No.1

**Expected:** One interpretation for both conditions.

```C++
if (int(if_value) = 0)
{
}

while (int(while_value) = 0)
{
}
```

**Implementation suggestion — Additive:** Reuse one condition-resolution pass for `if`, `while`, `switch`, and any future condition consumer. When the declaration candidate begins with a primitive type and contains the required initializer, retain it and discard the expression candidate. `_ExprOrVarCondition` should remain the single grammar entry for all condition forms.

## Type-Id and Expression Ambiguity

The syntax-only rules distinguish some type-id shapes from expressions. Other spellings share the same qualified-name structure and do not benefit from duplicate AST trees.

### Case No.1 — Template Arguments

**Expected:** The first argument is a type-id and the second is an expression.

```C++
X<int()> type_id_template_argument;
X<int(1)> expression_template_argument;
```

**Implementation suggestion — Additive:** Add a type-or-expression classifier that consumes the normalized declarator binding tree. In a template argument, prefer the viable type-id for `int()`. In `int(1)` the literal cannot declare a parameter. Run it uniformly on `_GenericArgument` rather than adding template-specific type productions.

### Case No.2 — `sizeof` Operands

```C++
sizeof(int());
sizeof(int(unsigned(a)));
sizeof(int(a));
```

[TestTypeExpr.cpp](../../Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp) requires both `CallExpr` and `DeclaratorType` inside `SizeofExpr.argument` for `int()` and `int(a)`. The name `a` could itself denote a type.

Keep the standard baseline explicit. [CWG 2228](https://cplusplus.github.io/CWG/issues/2228.html) changed the wording after N5046. Under the [revised rule](https://eel.is/c++draft/dcl.ambig.res), `sizeof` takes an expression or a `nofun-type-id`. The function-type readings of these three examples are excluded there. Template arguments still permit function types. The current BuiltIn-Cpp grammar uses the broader union in both positions.

### Case No.3 — Cast or Parenthesized Expression

```C++
(int()) + 1;
(int(unsigned(a))) + 1;
(int(a)) + 1;
```

Under the [revised cast rule](https://eel.is/c++draft/expr.cast), a direct function type is excluded from the C-style cast target. These examples have a grouped expression plus `1`. The spelling `(T)+1` still needs lookup of `T`.

**Implementation suggestion — Additive:** Apply the shared type-or-expression classifier before deciding whether the parenthesized prefix is a cast. Once the inner candidate is classified, retain the cast or ordinary parenthesized-expression branch. Keep this in the post-parse pass so `_AllPrefixUnaryExpr` and `_PrimitiveExpr` remain orthogonal consumers of `_Type` and `_Expr`.

### Case No.4 — Structurally Shared Qualified Names

**Expected:** Retain one lossless spelling tree and defer its semantic category; an ambiguity node containing duplicate qualified-name structures adds no information.

```C++
sizeof(T);
typeid(T);
X<T> value;
```

The [shared name path](SyntaxDesign.md#lookup-dependent-choices) already produces this representation. Carry the enclosing context into classification. A tree walk restricted to ambiguity wrappers would skip all three cases.

## Lookup-Dependent Ambiguities That Must Remain

These are the core cases where a symbol-blind parser should intentionally produce ambiguity. A postpass must not imitate compiler lookup by guessing that an identifier is a type or template.

### Case No.1 — Declaration or Expression

**Expected:** Preserve ambiguity.

```C++
A<B>C;
T * pointer_or_product;
T(value);
T(value) = other;
T(indexed)[5];
(T)(value);
```

`A<B>C;` can be a declaration or a relational-expression statement. The lines beginning with `T` also need its role. The final `(T)(value);` has two expression readings, call and cast. It is not a declaration beginning with a type specifier.

**Implementation suggestion — Additive:** Add an ambiguity-audit pass that records the unavailable lookup facts required by each candidate—type-name, template-name, or value-name—without selecting one. Only combine equivalent choices for the same span and field. Keep an inner choice attached to the candidate in which it occurs, especially when the comma or a closing angle has different owners.

### Case No.2 — Template-Id or Relational Operators

**Expected:** Preserve ambiguity.

```C++
A<B>::C;
Name<a < b>;
```

**Implementation suggestion — Additive:** Preserve a shared token/name prefix and annotate the alternatives with `TemplateNameNeedsLookup` versus relational-expression requirements. Do not give template syntax priority over operators in `_QualifiedName` or `_BExpr5`; lookup is the only valid selector.

### Case No.3 — Call, Binary Expression, or Function Type

Use `Parse_TypeOrExpr` on this input, without a statement terminator.

```C++
A<B>(C)
```

The [three-way fixture](../../Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Ambiguous_CBF.txt) admits a call, a comparison and a function type. In a block, `A<B>(C);` instead admits a declaration of `C` alongside the call and comparison. The [statement entry](Ambiguity.md#statement) changes the possible candidates.

**Implementation suggestion — Additive**

Keep the local alternatives for each entry. The audit pass should verify their source ranges and record what must be known about `A`, `B` and `C` to distinguish the candidates.

## AST Reclassification Without Lookup

The first two cases can be identified by their written form. The last two show the limit of syntax-only reclassification.

### Case No.1 — Deduction Guide

**Expected:** Reclassify the generic function-declaration node as a deduction guide.

```C++
template<typename T>
struct GuideBox
{
    GuideBox(T);
};

template<typename T>
GuideBox(T) -> GuideBox<T>;
```

The arrow and matching template-name shape identify the construct.

**Implementation suggestion — Additive:** Add a `DeductionGuideDeclaration` AST class in `Ast/DeclsFuncVar.txt` and a post-parse reclassifier that recognizes the untyped function-shaped declaration plus trailing return type. Reuse the existing generic header, declarator function part, and qualified-name nodes; do not add a parallel guide-specific declarator grammar.

### Case No.2 — Using-Enum Declaration

**Expected:** Reclassify the current using-value node as a using-enum declaration.

```C++
enum class Color
{
    red,
    green,
};

using enum Color;
```

The explicit `enum` token makes lookup unnecessary.

**Implementation suggestion — Additive:** Add `UsingEnumDeclaration` beside the other using declarations in `Ast/Decls.txt`, then reclassify currently accepted forms when the target's `NameIdentifier.kind` is `Enum`; the AST already retains the discriminator, so no raw-token reconstruction is needed. Keep `_QualifiedName` as the one target-name rule. This postpass does not cover the currently rejected root-qualified spelling `using enum ::Color;`, whose structural grammar extension remains in [C++20 Missing Features](Cases_20.md).

### Case No.3 — Shared Template Parameter Syntax [Lookup required]

```C++
namespace types {
    using C = int;
    template<C T> struct X {};
}
namespace constraints {
    template<class> concept C = true;
    template<C T> struct X {};
}
```

[`_TypedGenericParameter`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt) produces one `VariablesDeclaration` in each header. `T` is a constant parameter in the first and a constrained type parameter in the second. A consumer with lookup can classify [the same shared shape](Ambiguity.md#template-parameters-and-arguments) without duplicating the grammar. A default may independently contain `TypeOrExprToResolve`.

### Case No.4 — Comma-Less Ellipsis Classification [WON'T FIX]

```C++
template<typename T>
void dependent_pack_or_varargs(T...);

template<typename... Types>
void known_pack_parameter(Types...);

void known_varargs_parameter(int...);
void placeholder_pack_parameter(auto...);
```

A binder-aware postpass could classify these by resolving the surrounding parameter declarations:

- `T` is declared as a non-pack, so the first ellipsis is the deprecated C-style varargs suffix.
- `Types` is a declared type pack, so the second declaration has a function parameter pack.
- A built-in type cannot be a pack pattern, so `int...` is varargs.
- A placeholder followed by an ellipsis declares a parameter pack.

**Reason for not fixing in the grammar**

BuiltIn-Cpp does no name lookup. Preserve the ellipsis and its source range in the shared declarator. The planned [C++ AST pass](Ambiguity.md#packs-and-ellipsis) can use the parameter declarations to classify it.

## Language-Version Preference

### Case No.1 — Multidimensional Subscript or Comma Expression

**Expected:** One lossless, new-standard-preferred index representation: an ordered subscript argument list retaining the original source range.

```C++
matrix[row, column];
```

In C++23 this is a two-argument subscript. An earlier edition treats it as a single comma-expression index, but producing both AST candidates would add language-version ambiguity without helping the symbol-blind index.

**Implementation suggestion — Structural:** Change `IndexExpr` in `Ast/Expressions.txt` from one `index` field to an ordered argument list and retain the complete source range. Update the single `_PostfixUnaryExpr` index rule to parse comma-separated `_Expr_Argument` values. Prefer this C++23 shape for every edition; the same node still indexes every operand in compiler-verified historical source, and no version-aware grammar or postpass is required.

## Deliberate Practical Over-Acceptance

The indexer only receives compiler-verified source, so accepting an additional invalid spelling is harmless when it cannot change the interpretation of valid code.

### Case No.1 — Split Shift Punctuators

The grammar accepts adjacent and separated shift tokens. A shift assignment keeps the second angle and equals sign together.

```C++
left >> right;
left > > right;
left << right;
left < < right;
left >>= right;
left > >= right;
left <<= right;
left < <= right;
```

Each pair produces the same operator. The [comparison tokens](SyntaxDesign.md#comparison-and-shift-tokens) preserve the distinction between `>=` and a closing template angle followed by `=`. A spelling such as `left > = right` no longer forms a comparison.

**Implementation suggestion — Additive:** If spelling fidelity becomes necessary, retain the original operator token slice at AST assembly.

### Case No.2 — Split Operator Names

**Expected:** Apply the same normalization to operator-function identifiers.

```C++
struct PracticalOperatorNames
{
    PracticalOperatorNames operator > >(int);
    PracticalOperatorNames operator < <(int);
};
```

`_OperatorName` maps the separate `>` `>` and `<` `<` tokens to `Operators::RightShift` and `Operators::LeftShift`. The lexer leaves the tokens separate so the same closing angle brackets can end nested template arguments.

### Case No.3 — Longest New-Type-Id Boundary [WON'T FIX]

```C++
new int * i;
```

The standard consumes `*` as the pointer new-declarator and then rejects the stray `i`; it does not parse `(new int) * i`. Accepting the multiplication-shaped overparse is tolerable under the practical policy because the complete standard input is already invalid.

**Reason for not fixing:** The example is invalid and the accepted multiplication-shaped interpretation cannot misread compiler-verified input. [Allocation syntax](SyntaxDesign.md#allocation-and-deletion) already reuses the shared type and declarator components. That view must not gain extra machinery solely to reject this invalid boundary. Bounded over-acceptance is the intended outcome.

### Case No.4 — Declarator Keywords as Orthogonal Components

**Expected:** Accept both the valid declaration and the deliberately over-accepted alias type.

```C++
int static * method();
using X = int static *;
```

The second declaration is not standard C++, but it is harmless for compiler-verified input and follows from sharing the same declarator combinators everywhere a type is needed.

**Implementation suggestion — Additive:** Preserve `_DeclaratorKeyword` as a shared declarator component before and after the base type, as the current `_Type` and declarator configurations already do. Add regression coverage rather than distributing keyword-order matrices across declarations, type aliases, parameters, and nested declarators. A real compiler remains responsible for rejecting invalid placements.

## C++26 Reflection Boundary

Reflection has its own syntax-only longest-operand rule. Its valid boundary pairs and the deliberately excluded invalid form are documented in [C++26 Missing Features](Cases_26.md) under **Longest Reflect-Expression Boundary**.

**Implementation suggestion — Structural:** Put the longest-operand policy in the shared reflection-expression rule proposed by the C++26 gap document, with an explicit operand category and source boundary. The post-parse normalizer may discard shorter candidates only according to that syntax rule; it should not add reflection-specific exceptions to general prefix-expression ambiguity handling.
