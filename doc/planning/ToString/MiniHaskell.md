# Mini Haskell and the Prelude

The first version is a small, statically typed, pure language for writing functions over ParserGen ASTs, records and lists. A printer imports the types from its grammar and the Prelude below. The same expression language can later describe AST transformations. This version has no monads, mutable variables or I/O.

See the [complete printer examples](Examples.md) for two programs that use the language.

## Types and declarations

| Spelling | Meaning |
| --- | --- |
| `bool`, `int`, `string` | Boolean, signed machine integer and text. The C++ bindings use `bool`, `vl::vint` and `vl::WString`. |
| `token` | A text value with source metadata, backed by `vl::glr::ParsingToken` in [`<VlppParser2 repo>/Source/AstBase.h`](../../../Source/AstBase.h). An [escaped field](PrinterFacts.md#escaped-fields) exposes its processed token under the declared name. |
| `Node`, `Array`, `LiteralValue` | AST class references and enums imported from the current grammar. AST references can be null. |
| `['a]` | A list of elements of type `'a`. An AST field declared `Node[]` is read as `[Node]`. |
| `('a, 'b)` | An ordered pair with components of the two indicated types. |
| `'a -> 'b -> 'c` | A function taking `'a` and returning a function from `'b` to `'c`. |
| `Printable 'f 'a => ...` | A required overload for formatter `'f` and input `'a`. |

Every function and overload has an explicit signature introduced by `::`. A signature covers all the equations that follow for that overload. Local definitions in `where` also carry signatures. A type variable such as `'a` ranges over the whole signature. Parentheses group types and applications.

The compiler checks each body against its declared signature. Pattern variables take their types from the argument being matched. At a call, the compiler matches the arguments and expected result against the declared types. Ambiguous overloads are errors. The first version has no general type inference for function definitions.

### Structs

```haskell
struct Layout
{
    enabled :: bool   = false
    prefix  :: string = "  "
}

DefaultLayout :: Layout
DefaultLayout = Layout {}

WideLayout :: Layout
WideLayout = Layout { enabled = true, prefix = "    " }
```

Structs are immutable values. Construction uses the declared defaults for omitted fields. A field without a default must be supplied. Read a field with `x.prefix`. An empty struct is useful when the printer has no options.

### Overloads and constraints

A `class` declaration groups operations by their type parameters. A concrete signature and its equations implement an overload. A generic helper can require such an overload by putting a constraint before `=>` in its signature.

```haskell
class HasName 'a where
    NameOf :: 'a -> token

NameOf :: Element -> token
NameOf e => e.name

NameOf :: Attribute -> token
NameOf a => a.name

Names :: HasName 'a => ['a] -> [token]
Names xs => Select NameOf xs
```

With the XML AST, `Names e.attributes` selects the `Attribute` overload. Calling `Names` on a list of comments would fail because this program supplies no `NameOf` for `Comment`. The built-in `Printable` class additionally supports grammar-generated overloads.

## Equations and expressions

Use `=>` for an equation with arguments or a case arm. Use `=` for a value binding or a field initializer. Indentation groups case arms, guards and local bindings. The grammar language keeps its own `::=` notation.

```haskell
Space :: bool -> Doc
Space true  => " "
Space false => []
```

The same definition can name its parameter and match it inside the body.

```haskell
Space :: bool -> Doc
Space enabled =>
    case enabled of
        true  => " "
        false => []
```

Equations and case arms are tried in source order. A name binds a value, `_` ignores it and a literal matches its value. `[]` matches an empty list. `x : xs` binds the head and the remaining list. `(a, b)` matches a pair. `Array { items = xs }` tests the dynamic AST class and binds the selected field. Omitted fields remain unconstrained. A null reference fails a concrete class pattern.

A guard begins with `|`. After a pattern matches, evaluate guards in order until one succeeds. If all fail, continue with the next equation. `otherwise` is `true`. A `where` block is local to one equation and can refer to its arguments. Ordinary pattern matching fails if no arm applies. The printer has an additional static [leaf coverage check](PrinterHints.md#one-printer-per-program).

```haskell
Prefix :: Layout -> string
Prefix layout
    | layout.enabled => layout.prefix
    | otherwise      => ""
```

Application associates to the left. `Select (print f) xs` passes the partially applied `print f` to `Select`. A named helper or a typed lambda can be used as the function argument. For example, `Select (\(n : int) => n + 1) xs` adds one to each integer. Lambda arguments are annotated and the declared callback type checks the result.

Field access binds more tightly than application. Application binds more tightly than infix operators. From tighter to looser, the core operators are arithmetic, `:` and `++`, comparisons, `&&`, then `||`. Both list operators associate to the right. Boolean operators short-circuit. Only the selected branch of a case or guard is evaluated.

## Prelude

The following signatures describe the initial compiler registrations. They can be built into the compiler. Programs supply definitions only for their own functions and concrete overloads. The Prelude can also contain ordinary DSL functions such as `Join`.

### Basic operations

```haskell
not       :: bool -> bool
otherwise :: bool
otherwise = true

(&&) :: bool -> bool -> bool
(||) :: bool -> bool -> bool
(+)  :: int -> int -> int
(-)  :: int -> int -> int
(*)  :: int -> int -> int
(==) :: Eq 'a => 'a -> 'a -> bool
(!=) :: Eq 'a => 'a -> 'a -> bool
(<)  :: Ord 'a => 'a -> 'a -> bool
(<=) :: Ord 'a => 'a -> 'a -> bool
(>)  :: Ord 'a => 'a -> 'a -> bool
(>=) :: Ord 'a => 'a -> 'a -> bool
Compare :: Ord 'a => 'a -> 'a -> Ordering

(:)  :: 'a -> ['a] -> ['a]
(++) :: ['a] -> ['a] -> ['a]
(++) :: string -> string -> string
```

`Eq` requires equality. `Ord` requires a consistent ordering and equality. `Ordering` has the values `Less`, `Equal` and `Greater`. The compiler checks these requirements on the bound types. A list literal such as `[x, y]` means `x : y : []`.

### Lists

`['a]` maps to `vl::collections::LazyList<T>`, declared in `<Vlpp repo>/Source/Collections/OperationEnumerable.h` and implemented in `<Vlpp repo>/Source/Collections/Operation.h`. Both are included in [`<VlppParser2 repo>/Import/Vlpp.h`](../../../Import/Vlpp.h). The Prelude exposes all public list operations. Callbacks, counts and defaults precede the source list, so they can be partially applied. Operations on two lists preserve left-to-right operand order.

#### Projection, filtering and grouping

```haskell
Select     :: ('a -> 'b) -> ['a] -> ['b]
Where      :: ('a -> bool) -> ['a] -> ['a]
SelectMany :: ('a -> ['b]) -> ['a] -> ['b]
Cast       :: ['a] -> ['b]
FindType   :: ['a] -> ['b]
GroupBy    :: Ord 'k => ('a -> 'k) -> ['a] -> [('k, ['a])]
```

`Cast` and `FindType` require AST reference types for both type variables. Write `Cast<Text> nodes` or `FindType<Text> nodes` to supply the target type explicitly. `Cast` keeps a null entry for a failed cast. `FindType` keeps only successful casts.

`SelectMany` streams one inner list at a time. `GroupBy` builds all groups on the first read, then yields keys in first-occurrence order paired with the source items for each key.

#### Ordering

```haskell
OrderBy     :: ('a -> 'a -> Ordering) -> ['a] -> ['a]
OrderByKey  :: Ord 'k => ('a -> 'k) -> ['a] -> ['a]
OrderBySelf :: Ord 'a => ['a] -> ['a]
Reverse     :: ['a] -> ['a]
```

Ordering and reversing take a snapshot when called. `OrderBy` supplies a comparison function to the C++ sort. The key and self variants use the ordering of the selected type.

#### Reduction and inspection

```haskell
Aggregate :: ('a -> 'a -> 'a) -> ['a] -> 'a
Aggregate :: 's -> ('s -> 'a -> 's) -> ['a] -> 's
All       :: ('a -> bool) -> ['a] -> bool
Any       :: ('a -> bool) -> ['a] -> bool
Max       :: Ord 'a => ['a] -> 'a
Min       :: Ord 'a => ['a] -> 'a
First     :: ['a] -> 'a
First     :: 'a -> ['a] -> 'a
Last      :: ['a] -> 'a
Last      :: 'a -> ['a] -> 'a
Count     :: ['a] -> int
IsEmpty   :: ['a] -> bool
```

`Aggregate` folds from the left. Its seeded overload may use a different accumulator type and returns the seed on empty input. The unseeded form, `Max` and `Min` require a nonempty source. `First` and `Last` also require one unless given a default. For example, `First 0 xs` binds to `xs.First(0)`. On an empty list, `All` yields `true` and `Any` yields `false`.

#### Combining, slicing and materializing

```haskell
Concat    :: ['a] -> ['a] -> ['a]
Take      :: int -> ['a] -> ['a]
Skip      :: int -> ['a] -> ['a]
Repeat    :: int -> ['a] -> ['a]
Pairwise  :: ['a] -> ['b] -> [('a, 'b)]
Distinct  :: Ord 'a => ['a] -> ['a]
Intersect :: Ord 'a => ['a] -> ['a] -> ['a]
Except    :: Ord 'a => ['a] -> ['a] -> ['a]
Union     :: Ord 'a => ['a] -> ['a] -> ['a]
Evaluate  :: ['a] -> ['a]
Evaluate  :: bool -> ['a] -> ['a]
```

List `++` is `Concat`. `Repeat n xs` repeats the entire input. `Pairwise` stops at the shorter input. The set operations retain first occurrences in traversal order. `Intersect` and `Except` snapshot the right source and filter the left source. `Union` traverses the left source first. `Evaluate xs` can reuse an evaluated source. `Evaluate true xs` requests an owned copy of its elements.

#### Sources and iteration

```haskell
Range   :: int -> int -> [int]
From    :: ['a] -> ['a]
indexed :: ['a] -> [('a, int)]
```

`Range start count` supplies consecutive integers. `From` adapts a host collection at the binding boundary and is the identity on lists. `indexed` pairs each element with its zero-based index. These are companion functions in Vlpp.

The C++ binding handles `CreateEnumerator() const`, collection views and ownership. Vlpp operators can read indexed collections directly. The DSL exposes immutable list values and keeps each reader's position private to its traversal.

### An ordinary Prelude function

```haskell
Join :: ['a] -> [['a]] -> ['a]
Join _   []       => []
Join sep (x : xs) => x ++ SelectMany (Concat sep) xs
```

`Join [0] [[1], [2, 3], [4]]` yields `[1, 0, 2, 3, 0, 4]`. The JSON program uses exactly this definition with `'a` bound to `PrintOp`.

### Printing

```haskell
type Doc = [PrintOp]

class Printable 'f 'a where
    print :: 'f -> 'a -> Doc

Token  :: token -> Doc
Line   :: Doc
Indent :: string -> Doc -> Doc
```

`PrintOp` is an opaque output operation. `Token` emits an ordinary token's spelling and preserves its boundary, as in `Token e.name` for an XML element name.

The DSL imports the properties declared in the grammar. For `@escaping var content : token;` on a JSON `String`, the DSL sees `content` of type `token`. The additional `contentRaw` member belongs to the C++ AST. A token passed to `Token` alone carries no field-specific escaping policy. The [generated field printer](PrinterHints.md#printing-escaped-fields) knows the declaring class and field and encodes the current value once.

In a `Doc` position a quoted literal supplies a token or discarded text validated by the target lexer. For example, `"["` supplies the JSON opening bracket and `" "` supplies a single space. In a `string` position the literal remains ordinary text. `[]` is an empty document.

`Line` emits CRLF followed by the current indentation. `Indent s body` adds `s` to the indentation for the lines inside `body`. It emits no line break by itself. The renderer restores the previous indentation when it leaves the body. This keeps the public `print` function at two arguments even for nested formatting.

## Evaluation and coroutines

Use Vlpp's existing operators for the registered functions. `First (SelectMany f xs)` reads only through the first item of the first nonempty result. `All p xs` stops at the first false result and `Any p xs` at the first true one. The JSON layout guard can stop checking children early and start a separate traversal to print them.

Compile list-producing functions to `LazyList<T>` using the same coroutine factory pattern as Vlpp's streaming operators. For a `Doc`, wrap a factory in `vl::collections::CoroutineEnumerable<PrintOp>`. It returns a fresh `vl::collections::CoroutineEnumerator<PrintOp>` for each traversal. This lets the renderer release consumed operations as it goes. Directly returning a `LazyList<PrintOp>` from a function containing `co_yield` would keep the longest requested prefix for replay.

Matching `x : xs` inspects the head and leaves the tail lazy. In `Join`, the same traversal can continue with the tail after emitting the first document. Keep captured values and the owners of borrowed AST lists alive across suspensions. See [LazyList enumeration and evaluation](LazyListFacts.md) for the reader lifetime and replay contracts.
