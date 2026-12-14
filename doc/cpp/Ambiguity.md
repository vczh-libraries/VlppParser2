# Ambiguity in BuiltIn-Cpp

A consumer looking only for `ToResolve` nodes will miss some of the most important decisions in C++. Compare these two declarations.

```cpp
using T = int;
constexpr int n = 3;
auto a = sizeof(T);
auto b = sizeof(T[n]);
```

The first operand is one `QualifiedName`. The second operand has two trees, an array type and a subscript expression. Knowing that `T` names a type answers both questions. Only the second question has a wrapper.

BuiltIn-Cpp indexes compiler-checked input. The grammar does no name lookup, and it deliberately shares rules where more distinctions would only duplicate syntax. This catalog describes the current syntax AST and the decisions a **future C++ AST pass** will face. That pass has not been implemented. A candidate can be impossible in well-formed C++ even when the parser retains it. Keep the written form and the chosen interpretation separate.

- [Where the parser stores alternatives](#where-the-parser-stores-alternatives) covers all ten `@ambiguous` classes.
- [One tree with several meanings](#one-tree-with-several-meanings) covers [template parameters and arguments](#template-parameters-and-arguments), [packs](#packs-and-ellipsis), [names and declarations](#names-scopes-and-declarations), [declarators](#from-declarators-to-c-types-and-entities) and [expressions and bindings](#expressions-initialization-and-binding).
- [Choices already made by the grammar](#choices-already-made-by-the-grammar) gives controls and information that needs source tokens.
- [Processing order](#processing-order-for-a-future-pass) and [history](#history-and-regression-evidence) connect the cases to the implementation.

Each code block is a separate input to [`ParseCppFile`](../../Test/Source/BuiltIn-Cpp/CppFile.h). Its declarations give the reader context that the parser cannot use to eliminate alternatives. Short syntax probes only need their indicated entry or enclosing construct. They include deliberately over-accepted spellings.

## Where the parser stores alternatives

The left column uses the exact class names in the AST definitions. The generated classes in [CppAst.h](../../Test/Source/BuiltIn-Cpp/Generated/CppAst.h) have the `cpp_parser::Cpp` prefix. For example, `StatementToResolve` means `cpp_parser::CppStatementToResolve`. Keep the spelling `VarParanthesisInit` when searching the code.

| Marked class | Wrapper and typical owner | What can change |
| --- | --- | --- |
| [TypeOrExpr](#typeorexpr) | `TypeOrExprToResolve` in an operand, argument or default | Type, expression, operator grouping or attachment |
| [Statement](#statement) | `StatementToResolve` in a block or controlled statement | Declaration, expression or several readings of the same statement kind |
| [TypeOrExprOrOthers](#typeorexprorothers) | `TypeOrExprOrOthersToResolve` in a condition or classic `for` initializer | Declaration versus expression without a statement terminator |
| [Declaration](#declaration) | `DeclarationToResolve` in one declaration slot | Which tokens form the base type, if any |
| [DeclaratorVariablePart](#declaratorvariablepart) | `DeclaratorVariablePartToResolve` in `firstVarPart` or a comma tail | Declarator, initializer, body or next item |
| [Declarator](#declarator) | `DeclaratorToResolve` on a parameter | Parenthesized core versus function suffix, or keyword versus name |
| [DeclaratorFunctionPart](#declaratorfunctionpart) | `DeclaratorFunctionPartToResolve` in `funcPart` | How many parameters the suffix contains |
| [VarParanthesisInit](#varparanthesisinit) | `VarParanthesisInitToResolve` in an initializer | Which commas separate initializer arguments |
| [BraceExpr](#braceexpr) | `BraceExprToResolve` in a braced list | Which commas separate elements |
| [GenericArguments](#genericarguments) | `GenericArgumentsToResolve` in a name or declarator's `arguments` | Which template owns a comma and a closing angle |

The [generated assembler](../../Test/Source/BuiltIn-Cpp/Generated/Cpp_Assembler.cpp) maps the common candidate class to a wrapper. Thus two `NewExpr` objects can yield a `TypeOrExprToResolve`, and two `VariablesDeclaration` objects can yield a `DeclarationToResolve`. A marker enables a choice. It does not require one at every use of that type.

For a marked class with fields, read the fields on its generated `Common` branch. For example, `GenericArgumentsCommon.arguments` is one list and `GenericArgumentsToResolve.candidates` holds alternative lists. `DeclarationCommon` carries the shared declaration fields of concrete subclasses. Traverse each candidate recursively. [Replay](../AmbiguityAndAstExecution.md#nested-ambiguities) can put a decision inside just one branch of an enclosing decision. Candidate order carries no C++ preference.

### TypeOrExpr

[Ast/Ast.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt) defines the broad union. [API.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt) exposes different views. `Parse_Type` asks only for a type, `Parse_Expr` only for an expression, and `Parse_TypeOrExpr` for either. A narrower entry can still have ambiguous children.

**Call or C-style cast.** A parenthesized operand followed by another pair of parentheses can also be a cast target and its operand.

```cpp
using T = int;
int f(int x) { return (T)(x); }
int g(int x) { return (f)(x); }
```

Both sites admit `CallExpr` and `CastExpr`. Lookup selects the cast for `T` and the call for `f`. In `(T)(a, b)` the call has two arguments while the cast takes one parenthesized comma expression. In `(T)+x`, `(T)-x`, `(T)*x` and `(T)&x` a cast of a unary expression competes with a binary operator whose left operand is grouped. See [expression alternatives](../../Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Ambiguous_EE.txt).

**Type-id or expression.** Each row is a complete `Parse_TypeOrExpr` input, also useful as the operand inside `sizeof(...)` or an argument of a template. The type branch is a `DeclaratorType`. The outer context determines which categories are admissible.

| Probe | Type reading | Expression reading |
| --- | --- | --- |
| `T[n]` or `T[n][m]` | Array suffixes on `T` | One or more `IndexExpr` nodes |
| `T()` or `T(U)` | Function returning `T`, with zero or one parameter | Parenthesized `CallExpr` with zero or one argument |
| `T(U, V...)` | Function with a parameter ending in an ellipsis | Call with an expanded final argument |
| `int()` or `int(x)` | Function returning `int` if the parameter list is viable | Value initialization or explicit conversion |
| `T const(x)` | Function returning a qualified type | Type-shaped call admitted by the grammar |
| `T*(U)`, `T&(U)` or `T&&(U)` | Function returning a pointer or reference | Multiplication, bitwise AND or logical AND with a grouped right operand |

[Type/expression fixtures](../../Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Ambiguous_ET.txt) exercise these shapes. In `sizeof(int(a))` the function reading can treat `a` as a parameter **type**. Do not assume it is a named declarator. [TestTypeExpr.cpp](../../Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp) checks both branches locally, under `SizeofExpr.argument`. A later pass must apply [the rules of the enclosing context](Cases_Improvement.md#type-id-and-expression-ambiguity), including the restrictions on direct function types in [CWG 2228](https://cplusplus.github.io/CWG/issues/2228.html).

**Template-id or operators.** The name, angle brackets and following tokens can form very different trees.

```cpp
template<class T> struct A { static constexpr int value = 1; };
using B = int;
int read() { return A<B>::value; }
```

- `A<B>::value` is a qualified name or `(A < B) > ::value`. In `A<B<C>>::value` the two closers can also participate in a right shift. [Qualified-name cases](../../Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Ambiguous_EQ.txt)
- In the expression probe `Name<a < b>`, the first `<` can open the list containing `a < b`, or compare `Name` with the template-id `a<b>`. A root or member qualifier on `Name` does not settle this.
- `Parse_TypeOrExpr` on `A<B>(C)` admits a call, `(A < B) > (C)` and a function type returning `A<B>`. In `A<B>(C, D)` the comma can separate arguments, separate parameters or form a grouped comma expression. `Parse_Expr` excludes the function type. [Three-way cases](../../Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_Ambiguous_CBF.txt)
- In `f<T>(a) <=> f<T>(b)` even the outermost operator can change. There is a `Compare` of two calls and there are relational trees in which `<=>` binds more tightly than `<` or `>`. The same issue reaches `value<C<int>>>=0`, with `GT GT GE` at the end of the name. [Comparison fixtures](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/CompareCalls.txt)
- In `f(A<B,C>(d))` the whole `CallExpr` can differ. One call has a single argument `A<B,C>(d)`. The other has two, `A < B` and `C > (d)`. Ordinary calls store arguments directly. [Parenthesized initializers](#varparanthesisinit) have a dedicated list node.

**Allocation.** Both branches can have the same node class. The fields identify the difference.

```cpp
using T = int;
T* make(int x) { return new (T)(x); }
T** wrap(T* p) { return new T*(p); }
```

In `new (T)(x)` one `NewExpr` allocates parenthesized type `T` and initializes it with `(x)`. The other uses `T` as a placement argument and `(x)` as the type. Check `placementArguments`, `typeOpen`, `type[0]` and `init` together. In `new T*(p)` pointer allocation competes with `(new T) * (p)`. The [longest new-type-id rule](https://eel.is/c++draft/expr.new) matters here. In `new T && (p)` the allocation declarator has no reference branch, so the logical AND survives alone.

**Lambda constraint attachment.** A single clause can fit two optional headers.

```cpp
auto f = []<class T> requires true {};
auto g = []<class T>() requires true {};
```

For `f` the parser builds two `LambdaExpr` candidates. One sets `genericHeader.constraint` and leaves `functionHeader` absent. The other puts the clause in `functionHeader.constraint`. The written `()` in `g` fixes the latter attachment. Use [lambda syntax](https://eel.is/c++draft/expr.prim.lambda.general) to classify the first as a template-head constraint. No concept lookup is needed to find the attachment.

### Statement

[Statements.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt) admits both `DeclStat` and `ExprStat` through `_ExprStat`. The alternatives own the semicolon. In each line below the reader knows which names are types.

```cpp
template<class> struct A {};
using B = int;
using T = int;
void test(int n) {
    A<B> C;
    T *p;
    T &r = n;
    T &&s = 1;
    T(x) = n;
    T(y)[5];
}
```

`A<B> C;` competes with `(A < B) > C;`. Pointer and reference operators compete with multiplication, bitwise AND and logical AND. The last two lines declare a parenthesized name or use a call as the left operand of assignment or subscripting. Once the requisite names are known, apply [statement disambiguation](https://eel.is/c++draft/stmt.ambig) to the **whole** statement. For `int(x);` the built-in already establishes a type. For `T(x)++;` the increment rules out a declaration.

The [statement fixture](../../Test/Source/BuiltIn-Cpp/Input/Statements_Ambiguous.txt) uses `vector<string> xs;`. In `void f() { A<B>(C); }` a declaration of `C` competes with a call and a comparison. This differs from the function-type candidate for `Parse_TypeOrExpr` on the same tokens without the semicolon.

The shared untyped function route can also admit a declaration for `f();` or `f(x);` in a block. `T(x);` can have a typed declaration of `x`, an untyped function-shaped declaration of `T` and an expression. Check scope and [the untyped form](#declaration). Conversely, `(T)(x);` can retain two `ExprStat` readings, call and cast. Counting classes alone misses this difference.

A prefix in `using T = int; void f() { [[maybe_unused]] T *p; }` wraps the choice once in `AttributedStat`. In `using T = int; void f() { T *p __pragma(warning(pop)); }` each candidate owns its trailing pragma. [Statement tests](../../Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp) also check the interaction with block-end pragmas.

### TypeOrExprOrOthers

A condition or loop initializer has no inner statement terminator. Its alternatives are a `VariablesDeclaration` and an expression such as `BinaryExpr`. The control statement and body stay outside the choice.

```cpp
using T = int;
void walk(T* first) {
    for (T* p = first; p; ++p) break;
    if (T(x) = 1) {}
    while (T* q = first) break;
    switch (T(y) = 0) {}
}
```

[`_ForInit`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt) places the first choice in `ForStatLoopCondition.varsDecl`. The other reading assigns to the product `T * p`. [Loop cases](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/ClassicForInit.txt) also cover `T& y = x` and `Count<T> i = 0`. [`_ExprOrVarCondition`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt) puts the other choices in `condition`. For `T(x) = 1` the expression assigns to a call. A declaration condition requires an initializer.

The middle clause in `for (; p; )` still uses `_Expr`. The `if` initializer before `;` takes `_MultiVarsDecl`. Neither slot currently uses this union. Template parameter and argument arrays also have this wide element type. Its presence alone does not imply a choice, especially for [`template<C T>`](#template-parameters-and-arguments).


### Declaration

[DeclarationVariable.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt) reuses `VariablesDeclaration` for typed declarations and declarations without a written return type. When even the base changes, the choice belongs to the entire declaration.

```cpp
using T = int;
struct S { S(T); };
struct R { R(T) {};; };
struct N { N(T value) {}; };
```

- `S(T);` may have no `type` and declare `S` with an unnamed parameter of type `T`. The other candidate has base `S` and a parenthesized declarator naming `T`. The class name and the meaning of the parameter settle the constructor reading.
- `R(T) {};;` adds a second distinction. In the constructor candidate the block is `VarStatInit.stat`. In the typed candidate `T` has a `VarBraceInit`. The trailing semicolons let both routes consume the same span. Without a semicolon after the block only the definition survives. In `N` the named parameter rules out the parenthesized object name.
- The typed reading is useful in its own right. In `template<class T = int> struct Box {}; Box (object){};` the second declaration defines an object with class template argument deduction. An untyped function interpretation would need a suitable context. See [constructor semicolons](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/ConstructorSemicolons.txt).
- For historical input such as `template<class T> struct Box { Box<T>(T) {}; };` the member route also permits a template-id on the constructor name. `Box<T>` can then be the base or the untyped name with `arguments`. [Constructor template-ids](../../Test/Source/BuiltIn-Cpp/Input/Declarations/GenericMember_Decls/ConstructorTemplateIds.txt) exercise the member-only permission. Keeping the ordinary forward route narrower avoids an extra untyped reading of `A<B>(x);` in a block.

**Contextual keywords** can change the base even without a constructor. In the Microsoft syntax probe `abstract f();` the identifier can be a return type or a declaration keyword preceding an untyped `f`. In `void g(abstract T) {}` the parameter can be named `T` with type `abstract`, or unnamed with keyword `abstract` and type `T`. Use the dialect and declarations in scope. A choice confined to the part *after* a fixed type can be smaller, as in [Declarator](#declarator).

### DeclaratorVariablePart

When the base stays fixed, [DeclsFuncVar.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt) lets the choice cover a declarator, its optional initializer and its comma tail. Compare all three fields.

**Function or object.** The same parentheses can be `declarator.funcPart` or `init` of kind `VarParanthesisInit`.

```cpp
using A = int;
using B = int;
A X(B);
A Y();
int value = 1;
A Z(value);
```

`X` declares a function with an unnamed parameter. `Z` initializes an object from a value. `Y` declares a function even though the grammar can build an empty parenthesized initializer. The parser has no declaration of `B` or `value` available to consult when making this choice.

```cpp
struct S { S(int); };
int a = 1;
S f(int(a));
S x((int(a)));
S y{int(a)};
```

The first declares a function whose parameter is named `a`. Extra grouping or braces force the object in the other two. In `struct U {}; struct V { V(U); }; V v(U());` the apparent temporary can instead declare an unnamed function parameter. The declaration names a function taking a pointer to a function that returns `U`. The spelling `int(a)` can also be a conversion in the initializer candidate. A [declarator choice](#declarator) can occur inside the parameter candidate. The [declaration rule](https://eel.is/c++draft/dcl.ambig.res) also has a trailing-return exception. In the probes `S object_case(B()->C);` and `S function_case(auto()->C);`, only the second potential parameter declaration starts with `auto`. It still needs to be established that `C` is a type. See [the full set of controls](Cases_Improvement.md#standard-declaration-ambiguity).

**Body or initializer.** The base `void` is common to both branches here.

```cpp
struct Owner {
    void f() {};;
    void g() { return; };
    virtual void h() = 0;
};
```

- In `f` the same empty braces can be a body or a braced initializer after the function declarator. The latter is grammar over-acceptance. As with constructors, a semicolon makes this overlap possible. The `return;` in `g` forces a body. See [typed function semicolons](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/TypedFunctionSemicolons.txt).
- In `h` the `0` can be a `FunctionKeyword` in the function suffix or the expression of a `VarValueInit`. Classify the pure-specifier after establishing that this declares a member function. Compare `struct S { int x = 0; S() = default; S(int) = delete; };`. The first initializes data. The other two use function suffixes.

**Bit-field width or default.** In `struct Bits { unsigned x : 3 = 1; };` one declarator puts `3 = 1` in `bitfield`. Another ends the width at `3` and stores `1` in `init`. The grammar uses a broad expression rule. Apply the [longest syntactically valid constant-expression rule](https://eel.is/c++draft/class.mem.general). A conditional can absorb an assignment in its last arm. In `int n; struct Bits { int x : true ? 8 : n = 42; };` the entire conditional is the width. Parenthesizing just the conditional before `= 42` leaves an initializer.

**Comma in a template-id or another declarator.**

```cpp
int a, b, c, d;
int x = a < b, y = c > (d);
```

One part initializes `x` with `a<b, y = c>(d)`. The other initializes `x` with `a < b` and links a `nextVarPart` for `y = c > (d)`. The declarations in this example make the second interpretation appropriate. Inspect the entire chain before entering names in scope.

### Declarator

[Types.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt) permits a choice inside a single declarator even when its base and parameter slot are fixed.

```cpp
using C = int;
void f(int(C)) {}
void g(int(C[3])) {}
```

The parameter of `f` can have a parenthesized name `C` in `innerDeclarator`, or be an unnamed function returning `int` and taking `C` in `funcPart`. In `g` the brackets can belong to the named array or to the parameter of that inner function. Apply the [parameter-declaration rule](https://eel.is/c++draft/dcl.ambig.res) before adjusting a function or array parameter to a pointer. With `C` a type the function interpretation wins.

Two more probes expose other fields.

- `Parse_Type` on `void(int(...))` or `void(T(...))` has an inner parameter whose declarator can group an ellipsis (`innerDeclarator.variadic`) or take a variadic function suffix (`funcPart.variadic`). [TestTraced.cpp](../../Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp) checks the two paths. Compare [a single trailing ellipsis](#packs-and-ellipsis) without the inner parentheses.
- In `using T = int; void f(T abstract) {}` the parameter base is fixed. The final word can be an identifier or a Microsoft declarator keyword. Look at `id` and `keywords` on the candidate, independently of the declaration's own keyword list.

### DeclaratorFunctionPart

A comma can divide parameters or belong to a template-id in a default argument. This example isolates the suffix by using a function definition.

```cpp
using T = int;
int a, b, c, d;
void f(int x = a < b, T = c > (d)) {}
```

The parser gives `funcPart` two `DeclaratorFunctionPartCommon` candidates for the same parentheses.

| Parameters | First default | Remaining parameter |
| --- | --- | --- |
| One | `a<b, T = c>(d)` | None |
| Two | `a < b` | Unnamed `T` with default `c > (d)` |

Here `a` is an object, so there are two parameters. This is a separate probe for [the function suffix](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt). A choice wholly inside one default expression can stay in `TypeOrExpr`. A trailing `...` need not change the parameter count either.

### VarParanthesisInit

```cpp
template<class, class> struct Pair { Pair(int); };
using T = int;
using U = long;
struct Owner {
    Pair<T, U>* member;
    Owner(int n) : member(new Pair<T, U>(n)) {}
};
```

Both candidates initialize the same member. In `VarStatInitItem.init` one list contains the allocation `new Pair<T, U>(n)`. The other contains two expressions, `new Pair < T` and `U > (n)`. The comma changes the length of `arguments`. In `member((new Pair<T, U>(n)))` the extra pair keeps the comma inside a single initializer argument. A decision may remain within that expression.

The same parenthesized initializer rule serves direct initialization and `new` initializers. Compare the [member initializer fixture](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/InitializerArguments.txt) with [the candidate checks](../../Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp). For a plain function call the argument list belongs directly to the call.

### BraceExpr

```cpp
template<class> struct A { static constexpr int value = 1; };
template<class, class> struct B {};
using X = int;
using Y = long;
int v{A<B<X, Y>>::value};
```

In `VarBraceInit.braces` a single element can refer to the static member of `A<B<X, Y>>`. A second list has two elements, `A < B < X` and `Y >> ::value`. Within the one-element list there can still be a [name or operator](#typeorexpr) choice. Count elements on each `BraceExprCommon` separately.

[Expressions.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt) also uses `BraceExpr` in `CallExpr.braces`. In the [nested initializer tests](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/NestedInitializerArguments.txt), compare `A<B<X, Y>>{}`. An empty braced list cannot supply the right operand in `Y >> {}`. The grammar no longer invents that reading.

### GenericArguments

Here both alternatives are template argument lists. The name that owns the list can remain fixed.

```cpp
template<bool, class> struct A {};
constexpr int B = 1, C = 2;
template<class> struct D {};
using E = int;
using Z = A<B<C, D<E>>;
```

- The two-argument list reads `A<(B < C), D<E>>`. The first closing angle ends `D<E>`.
- The one-argument list reads `A<B<C, (D < E)>>`. Now the first closing angle ends `B<...>`.

Only the two-argument reading fits these declarations. [QualifiedName.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt) keeps each complete list on the `GenericArguments` wrapper shared by `QualifiedName.arguments` and `Declarator.arguments`. When the boundaries stay fixed, an ambiguity inside one argument can remain a `TypeOrExpr` choice. In `template<class T> constexpr bool f = false; template<class T, int N> constexpr bool f<T[N]> = f<T>;` the declarator owns one argument, an array type or a subscript. The `=` begins the initializer and the second `f` has its own arguments. See [variable template initializers](../../Test/Source/BuiltIn-Cpp/Input/Declarations/GenericPS_Decls/VariableTemplateInitializers.txt).

**Overlapping choices.** These pairs exercise how a decision moves when the surrounding grammar changes.

| Namespace declaration and matching block statement | What to inspect in the block |
| --- | --- |
| `A<B<C, D<E>>> x;` and `void f() { A<B<C, D<E>>> x; }` | The declaration can consume all three closers. The expression statement can use the last `>` as a comparison with `x` and keep a list choice on the left. [Nested lists](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/NestedArgumentLists.txt) |
| `A<B<C<T>, U>> h;` and `void f() { A<B<C<T>, U>> h; }` | The competing statement can use a comma expression with left side `(A < B) < C<T>` and right side `U >> h`. [Local nested type](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/LocalNestedType.txt) |
| `Func<Ptr<U>(T)> value;` and `void f() { Func<Ptr<U>(T)> value; }` | Even the declaration has a function-type or call decision inside its argument. The local statement can add an outer declaration or expression decision. [Function-type argument](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/FunctionTypeArgument.txt) |

Do not combine a comma split from one branch with a closing angle from another. Traverse alternatives in the parent that produced them.

## One tree with several meanings

A node's class often describes how tokens are grouped. Its C++ role comes from the enclosing construct, the declaration a name denotes, or both. The examples below focus on distinctions that affect the shape of the resulting C++ AST and the entities an indexer should record. A shared node can itself have ambiguous children.

### Template parameters and arguments

**A type or a concept before the parameter name.** Compare the declarations of `Box` in these two scopes.

```cpp
namespace values {
    using C = int;
    template<C T> struct Box {};
    Box<3> x;
}
namespace types {
    template<class> concept C = true;
    template<C T> struct Box {};
    Box<int> x;
}
```

Both `GenericHeader.parameters[0]` entries are a single `VariablesDeclaration` with `type` spelling `C` and a declarator naming `T`. In `values`, `T` is a constant template parameter (also called a non-type template parameter) of type `C`. In `types`, `T` is a type parameter constrained by `C<T>`. Entering `T` in the wrong category would change the interpretation of every later use. The historical `ConstrainedGenericParameter` branch is gone.

[Generic.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt) uses the same approach when the name or default is absent, the prefix is a template-id, or there is a pack.

```cpp
namespace values {
    template<class> using A = int;
    template<class T, A<T> U = 0> struct Named {};
    template<class T, A<T> = 0> struct Unnamed {};
    template<class T, A<T>> struct Bare {};
    template<class T, A<T>... Us> struct Pack {};
}
namespace types {
    template<class, class> concept A = true;
    template<class T, A<T> U = int*> struct Named {};
    template<class T, A<T> = int*> struct Unnamed {};
    template<class T, A<T>> struct Bare {};
    template<class T, A<T>... Us> struct Pack {};
}
```

| Written parameter after `class T` | Syntax to read | Decision |
| --- | --- | --- |
| `A<T> U`, with or without a default | `VariablesDeclaration.type` and `firstVarPart.declarator.id` | An alias gives the declared type. A concept gives the constraint `A<U, T>`, with the new parameter inserted **first**. |
| `A<T> = ...` | `firstVarPart.init` exists without a declarator | Keep the unnamed slot. A `VarValueInit.expr` can hold a default **type** here. |
| `A<T>` alone | The base itself, here a `QualifiedName` | The same type or constraint decision applies even with no `VariablesDeclaration`. |
| `A<T>... Us` or `A<T>...` | A declarator with `variadic` and an optional `id` | A pack of constants of the indicated type or a pack of individually constrained types. |

A default has its own classification. In `template<class T, class U = T> struct X {};` a bare name denotes a type. In `template<int T, int U = T> struct X {};` it denotes a value. In `template<class T, class U = T()> struct X {};` the default can itself contain a function-type or call choice. Decide the slot's category before interpreting the default. See [constant defaults](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/DefaultedNonTypes.txt), [constrained defaults and packs](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/ConstrainedTypeDefaults.txt) and [template parameter rules](https://eel.is/c++draft/temp.param).

**Explicit parameter kinds.** Some fields already settle the role.

```cpp
struct Tag {};
template<class T, typename U, template<class> class F, struct Tag* P> struct X {};
```

`T` and `U` are ordinary type parameters. `F` is a template-template parameter, identified by the nested `OrdinaryGenericParameter.genericHeader`. The final parameter has a pointer type with an elaborated class name. The grammar reserves bare `class T` for the ordinary route. Do not classify every occurrence of a class-key as a template type parameter.

**Constrained placeholders.** The prefix and the placeholder are separate in `ConstrainedPlaceholder`. The owner determines what is deduced.

```cpp
template<class> concept C = true;
C auto n = 1;
void use(C auto x) {}
C decltype(auto) get(int& x) { return (x); }
template<C auto N> struct Count {};
auto id = [](C auto x) { return x; };
```

The variable has a deduced type. `use` has an invented constrained type parameter. `get` has a constrained return type deduced by `decltype` rules. `N` is a **constant** parameter with a constrained deduced type even though `C` is a concept. The lambda has a templated call operator without a written template head. The [concept fixtures](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/Concepts.txt) also distinguish an explicit template-head constraint, a trailing constraint, a nested requirement and a compound requirement's return-type constraint. In `template<class T> concept Test = requires(T t) { { t } -> C; };` the last `C` constrains `decltype((t))`. It is not a trailing return type.

**Arguments at the use site.** There is no syntactic category tag for the three bare names below.

```cpp
template<class> struct Vec {};
using T = int;
constexpr int N = 3;
template<class, int, template<class> class> struct Box {};
Box<T, N, Vec> b;
```

All three elements of `GenericArgumentsCommon.arguments` are `QualifiedName` nodes. Map them to the selected template's parameters. `T` supplies a type, `N` a constant expression and `Vec` a template. Applying the template in `Vec<T>` supplies a type. A pack expansion adds a `GenericArgument` wrapper. See [template arguments](https://eel.is/c++draft/temp.arg).

```cpp
template<template<class> class> struct Accept {};
template<class T> using Bare = Accept<T::template Rebind>;
template<class T> using Applied = typename T::template Rebind<int>;
```

Both member names have `templateKeyword`. The first supplies the template itself. The second has `arguments` and denotes the result of applying it. Preserve the disambiguator when resolution depends on `T`. An absent `arguments` and a present empty list also differ, as in `template<class T = int> struct X {}; X<> x;`. See [dependent names](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/TypeAlias_TypenameTemplate.txt) and [template names](https://eel.is/c++draft/temp.names).

**The entity named by a template-id.** A `QualifiedName` with arguments can also denote a value or a callable entity.

```cpp
template<class> concept C = true;
template<class> constexpr bool flag = true;
template<class> struct Tag {};
template<class> int make() { return 1; }
static_assert(C<int> && flag<int>);
Tag<int> x;
int y = make<int>();
```

These uses name a concept, a variable template specialization, a class specialization and a function specialization. A constraint containing `C<int>` needs the concept definition. An ordinary boolean variable template is a different entity even if its value is the same.

**Template declaration, specialization or instantiation.**

```cpp
template<class T> struct X { template<class U> void f(U); };
template<class T> struct X<T*> {};
template<> struct X<int> {};
template<class T> template<class U> void X<T>::f(U) {}
extern template struct X<long>;
template struct X<long>;
```

Read the `TemplateDeclaration` chain together with the target name and prior declarations. Here the first three are a primary, a partial specialization and an explicit specialization. The two nonempty heads on the function belong to the enclosing class template and the member template. For a member specialization, match each written head to its level. In `template<class T> struct A { void g(); }; template<> void A<int>::g() {}` the specialization concerns `g`. An absent head on a use of `X<int>` alone establishes none of these roles. `ExplicitInstantiationDeclaration.externKeyword` distinguishes an instantiation declaration from a definition. Compare [the specialization fixtures](../../Test/Source/BuiltIn-Cpp/Input/Declarations/GenericPS_Decls) and [instantiations](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/Instantiation.txt).

### Packs and ellipsis

**An ellipsis at the end of a parameter clause.**

```cpp
using T = int;
void log(T...);
template<class... U> void forward(U...);
void abbreviated(auto...);
void print(int, ...);
void anything(...);
```

In the function readings of the first three, the parameter has a pack-shaped `Declarator.variadic`. An outer [function or object choice](#declaratorvariablepart) is independent of this decision. For `log` the final ellipsis is the comma-less C-style varargs marker after one `int`. In `forward` the type contains an unexpanded pack. In `abbreviated` it contains `auto`. These two declare function parameter packs. Look through aliases and dependent type expressions as needed for the [parameter-clause rule](https://eel.is/c++draft/dcl.fct). In `print` and `anything` the parser already sets `DeclaratorFunctionPart.variadic`. The [named comma-less spelling](Cases_17.md#comma-less-variadic-parameters) remains a coverage gap.

**Pack declaration, expansion, count or fold.**

```cpp
template<class...> struct List {};
template<class... B> struct Derived : B... {
    Derived() : B()... {}
    using Types = List<B...>;
};
template<class... T> auto total(T... xs) {
    auto count = sizeof...(xs);
    return (0 + ... + xs);
}
```

Identify the declaration that introduces each pack and the pattern at each expansion. The base list expands types. `VarStatInitItem.variadic` expands base initializers. `GenericArgument.variadic` expands template arguments. In `void sink(...); template<class... T> void send(T... xs) { sink(xs...); }` the `VariadicExpr` expands function arguments. `sizeof...` counts a pack. In a binary `FoldExpr`, distinguish `(0 + ... + xs)` from `(xs + ... + 0)` by locating the pack operand. The first folds left and the second folds right. A unary fold like `(... + xs)` already exposes the direction. [Fold operators](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/FoldOperators.txt) exercise the syntax.

### Names, scopes and declarations

**Lookup has a location.** Preserve the root, each parent and the original scope. The category can change at every step.

```cpp
namespace N {
    struct S {
        using T = int;
        static constexpr int n = 2;
    };
    enum class Color { red };
}
using U = ::N::S::T;
int a[N::S::n];
auto c = N::Color::red;
```

`QualifiedNameKinds::Member` records a `::` step. In this example the owners include a namespace, a class and an enum. The terminals are an alias, a static object and an enumerator. A name can also denote a set of overloaded functions. A namespace declaration may extend an existing scope. In `namespace N { int x; } namespace N { int y = x; }` the two bodies share one namespace. In `int x; int f(int x) { return x + ::x; }` the unqualified use and the global use refer to different objects. In `template<class T> using U = typename T::type;` the type category is known but the declaration may depend on substitution. Keep both facts. A leading `typename` can also be absent in a type-only context, as in the C++20 alias `template<class T> using U = T::type;`.

**Class names.** In `struct S { S* next; };` the inner `S` is the injected class name. In `template<class T> struct Box { Box* next; };` it denotes the current specialization in this type position. In `struct Node* head; struct Node { int n; };` the first elaborated type can introduce the class. With a prior declaration the same syntax refers to it. Link those declarations before interpreting fields. In `struct S {}; int S; struct S* p;` the class-key permits type lookup despite the object hiding the plain name.

**Using declarations.** The name `UsingValueDeclaration` covers more than values.

```cpp
namespace N {
    using T = int;
    int n;
    void f(int);
    void f(double);
}
using N::T;
using N::n;
using N::f;
struct B { B(int); };
struct D : B { using B::B; };
enum class Color { red, blue };
using enum Color;
```

These introduce a type, an object, an overload set, inherited constructors and the enumerators of `Color`. An individual `using Color::red;` imports only one. For `using enum Color;` inspect the `Enum` kind of the identifier. A dependent `using typename T::type;` retains `UsingDeclarator.typenameKeyword`. `using Alias = N::T;` and `using namespace N;` already have distinct node classes. See [declaration rules](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt) and the [remaining using-enum cases](Cases_20.md).

**Friends.** In `template<class T> struct S { friend T; }; struct A {}; S<A> a; S<int> b;` one `FriendTypeDeclaration` names a class in one instantiation and a non-class type in the other. Only the former grants friendship. In `struct B { friend class A; friend void visit(B); };` the class-key can introduce a class, and the function is a non-member even though its declaration is in the class. Track hidden friends for argument-dependent lookup. See [friend declarations](https://eel.is/c++draft/class.friend).

### From declarators to C++ types and entities

Read the shared base and each `firstVarPart` or `nextVarPart` together. Start at the identifier, or the empty core of an abstract declarator, and work outward across `innerDeclarator` boundaries. Visit that level's suffixes before moving left across its prefix. The grammar queues components in source order. C++ binding determines what they qualify.

| Independent example | What the future AST should represent |
| --- | --- |
| `static int *p, a[3], f(double);` | One base and storage specifier, three entities. Only `p` is a pointer. `a` is an array. `f` is a function. In `typedef int I, *P;` the outer `TypedefDeclaration` makes both names aliases. |
| `struct S { int n; } s, *p;` | A class definition followed by an object and a pointer to that class. An enum body can also carry `firstVarPart`, as in `enum E { v } e;`. |
| `int *a[3]; int (*b)[3];` | Array of pointers versus pointer to array. Keep the bracket order in `int c[2][3];`. The outer array has length two. |
| `int *f(double); int (*g)(double);` | Function returning a pointer versus pointer to a function. In `int (*h())(double);` a function returns a function pointer. The mere presence of a `funcPart` does not classify the entity. |
| `using F = int(double); F f; F* p;` | Lookup of `F` reveals a function declaration even without a written function suffix on `f`. `p` is an object. |
| `const int *p; int *const q = nullptr;` | In `p` the pointee is const. In `q` the pointer is const. Normalize leading and trailing base qualifiers but retain the attachment of pointer qualifiers, attributes and calling conventions. |
| `struct C { int x; int f() const; }; int C::f() const { return x; } int C::*p = &C::x; int (C::*q)() const = &C::f;` | `AdvancedTypeKinds::Member` can qualify a declared name or take part in a pointer-to-member type. Distinguish data and function members. The trailing `const` qualifies the implicit object of the function. |
| `void f(int a[3], int g(), const int n) {}` | Preserve the written parameters. For function type comparison, adjust the array and function to pointers and remove top-level cv. `void h(int (&a)[3]) {}` keeps the array reference. `void k(void) {}` has zero parameters. |
| `template<class T> void f(T&& x) {} void g(int&& x) {}` | In `f` the deduced cv-unqualified parameter permits forwarding. In `g` the reference is an ordinary rvalue reference. For `using L = int&; int n; L&& r = n;` reference collapsing gives `int&`. |
| `auto f() -> int { return 1; } auto g() { return 1; }` | `deferredType` supplies the first result type. The second needs return deduction. In `int x; decltype(x) a = 1; decltype((x)) b = x;` only `b` is a reference. Preserve grouping for `decltype(auto)` as well. |
| `struct Bits { unsigned x : 3; unsigned : 0; };` | The first bit-field names a member. The unnamed zero-width field affects layout and introduces no member name. Compare an absent `id` on an unnamed parameter or abstract type. |

[Declarator configurations](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt) and the [declarator guide](SyntaxDesign.md) explain how the component lists are assembled. The [function fixtures](../../Test/Source/BuiltIn-Cpp/Input/Declarations/Generic_Decls/Forward_FunctionsWithAmbiguity.txt) include overloads with different array bounds and dependent references.

**Declarations without a return type.**

```cpp
template<class T> struct Box {
    Box(T);
    ~Box();
    operator T() const;
    T operator()() const;
};
Box(int) -> Box<int>;
```

`VariablesDeclaration.type` can be absent for a constructor, destructor, conversion function or deduction guide. Use the enclosing or qualified class name, `NameKinds::Dtor`, `OperatorTypeIdentifier.type` and `funcPart.deferredType` respectively. The guide relates a parameter list to a class specialization. It declares no ordinary callable function. `operator()` is an operator function with a written result type. Preserve the distinction between a conversion target such as `operator int*()` and a return type. In `struct S { void f(); }; void S::f() {}` the typed out-of-class declaration needs to be matched to the member.

**Initializer targets.**

```cpp
struct Base { Base(int); };
struct D : Base {
    int n;
    D(int x) : Base(x), n(x) {}
    D() : D(0) {}
};
```

All three initializers use `VarStatInitItem.name`. The first initializes a base, the second a data member and the third delegates to another constructor of `D`. An alias can name a base. Resolve the target in class context and the arguments in constructor scope. In `struct S { int x; S(int x) : x(x) {} };` the two identical spellings in `x(x)` refer to different declarations.

**Default access.** For `struct B {}; struct S : B {}; class C : B {};` an omitted base access specifier means public in `S` and private in `C`. Apply the same class-key distinction to members preceding the first access label.

### Expressions, initialization and binding

**Type or expression positions.** The operand category comes from both the consuming construct and the name.

```cpp
using T = int;
constexpr int n = 8;
alignas(T) char first;
alignas(n) char second;
auto a = sizeof(T);
auto b = sizeof(n);
auto c = alignof(T);
auto d = noexcept(n);
```

`AttributeSpecifier.alignment` may request alignment by type or by constant value. `sizeof` and `typeid` accept types or expressions, as in `typeid(T)` and `typeid(n)`. For `typeid` on a polymorphic glvalue the run-time type can matter. The grammar also uses `_TypeOrExpr` for the `SysFuncExpr` operands of `alignof` and `noexcept`. Standard `alignof` takes a type-id and `noexcept` an expression. Filter by the keyword first. A function's `noexcept(n != 0)` specifier is a `FunctionKeyword`. A `decltype(n)` name has an expression operand, even when the name itself appears in a type slot.

**Call, conversion or initialization.**

```cpp
int twice(int n) { return 2 * n; }
struct Fn { int operator()(int n) const { return n; } };
using T = int;
Fn fn;
int (*p)(int) = twice;
int a = twice(1), b = fn(1), c = p(1), d = T(1);
```

These parenthesized `CallExpr` nodes invoke a function, a call operator and a function pointer, then perform an explicit conversion. In `template<class T> struct Box { Box(T); }; auto x = Box(1);` a class template name triggers deduction before construction. In `struct A { int n; }; struct B { B(int); }; auto a = A{1}; auto b = B{1};` the two braced calls use aggregate initialization and a constructor. A designated element such as `A{.n = 1}` needs to bind its name to the corresponding member.

Keep initialization form until type deduction and overload resolution. In `struct S { explicit S(int); }; S x(1); S y{1};` direct and direct-list initialization both allow the explicit constructor. In `int x = 1; int y = {1};` a `VarValueInit` can contain an ordinary expression or a braced list. `int a[3]{};` uses the braces to initialize an array. In `int* p = new int[3]{};` the array belongs to the allocated type. In `struct X { int x; }; X a(1);` parenthesized aggregate initialization is also possible from C++20.

**Operators and member access.** These are independent examples of a fixed syntax tree needing lookup.

| Example | Decision |
| --- | --- |
| `struct C { int x; static int y; }; auto p = &C::x; auto q = &C::y;` | The first address forms a pointer to member. The second is an ordinary pointer. A qualified function name may additionally need a target type to select an overload. |
| `struct S {}; S operator+(S,S); S a,b; auto c = a+b; int n = 1+2;` | The same `BinaryExpr` operator can denote a function or a built-in operation. Arity and signature also distinguish `operator*` as dereference or multiplication. |
| `struct S { int n; }; struct P { S* operator->(); }; int f(P p, S* q) { return p->n + q->n; }` | The left access invokes an operator before accessing the member. The right follows a pointer directly. Resolve an unqualified `n` within a member function against local names and the implicit object. |
| `struct S { int n; }; int read(S s, int S::*p) { return s.*p; }` | The member-pointer operand is a value. Resolve it separately from a member name in `s.n`. |
| `template<class T> void end(T* p) { p->~T(); }` | A destructor spelling can name a class destructor or a pseudo-destructor for a scalar type. The category may remain dependent. |
| `namespace N { struct A {}; int f(A); } int g(N::A a) { return f(a); }` | An unqualified call can find its target by argument-dependent lookup. Leave dependent and overloaded calls open until the relevant argument types are available. |

**Captures and structured bindings.**

```cpp
int f(int n) {
    auto a = [n] { return n; };
    auto b = [n = n + 1] { return n; };
    auto c = [&] { return n; };
    return a() + b() + c();
}
```

A simple `LambdaCapture` names an existing entity. An init-capture creates a new one and uses the enclosing scope in its initializer. A default capture requires examining uses in the body. In `struct S { int n; void f() { auto a = [this] { return n; }; auto b = [*this] { return n; }; } };` the pointer and object-copy captures have different effects. A capture pack such as `[xs...]` expands existing captures, whereas `[...ys = xs]` introduces an init-capture pack.

```cpp
struct Pair { int a, b; };
int data[2] = {};
auto& [x, y] = data;
auto [p, q] = Pair{1, 2};
```

`StructuredBindingDeclaration.bindings` lists names. Recover the hidden object, its cv and reference type, and each binding's target. Here the first binds array elements and the second binds members. For `auto [i, j] = std::tuple{1, 2};` with `<tuple>` included the tuple protocol uses `std::tuple_size`, `std::tuple_element` and, for this example, `std::get`. Follow [structured binding rules](https://eel.is/c++draft/dcl.struct.bind) before assuming field order. The same classification is needed for a range declaration such as `void f(Pair (&a)[2]) { for (auto& [x,y] : a) ++x; }`.

## Choices already made by the grammar

These controls help distinguish a lost fact from a decision that survives in some other field. A consumer should not manufacture a second parse for each one.

| Example | What survives |
| --- | --- |
| `A::B::X() {}` as a declaration probe | One untyped declarator with a qualified prefix. Earlier versions split a named base before an invented global `::`. In `T C::*p;` the component `C` really does begin a new prefix. In `int ::C::*p;` a built-in leaves the initial global qualifier available. See [context specialization](SyntaxDesign.md#context-specialization). |
| `struct X final {}; int final;` | In the definition `final` is a class specifier. In the variable it is a name. In `struct X {}; struct X final;` the second declaration names an object. The special treatment of `final` and Microsoft `abstract` after a class-key prevents the braced class definition from also becoming an object initialization. |
| `auto x = 1;` | The modern placeholder wins. The old storage-class use in `void f() { auto int i; }` is outside this grammar. A missing keyword can also masquerade as a name. `constinit auto x = 1;` can look like a constrained placeholder. See [C++20 cases](Cases_20.md). |
| `if (a) if (b) f(); else g();` as a statement | The nearest eligible `if` owns the `else`. In `void f() { ;;; }` semicolons in the block are statements. In `struct S { ;;; int x;;; };` declaration separators disappear. The same member list discards `[[marker]];`. In a block `[[marker]];` survives as an attributed empty statement. |
| `enum E { a = (1,2), b = 3, };` | Parentheses retain the comma operator. The outer commas delimit enumerators. Similarly `X<(1 > 0)>` restores comparison inside a nested group while the final angle closes the argument list. |
| `A<B>{}` and `T*U{a}` as expressions | A braced construction needs a suitable written operand. The latter can multiply `T` by `U{a}`. A standalone `T*{a}` is no longer accepted as multiplication with a bare braced right operand. |
| `sizeof (p)[i]` and `sizeof (fn)(x)` as expressions | The postfix operation belongs inside `sizeof`. The special treatment of a lone group avoids another route to `sizeof(T)`. |
| `struct X { void operator delete[](void*); };` | The longer operator name wins and records `DeleteArray`. The same applies to `operator new[]`. In `void f(int* p) { delete[] p; }` the expression rule currently leaves `DeleteExpr.array` unset, just as in `delete p;`. Recover brackets from tokens. |
| `template<class T> using U = typename T::type;` | `_TypenameType` returns the qualified name directly. The context requires a type but the spelling of the disambiguator may need the surrounding tokens. This differs from the explicit `typenameKeyword` on a using-declarator. |
| `int f(int* p) { return p[(1,2)]; }` and the expression probe `obj[1,2]` | Both use one `IndexExpr.index`. In C++23 the unparenthesized comma can delimit multiple subscript arguments. Preserve parentheses and use the [C++23 interpretation](Cases_23.md) when rebuilding arguments. |
| `unsigned long long operator "" _km(unsigned long long); auto x = 42_km; auto y = 42ULL;` | The user-defined suffix can be a separate identifier. The built-in suffix stays in the numeric token. Check adjacency, the original literal and each string fragment before binding a literal operator. [Tokenizer details](Cases_Tokenizer.md) |
| `a >> b`, `a > > b` and `A<B<C>>` as token probes | The grammar can join individual angle tokens into shifts. `>=` has its own token. The spelling `X<T> = n` preserves a separate closer and assignment. Recover spacing from the input when it matters. [Operator details](SyntaxDesign.md#comparison-and-shift-tokens) |

## Processing order for a future pass

1. Keep tokens, source ranges, enclosing scopes, the parser entry and the original candidate trees. A node's class alone loses details such as the brackets on `delete[]`. Never assume candidate zero is preferred.
2. Apply the local syntax rules that do not require names. Examples include the nearest `else`, the declarator grouping in `int (*p)[3]`, and the written `auto` requirement for a trailing return. Distinguish rules already enforced by the parser from the [proposed cleanup](Cases_Improvement.md).
3. Build scopes in declaration order with C++ visibility rules. Process template parameters from left to right. For `template<class> concept C = true; template<C T, T N> struct X {};` the category of `C` affects both later names. Keep speculative declarations local to the candidate until the choice is settled.
4. Use the enclosing construct, lookup and C++ disambiguation rules to select the relevant declaration, list lengths and operand categories. Resolve a nested choice in the scope of its surviving parent. For example, a comma in a parameter default can change which other parameters exist. Do not choose by asking which branch happens to type-check first.
5. Build C++ entities and types, preserving written aliases, qualification, parentheses, attributes, parameter adjustments and initializer form along with the resulting types. Classify one-tree cases here too. A consumer should be able to ask for a constructor, a constrained type parameter or a pointer to member without inspecting the syntax component lists.
6. Keep a dependent reference or an unresolved set when substitution, overload resolution, a missing declaration or the language edition prevents a unique answer. Retain the source and the missing information needed to revisit it. Template definitions and individual instantiations can have different answers.

## History and regression evidence

This inventory follows the history of [the syntax definitions](../../Test/Source/BuiltIn-Cpp/Syntax) from `132ca579` through `61009efd`, including the test inputs and assertions added alongside them. These commits explain why some older traces and class names no longer describe today's output.

| Changes | What to take from the history |
| --- | --- |
| `132ca579`, `514c0061`, `501da858`, `59192e73` | Early declaration inputs cover overloads, member pointers, packs, alias templates, partial specializations and dependent members. Many are lookup problems even with a single parse. |
| `066ab4fb`, `ebb36dc5`, `cf0993e5`, `c1805a40`, `b0e9ab94` | The expression and type grammar grew around casts, array suffixes, calls and angle operators. The broad shared base and the greater-than switch let outer contexts own delimiters. |
| `7b1ed3a9`, `46381075`, `644b718f`, `f9fb5c05`, `f7917814`, `bc228dca` | Type/expression probes and candidate assertions preceded the literal `@ambiguous` annotations on `TypeOrExprOrOthers`, `TypeOrExpr` and `Statement`. The three-way call, binary and function-type fixture is still useful. |
| `d6b8b381`, `fac54670`, `4d25b449`, `129bfc3f`, `192b6bd8`, `1d4e5d95`, `7e1cc3ab`, `7638ccb0` | Tracing `A X(B);` and `A X();` led to separate declaration, variable-part and function-part choices. Early `...Base` classes moved to marked classes with fields. A temporary declarator marker disappeared during this work. |
| `b60fe708`, `f8d20390`, `751be974`, `2133990d`, `83b9cd56` | Nested `void(int(...))` needed the declarator marker again. Public sealed classes, the qualified-name boundary and factored declarator rules explain the current placement of choices. Old qualified-constructor trace names do not imply a current ambiguity. |
| `065aab49`, `07260692`, `703687a9`, `a7464ce6` | Experiment cases added the whole parenthesized initializer choice, constrained syntax, class and statement attachments, constructor and typed body alternatives, and unnamed bit-fields. Separators no longer create competing member counts. |
| `18bc411b`, `f7ad6b60`, `474c6628`, `8fce53ee`, `61009efd` | Overlapping replay, `BraceExpr` and `GenericArguments` preserve complete lists. Typed and constrained parameters now share syntax. Historical constructor template-ids, friend types and qualified `__declspec` placement supply further controls. |

For the current contract start with [TestAmbiguity.cpp](../../Test/UnitTest/BuiltInTest_Cpp/TestAmbiguity.cpp) and [TestTraced.cpp](../../Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp). [TestTypeExpr.cpp](../../Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp) and [TestStatements.cpp](../../Test/UnitTest/BuiltInTest_Cpp/TestStatements.cpp) check the narrower entry points. [TestDecls.cpp](../../Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp) parses the [declaration corpus](../../Test/Source/BuiltIn-Cpp/Input/Declarations). Acceptance alone does not assert a particular candidate set. The small probes above also cover combinations such as the default argument in [DeclaratorFunctionPart](#declaratorfunctionpart) that lack a dedicated checked-in trace.
