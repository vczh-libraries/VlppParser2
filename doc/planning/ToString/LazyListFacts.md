# LazyList enumeration and evaluation

The [Prelude](MiniHaskell.md#lists) binds the coroutine implementation of `vl::collections::LazyList<T>` in [`<VlppParser2 repo>/Import/Vlpp.h`](../../../Import/Vlpp.h). The source declarations and reader types live in `<Vlpp repo>/Source/Collections/OperationEnumerable.h`. The operators live in `<Vlpp repo>/Source/Collections/Operation.h`.

## Independent readers and shared results

Each traversal starts at the beginning with its own position. The source determines whether two traversals recompute or share values.

| Source | What a new reader does |
| --- | --- |
| A collection viewed through `From(collection)` | Reads the collection from the start. The view can borrow the collection. |
| A query such as `xs.Select(f)` or a `CoroutineEnumerable<T>` constructed with a factory returning `CoroutineEnumerator<T>` | Creates a suspended reader for this traversal. Its first `Next()` starts the computation. The selector can run again on the next traversal. |
| A function that uses `co_yield` and directly returns `LazyList<T>` or `CoroutineEnumerable<T>` | Replays the prefix already produced by a single shared coroutine. Reading beyond the cached prefix resumes that producer. |

For example, read two items, then start another reader and request three. A factory can compute the first two results twice. A directly returned coroutine produces three results in total. Its replay state keeps those values and any terminal exception for later readers. A reader reaching the failure position observes the same exception.

`vl::collections::IEnumerator<T>` in `<Vlpp repo>/Source/Collections/Interfaces.h` exposes `Current()`, `Index()`, `Next()` and `Evaluated()`. The interface has no `Clone()` or `Reset()`. `Repeat` traverses its input again for each repetition. A repeated direct coroutine therefore reuses the values that have already been produced.

The independent reader, interleaved replay, early release and exception cases are exercised in `<Vlpp repo>/Test/Source/TestList_LoopFrom_LazyList.cpp`.

## When operators inspect their inputs

| Expression | Work performed |
| --- | --- |
| `xs.Select(f).First()` | Calls the selector on the first item of a nonempty input. |
| `xs.SelectMany(f).First()` | Visits outer items until an inner sequence yields its first value. Later outer items remain untouched. |
| `xs.All(p)`, `xs.Any(p)` | Stop at the first false or first true result, respectively. Empty input gives `true` for `All` and `false` for `Any`. |
| `xs.IsEmpty()` | Uses a known count when available or requests at most the first item. |
| `xs.GroupBy(key)` | Defers work until traversal. The first group requires reading the entire input. Groups follow the order of first key occurrence. |
| `xs.OrderBy(cmp)`, `xs.OrderByKey(key)`, `xs.OrderBySelf()`, `xs.Reverse()` | Snapshot the input when the operator is called. |
| `xs.Intersect(ys)`, `xs.Except(ys)` | Snapshot the right operand when called and filter the left operand during traversal. |
| `xs.Evaluate()`, `xs.Evaluate(true)` | The default can reuse an evaluated source. The forced form copies the elements into owned storage. |

## Consequences for the printers

In the [JSON example](Examples.md#json), the compactness test for `[[1], 2, 3]` stops after examining `[1]`. The subsequent `Select visitor xs` traverses all three children from the beginning. In the [XML example](Examples.md#xml), `SelectMany Fragment (Select emit xs)` can supply output from the first child before invoking the visitor for the next child. Each visit returns a finished string. Only the surrounding list defers work on the remaining children.

A reader's `Current()` reference is valid only until that reader advances or is destroyed. A deferred document that needs an AST node later must retain the node or copy the needed value. Copying a borrowed list view alone does not keep the underlying AST alive. A factory keeps its closure alive for its readers, so capturing [the visitor](PrinterFacts.md#visitor-ownership) and the owner of the input by value can retain both across suspensions.

## The cost of splitting a list

`LazyList<T>::Skip` in `<Vlpp repo>/Source/Collections/Operation.h` creates a new query. On traversal it opens a reader and skips the specified number of elements. The reader in `<Vlpp repo>/Source/Collections/OperationEnumerable.h` can jump to an index for an array. For a coroutine source it advances one element at a time.

Consider `ys = Select f [a, b, c]`. Testing `IsEmpty ys`, then evaluating `First ys`, then reading `First (Skip 1 ys)` uses three readers. The selector sees `a` three times and `b` once. A single reader can obtain the same head and next element by calling `Next()` twice. Repeatedly starting over at increasing offsets can turn a linear scan into quadratic work.

If a tail has two consumers, each must see the second element first. Advancing one shared reader for both would give the second consumer the wrong position. A directly returned coroutine can share produced values through replay, at the cost of retaining them. The [proposed code for `Join`](MiniHaskell.md#compiling-list-patterns) takes advantage of a single forward use of the tail.
