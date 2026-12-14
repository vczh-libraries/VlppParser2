# C++ 20 Missing Features

## Feature and Case Index

- Modules and Export Declarations
  - Case No.1
  - Case No.2
  - Case No.3
  - Case No.4
  - Case No.5
  - Case No.6
  - Case No.7
  - Case No.8
  - Case No.9
- Lambda Constraints [Implemented]
  - Case No.1
  - Case No.2
- Coroutines
  - Case No.1
  - Case No.2
  - Case No.3
  - Case No.4
  - Case No.5
  - Case No.6
  - Case No.7
- Array-Bound Deduction in New Expressions [Implemented]
  - Case No.1
- Range-For Init-Statements
  - Case No.1
  - Case No.2
  - Case No.3
- Constinit Declarations
  - Case No.1
- Nested Inline Namespace Components [Implemented]
  - Case No.1
- C++20 Standard Attribute Uses [Implemented]
  - Case No.1
  - Case No.2
  - Case No.3
- Using-Enum AST Classification
  - Case No.1
  - Case No.2

This file contains phase-7 syntax and AST gaps introduced by C++20. It assumes the input has already passed through a C++ scanner and preprocessor; missing keyword tokens, header-name recognition, and preprocessing are recorded in [Tokenizer and Preprocessor Gaps](Cases_Tokenizer.md).

Modules, coroutines, `constinit`, range-for initializers and parts of `using enum` remain open. [Concepts and requires-expressions](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/Concepts.txt) cover constrained placeholders, abbreviated parameters and all four requirement kinds. Entries marked **[Implemented]** serve as controls. An **AST fidelity gap** means the tokens parse but the tree still needs classification.

Implementation categories used below:

- **Implementation suggestion — Additive:** introduce a wholly absent syntax family in the AST and syntax box that owns that family, then connect it to the existing public routers.
- **Implementation suggestion — Structural:** generalize an existing shared representation and route all affected consumers through the redesigned rule instead of adding a context-specific production.

Apply the [C++ Syntax Implementation Philosophy](Philosophy.md) in its stated priority order: keep shared grammar concepts orthogonal, tolerate bounded invalid supersets, and preserve ambiguity that would require lookup, while preferring the modern standard spelling and avoiding unnecessary ambiguity.

## Modules and Export Declarations

There are no module-unit, module declaration, import, partition, fragment, or C++20 export productions. Each case is a separate valid translation unit because the standard places ordering constraints on module declarations; the indexer grammar does not need to enforce those constraints. Header-unit cases additionally require context-sensitive tokenizer support.

### Case No.1

```C++
export module Primary;
export int function();
```

### Case No.2

```C++
module Implementation;
```

### Case No.3

```C++
export module Library.Core:Interface;
```

### Case No.4

```C++
module Library.Core:Implementation;
```

### Case No.5

```C++
module;
export module Library;
```

### Case No.6

```C++
export module Library;
module :private;
int implementationDetail();
```

### Case No.7

```C++
export module Consumer;
import Dependency.Core;
import :Partition;
export import PublicDependency;
```

### Case No.8

```C++
export module HeaderConsumer;
import <standard_header>;
import "local_header.hpp";
```

### Case No.9

```C++
export module Grouped;
export
{
    int first();
    int second();
}
```

**Implementation suggestion — Additive:** Create dedicated `Syntax/Ast/DeclsModule.txt` and `Syntax/Syntax/DeclarationModules.txt` boxes for module declarations, imports, exports, partitions, and fragments. Route all declaration-shaped forms through `Syntax/Syntax/Declarations.txt` and retain them in the ordinary source-ordered `File.decls` sequence. Do not encode module-unit ordering or uniqueness in `Syntax/Syntax/API.txt::_File`; accepting misplaced module declarations is a bounded invalid superset that keeps the declaration router orthogonal, while an optional downstream validator can enforce ordering without changing the parser.

## Lambda Constraints

**Implemented.** `_LambdaExpr` composes `_GenericHeader` with `_DeclaratorFunctionPartOptionalParameters`. Each has its own `constraint` field. The [shared parameter](Ambiguity.md#template-parameters-and-arguments) in `<Any T>` needs lookup to establish that `Any` is a concept.

### Case No.1

```C++
template<typename T>
concept Any = true;

auto lambda =
    []<Any T> requires Any<T>
    (T value) requires Any<decltype(value)>
    {
        return value;
    };
```

### Case No.2

The requires-clause after an explicit template parameter list does not require a lambda parameter list, even before C++23's general relaxation for omitted lambda parentheses.

```C++
template<typename T>
concept Any = true;

auto noFunctionParameters = []<typename T> requires Any<T>
{
};
```

In Case No.1 the parameter list separates the two constraints. In Case No.2 the grammar also accepts the lone clause as a parameterless function tail. Both `LambdaExpr` candidates survive inside [`TypeOrExprToResolve`](Ambiguity.md#typeorexpr). The template-head reading is available even without `()`.

## Coroutines

There are no await-expression, yield-expression, coroutine-return-statement, or `operator co_await` productions. The operand categories and braced alternatives should remain distinct in the AST.

### Case No.1

```C++
co_await task
```

### Case No.2

```C++
co_yield value
```

### Case No.3

```C++
co_yield {first, second}
```

### Case No.4

```C++
co_return;
```

### Case No.5

```C++
co_return value;
```

### Case No.6

```C++
co_return {first, second};
```

### Case No.7

```C++
struct Awaitable
{
    int operator co_await();
};
```

**Implementation suggestion — Additive:** Add await/yield nodes in `Syntax/Ast/Expressions.txt`, a coroutine-return node in `Syntax/Ast/Statements.txt`, and `CoAwait` in `Syntax/Ast/QualifiedName.txt::Operators`. Own their grammar respectively in `Syntax/Syntax/Expressions.txt` at the unary/assignment-expression families, `Statements.txt` at the jump-statement family, and `QualifiedName.txt::_OperatorName`.

## Array-Bound Deduction in New Expressions

**Implemented.** [`_NewDeclarator`](SyntaxDesign.md#allocation-and-deletion) reuses `_DeclaratorArrayPart`. Empty brackets produce an array part with a null `argument`.

### Case No.1

```C++
new Type[]{first, second, third}
```

The parser keeps the omitted bound and the initializer. Deduction of the element count belongs to a later phase.

## Range-For Init-Statements

C++20 range-for statements can begin with the same init-statement family used by selection statements. The current range-for branch begins directly with its range declaration.

### Case No.1

```C++
void process();

void function()
{
    int values[2]{};

    for (process(); int value : values)
    {
    }
}
```

### Case No.2

```C++
void function()
{
    int values[2]{};

    for (; int value : values)
    {
    }
}
```

### Case No.3

```C++
void function()
{
    int values[2]{};

    for (int count = 0; int value : values)
    {
        ++count;
    }
}
```

**Implementation suggestion — Structural:** Add a canonical `InitStatement` AST/rule family to `Syntax/Ast/Statements.txt` and `Syntax/Syntax/Statements.txt`, covering expression, simple-declaration, and later alias-declaration forms. Make `_IfStatConditionPart`, classic `_ForLoopCondition`, range-for, and `switch` consume that one family, and add an init field to the selection/iteration AST rather than another range-for-only declaration slot.

## Constinit Declarations

`constinit` still lexes as `ID`. In `constinit auto x = 1;` it occupies the constraint field of a `ConstrainedPlaceholder`. A real specifier must compose with `thread_local` and static local declarations.

### Case No.1

```C++
constinit int globalValue = 0;
thread_local constinit int threadValue = 0;

void function()
{
    static constinit int localValue = 0;
}
```

**Implementation suggestion — Structural:** Refine the declaration-specifier taxonomy in `Syntax/Ast/Types.txt` and `Syntax/Syntax/DeclaratorComponents.txt` so `constinit` is a declaration-only specifier that composes with the existing storage-class specifiers. All declaration paths in `Syntax/Syntax/DeclarationVariable.txt` should inherit it from that shared layer; putting it in a generic declarator-prefix bucket or patching individual variable rules would lose its placement information.

## Nested Inline Namespace Components

**Implemented.** [`_NsName`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt) keeps an optional `inlineKeyword` on each `NamespaceName`. A leading `inline namespace` sets `NamespaceDeclaration.inlineKeyword` instead.

### Case No.1

```C++
namespace Library::inline Version1::Detail
{
}

namespace Library::Version2::inline Detail
{
}
```

The [namespace fixtures](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/NamespacesAndEmptyDeclarations.txt) exercise both positions, including empty bodies.

## C++20 Standard Attribute Uses

**Implemented.** The shared [attribute grammar](SyntaxDesign.md#attribute-attachment) handles these positions. The payload stays a tree of balanced tokens.

### Case No.1

```C++
struct Empty
{
};

struct Data
{
    [[no_unique_address]] Empty marker;
    int value;
};
```

### Case No.2

```C++
[[nodiscard("the result must be checked")]]
int calculate();
```

### Case No.3

```C++
int choose(bool condition)
{
    if (condition)
        [[likely]] return 1;
    else
        [[unlikely]] return 0;
}
```

Case No.1 attaches to a member declaration and Case No.2 to the function declaration. In Case No.3 each branch owns an `AttributedStat` wrapping its return statement. The parser leaves the attribute names and their effects to consumers.

## Using-Enum AST Classification

Case No.1 is an **AST fidelity gap**. `_UsingValueDecl` records a `UsingDeclarator` whose name starts with `NameKinds::Enum`. Case No.2 still fails. [`_RootClassIdentifier`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt) admits `class`, `struct` and `union` before `::`, while the enum alternative of `_Identifier` requires a name immediately after the key.

### Case No.1

```C++
enum class Color
{
    red,
    green,
};

using enum Color;
```

### Case No.2

```C++
enum class Color
{
    red,
    green,
};

using enum ::Color;
```

A later pass can reclassify the existing enum-shaped target. Extend the shared name grammar for `enum ::Color` and preserve the root and enum token. Avoid adding a second parse for the already accepted form.

## Already Covered or Practically Accepted

The following C++20 features do not need missing-case entries:

- `char8_t` and `<=>` expressions already have grammar support.
- Explicit lambda template parameter lists and lambda init-capture packs are accepted.
- `[=, this]` and lambdas in unevaluated operands fit existing productions.
- Bit-field default initializers parse. The [width and initializer boundary](Ambiguity.md#declaratorvariablepart) can still require a syntax-only choice.
- Designated initializers, conditional `explicit` and `consteval` function specifiers are represented directly.
- Parenthesized aggregate initialization is already accepted as a type-shaped call; aggregate validity is semantic.
- Class-type non-type template parameter spellings use the existing type/expression template parameter model.
- Plain defaulted `operator==` declarations are accepted.

## Standards References

- [N4861 — C++20 working draft](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2020/n4861.pdf)
- [P2131R0 — changes between C++17 and C++20](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2020/p2131r0.html)
- [P1091R3 — extending structured bindings](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2019/p1091r3.html)
