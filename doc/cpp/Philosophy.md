# C++ Syntax Implementation Philosophy

BuiltIn-Cpp indexes compiler-checked C++ and preserves the written structure. It performs no name lookup. A future pass can interpret declarators and other shared syntax as C++ entities. The [ambiguity catalog](Ambiguity.md) describes the information available to that pass.

The priorities below are listed in increasing order. A later principle takes precedence when two conflict.

## Accept History of C++ Version but Prefer New Standard

The indexer may receive input from different C++ editions. Accept historical forms when possible. When identical spelling has changed meaning, prefer the modern interpretation.

## Orthogonality

Use one rule for a construct wherever possible. When the context changes what can end the construct, specialize just that behavior. In `X<a > b>` the first ungrouped `>` ends the argument list. In `X<(a > b)>` the parentheses allow a comparison. The grammar uses [`allow_GT`](SyntaxDesign.md#context-specialization) to share the expression rules across both contexts.

Contextual words provide another example. The lexer gives `final` and `override` dedicated tokens. The shared `_NameToken` in [QualifiedName.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt) also accepts them in names. This lets `struct S final {};` use a specifier and `int final;` declare an object.

## Accepting Limited Incorrect Syntax

Accepting limited incorrect syntax could sometimes maintain orthogonality.
For example, `int static *method();` places `static` after the base type. Sharing the declarator prefix rule also admits `using X = int static *;`. A compiler has already excluded the invalid alias from the input.

Similarly, composing shifts from individual angle tokens lets the grammar accept both `a >> b` and nested template closers in `A<B<C>>`. It also accepts the separated spelling `a > > b`.

## No Introduction of Unnecessary Ambiguity

Before C++11, `auto` could specify automatic storage duration, as in `void f() { auto int x; }`. It was already a keyword. BuiltIn-Cpp gives it the modern placeholder role in `auto x = 1;` and omits the historical storage-class alternative.

Keep distinct trees when the syntax really differs. For `sizeof(T)`, both meanings use the same qualified name. For `sizeof(T[N])`, the array type and subscript have different structures. Only the latter choice needs multiple candidates.
