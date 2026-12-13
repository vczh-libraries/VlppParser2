# C++ 17 Missing Features

## Feature and Case Index

- Complete Decl-Specifier Ordering and Fundamental Type Sequences
  - Case No.1
  - Case No.2
- Complete Throw-Expression Operand
  - Case No.1
  - Case No.2
  - Case No.3
  - Case No.4
- Mixed Comparisons in a Logical OR Expression
  - Case No.1
- Trailing Commas in Braced Initializer Lists
  - Case No.1
  - Case No.2
- Alias Declarations with Defining Class or Enum Types
  - Case No.1
  - Case No.2
- Complete Classic-For Init-Statements
  - Case No.1
- Ambiguous Classic-For Init-Statements
  - Case No.1
  - Case No.2
  - Case No.3
- Function Bodies with Ambiguous Sizeof Conditions
  - Case No.1
- Declaration Conditions in Classic For Statements
  - Case No.1
- C++17 Selection-Statement Initializers
  - Case No.1
  - Case No.2
  - Case No.3
- Structured Bindings
  - Case No.1
  - Case No.2
- Namespace Aliases
  - Case No.1
- Root-Qualified Using Directives
  - Case No.1
- Standard Asm Declarations
  - Case No.1
- Enum-Struct Declarations
  - Case No.1
- Qualified Enum Definitions
  - Case No.1
  - Case No.2
- Qualified Class Heads and Class Final
  - Case No.1
- Virtual Base Specifiers
  - Case No.1
- Complete Friend Type Forms
  - Case No.1
  - Case No.2
- Function Suffixes After a Trailing Return Type
  - Case No.1
- Function-Try-Blocks
  - Case No.1
  - Case No.2
- Typename Template-Template Parameter Keys
  - Case No.1
- Ambiguity in Variable Template Partial Specializations
  - Case No.1
  - Case No.2
- Nested Template-Ids in Initializer Lists and Calls
  - Case No.1
  - Case No.2
  - Case No.3
- Consecutive Defaulted Non-Type Template Parameters
  - Case No.1
- Local Declarations with Nested Template-Ids
  - Case No.1
- Deduction-Guide AST Classification
  - Case No.1
- Historical Exported Templates
  - Case No.1
- ~~Historical Auto Storage-Class Specifier [WON'T FIX]~~
  - ~~Case No.1~~
- Historical Class Access Declarations
  - Case No.1
- Comma-Less Variadic Parameters
  - Case No.1
  - Case No.2

This file contains phase-7 syntax and AST gaps in `Test/Source/BuiltIn-Cpp` for C++17 and every earlier standard edition. Token formation and preprocessing are intentionally excluded and are covered by [Tokenizer and Preprocessor Gaps](Cases_Tokenizer.md).

Most sections describe spellings the current parser rejects. A few are called out as **AST fidelity gaps**: the token sequence is accepted, but the resulting generic node does not identify the standard construct well enough for a code indexer. Cases containing a complete declaration are intended for the `_File` entry; cases explicitly described as expressions are intended for `_TypeOrExpr` or `_Expr`.

The main missing families are nullable translation-unit/declaration forms, the standard attribute system, complete specifier/declarator forms, several expression and statement productions, namespace and class-head variants, and template declarations that do not use an ordinary template header.

Implementation notes use two categories:

- **Implementation suggestion — Additive:** the construct has no current AST or grammar representation, so it should be added to the named responsibility box.
- **Implementation suggestion — Structural:** the construct overlaps an existing category, so its canonical AST and rule family should be generalized for all consumers instead of patching one use site.

Apply the [C++ Syntax Implementation Philosophy](Philosophy.md) in its stated priority order: accept historical versions where possible, keep shared grammar concepts orthogonal, tolerate bounded invalid supersets, and preserve ambiguity that would require lookup, but do not add unnecessary ambiguity. A section marked **[WON'T FIX]** records a real standard spelling that is deliberately excluded by a higher-priority principle.

## Complete Decl-Specifier Ordering and Fundamental Type Sequences

BuiltIn-Cpp separates declaration keywords from the base type and generally requires non-CV keywords before the type. Standard decl-specifiers can be interleaved, and the fundamental type grammar permits valid combinations and orders not represented by `_PrimitiveType`.

### Case No.1

```C++
long unsigned int a;
short int b;
short unsigned int c;
long long int d;
unsigned long long int e;
int long long signed f;
double long g;
```

### Case No.2

```C++
signed static int object;
unsigned extern long externalObject;
signed inline long function();
int typedef Integer;

struct Owner
{
    signed friend int friendFunction();
};
```

**Implementation suggestion — Structural:** Replace the split between `Types.txt::_PrimitiveType` and position-sensitive keyword parsing in `DeclaratorComponents.txt` with one shared decl-specifier-sequence representation in `Syntax/Ast/Types.txt`. Parse atomic type, storage, function, CV, friend, and typedef specifiers in source order, then normalize fundamental-type combinations and declaration-wide properties once. Expose context views from that sequence—type-only, ordinary declaration, parameter, and class-member—so every consumer shares ordering logic while invalid specifier families can be excluded without cloning the grammar.

## Complete Throw-Expression Operand

`_ThrowExpr` stops at `_BExpr10`, while the standard operand is an optional assignment-expression. Logical-or, conditional, and assignment operands are therefore missing.

### Case No.1

```C++
throw first || second
```

### Case No.2

```C++
throw condition ? first : second
```

### Case No.3

```C++
throw target = source
```

### Case No.4

```C++
throw throw value
```

**Implementation suggestion — Structural:** Make the assignment-expression layer the canonical comma-free endpoint in `Expressions.txt` and let `_ThrowExpr` take that rule recursively, matching the standard grammar. Keep `_BExpr` as the sole comma wrapper so throw, conditional, and assignment operands do not acquire separate precedence implementations.

## Mixed Comparisons in a Logical OR Expression

Two `<` comparisons followed by two `>=` comparisons in the same disjunction can fail during `ResolveAmbiguity/BuildExecutionOrder`. The parser recognizes all four comparisons before the failure.

### Case No.1

```C++
void f(int a, int b, int c, int d)
{
    if (a < b || c < d || a >= b || c >= d) return;
}
```

The parser finishes if you parenthesize `a < b`, remove the last comparison or change both `>=` operators to `>`.

**Implementation suggestion — Structural:** Check the overlapping template and relational interpretations across `||` in [execution ordering](../AmbiguityAndAstExecution.md). Preserve the [shared punctuator tokens](Cases_Tokenizer.md#composite-punctuators) and the comparison reading of the complete condition.

## Trailing Commas in Braced Initializer Lists

The expression and variable brace rules do not permit an optional final comma.

### Case No.1

```C++
int values[] = {1, 2, 3,};

struct Point
{
    int x;
    int y;
};

Point point{1, 2,};
```

### Case No.2

```C++
Point{1, 2,}
```

**Implementation suggestion — Structural:** Factor one braced-initializer-list rule and AST representation shared by `Expressions.txt` brace expressions/calls and `DeclarationVariable.txt::_VarBraceInit`. Put the optional trailing comma on that canonical list so every braced initializer consumer receives identical delimiter behavior.

## Alias Declarations with Defining Class or Enum Types

A standard `defining-type-id` may contain a class or enumeration definition. `_UsingTypeDecl` accepts only `_Type`, which has no defining class/enum branch.

### Case No.1

```C++
using Record = struct
{
    int value;
};
```

### Case No.2

```C++
using Choice = enum
{
    first,
    second,
};
```

**Implementation suggestion — Structural:** Introduce a shared defining-type-id view that combines the ordinary `API.txt::_Type` path with class and enum definitions, and change `UsingTypeDeclaration` in `Syntax/Ast/Decls.txt` to retain that common result. `DeclarationOthers.txt::_UsingTypeDecl` should consume this view instead of adding class/enum alternatives locally.

## Complete Classic-For Init-Statements

Classic `for` accepts an expression or `_MultiVarsDecl`, not every standard simple-declaration. A typedef declaration is a compact regression case.

### Case No.1

```C++
void function()
{
    for (typedef int Integer; ; )
    {
        Integer value = 0;
        break;
    }
}
```

**Implementation suggestion — Structural:** Define one init-statement AST/rule family in `Syntax/Ast/Statements.txt` and `Syntax/Syntax/Statements.txt` that covers empty, expression, and standard simple-declaration forms. Make classic `for`, selection statements, and later range-for extensions reuse it rather than keeping `_ForStatConditionPart` branches tied to `_MultiVarsDecl`.

## Ambiguous Classic-For Init-Statements

In a classic `for` initializer, `T* p = first` can parse as a pointer declaration or as an assignment whose left operand is a product. Likewise, `T& y = x` admits a reference declaration and a bitwise AND reading. The [statement grammar](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt) creates a separate `ForStatLoopCondition` for each reading. AST assembly fails because [that node](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt) cannot hold alternatives.

### Case No.1

```C++
template<class T>
void walk(T* first)
{
    for (T* p = first; p; ++p) break;
}
```

### Case No.2

```C++
template<class T>
void reset(T& x)
{
    for (T& y = x; ; ) break;
}
```

### Case No.3

```C++
template<class T> using Count = int;

template<class T>
void g()
{
    for (Count<T> i = 0; i < 2; ++i) {}
}
```

The declaration uses `Count<T>` as the type of `i`. The expression candidate reads `<` and `>` as comparisons on the left of the assignment.

**Implementation suggestion — Structural:** Let the [shared init-statement rule](#complete-classic-for-init-statements) return the declaration and expression candidates through the ambiguity-enabled [TypeOrExprOrOthers](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt) already used by `varsDecl`. Keep the condition and increment outside this choice.

## Function Bodies with Ambiguous Sizeof Conditions

An `if` without an `else` directly inside a function body can cause AST assembly to wrap the entire block in `StatementToResolve` when the condition starts with `sizeof(T)`. The [function body field](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt) expects a [BlockStat](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt).

### Case No.1

```C++
template<class T>
void f()
{
    if (sizeof(T) > 0) {}
}
```

This also occurs with `if constexpr`. The parser finishes if you parenthesize the condition as `if ((sizeof(T) > 0))`, add `else {}` or place the statement inside a nested block.

**Implementation suggestion — Structural:** Keep the [type and expression readings of the operand](Cases_Improvement.md#type-id-and-expression-ambiguity) local to the condition. Check the interaction between the optional `else` and the ambiguity boundary before changing the function body's AST type.

## Declaration Conditions in Classic For Statements

`_ForStatConditionPart` uses `_Expr` for the condition between its two semicolons. Standard classic `for` also permits a declaration condition, just like `if`, `while`, and `switch`.

### Case No.1

```C++
int next();

void function()
{
    for (; int value = next(); )
    {
        if (value == 0)
            break;
    }
}
```

**Implementation suggestion — Structural:** Change `ForStatLoopCondition.condition` in `Syntax/Ast/Statements.txt` to the shared type-or-expression-or-declaration result and make the classic-for grammar reuse `DeclarationVariable.txt::_ExprOrVarCondition`. Keep the init-statement on the separate shared init-statement path, and preserve type-versus-expression candidates rather than attempting lookup in the grammar.

## C++17 Selection-Statement Initializers

`if` supports only an ordinary multi-variable declaration initializer. Expression and empty init-statements are missing, other simple-declarations are missing, and `switch` has no initializer branch at all.

### Case No.1

```C++
bool prepare();
bool ready();

void function()
{
    if (prepare(); ready())
    {
    }

    if (; ready())
    {
    }
}
```

### Case No.2

```C++
void function()
{
    if (typedef int Integer; true)
    {
        Integer number = 0;
    }
}
```

### Case No.3

```C++
int value();
bool prepare();

void function()
{
    switch (int selected = value(); selected)
    {
    default:
        break;
    }

    switch (prepare(); value())
    {
    default:
        break;
    }
}
```

**Implementation suggestion — Structural:** Add a distinct init-statement field to both `IfElseStat` and `SwitchStat` in `Syntax/Ast/Statements.txt`, backed by the shared init-statement rule rather than the current `IfElseStat.varsDecl` special case. Rebuild `_IfStatConditionPart` and the switch production from `init-statement? + condition`, leaving condition ambiguity in `_ExprOrVarCondition`.

## Structured Bindings

There is no structured-binding declaration. Coverage should include copy and reference forms, all initializer spellings, and range-for declarations. Storage-duration specifiers on structured bindings are a C++20 extension and are covered in [C++20 Missing Features](Cases_20.md).

### Case No.1

```C++
struct Pair
{
    int first;
    int second;
};

Pair pair{};
auto [a, b] = pair;
auto& [c, d] = pair;
auto&& [e, f](Pair{});
```

### Case No.2

```C++
struct Pair
{
    int first;
    int second;
};

void iterate()
{
    Pair pairs[1]{};
    for (auto [x, y] : pairs)
    {
    }
}
```

**Implementation suggestion — Additive:** Add a structured-binding declaration node and binding-item list to `Syntax/Ast/DeclsFuncVar.txt`, with canonical rules in `Syntax/Syntax/DeclarationVariable.txt` for its specifiers, ref-qualifier, identifier list, and initializer. Export the declaration view to `Declarations.txt`, statement conditions, and `_ForEachParameter` so ordinary and range-for bindings share one representation.

## Namespace Aliases

There is no namespace-alias declaration, including a root-qualified target.

### Case No.1

```C++
namespace Original
{
    namespace Nested
    {
    }
}

namespace Alias = ::Original::Nested;
```

**Implementation suggestion — Additive:** Add `NamespaceAliasDeclaration` to `Syntax/Ast/Decls.txt` and a public `_NsAliasDecl` to `Syntax/Syntax/DeclarationOthers.txt`, using the qualified namespace target representation and routing it through `Declarations.txt` with normal semicolon ownership.

## Root-Qualified Using Directives

`_UsingNsDecl` requires its first namespace component to be an identifier and cannot begin with `::`.

### Case No.1

```C++
namespace Services
{
}

using namespace ::Services;
```

**Implementation suggestion — Structural:** Replace `UsingNamespaceDeclaration.names` with a qualified namespace target that records root versus contextual scope and components, shared with namespace aliases. Make `DeclarationOthers.txt::_UsingNsDecl` consume that target rather than maintaining its own identifier-only path loop.

## Standard Asm Declarations

Standard `asm` is both a missing tokenizer keyword and a missing syntax production. This section records the grammar gap assuming the keyword token is available.

### Case No.1

```C++
asm("");

void function()
{
    asm("");
}
```

**Implementation suggestion — Additive:** After the tokenizer supplies the standard `asm` keyword, add `AsmDeclaration` to `Syntax/Ast/Decls.txt` and a public `_AsmDecl` to `Syntax/Syntax/DeclarationOthers.txt`. Route it through `Declarations.txt` so the same declaration node works at namespace and block scope.

## Enum-Struct Declarations

The scoped-enum grammar accepts `enum class` but not the synonymous `enum struct` key.

### Case No.1

```C++
enum struct State
{
    ready,
};

enum struct Forward : unsigned;
```

**Implementation suggestion — Structural:** Factor a shared enum-key partial rule in `DeclarationOthers.txt` and use it from both `_EnumDecl` and `_EnumForwardDecl`. Map both `class` and `struct` scoped keys to the existing `EnumKind.EnumClass` representation so the synonymous spelling cannot drift between definitions and opaque declarations.

## Qualified Enum Definitions

An enum head can use a nested-name-specifier when defining a previously declared member enum. The current grammar accepts only a single optional `ID`.

### Case No.1

```C++
struct Owner
{
    enum State : int;
};

enum Owner::State : int
{
    ready,
};
```

### Case No.2

```C++
template<typename T>
struct GenericOwner
{
    enum class State : int;
};

template<>
enum class GenericOwner<int>::State : int;
```

**Implementation suggestion — Structural:** Replace `EnumDeclaration.name : token` in `Syntax/Ast/DeclsEnum.txt` with a reusable enum-head-name/qualified-name representation, and factor one enum-head rule shared by full and opaque declarations in `DeclarationOthers.txt`. Keep enum key, qualified head, underlying type, and body as independent fields.

## Qualified Class Heads and Class Final

Class definitions accept only an optional unqualified identifier/template argument list and have no class `final` property.

### Case No.1

```C++
struct Outer
{
    struct Inner;
};

struct Outer::Inner final
{
};
```

**Implementation suggestion — Structural:** Introduce a class-head representation in `Syntax/Ast/DeclsClass.txt` containing the class key, qualified name/template-id, and optional `final` token. Make `DeclarationClasses.txt::_ClassDecl` and `_ClassForwardDecl` reuse the applicable head components instead of extending the current `ID` plus separate generic-arguments fields.

## Virtual Base Specifiers

Base specifiers have no `virtual` branch. Both standard orders relative to an access specifier must be accepted.

### Case No.1

```C++
struct Base
{
};

struct First : virtual public Base
{
};

struct Second : public virtual Base
{
};
```

**Implementation suggestion — Structural:** Add virtuality to `ClassInheritance` in `Syntax/Ast/DeclsClass.txt` and replace the duplicated first/second inheritance productions with one base-specifier core plus delimiter wrappers. That core should parse access and `virtual` in either standard order before the shared `_Type` base.

## Complete Friend Type Forms

The friend-type rule takes only `_QualifiedName`. It excludes fundamental types and dependent `typename` forms. A non-class friend type is syntactically valid and is ignored semantically.

### Case No.1

```C++
template<typename T>
struct Owner
{
    friend int;
    friend typename T::Nested;
    friend typename T::template Rebind<int>;
};
```

### Case No.2

```C++
namespace Friends
{
    class Type;

    template<typename>
    class Template;
}

struct Owner
{
    friend class Friends::Type;
    friend class Friends::Template<int>;
};
```

**Implementation suggestion — Structural:** Make `friend` a declaration-wide property of the shared decl-specifier/declaration model instead of both a loose `_DeclaratorKeyword` and a separate narrow type rule. A canonical friend-declaration router should wrap either the common friend-type specifier path or the ordinary function/template declaration core, while preserving flexible specifier order. Reuse `_Type`/elaborated-type and existing declarator rules underneath; accepting `friend` in a few otherwise invalid specifier positions is a bounded superset that is preferable to duplicating every declaration family around the keyword.

## Function Suffixes After a Trailing Return Type

BuiltIn-Cpp stores every `_FunctionKeyword` before `->`. Standard virt-specifiers, pure-specifiers, and deleted/defaulted function bodies follow the complete declarator and therefore follow a trailing return type.

### Case No.1

```C++
struct Interface
{
    virtual auto first() -> int = 0;
    virtual auto second() -> int override;
    auto removed() -> int = delete;
    auto operator=(const Interface&) -> Interface& = default;
};
```

**Implementation suggestion — Structural:** Split `DeclaratorFunctionPart` in `Syntax/Ast/Types.txt` into parameters-and-qualifiers, trailing return type, post-declarator virt-specifiers, and function-body specifier fields. Reorganize `DeclaratorComponents.txt::_DeclaratorFunctionPart` and the declaration-completion rules so `override`/`final`, pure specifiers, and `= delete`/`= default` attach after the complete declarator instead of living in one pre-arrow `_FunctionKeyword` list.

## Function-Try-Blocks

Only ordinary statement `try` blocks exist. Function definitions and constructors cannot place `try` before the function body/constructor initializer.

### Case No.1

```C++
int function() try
{
    return 0;
}
catch (...)
{
    return 1;
}
```

### Case No.2

```C++
struct Object
{
    int value;

    Object() try
        : value(0)
    {
    }
    catch (...)
    {
    }
};
```

**Implementation suggestion — Structural:** Extract the catch-handler AST and syntax from statement-only `_TryStat` into a shared handler-sequence contract, then add ordinary-body and function-try-body variants to the function-definition representation in `Syntax/Ast/DeclsFuncVar.txt`. `DeclarationVariable.txt` should reuse the same constructor-initializer and block rules for both variants rather than copying statement `try` syntax.

## Typename Template-Template Parameter Keys

C++17 permits `typename` as the key after a template-template parameter's inner template header. The current grammar accepts only `class` there.

### Case No.1

```C++
template<template<typename> typename Container>
struct UsesContainer
{
};
```

**Implementation suggestion — Structural:** Factor a shared type-parameter-key rule for `class` and `typename` in `Generic.txt` and reuse it both for ordinary type parameters and after a template-template parameter's inner `_GenericHeader`. The existing `OrdinaryGenericParameter.typenameToken` field can retain either spelling.

## Ambiguity in Variable Template Partial Specializations

The parser recognizes these C++14 declarations but fails while building the execution order for overlapping ambiguities. The initializer in each example is a template-id.

### Case No.1

```C++
template<class> constexpr bool f = true;
template<class T, class U> struct C {};
template<class T, class U> constexpr bool f<C<T, U>> = f<T>;
```

The last line alone reproduces an out-of-range trace index. The same failure occurs with a different template name on the right.

### Case No.2

```C++
template<class> constexpr bool f = true;
template<class T, int N> constexpr bool f<T[N]> = f<T>;
```

The array specialization reports `BuildStepList corrupted with a currentTrace after startIns.` Both examples parse with either `= (f<T>)` or `= true`.

**Implementation suggestion — Structural:** Check how [execution ordering](../AmbiguityAndAstExecution.md) handles a nested ambiguity that extends past the enclosing branch's end. The declaration must keep the specialization arguments and the initializer separate without requiring lookup.

## Nested Template-Ids in Initializer Lists and Calls

These examples pass token recognition and fail in `ResolveAmbiguity/BuildExecutionOrder`. The failures involve nested template arguments inside a constructor initializer, a call or a braced initializer list.

### Case No.1

```C++
template<class> struct A {};
template<class, class> struct B {};

template<class X, class Y>
struct S
{
    S(A<B<X, Y>>, int);
    S() : S{A<B<X, Y>>{}, 0} {}
};
```

Parenthesizing just the first argument as `(A<B<X, Y>>{})` lets the parser finish. The inner comma belongs to the template argument list and the outer comma separates constructor arguments.

### Case No.2

```C++
template<class> struct A {};
template<class> struct B {};
template<class> struct C {};
template<class T> void consume(T);

template<class X>
void send()
{
    consume(A<B<C<X>>>{});
}
```

Here the call has only one argument. Parenthesizing it still fails. Reducing the nesting to `A<B<X>>{}` succeeds.

### Case No.3

```C++
template<class> struct A { static constexpr int value = 1; };
template<class, class> struct B {};

template<class X, class Y>
void f()
{
    int v{A<B<X, Y>>::value};
}
```

The only comma here separates `X` and `Y` inside the qualified name. The enclosing list has a single element.

**Implementation suggestion — Structural:** Check the boundaries of the [nested ambiguity regions](../AmbiguityAndAstExecution.md) around closing angles, braces and argument separators. Preserve complete argument lists when alternative readings assign the same comma to different lists.

## Consecutive Defaulted Non-Type Template Parameters

Two adjacent unnamed non-type parameters with template-id types and default arguments can trigger a stack overflow during ambiguity resolution. The parser recognizes the template header, then repeatedly tries to build the execution order for the same ambiguity.

### Case No.1

```C++
template<class T> using A = int;
template<class T> using B = int;
template<class T, class U = T, A<U> = 0, B<T> = 0> void f();
```

Naming the parameters `A<U> a = 0, B<T> b = 0` or dropping the last parameter allows the declaration to parse. Removing just the default on `U` still reproduces the overflow.

**Implementation suggestion — Structural:** Check that [execution ordering](../AmbiguityAndAstExecution.md) makes progress when it descends into a template parameter's alternatives. Keep each parameter's default argument within that parameter and preserve the comma separating the two.

## Local Declarations with Nested Template-Ids

A local variable whose type contains three nested template-ids and a comma can trigger a duplicate branch key in [CollectNestedAmbiguities](../../Source/TraceManager/TmRa_BuildExecutionOrder.cpp). The failure occurs even without an initializer.

### Case No.1

```C++
template<class> struct A {};
template<class, class> struct B {};
template<class> struct C {};

template<class T, class U>
void f()
{
    A<B<C<T>, U>> h;
}
```

The variable template `template<class T, class U> A<B<C<T>, U>> h;` at namespace scope parses, as does the local declaration `A<B<T, U>> h;`.

**Implementation suggestion — Structural:** Check the nested ambiguities that share a branch trace before indexing them by that trace. Preserve all distinct alternatives for the statement without guessing which names denote templates.

## Deduction-Guide AST Classification

This is an **AST fidelity gap**. A deduction-guide spelling can be accepted as a generic untyped function declaration with a trailing return type, but the AST does not identify a deduction guide. The arrow and matching template-name shape allow a syntax-only postpass to reclassify it.

### Case No.1

```C++
template<typename T>
struct Box
{
    Box(T);
};

template<typename T>
Box(T) -> Box<T>;

Box(const char*) -> Box<const char*>;
```

**Implementation suggestion — Additive:** Add `DeductionGuideDeclaration` in `Syntax/Ast/DeclsFuncVar.txt` and reclassify the already accepted untyped-function-shaped declaration when its function part has the deduction-guide trailing return. Reuse `_DeclaratorUntypedFuncWithoutKeyword`, `_DeclaratorFunctionPart`, and the existing template/name AST unchanged; retain an ambiguity candidate only where the accepted spelling also has another viable untyped declaration interpretation.

## Historical Exported Templates

The indexer must retain the C++98/C++03 `export template` spelling even though it was removed from later standards.

### Case No.1

```C++
export template<typename T>
T identity(T value)
{
    return value;
}
```

**Implementation suggestion — Structural:** Add an export token/property to `TemplateDeclaration` in `Syntax/Ast/Decls.txt` and factor the ordinary template-declaration prefix in `Declarations.txt` so `export` composes only with the `_GenericHeader` form. Keep explicit specialization and explicit instantiation as separate template declaration families.

## Historical Auto Storage-Class Specifier [WON'T FIX]

Before C++11, `auto` could be a storage-class specifier followed by an ordinary type. This remains a real historical spelling, but the philosophy explicitly gives the modern placeholder meaning priority instead of restoring `auto` as a second declaration-specifier role.

### Case No.1

```C++
void function()
{
    auto int value;
}
```

**Decision — [WON'T FIX]:** Keep `auto` exclusively on the modern placeholder-type path and continue rejecting the pre-C++11 storage-class spelling. Recovering this removed role is not worth weakening the higher-priority preference for the new standard around a token whose modern type interpretation is pervasive.

## Historical Class Access Declarations

Pre-C++11 access declarations used a qualified member name without `using`. They were replaced by using-declarations but remain part of the union-of-versions input language.

### Case No.1

```C++
struct Base
{
    void function();
};

struct Derived : Base
{
    Base::function;
};
```

**Implementation suggestion — Additive:** Add `ClassAccessDeclaration` to `Syntax/Ast/DeclsClass.txt` and a `_ClassAccessDecl` rule to `Syntax/Syntax/DeclarationClasses.txt` using the shared qualified-name representation. Route it through the ordinary declaration router; accepting this otherwise invalid form outside class scope is a bounded superset that avoids a class-only routing exception and cannot alter valid compiler-verified input.

## Comma-Less Variadic Parameters

The standard retains the deprecated `parameter-declaration-list ...` alternative in addition to the comma form. The current parser rejects a named final parameter followed immediately by the ellipsis. An unnamed non-placeholder spelling can be accepted with a pack-shaped AST, which is an AST fidelity issue for a union-of-versions indexer.

### Case No.1

```C++
void log(const char* format...);
```

### Case No.2

```C++
void function(int...);
```

**Implementation suggestion — Structural:** Give the parameter-clause AST in `Syntax/Ast/Types.txt` an explicit C-style variadic-tail representation, including whether a comma token was present, and generalize `DeclaratorComponents.txt::_DeclaratorFunctionParameters` to accept both spellings. Keep the unnamed `int...` parse ambiguous with an abstract parameter-pack declarator instead of collapsing the two structures.

## Standards References

- [N4659 — C++17 working draft](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2017/n4659.pdf)
- [P0636R1 — changes between C++14 and C++17](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2017/p0636r1.html)
