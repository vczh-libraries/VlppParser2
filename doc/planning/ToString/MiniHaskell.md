# Mini Haskell and the Prelude

The first version is a small, statically typed, pure language for writing functions over ParserGen ASTs, records and lists. A program imports the types from its grammar and the Prelude below. It has ordinary generics and a declaration for AST visitors. Evaluation is strict. List producers can stream results through Vlpp coroutines. There are no type classes, monads, mutable variables or I/O.

See the [complete printer examples](Examples.md) for two programs that use the language.

## Types and declarations

| Spelling | Meaning |
| --- | --- |
| `bool`, `int`, `string` | Boolean, signed machine integer and text. The C++ bindings use `bool`, `vl::vint` and `vl::WString`. |
| `token` | A text value with source metadata, backed by `vl::glr::ParsingToken` in [`<VlppParser2 repo>/Source/AstBase.h`](../../../Source/AstBase.h). An [escaped field](PrinterFacts.md#escaped-fields) exposes its processed token under the declared name. |
| `Node`, `Array`, `LiteralValue` | AST class references and enums imported from the current grammar. AST references can be null. |
| `PrintJsonVisitor` | A named visitor type introduced by `@visitor PrintJsonVisitor`. Its values are callable on AST nodes. |
| `['a]` | A list of elements of type `'a`. An AST field declared `Node[]` is read as `[Node]`. |
| `('a, 'b)` | An ordered pair with components of the two indicated types. |
| `'a -> 'b -> 'c` | A function taking `'a` and returning a function from `'b` to `'c`. |

Every function, visitor and visit case has an explicit signature introduced by `::`. A signature covers the equations that follow it. Local definitions in `where` also carry signatures. Parentheses group types and applications.

The compiler checks each body against its declared signature. Pattern variables take their types from the argument being matched. At a call, the compiler matches the arguments and expected result against the declared types. The first version has no general type inference for function definitions.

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

Structs are immutable values. Construction uses the declared defaults for omitted fields. A field without a default must be supplied. Read a field with `x.prefix`.

### Ordinary generics

A type variable such as `'a` ranges over one signature. Pass the operations a generic helper needs as ordinary function arguments.

```haskell
PrintAll :: ('a -> string) -> ['a] -> Doc
PrintAll emit xs => SelectMany Fragment (Select emit xs)
```

In the [XML program](Examples.md#xml), `PrintAll @visitor e.attributes` binds `'a` to `Attribute`. The call `PrintAll @visitor e.subNodes` binds it to `Node`. In each case the list fixes the input type of the callback. The body of `PrintAll` can use any function with that signature.

### Visitor declarations

```haskell
@visitor PrintJsonVisitor
print :: JsonFormatting -> @return string

@visit print :: JsonFormatting -> Array -> string
print f a => Render ("[" ++ Items f @visitor IsSimple a.items ++ "]")
```

`@visitor PrintJsonVisitor` introduces two names. The identifier `PrintJsonVisitor` names a new type in the DSL and its generated C++ class. The function `print` constructs values of that type. Its ordinary callable signature is `JsonFormatting -> PrintJsonVisitor`. Two visitor declarations introduce distinct types even when they take the same arguments and return the same result.

The declaration has zero or more constructor parameter types followed by `@return` and the result of visiting one AST node. The marker is part of this declaration's grammar. It cannot appear in a type expression, a field, a callback or a visit case.

| Declaration after `@visitor` | Corresponding leaf signature | Call |
| --- | --- | --- |
| `print :: @return string` | `@visit print :: Element -> string` | `print e` |
| `print :: JsonFormatting -> @return string` | `@visit print :: JsonFormatting -> Array -> string` | `print f a` |
| `measure :: int -> int -> @return int` | `@visit measure :: int -> int -> Array -> int` | `measure 1 0 a` |

The visitor declaration fixes the parameter prefix and result for every case. Insert exactly one AST leaf type between them. Write `@visit` with equations, or `@discard` with only a signature to generate a throwing case. The printer extension also accepts `@generated` to derive cases from a grammar rule. These declarations populate a single visitor. Calls never perform overload resolution among cases. See [visitor generation and coverage](PrinterHints.md#visitor-generation-and-coverage).

### Partial application and recursion

Functions may receive their arguments in stages. A partially applied constructor follows the ordinary function rules until all constructor arguments have been supplied. At that point the value is a visitor. Applying that value to a node performs a visit.

Here is a second visitor for the JSON AST. It assigns a weight to each container and another weight to each number. It accepts trees of arrays, objects and numbers. A field contributes the weight of its value.

```haskell
@visitor MeasureVisitor
measure :: int -> int -> @return int

@visit measure :: int -> int -> Number -> int
measure _ number _ => number

@visit measure :: int -> int -> Array -> int
measure container _ a => Aggregate container (+) (Select @visitor a.items)

@visit measure :: int -> int -> Object -> int
measure container _ o => Aggregate container (+) (Select @visitor o.fields)

@visit measure :: int -> int -> ObjectField -> int
measure _ _ field => @visitor field.value

@discard measure :: int -> int -> String -> int
@discard measure :: int -> int -> Literal -> int

WithUnitContainers :: int -> MeasureVisitor
WithUnitContainers = measure 1

CountContainers :: MeasureVisitor
CountContainers = WithUnitContainers 0

CountValues :: MeasureVisitor
CountValues = WithUnitContainers 1
```

`measure 1` still needs the weight of a number. Its C++ representation can be `vl::Func<vl::Ptr<MeasureVisitor>(vl::vint)>`. Supplying `0` or `1` constructs a `vl::Ptr<MeasureVisitor>`. For a node holding `{"x":[2,3]}`, `CountContainers node` returns `2` and `CountValues node` returns `4`. Both throw on `[true]` when they reach the discarded `Literal` case. With zero constructor parameters the constructor name alone yields the visitor, as in the [XML example](Examples.md#xml).

Inside a visit equation, the expression `@visitor` denotes the current instance, with its declared visitor type. Use `@visitor child` for direct recursion. Pass `@visitor` to an ordinary function for indirect recursion. Helpers receive it explicitly and can store it, return it or pass it on. Outside a visit equation there is no implicit current visitor.

```haskell
PrintChild :: PrintJsonVisitor -> Node -> string
PrintChild visitor child => visitor child
```

The calls `@visitor child` and `PrintChild @visitor child` visit the child with the same instance. Evaluating `print f` constructs a new instance, even inside a visit equation. This distinction lets a helper use two visitors with different formatting options without any implicit global state.

When a callback expects `Node -> string`, a `PrintJsonVisitor` can supply it by capturing the instance and visiting the argument. For `Select visitor xs` in `Items`, the element type of `xs` determines the callback's input at each generic instantiation. It must be an AST class covered by that visitor. A list of integers would fail this check. The static AST type may be abstract. The concrete node determines which case executes.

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

Equations and case arms are tried in source order. A name binds a value, `_` ignores it and a literal matches its value. `(a, b)` matches a pair. `Array { items = xs }` tests the dynamic AST class and binds the selected field. Omitted fields remain unconstrained. A null reference fails a concrete class pattern.

`[]` matches an empty `LazyList<T>`. The pattern `(x : xs)` matches a nonempty list, binding `x` to the first element and `xs` to the remaining list. These patterns apply only to lists. For a `string`, use a literal pattern such as `""` or bind the entire value. Both `[]` and `(x : xs)` on a string are type errors.

A guard begins with `|`. After a pattern matches, evaluate guards in order until one succeeds. If all fail, continue with the next equation. `otherwise` is `true`. A `where` block is local to one equation and can refer to its arguments. Ordinary pattern matching fails if no arm applies. The visitor's static leaf coverage check is independent of matching patterns within one case.

```haskell
Prefix :: Layout -> string
Prefix layout
    | layout.enabled => layout.prefix
    | otherwise      => ""
```

Application associates to the left. `print f node` means `(print f) node`. A named helper, a parenthesized operator such as `(+)` or a typed lambda can be used as a function argument. For example, `Select (\(n : int) => n + 1) xs` adds one to each integer. Lambda arguments are annotated and the declared callback type checks the result.

Field access binds more tightly than application. Application binds more tightly than infix operators. From tighter to looser, the core operators are arithmetic, `:` and `++`, comparisons, `&&`, then `||`. Both list operators associate to the right. Boolean operators short-circuit. Only the selected branch of a case or guard is evaluated.

## Prelude

The following signatures describe the initial compiler registrations. The Prelude can also contain ordinary DSL functions such as `Join`. Each program declares its own visitors.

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
(==) :: 'a -> 'a -> bool
(!=) :: 'a -> 'a -> bool
(<)  :: 'a -> 'a -> bool
(<=) :: 'a -> 'a -> bool
(>)  :: 'a -> 'a -> bool
(>=) :: 'a -> 'a -> bool
Compare :: 'a -> 'a -> Ordering

(:)  :: 'a -> ['a] -> ['a]
(++) :: ['a] -> ['a] -> ['a]
(++) :: string -> string -> string
```

`Ordering` has the values `Less`, `Equal` and `Greater`. The compiler checks the operations needed by a built-in binding when its concrete types are known. For example, equality needs comparable operands, `GroupBy` needs ordered keys, and `Distinct` needs ordered elements. Reject unsupported instantiations. The alternative signatures for built-ins such as `++` and `First` are fixed Prelude registrations. A list literal such as `[x, y]` means `x : y : []`.

### Lists

`['a]` maps to `vl::collections::LazyList<T>`, declared in `<Vlpp repo>/Source/Collections/OperationEnumerable.h` and implemented in `<Vlpp repo>/Source/Collections/Operation.h`. Both are included in [`<VlppParser2 repo>/Import/Vlpp.h`](../../../Import/Vlpp.h). The Prelude exposes all public list operations. Callbacks, counts and defaults precede the source list, so they can be partially applied. Operations on two lists preserve left-to-right operand order.

#### Projection, filtering and grouping

```haskell
Select     :: ('a -> 'b) -> ['a] -> ['b]
Where      :: ('a -> bool) -> ['a] -> ['a]
SelectMany :: ('a -> ['b]) -> ['a] -> ['b]
Cast       :: ['a] -> ['b]
FindType   :: ['a] -> ['b]
GroupBy    :: ('a -> 'k) -> ['a] -> [('k, ['a])]
```

`Cast` and `FindType` require AST reference types for both type variables. Write `Cast<Text> nodes` or `FindType<Text> nodes` to supply the target type explicitly. `Cast` keeps a null entry for a failed cast. `FindType` keeps only successful casts.

`SelectMany` streams one inner list at a time. `GroupBy` builds all groups on the first read, then yields keys in first-occurrence order paired with the source items for each key.

#### Ordering

```haskell
OrderBy     :: ('a -> 'a -> Ordering) -> ['a] -> ['a]
OrderByKey  :: ('a -> 'k) -> ['a] -> ['a]
OrderBySelf :: ['a] -> ['a]
Reverse     :: ['a] -> ['a]
```

Ordering and reversing take a snapshot when called. `OrderBy` supplies a comparison function to the C++ sort. The key and self variants use the ordering of the selected type.

#### Reduction and inspection

```haskell
Aggregate :: ('a -> 'a -> 'a) -> ['a] -> 'a
Aggregate :: 's -> ('s -> 'a -> 's) -> ['a] -> 's
All       :: ('a -> bool) -> ['a] -> bool
Any       :: ('a -> bool) -> ['a] -> bool
Max       :: ['a] -> 'a
Min       :: ['a] -> 'a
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
Distinct  :: ['a] -> ['a]
Intersect :: ['a] -> ['a] -> ['a]
Except    :: ['a] -> ['a] -> ['a]
Union     :: ['a] -> ['a] -> ['a]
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

`Join [0] [[1], [2, 3], [4]]` yields `[1, 0, 2, 3, 0, 4]`. The JSON program uses this definition with `'a` bound to `PrintOp`. The pattern splits the outer list of documents. It never splits a string.

### Printing

```haskell
type Doc = [PrintOp]

Token    :: token -> Doc
Fragment :: string -> Doc
Line     :: Doc
Indent   :: string -> Doc -> Doc
Render   :: Doc -> string
```

`PrintOp` is an opaque output operation. A `Doc` is an ordinary list of these operations. `Token` emits an ordinary token's spelling and preserves its boundary, as in `Token e.name` for an XML element name.

The DSL imports the properties declared in the grammar. For `@escaping var content : token;` on a JSON `String`, the DSL sees `content` of type `token`. The additional `contentRaw` member belongs to the C++ AST. A token passed to `Token` alone carries no field-specific escaping policy. The [generated field printer](PrinterHints.md#printing-escaped-fields) knows the declaring class and field and encodes the current value once.

In a `Doc` position a quoted literal supplies a token or discarded text validated by the target lexer. For example, `"["` supplies the JSON opening bracket and `" "` supplies a single space. In a `string` position the literal remains ordinary text. `[]` is an empty document.

`Render` consumes a document, checks token boundaries and returns a complete string. `Fragment` takes a child visitor's finished string and recovers its tokens for composition with neighboring output. The empty string contributes no operations. See [rendering a document](PrinterHints.md#rendering-a-document).

`Line` emits CRLF followed by the current indentation. `Indent s body` adds `s` to the indentation inside `body` and restores the previous indentation on exit. It emits no line break by itself. Child strings can already contain line breaks. For example, when a multiline JSON array contains a multiline object, the enclosing indentation applies to the object's layout lines as well.

## Evaluation and coroutines

An ordinary function evaluates its arguments before entering its body. A value binding evaluates its expression when control enters its scope. Pattern alternatives, guards, `&&` and `||` follow their control flow. There is no general mechanism for suspending or memoizing arbitrary expressions.

In JSON, evaluating `Select visitor xs` creates a list. Its reader invokes `visitor` as it requests elements. Each invocation returns a complete child string. `First (SelectMany f xs)` reads only through the first item of the first nonempty result. `All p xs` stops at the first false result and `Any p xs` at the first true one. The JSON layout guard can stop checking children early and start a separate traversal to print them.

Compile streaming list producers to `LazyList<T>` using the same coroutine factory pattern as Vlpp's streaming operators. The call evaluates the arguments and builds the list. Each reader starts the producer body on its first request. For a `Doc`, wrap a factory in `vl::collections::CoroutineEnumerable<PrintOp>`. It returns a fresh `vl::collections::CoroutineEnumerator<PrintOp>` for each traversal. This lets the renderer release consumed operations as it goes. Directly returning a `LazyList<PrintOp>` from a function containing `co_yield` would keep the longest requested prefix for replay.

Keep captured values and the owners of borrowed AST lists alive across suspensions. Use the registered Vlpp operators with their existing [evaluation and replay behavior](LazyListFacts.md). Operations such as `OrderBy` can still materialize their input immediately.

### Compiling list patterns

The XML example matches `e.subNodes` against `[]` and `_`. The backend can use `IsEmpty()`. For the two patterns `[]` and `(x : xs)`, a single `Next()` can test for emptiness and position the reader at the head. A rejected guard must leave the next equation looking at the same input.

In `Join` the tail has one forward consumer. The following is a possible C++ reader for that particular use of `(x : xs)`. A factory can create a fresh reader for every traversal.

```cpp
template<typename T>
vl::collections::CoroutineEnumerator<T> ReadJoin(
    vl::collections::LazyList<T> separator,
    vl::collections::LazyList<vl::collections::LazyList<T>> input)
{
    auto reader = vl::Ptr(input.CreateEnumerator());
    if (!reader->Next()) co_return;
    for (auto&& item : reader->Current()) co_yield item;
    while (reader->Next())
    {
        for (auto&& item : separator) co_yield item;
        for (auto&& item : reader->Current()) co_yield item;
    }
}
```

Here `reader->Current()` is the first document until the loop advances. The loop consumes the remaining documents from that position. Stopping inside the first document leaves later documents unread. Empty inner documents still count as entries, so `Join [0] [[], [1], []]` yields `[0, 1, 0]`.

The general case remains open. If a function returns `xs`, reads it twice or tests it in a guard that can fail, the tail must behave like a reusable list. One mutable reader cannot represent all those uses. A view such as `Skip 1 input` can repeat earlier work, while replay can retain a growing prefix. The choice of representation and when to use the single-pass optimization need further design. See [the cost of splitting a list](LazyListFacts.md#the-cost-of-splitting-a-list).
