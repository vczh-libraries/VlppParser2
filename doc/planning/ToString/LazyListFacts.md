# LazyList enumeration and evaluation

## Repeated enumeration

`vl::collections::LazyList<T>` in [`<VlppParser2 repo>/Import/Vlpp.h`](../../../Import/Vlpp.h) holds an enumerator prototype. `CreateEnumerator()` clones that prototype. Two traversals can therefore advance independently, and a deferred computation such as `Select` can run again during the second traversal.

The `vl::collections::IEnumerator<T>` contract also covers an enumeration already in progress. After reading the first two elements of `[a, b, c]`, a clone has the same current value `b`. Advancing the clone to `c` leaves the original at `b`. Calling `Reset()` on the clone lets it start again at `a`. The interface is defined in `<Vlpp repo>/Source/Collections/Interfaces.h`.

## Callers of Clone and Reset

The following cases distinguish starting another traversal from continuing at an existing position. They come from a source search across the 17 local repositories, counting imported and amalgamated copies only once.

| Caller | State required |
| --- | --- |
| `LazyList<T>::xs()` in `<Vlpp repo>/Source/Collections/Operation.h` | Clones the stored prototype. The list shares this prototype across copies and never advances it itself. Its public constructors can also accept an existing enumerator. |
| `RepeatEnumerator<T>::Next()` in `<Vlpp repo>/Source/Collections/OperationSequence.h` | Calls `Reset()` when the input runs out. Each repetition starts at the beginning. |
| `TypedEnumerator<T>` in `<VlppReflection repo>/Source/Reflection/Wrappers/ContainerWrappers.h` | Calls its own `Reset()` during construction to create the underlying enumerator. Its `Clone()` implementation obtains a new enumerator and advances it to the saved index. |
| `CppTokenReader` in `<Document repo>/Tools/CppDoc/Core/Source/Lexer.cpp` | Clones a live `IEnumerator<RegexToken>`. The original reader continues scanning while a second reader retains a position for deferred parsing. |

The other calls in Vlpp collection operators propagate a clone or reset to their inputs. These operators are `Concat`, `Pairwise`, `Select`, `Where`, `Take`, `Skip`, `Repeat`, `Distinct` and the shared `Intersect` / `Except` implementation. The generic checks in `<Vlpp repo>/Test/Source/AssertCollection.h` exercise cloning before and after the first item and resetting both the original and the clone.

### An independent pass from the beginning

When copying a `LazyList<T>` into an `Array<T>`, `CopyFromAlgorithm<Ds, Ss, true, false>` in `<Vlpp repo>/Source/Collections/OperationCopyFrom.h` calls `CreateEnumerator()` twice. The first pass counts the items. The second fills the resized destination. A single exhausted enumerator cannot supply both passes.

The lifetime of the source also matters. The pointer overload of `From(begin, end)` in `<Vlpp repo>/Source/Collections/Operation.h` converts a temporary `FromIteratorEnumerable` to a lazy list. Its enumerator in `<Vlpp repo>/Source/Collections/OperationSequence.h` stores the iterators by value. The temporary wrapper is gone when the caller starts iterating.

Workflow already supports repeated enumeration of a coroutine. In `<Workflow repo>/Source/Library/WfLibraryPredefined.cpp`, `CoroutineEnumerable::CreateEnumerator()` gives each new enumerator the creator function. The first `Next()` creates that enumerator's coroutine. The reflected `IValueEnumerator` in `<VlppReflection repo>/Source/Reflection/Predefined/PredefinedTypes.h` exposes only `GetCurrent()`, `GetIndex()` and `Next()`.

### Continuing at a token boundary

In `<Document repo>/Tools/CppDoc/Core/Source/Parser_Declaration_FuncVar_Func.cpp`, `DelayParseFunctionStatement` saves a copy of the cursor before skipping the function body. `CppTokenCursor::Clone` copies both the cached cursor chain and the underlying reader. Later, `EnsureFunctionBodyParsed` in `<Document repo>/Tools/CppDoc/Core/Source/Parser.cpp` resumes at the saved cursor and checks the ending position.

In `<VlppRegex repo>/Source/Regex/RegexTokens.cpp`, `RegexTokenEnumerator<T>` implements `Clone()` by copying the pending token, input position and coordinates. The lexer itself never calls `Clone()`. The only direct call within VlppRegex is in `<VlppRegex repo>/Test/Source/TestLexerExtended.cpp`.

For input `??\n/*x*/!7`, the first `Next()` returns the invalid run `??\n` after reading the comment ahead. The test callback extends the comment through `!`, changes its kind to `Modified` and marks it incomplete. The test clones the enumerator at that point. Both readers see the edited token followed by `7`, with a single callback visit to the comment. A separate `ReadToEnd` pass checks that the discard predicate sees the edited kind.

In the same implementation, `Reset()` rewinds the input pointer, clears the pending-token flag and resets the index. It leaves `rowStart` and `columnStart` unchanged. After reading a one-character token `a` and resetting, the next `a` starts at column 1. A new enumerator starts at column 0.

## When operators inspect their inputs

The following behavior comes from `<Vlpp repo>/Source/Collections/Operation.h` and the copy in [`<VlppParser2 repo>/Import/Vlpp.h`](../../../Import/Vlpp.h).

| Expression | Work performed |
| --- | --- |
| `xs.Select(f).First()` | On a nonempty input, the selector runs on the first item only. |
| `xs.SelectMany(f).First()` | `SelectMany` uses `Aggregate` to concatenate the results. It calls `f` for every outer item before `First` requests an inner item. |
| `xs.All(p)` and `xs.Any(p)` | Both use `Select(p).Aggregate(...)`. They call `p` on every item, even after the answer is known. |

For comparison, `JsonIsCompactVisitor` in [`<VlppParser2 repo>/Source/Json/GlrJson.cpp`](../../../Source/Json/GlrJson.cpp) stops checking the direct children of a container as soon as it finds a nonempty array or object. For `[[1], 2, 3]`, the outer compactness check examines only `[1]`. Printing still visits all three children.
