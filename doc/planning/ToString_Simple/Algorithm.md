# Choosing syntax from an AST

Given `Mul(Add(a, b), c)`, print **`(a + b) * c`**. The first pair makes the sum a legal operand of multiplication. The other pairs in `(((a) + b)) * c` can go. Removing every pair gives `a + b * c`, a perfectly valid program with the wrong tree. In Workflow, `(a + b)c` is invalid and `(a + b)(c)` is a call.

For each occurrence, ask **which spellings survive in this grammar context and reproduce the requested AST?** The left operand of `*` must admit the sum. The `then` branch of an outer `if` must leave the following `else` for its parent. Both decisions depend on the rule at the call site and on what the child can consume there.

This is a proposed generation algorithm. Start with the [round-trip contract](#what-counts-as-a-solution) and the [writes made by the grammar](#reading-the-grammar-backwards). Then [infer the context](#checking-a-child-in-context), [choose grouping](#choosing-the-fewest-grouping-pairs), [preserve token boundaries](#automatic-separation) and [report unresolved choices](#what-the-generator-should-report). The [checks](#checking-the-algorithm) use separate models and the existing C++ parsers.

## What counts as a solution

Fix the entry rule, target tree `T` and formatting options. Let `P` be the result of parsing the complete output under the same entry, after [priority competitions](../../RuntimeParsing.md#priority-competitions) and AST assembly. Lexer errors, recovery, failed assembly and parser exceptions all disqualify a spelling.

**The default is `P == T`.** Compare concrete classes, enum and token values, absent fields, children and ordered lists recursively. Ignore source positions, object identity and discarded layout. Compare escaped data after the public decoding step. An application that normalizes data must name its target first. For example, XML derives the closing name from the chosen element form and compares [runs of text](Examples.md#adjacent-xml-text). InstanceQuery can compare [cascade steps](Examples.md#cascade-grouping) in order. Keep these equivalences local to the application that requests them.

To obtain `T`, follow enabled, populated [`desugar` links](#selecting-after-desugaring) and then apply any [unique placement of a distinct list suffix](#a-list-with-a-distinct-final-item). Compare the grammar-owned fields of the resulting tree. Compiler caches used to find it are outside the comparison. Keeping a populated expansion disabled requests the original syntax.

Apply the same contract to [compiler-built Workflow trees](Workflow.md#printing-compiler-built-trees). The [open issue for synthetic identifiers](README.md#known-issue) concerns diagnostic output that may be impossible to reparse. It grants no general exemption for compiler-built input.

| What happened during parsing? | Example | What the printer must preserve |
| --- | --- | --- |
| Several strings give one tree | `a`, `(a)`, `((a))` | Pick a canonical spelling in context. |
| A priority selected one interpretation | [Dangling `else`](#dangling-else-with-a-preferred-optional) | Preserve the winner. A discarded derivation cannot count as a candidate. |
| The parser retained several interpretations | [`a++` in GenericAmbiguity](#printing-a-preserved-ambiguity) | Preserve the local `ToResolve` node when it is part of the target. |
| The application already selected a candidate | `Increment(a)` extracted from `ExprToResolve` | Require the selected tree as the [actual parse result](#after-the-application-selects-a-candidate). |
| The parser cannot return the ambiguity | [`a in b and c` in Workflow](#when-a-child-can-take-the-next-operator) | Find a spelling that selects the intended tree or report failure. |

If no complete input can produce the effective tree under the selected entry, the generated printer raises [`PrinterNoRepresentation` at runtime](Diagnostics.md#runtime-errors-for-unrepresentable-trees). Determine this from the grammar, parser priorities and AST assembly. A printer's formatting constraints can exclude otherwise valid spellings and require a separate diagnostic.

### Printing a preserved ambiguity

The [GenericAmbiguity grammar](../../../Test/Source/GenericAmbiguity/Syntax/Syntax.txt) declares [`@ambiguous class Expr`](../../../Test/Source/GenericAmbiguity/Syntax/Ast.txt). Its [lexer](../../../Test/Source/GenericAmbiguity/Syntax/Lexer.txt) reads two plus tokens in `a++`.

```text
Exp2
    ::= !Exp1
    ::= Exp2:expr "+" as PostfixExpr {op = Add}
    ::= Exp2:expr "+" "+" as PostfixExpr {op = Increment}
    ...
```

The [actual result](../../../Test/ParserLog/Generated-GenericAmbiguity/Output%5BAmbiguity_Increment%5D.json) has one `Module` whose `expr` is

```text
ExprToResolve([Increment(a), Add(Add(a))])
```

Printing **`a++`** is an exact round trip for this target. The wrapper is created by [ambiguity assembly](../../AmbiguityAndAstExecution.md#local-ambiguity-in-the-returned-ast). It has no clause of its own. At the affected occurrence find **one shared spelling** for all candidates under the same requested rule. Check that the surviving parses produce exactly the requested wrapper and candidate list, including the absence of extra candidates. Emit that token range once. Picking the first candidate's preferred spelling can lose the others.

For example, `(a+)+` preserves only `Add(Add(a))`. The candidates `Add(Add(a))` and `Add(Add(b))` can each be printed exactly in isolation. An edited wrapper containing both has no common identifier spelling. For [`Func(a++, b++)`](../../../Test/ParserLog/Generated-GenericAmbiguity/Output%5BAmbiguity_CallWithIncrement%5D.json), handle two independent local wrappers in their argument slots. There is no need to build four copies of the call. In [`Func(a < b, c > (d))`](../../../Test/ParserLog/Generated-GenericAmbiguity/Output%5BAmbiguity_CallWithComparison%5D.json), the competing parses disagree on the number of arguments, so the shared spelling must cover the call.

#### Checking a common spelling

Distinguish two decisions. Several clauses can encode one object, in which case a preference can choose a clause. A [generated `ToResolve` class](../../../Source/Ast/AstSymbol.cpp#L198) stores several interpretations of one occurrence. Every candidate constrains that occurrence. A preference cannot discard any of them.

1. Match each candidate under the same incoming rule and continuation. Keep derivations that can coexist with other candidates. Requiring each candidate to round-trip alone at this step would eliminate `Increment(a)`.
2. Advance the alternatives together by visible token kind and spelling. Keep the origins of each aligned token in every branch. For the two postfix derivations the aligned sequence is `ID(x) "+" "+"`. Generate a test that both captured names equal `x`. Grouping the inner addition produces an unmatched `(` and drops that plan. Different numbers of child calls are legal if the terminals align.
3. Verify the result of the whole sequence in context. Check parser priorities, the wrapper location and class, candidate order, multiplicities and nested wrappers. Matching the requested derivations proves their presence only. An extra surviving candidate also fails the check. Require one compatible layout, including any visible insertions requested by different emitting rules. Apply printing preferences only to complete shared plans.
4. Emit the winning text once with [markers from all branches](Generation.md#markers-for-shared-text). On `a++`, both top candidate nodes and the wrapper cover `[0,2]`. The inner addition covers `[0,1]`. Both references and their name tokens cover `[0,0]`.

Generate these tests for families whose possible continuations and competing derivations can be established statically. For example, a complete `Module` containing a single identifier followed by exactly two plus tokens has just the two postfix derivations above. The same argument does not cover an arbitrary longer postfix chain. If the analysis cannot establish the complete result for a required family, issue [`PrinterAnalysisIncomplete`](Diagnostics.md#when-to-ask-for-a-choice) at generation unless a typed override owns the occurrence. If the two captured identifiers in an edited wrapper disagree, the generated check raises `PrinterNoRepresentation` at runtime before output. Never search by repeatedly running the parser at print time.

### After the application selects a candidate

Every derivation of `Increment(a)` ends in `Exp2 "+" "+"`. Replacing that step with two postfix `Add` steps derives the same tokens at the same site. Whitespace in `a+ +`, grouping the operand in `(a)++` and enclosing the result in `(a++)` all preserve the ambiguity.

| Target | Output | Result |
| --- | --- | --- |
| The full `ExprToResolve` above | `a++` | Exact, both candidates survive. |
| Only `Add(Add(a))` | `(a+)+` | Exact, only the requested candidate survives. |
| Only `Increment(a)` | No output | Raise `PrinterNoRepresentation` at runtime. |

An application resolver may select `Increment(a)` from the returned wrapper. The printer checks the parser's result before any application selection. Merely finding `T` in `Candidates(P)` cannot satisfy this check. A caller that wants `a++` can supply the complete wrapper.

## Reading the grammar backwards

Work on [validated, switch-specialized syntax](../../SyntaxValidation.md) before [automaton construction](../../AutomatonConstruction.md). Retain source locations, clause boundaries, output hints and the correspondence between a repetition and its separator. A switch specialization is part of the requested rule. Keep a parser view with hints erased and a printer view with hints intact. Preserve the source choice that owns each `@prefer` through specialization, partial expansion and the lowering of alternatives.

For each entry, build a table indexed by **requested rule and concrete AST class**. A cell contains alternatives with field constraints, child requests and a sequence of output operations. Record each call site. Two occurrences of the same field type can require different rules.

| Forward syntax | Evidence available to the printer |
| --- | --- |
| `as C` | Construct exactly `C`. A common return base alone cannot identify this clause. |
| `{op = Mul}` | Require the resulting enum to be `Mul`. |
| `as partial C` | Compose that rule's writes and literals into the same object at the call site. |
| `!R` | Use the current object for `R`. Retain surrounding captures, assignments and tokens. |
| `R:f` | Require the child and request **`R`** for it. For an array consume its next element. |
| `NAME:f` | Require a spelling accepted in that token position. For `@escaping`, use the [prepared spelling](Generation.md#preparing-the-ast). |
| `"true"`, `'a'` | The [fixed or conditional literal](../../SyntaxValidation.md) supplies a known spelling even without a field. |
| `[S]` | Compare complete paths, including what would remain unassigned on a skipped path. Omit an [AST-neutral optional](#the-optional-colon) by default. |
| `@prefer` | Favor a marked clause, alternative arm or optional body among the [safe completions of this choice](#applying-printer-preferences). |
| `{A ; B}` | Match the first item, then zero or more separator and item pairs, or match nothing. A [printer-only separator](Generation.md#printer-only-separators) consumes no AST data. |

### Accumulate the whole object's writes

A local check on a child rule can reject a valid tree. In [InstanceQuery](Facts.md#instancequery), the following abbreviated path constructs **one** `PrimaryQuery`.

```text
QPrimary           ::= "//" !QPrimaryAttributed {childOption = Indirect}
QPrimaryAttributed ::= "@" [NAME:attributeName] ":" !QPrimaryFragment
                       {attributeNameOption = Specified}
QPrimaryFragment   ::= NAME:typeName ["." NAME:referenceName] as PrimaryQuery
                       {typeNameOption = Specified}
```

The three enum values and the tokens `slot`, `Button`, `ok` select `//@slot:Button.ok`. The fragment alone cannot account for the child or attribute options. Conversely, `!QPrimaryAttributed` does not make the leading `"//"` optional. Reuse can **modify** the returned object.

Model the writes in assembler order. In [Feature_FA](../../../Test/Source/Feature_FA/Syntax/Syntax.txt), `[FaPrefix] 'a' as FaFeature {fa ?= A}` has a prefix that sets `fa = B`. The weak assignment fills only an unassigned field. The inverse of `B` therefore prints `field_assignment b a`, and `A` prints `field_assignment a`. Requiring both `B` and `A` would incorrectly discard the first path. A second strong write fails [assembly](../../../Source/AstBase.h).

Only after composing the complete object can we check that every grammar-owned field is explained. Require unassigned fields to retain their parser defaults. Exclude application caches and explicitly redirected fields according to their contracts. An absent optional child, an empty list and a present token whose decoded value is empty are three different cases.

### The optional colon

The [current Workflow grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) contains

```text
[":" {_Type:baseTypes ; ","}]
```

| `baseTypes` | Skip the optional | Take the optional |
| --- | --- | --- |
| `[]` | `class C {}` | `class C : {}` |
| `[B]` | Reject, leaves `B` unused | `class C : B {}` |
| `[B, D]` | Reject, leaves two items unused | `class C : B, D {}` |

Only the empty list permits both paths. Taking the optional writes no fields and advances no cursors in this case. The AST has no presence bit for `:`. **Omit the optional by default**, giving `class C {}` without a diagnostic. With one or more bases the skip path fails and the printer must emit the colon. The same rule handles `baseConstructorCalls` in `_Constructor`.

To request the bare colon for an empty list, mark the optional in `Syntax.txt`.

```text
[@prefer ":" {_Type:baseTypes ; ","}]
```

Both versions accept exactly the same inputs. The marker changes only which spelling the printer emits when both survive. The test depends on the actual list at this occurrence, even though the optional contains a field capture.

If a bare colon is a grammar bug, require the first element inside the optional.

```text
[":" _Type:baseTypes {"," _Type:baseTypes}]
```

Now the skip path requires zero elements and the take path requires at least one. This edit changes the input language. The [Workflow listing](Workflow.md#declarations) keeps the original grammar. The [constructor and class overrides](Workflow.md#what-still-needs-the-application) can follow the same omission rule while handling layout.

### Lists and alternatives

Use one cursor per repeated field for the current object. An alternative sees a copy of the incoming cursors. A successful path returns updated cursors. A complete plan must consume each occurrence exactly once, in the order of the effective list after [any forced placement](#a-list-with-a-distinct-final-item). Account for captures inside separators too.

- In [XML](../../../Source/Xml/Syntax/Syntax.txt), `{XInstruction:prologs | XComment:prologs}` chooses the branch from the next element's class. A single list preserves interleaving.
- In Workflow, `{_Declaration:declarations} [_StateMachine:declarations]` uses **one** cursor over the planned order. The ordinary declaration rule excludes state machines. Only the optional suffix can consume a surviving state machine.
- In `_StateMachine`, `{_StateInput:inputs | _StateDecl:states}` uses **two** cursors. If both lists are nonempty, either can advance first. Marking the first arm [prints inputs first](Diagnostics.md#two-lists-with-no-relative-order). The original interleaving is lost.

For one list, derive the accepted element sequences for each arm using the classes, enum tests and child-rule constraints above. A loop followed by a suffix needs a valid split. For example, `{Item:items} Last:items` may have to reserve the last element even if `Item` accepts it. A greedy loop can consume too much. For a finite set of element tests, a finite automaton over these tests can identify legal splits and detect overlapping output paths. Retain the split's output operations when merging states.

A parser loop can consume tokens without consuming AST data, as in `{","}`. In reverse this gives unbounded choices for the same object. Detect a repeatable path with no field or cursor progress and require an explicit policy before generating a loop. A separator may supply progress even when the item alone does not.

### A list with a distinct final item

Consider `{A:items} [B:items]`. Compute the possible concrete results of `A` and `B`, including reuse and partial rules. If the sets are disjoint and this is the only placement in the enclosing syntax, the grammar fixes which items belong to each part. After splicing enabled expansions, scan the occurrences once. Retain the `A` items in their existing order and reserve the sole `B` item, if any, for the suffix. Carry the original node, index and expansion origins with each item. The stored array stays intact.

Use this planned order for matching, layout, markers and round-trip comparison. For [Workflow class members](Workflow.md#an-implicit-constructor-after-a-state-machine), `[field, machine, constructor]` has the unique placement `[field, constructor, machine]`. Two surviving machines exceed the capacity of the suffix. If no other complete plan fits, that input raises [`PrinterNoRepresentation`](Diagnostics.md#runtime-errors-for-unrepresentable-trees).

Derive the placement from the captures and accepted classes. It needs no language-specific predicate or `@prefer`. Preserve the existing sequence for overlapping item classes, alternatives within a single repetition such as XML prologs, or any case where the grammar admits different placements.

**Satisfy the grammar first, then preserve the order of the remaining items.** Suppose the stored list is `[X, A2]` and `X` expands to `[A1, B]`. Moving `B` to the only legal suffix gives `[A1, A2, B]` even though it separates the replacements of `X`. If the three items print as `a,c,b` with comma separators, the inclusive range of `X` is `[0,4]`. It spans `A2`, which retains its own range `[2,2]` and its original parent. Range bookkeeping cannot veto the move.

## Selecting after desugaring

Resolve the [replacement field](Generation.md#desugaring) before looking up a body by concrete class. For a **single pointer**, keep the incoming rule and continuation. The parent may have several possible child rules, so test the replacement against each viable slot before committing to an alternative. For an **array**, [rebuild the parent's logical sequence](#splicing-an-array-into-its-parent) before assigning any item to a slot.

```text
planOccurrence(original, requested, continuation, inherited):
    node = original
    while a pointer desugar declaration applies to node:
        if its condition is false or its field is null: break
        remember node as the origin of this replacement
        node = the field value
        reject a cycle on this active path
    local = applyCommonBlock(requested, inherited)
    local = applyFirstMatchingBranchOrFallback(requested, node, local)
    plans = match(node, requested, continuation, local)
    return plans with the original range markers around the replacement
```

Follow replacements once per occurrence. Each rule invocation then applies its [common block and guards](Generation.md#formatting-scope) before testing `wrap class` and dispatching `format` for the effective node. Reuse and grouping stay within the same occurrence. A disabled or null link falls through to ordinary printing of the current node, including its overrides. A taken link commits to the replacement. If it cannot fit, try another legal parent plan or report the failed request. Falling back to the original spelling here would silently change the selected target.

Two [Workflow cases](Facts.md#workflow-expansion-fields) illustrate different effects.

| Incoming request | Before expansion | After expansion |
| --- | --- | --- |
| `_Exp2` for the right operand of `&` | A format string fits directly as a primitive. | The [new binary expression](Examples.md#printing-an-expanded-expression) needs a group. Recompute both its precedence and the boundary exposed to the parent. |
| `_FunctionStat` for a function body | A coroutine provider takes the `!_CoProvider` arm. | Its replacement block takes the `!_Block` arm. Committing to `_CoProvider` first would reject a valid function. |

A caller explicitly asking for `_CoProvider` alone cannot print that block under the same rule. A convenience API that accepts any statement can select an entry from the effective node, using `_Statement` for the block. Preserve a caller's explicit entry choice.

Use the effective subtree for operand states and grouping costs. Keep replaced nodes on the active path until the selected subtree is complete. A later sibling can reuse the same object. Cache decisions with the requested context and relevant option values. When emitting, open the original ranges from outermost to innermost, print the selected node once with its own markers, then close in reverse order. The original and replacement can share the same span including necessary parentheses. Skipped children emit no tokens or range events.

### Splicing an array into its parent

For `desugar C.children;`, the occurrence being replaced is the **owner** of `children`. If a parent holds `[A, X, D]` and `X.children` holds `[B, C]`, its effective array is `[A, B, C, D]`. The [container check](Diagnostics.md#checking-array-replacements) ensures that every occurrence of this owner has an array to receive the new items.

```text
expandItem(node, inherited, origins):
    reject a cycle on the active occurrence path
    link = applicable desugar declaration for node
    if link is absent, disabled, null or empty:
        yield (node, origins)
    else if link is a pointer:
        expandItem(link.value, inherited, origins + node)
    else:
        for child in link.value in order:
            expandItem(child, inherited, origins + node)
```

Concatenate these results for all elements of **one field** in the parent's formatting scope. Keep the original AST intact. After placing any distinct suffix, use the same sequence for every count, presence test, cursor, split and child request involving that field. A yielded occurrence is already resolved. Keep its origin path active when descending into its children. A cyclic expansion is invalid even when the field's declared type allows recursion.

For [Workflow class members](Workflow.md#printing-declaration-lists), a state machine can expand to ordinary declarations. Apply [forced placement](#a-list-with-a-distinct-final-item) after splicing. Moving a machine before expanding it could change the relative order of ordinary declarations.

The parent supplies one separator per gap in the resulting sequence. With comma separation the example prints `A, B, C, D`. The range of `X` covers `B, C`, excluding both outside separators. For each origin occurrence, find its first and last replacements **in final output order** and bracket that interval. This also works for [separated replacements](#a-list-with-a-distinct-final-item). Pair [markers by occurrence](Generation.md#markers-for-shared-text) even when intervals overlap. A [format override](Generation.md#custom-printing) receives the same planned items and origins. An override for `X` itself runs only if `X` survives.

## Checking a child in context

An AST class answers only part of the selection question. At each occurrence the parent also supplies a **requested rule** and a **continuation**, the syntax that may follow that occurrence. Retain the rule after switch specialization. A continuation can extend into an ancestor when an enclosing rule can finish without consuming another token.

| Occurrence | Constraint from the parent | Evidence needed from the child |
| --- | --- | --- |
| Left side of `*` | Must fit `_Exp2` | Is the addition body reachable directly? |
| Right side of `-` | Must fit `_Exp2` even though the left side uses `_Exp3` | Can another subtraction appear there? |
| Left side of `and` | The following `and` must stay outside the child | Can an exposed collection absorb it? |
| `then` branch before `else` | The parent must retain this `else` | Can an inner preferred optional take it? |

For each admissible body, request plans for its child occurrences. Each plan describes its output operations and just enough information about its boundaries to test enclosing choices. Use the same three steps in all four rows.

1. Check whether the requested rule admits the body directly or through a grouping production. Preserve the rule requested inside a group.
2. Combine child plans with the surrounding tokens. Check which derivations survive the parent's continuation and the parser's priorities. Retain the alternatives needed by the [round-trip contract](#what-counts-as-a-solution).
3. Keep alternatives whose observable boundaries differ until the enclosing context can decide between them. A more expensive spelling of a child can make the parent printable. [Compare costs](#choosing-the-fewest-grouping-pairs) only between plans interchangeable in that context.

The grammar determines what information to retain. An ordinary precedence ladder needs the operand rule. A preferred optional in the statement example needs one additional bit. The [infix fragment](#a-finite-algorithm-for-the-infix-fragment) uses three states. These are separate derivations of the same selection procedure.

### Why parentheses can disappear

Consider three clauses from [Workflow expressions](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt).

```text
    ::= "(" !_Expression ")"
    ::= "[" _Expression:body "]" as OrderedLambdaExpression
    ::= _ExpPrimitive:function "(" [_Expression:arguments {"," _Expression:arguments}] ")"
        as CallExpression
```

The first clause consumes two literals and returns the very object produced by `_Expression`. It creates no node, captures no other data and assigns no field. That is the evidence for treating the pair as grouping. The second constructs a lambda. The third constructs a call even when its argument list is empty. Erasing either of those delimiters can change the tree. The character `(` alone tells us nothing.

Recognize two kinds of paths after composing partial and reuse effects.

1. **Forwarding**. A bare `!S` with no other observable effect lets a request for `R` use the direct bodies of `S`. Compute reachability through these edges, including the starting rule. Iterate to a fixed point.
2. **Grouping**. A reachable `"(" !S ")"` with the identity effect above lets the printer surround one rendering under `S`. Record both the outer position and the inner rule. Prove separately that the delimiters isolate that occurrence in the surrounding grammar.

Preserve any formatting, field-origin or callback effects along a path. Do not silently contract a reuse that changes them. A different pair of delimiters returning the same object is another candidate. The grammar alone may give no reason to prefer one spelling.

Write `direct(R, body)` when the rule defining the chosen body occurs in the forwarding closure of `R`. Keep the grouping edges out of this closure. Otherwise `_ExpPrimitive` would appear to accept every expression directly, destroying exactly the precedence information we want.

### Adding parentheses can introduce ambiguity

The identity proof applies **inside the grouping clause**. The enclosing rule can still interpret the opening parenthesis as part of something else. Consider two [Workflow constructor arguments](Workflow.md#constructor-separators).

| Text | Possible argument lists |
| --- | --- |
| `{a b}` | `[a, b]` |
| `{a (b)}` | `[a, b]` or `[Call(a, b)]` |
| `{(a) (b)}` | The same two interpretations |
| `{a; b;}` | `[a, b]` |

The existing parser rejects both middle rows as ambiguous. A space cannot stop the call production. Even wrapping **every** argument fails here. Choosing the semicolon arm establishes the argument boundaries. This is why a printer must consider the enclosing alternative together with the placement of groups.

### Deriving precedence from operand rules

Here is the relevant part of the ladder. The rest of each rule is omitted.

```text
_ExpPrimitive ::= "(" !_Expression ")"
_Exp0         ::= !_ExpPrimitive
_Exp1         ::= !_Exp0
_Exp2         ::= !_Exp1
              ::= _Exp2:first "*" _Exp1:second as BinaryExpression {op = Mul}
_Exp3         ::= !_Exp2
              ::= _Exp3:first "+" _Exp2:second as BinaryExpression {op = Add}
              ::= _Exp3:first "-" _Exp2:second as BinaryExpression {op = Sub}
_Exp11        ::= !_Exp10
              ::= _Exp10:first "=" _Exp11:second as BinaryExpression {op = Assign}
_Expression   ::= !_Exp11
```

For `Mul(Add(a, b), c)` the root requests `_Expression`. Its forwarding closure reaches the multiplication body in `_Exp2`. That body requests `_Exp2` for `first` and `_Exp1` for `second`.

- The left request reaches `_Exp2`, `_Exp1`, `_Exp0` and `_ExpPrimitive`. None defines addition. The grouping edge in `_ExpPrimitive` reopens `_Expression`, which reaches `_Exp3`. Emit `(a + b)`.
- The right request reaches the name body in `_ExpPrimitive` directly. Emit `c`.

This proves that one pair is necessary and sufficient for this tree in the arithmetic fragment. Grouping the entire product leaves the left request unchanged.

| Target | Minimal spelling | Deciding fact |
| --- | --- | --- |
| `Add(a, Mul(b, c))` | `a + b * c` | The right slot already admits multiplication. |
| `Sub(Sub(a, b), c)` | `a - b - c` | The left slot admits another subtraction. |
| `Sub(a, Sub(b, c))` | `a - (b - c)` | The right slot stops at `_Exp2`. |
| `Add(a, Add(b, c))` | `a + (b + c)` | Even an algebraically associative operator must preserve the AST. |
| `Assign(a, Assign(b, c))` | `a = b = c` | The right slot admits assignment. |
| `Assign(Assign(a, b), c)` | `(a = b) = c` | The left slot stops at `_Exp10`. This is a syntax test only. |
| `Exp(a, Exp(b, c))` | `a ^ (b ^ c)` | Workflow's `^` recurses on the left. |
| `Index(Add(a, b), Add(c, d))` | `(a + b)[c + d]` | The receiver requires a primitive. The index is a delimited full expression. |
| `If(If(a,b,c),d,e)` | `(a ? b : c) ? d : e` | Only the condition stops at `_Exp9`. Both branches admit `_Exp10`. |

The same analysis gives `(/A + /B) * /C` and `/A + /B * /C` in [InstanceQuery](Examples.md#instancequery). Its grouping clause is `"(" !QueryRoot ")"` in `QPrimary`. The [BinaryOp test grammar](../../../Test/Source/BinaryOp/Syntax/Syntax.txt) uses `Exp6` for the inner rule. No rule name, operator spelling or numeric suffix needs a built-in precedence.

### When a child can take the next operator

Direct reachability proves that the desired derivation exists. A GLR parser can still find **another** derivation of the same tokens. Workflow has this production in `_ExpPrimitive`.

```text
    ::= _ExpPrimitive:element _SetTestingOperator _Expression:collection
        as SetTestingExpression
```

The result fits every ordinary operand position. Its last child can also take a [full expression](../../../.github/KnowledgeBase/manual/workflow/lang/expr_precedences.md#1). For `a in b and c`, the two checks below both succeed.

| Proposed root | Why the child fits directly | Safe output |
| --- | --- | --- |
| `And(In(a,b),c)` | The left operand of `and` reaches `_ExpPrimitive`. | `(a in b) and c` |
| `In(a,And(b,c))` | The collection reaches the body of `and`. | `a in (b and c)` |

The existing parser rejects both `a in b and c` and `(a in b and c)` as ambiguous. Enclosing the collection in the second row prevents `and c` from escaping. Looking only for a token **after** the current subtree misses this case at end of input.

The effect can pass through an ancestor. In `a + b in c + d`, the middle membership can take the last addition even though the immediate left child of that addition is itself an addition in the intended tree. Both `a + (b in c) + d` and `(a + b in c) + d` recover `Add(Add(a,In(b,c)),d)`.

There are also trees that need two independent decisions. For `And(In(a,And(b,c)),d)`, `(a in b and c) and d` is ambiguous inside the first pair. In `a in (b and c) and d`, the last operation can still enter the collection. Print **`(a in (b and c)) and d`**.

### Dangling else with a preferred optional

[IfElsePriority](../../../Test/Source/IfElsePriority/Syntax/Syntax.txt) expresses the preference directly in the grammar.

```text
If    ::= "if" "cond" "then" Stat:thenBranch +["else" Stat:elseBranch] as IfStat
Stat  ::= !Do
      ::= !Block
      ::= !If
Do    ::= "do" ";" as DoStat
Block ::= "{" {Stat:stats} "}" as BlockStat
```

Write `D` for a `DoStat`, `I(t,e)` for an `IfStat` and `-` for an absent branch. The grammar admits two placements of the optional before priority is applied. **The `+[]` parser returns exactly one tree.**

```text
if cond then if cond then do; else do;
```

| Target | What happens to the only `else` |
| --- | --- |
| `I(I(D,D),-)` | The inner optional takes it. This is the [actual parser result](../../../Test/ParserLog/Generated-IfElsePriority/Output%5BIfElseSwitch2%5D.json) for this statement. |
| `I(I(D,-),D)` | The outer optional needs it. The inner take wins over the skip required by this tree. |

There is no `StatToResolve` containing both. The [competition](../../RuntimeParsing.md#priority-competitions) has already removed the second interpretation. A bare child fits `Stat` in both rows, so a check of the requested rule alone misses the problem.

#### Deriving the test from a preferred optional

Recognize a trailing [preferred optional](../../AutomatonConstruction.md#priority-optionals) of the form `R:t +["k" R:e]` in a recursive family. The prefix introducing the construct must be distinguishable. Here the optional starts with a distinct token and its remainder is the same statement language at every competing site. The alternative that takes the suffix can complete whenever the enclosing site could take it. Check these properties after expanding forwarding and partial rules. The names `If`, `Stat` and `else` carry no special meaning.

For a valid spelling of a statement, let `canTakeElse` mean that appending `else` and a complete statement would let an optional **inside this spelling** take that suffix. Compute this bit on the chosen plan, from its right edge inwards.

| Selected plan | Required check | `canTakeElse` returned to the caller |
| --- | --- | --- |
| `Do` or a complete `Block` | Validate the contents independently. | False. The terminator or closing delimiter leaves no optional exposed. |
| `I(t,-)` | Validate `t`. | True. If `t` leaves the suffix free, this `if` takes it. |
| `I(t,e)` with `e` present | Require a plan for `t` with `canTakeElse == false`. | The bit from `e`. The current optional has been taken. |
| An identity group around a statement, if available | Validate the inner statement and the delimiters. | False if the closing delimiter shields the statement. |

Generate these transitions from the grammar. A skipped trailing preferred optional exposes its own suffix. A taken optional forwards the last child's exposure when nothing intervenes. Forwarding rules pass it through. A required closing token blocks exposure from the enclosed child. Follow nullable suffixes along all viable paths and keep distinct states when the paths differ. This is a fixed-point computation over the rule graph. Applying the transitions to a finite AST is a bottom-up pass.

The two-state test follows by induction. With no outer `else`, an unmatched `if` can remain exposed. When an outer `else` is present, any exposed inner optional can consume its entire suffix. Taking it beats skipping it in that invocation. Once the inner statement is closed, only the parent can take the suffix. If that suffix ends with another exposed statement, the same argument applies one level higher.

For example, the middle `if` below **already has an else**, but its last child can still take the final `else`.

```text
if cond then if cond then do; else if cond then do; else do;
```

Label the three `if` occurrences A, B and C from left to right. With `+[]`, B takes the first `else` and C takes the second. A has no `else`. The [unique result](../../../Test/Source/TestCase_IfElse/Output/IfElseSwitch4.json) is `I(I(D,I(D,D)),-)`. Here is the binding, with indentation for illustration.

```text
if cond then
    if cond then do;
    else
        if cond then do;
        else do;
```

If the target instead assigns the second `else` to A, B's plan ends in an unmatched C. The true bit propagates from C through B's `elseBranch`. A must reject that plan for its `thenBranch`. Testing only whether B has its own `elseBranch` would miss this conflict.

This derivation has limits. A general `+[]` expresses a preference among viable paths, and the favored path can fail later. If two occurrences start with the same token but accept different suffixes, a shared first token alone cannot prove the conflict. Retain more context or report that the generator cannot establish safety for those paths.

#### What grouping can repair

The same remedy as for `(a + b) * c` works **when the grammar supplies it**. Suppose a grammar had the following identity production in place of its ordinary block production.

```text
Stat ::= "{" !Stat "}"
```

Then `if cond then { if cond then do; } else do;` would recover `I(I(D,-),D)`. The braces hide the inner optional and return the same statement. The actual [`BlockStat`](../../../Test/Source/IfElsePriority/Syntax/Ast.txt) production instead constructs `I(Block([I(D,-)]),D)`. That spelling is exact for a tree already containing the block. For the block-free target, the author must allow a normalization that adds a block or provide a different grammar. Adding both brace productions with overlapping syntax would introduce another ambiguity.

[Workflow](Workflow.md#statements) already asks for `_Block:trueBranch`. Its [AST](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast/Statements.txt) declares the field as `Statement`, but every parsed true branch has the closing brace. Only the false branch admits an unbraced `else if` through `_ElseStat`. No extra grouping is needed for this case.

#### Reading the same constraint from ordinary rules

[IfElseSwitch](../../../Test/Source/IfElseSwitch/Syntax/Syntax.txt) expresses the same rule without `+[]`. Compare the two [specializations](../../../Test/Source/IfElseSwitch/Syntax/SyntaxRewritten.txt) for a nested `if` in the then branch. The `thenBranch` reference stays the same while the `ElseBranch` reference changes with the caller's setting.

```text
IfTail_SWITCH_0allow_half_if
  ::= If_SWITCH_0allow_half_if:thenBranch "else"
      ElseBranch_SWITCH_0allow_half_if as partial IfStat

IfTail_SWITCH_1allow_half_if
  ::= If_SWITCH_0allow_half_if:thenBranch "else"
      ElseBranch_SWITCH_1allow_half_if as partial IfStat
```

Both clauses require a closed then branch. The parser consumes `else` once along either path. The next token selects an alternative of the partial rule `ElseBranch`. A `do` or `{` selects the shared `OtherStat` clause. An `if` selects the `If` specialization that inherits the caller's setting.

With `allow_half_if` off, every exposed `if` along the else branch must have an `else`. The single `Stat` rule enables `allow_half_if` at module and block boundaries, where the end of the input or the closing brace protects the statement from an outside `else`.

The [manual grammar](../../../Test/Source/IfElseManual/Syntax/Syntax.txt) distinguishes three cases for an `IfStat` in the then branch. Only a `CompleteIf` permits the caller to print its own `else` immediately afterwards.

| Rule | Example | Where a following `else` binds |
| --- | --- | --- |
| `HalfIf` | `if cond then do;` | Inside this statement. The root has no `else`. |
| `IfWithOpenElse` | `if cond then do; else if cond then do;` | Inside the else branch, at the inner `if`. |
| `CompleteIf` | `if cond then do; else { if cond then do; }` | Outside this statement. Both branches are closed. |

`IfWithOpenElse` may end in another `IfWithOpenElse`. Following the else branches eventually reaches a `HalfIf`. This is why the printer can follow the requested rule at any depth. Testing only whether the root has an `elseBranch` would confuse the last two rows. The [three-grammar regression](Facts.md#three-grammars-for-dangling-else) shows how that changes the tree.

## Applying printer preferences

For a given target and caller, retain the complete plans that satisfy field, token, grouping and parser constraints. Keep each plan's decisions at the original sites in `Syntax.txt`. Erase `@prefer` when building the parser. In particular, `+[]` and `-[]` still determine which parses survive. A printer preference cannot bring back a losing parse.

Resolve choices from the outside in. At a given site and invocation, compare plans with the same decisions up to that site. If the preferred branch has a safe completion, keep the plans through that branch. Otherwise leave the remaining choices available. Apply the same test inside each surviving branch. A nested marker cannot choose its enclosing clause. Two occurrences of the same rule can make different decisions.

| Site in `Syntax.txt` | Decision |
| --- | --- |
| `::= @prefer ...` | Choose this clause among the eligible clauses of the rule. |
| `(@prefer A \| B)` or `(A \| @prefer B)` | Choose the marked arm at this particular alternative. |
| `[S]` | When taking `S` leaves the same effective fields and cursor positions as skipping it, choose omission if both paths are safe. |
| `[@prefer S]` or `[@prefer (A \| B)]` | Prefer presence when safe. In the second form, resolve the inner choice between `A` and `B` separately. |

Mark at most one sibling at a given choice. Grouping preserves the [site of each marker](Specification.md#bind-a-preference-to-its-choice). Separate markers can control nested choices. For example, suppose `";"` and `","` both finish the same node.

```text
End
    ::= @prefer "end" [@prefer (";" | @prefer ",")] as Stop
    ::= "stop" as Stop
    ;
```

For a `Stop` with all four spellings available, the clause selects `end`, the optional selects a suffix and the inner arm selects `,`. The result is `end,`. Removing the marker on the optional gives `end`. Keeping the optional marker but removing the arm marker leaves `end;` and `end,` tied. A choice depends on the location of the marker, so counting markers in a complete output would give the wrong answer.

Check the effect of an optional **at its boundary**. In `[Item:items] ";" {Item:items}`, moving an element across the semicolon advances a cursor in the optional. The two complete trees can be equal even though the optional contributes an item. The omission default alone cannot select that split.

For a loop, compare the arms anew at each iteration. `{@prefer _StateInput:inputs | _StateDecl:states}` consumes the next input whenever that can lead to a complete plan, then consumes states when the input list runs out. The marker supplies no iteration count. Reject a cycle that can repeatedly emit text without advancing the match. In particular, repeatedly choosing a transparent grouping clause around the same occurrence cannot serve as a termination strategy. Use `wrap class` to request a single grouping pair per occurrence.

## Choosing the fewest grouping pairs

Apply the following order to each occurrence.

1. Satisfy the field constraints and all explicit output requirements. Enforce the [round-trip contract](#what-counts-as-a-solution) in context, including priority and requested ambiguity nodes. If the analysis cannot establish safety, report that limitation separately.
2. Apply [local printer preferences and the optional default](#applying-printer-preferences) to the eligible paths. Merge plans with identical operations, including child requests, formatting scopes and range markers. If distinct non-grouping choices survive, ask for a policy.
3. For one chosen body and field mapping, minimize the number of **additional transparent grouping pairs** in the complete plan. Break ties by minimizing the sum of the sizes of the subtrees they enclose. Count AST occurrences, including the grouped root. If still tied within this family, prefer leaving the first differing occurrence in preorder bare.

The second measure chooses `a + (b in c) + d` above. Both spellings use one pair. One encloses three nodes and the other five. The measure is independent of variable name length, whitespace and grammar source order. The choice between `{a b}` and `{a; b;}` belongs to the local alternative, and the [empty base-list colon](#the-optional-colon) follows the optional default.

A `wrap class` directive selects occurrences by AST class. For example, `wrap class SetQuery;` applies to set operations built by either `Query1` or `Query2`. Each selected occurrence needs a legal grouping path in its incoming rule. One pair satisfies both a style request and a grammatical need. Consume the request before descending through the grouping edge. Explicit visible `@@` tokens remain in the plan. If they already provide a valid group around exactly this occurrence, account for that protection before adding another pair. A call's argument delimiters do not group its receiver.

### A finite algorithm for the infix fragment

Here is a case that requires an ordinary, unambiguous result and can generate small C++ tables. The fragment has atomic identifiers, grouping and infix operations. It allows both a conventional precedence ladder and the unusual membership production above. Extract the following facts from the grammar.

- For each ordinary infix body, record its defining rule and its two operand rules. After forwarding, each tier extends a tighter tier by chaining on one consistent side. The distinct operator token sequences determine the tier. A tier with one side recursing into itself and the other side accepting only tighter forms determines associativity.
- A second kind of infix body returns a primitive, takes a primitive on the left and a full expression on the right. In Workflow both `in` and `not in` have this shape. Recognize the shape through the partial operator rule. No list of special keywords belongs in the generator.
- Check that the token sequences in this fragment have no competing uses in the same positions, the operands are uniquely delimited or atomic, and a grouped full expression acts as a primitive. Analyze the actual alternatives of the requested entry. Other constructs that could also consume these tokens need a separate check.
- Start the proof at a full-expression boundary. The enclosing region must admit both consuming the remaining chain inside the collection and continuing it outside the membership. Apply the operand rules within that region. A restricted entry requires a separate check of which continuations can finish.

For example, the [Workflow expression entry](Workflow.md#printertxt) allows both `In(a, And(b,c))` and `And(In(a,b),c)` for `a in b and c`. If a printer instead requested [`_ExpPrimitive`](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt#L63) as its entire entry, only the first tree could consume the complete input. The top-level `and` needs [`_Exp7`](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt#L126). Applying the three-state pruning below to that restricted entry would add an unnecessary pair around `b and c`.

Within one region between matching parentheses, temporarily reduce each already grouped subexpression to one atom. If a membership operator has another infix operator to its right in that region, there are at least two derivations. Its collection can end at the next atom, leaving the remaining chain outside, or take the entire suffix. In either case the membership result can occupy a primitive position. Conversely, if membership occurs only as the last operator, replace that last pair of atoms and the membership operator by a primitive. The ordinary ladder has a unique parse. Apply this argument recursively inside the groups.

Keep the cheapest valid plan for each **occurrence, requested rule and state**. Three states suffice here.

| State | What the enclosing region sees |
| --- | --- |
| `Atom` | A name or a grouped expression. No exposed operator. |
| `Ordinary` | At least one exposed infix operator, all ordinary. |
| `Membership` | The final exposed operator is membership. Appending an infix operator would create ambiguity. |

```text
plans(node, requested):
    body = selected body of node
    for each combination of child plans under the operand rules of body:
        if body is a name:
            state = Atom
        else:
            if left.state == Membership: continue
            if body is membership and right.state != Atom: continue

            if body is membership or right.state == Membership:
                state = Membership
            else:
                state = Ordinary

        p = concatenate body and child plans
        if direct(requested, body) and no wrap is required:
            keepBest(state, p)
        for inner in groupingTargets(requested):
            if direct(inner, body):
                keepBest(Atom, group(p))
    return retained plans
```

A leaf has one empty combination of children. A grouped option remains available even when the bare option fits. For example, the parent of `a + b in c` may need to append `+ d`. Losing the more expensive `Ordinary` plan `a + (b in c)` at the child would lose the narrower of the two optimal solutions. At a full-expression boundary choose the cheapest retained state. In an operand slot let the enclosing combination make that decision.

**Why pruning works here.** The parent can observe only the requested slot and these three states. Replacing one plan by a cheaper plan in the same state preserves every legal enclosing combination. Pair counts and enclosed subtree sizes add. A second consecutive wrapper around the same occurrence leaves it an atom and costs more.

There are at most nine child-state combinations per binary body and requested rule. Use backpointers for concatenation and compute subtree sizes once. To break a remaining tie in constant time, rank the retained plans at each occurrence by the triple `(grouped here, left preorder rank, right preorder rank)`, with bare first. For a fixed grammar this takes linear space and a linear number of table operations. Emit only the winning plan.

### Beyond that fragment

The three states are specific to the fragment. Test which surrounding tokens a child can absorb and which operators can move outside it. Two more examples from Workflow illustrate the missing distinctions.

| Ambiguous input | One target | The other target |
| --- | --- | --- |
| `a in b(c)` | `(a in b)(c)` calls the membership result. | `a in (b(c))` uses the call as the collection. |
| `func () : T*` | `(func () : T)*` is a pointer to a function. | `func () : (T*)` is a function returning a pointer. |

The [type grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Types.txt) uses `_Type` for the function result and for the operand of `*`. Even `func () : (T)*` is ambiguous. A table with one numeric precedence per AST class would miss this distinction. The [Workflow sample](Workflow.md#types) explicitly delimits the function and its result for compatibility.

A generator can handle another such family by proving a sufficient set of boundary states for its productions. Until then, an explicit group in the grammar, a restricted spelling or a custom printer can isolate the problematic occurrence. A local matching clause alone gives no guarantee for an arbitrary GLR grammar.

## Automatic separation

The printer has already chosen the tokens and applied [lexical formatting](Generation.md#lexical-formatting). Can it insert copies of the [discarded separator](Specification.md#choose-a-discarded-separator) so the target lexer reads exactly those tokens? This is a question about **the whole entry**, even when a mismatch first appears at one gap.

### Why an earlier gap can still matter

Consider this small lexer and the requested tokens `A B C`.

```text
A:a
B:b
C:c
BC:bc
LONG:ab/s+c
discard SPACE:/s+
```

| Insertions | Text | Retained tokens |
| --- | --- | --- |
| None | `abc` | `A BC` |
| After `a` | `a bc` | `A BC` |
| After `b` | `ab c` | `LONG` |
| After both | `a b c` | `A B C` |

On `abc` the first token `A` is [closed](../ToString/LexerFacts.md#a-token-can-extend-across-two-boundaries). Appending characters cannot change it. Inserting a space between `b` and `c` **changes the lookahead that closed it**. The lexer now matches `LONG` from the very beginning. The `/s+` matters here. With `LONG:ab c` two spaces after `b` would avoid `LONG`. With `LONG:ab/s+c` every positive count there still matches `LONG` unless we also separate `a` and `b`. Dropping `a` and its outgoing gap loses every repair.

A second lexer has `A:a`, `B:b`, `FUSED:ab|a b` and `discard SPACE:/s+`. With `discard " ";` the texts `ab` and `a b` both produce `FUSED`. The shortest spelling of `A B` is `a␠␠b` where each `␠` represents one inserted space in the same gap. The lexer discards them as one token. Change `FUSED` to `a/s*b` and no number of spaces can work. A retry loop needs a way to prove failure.

### Decide what can change

Record the operations for one complete output plan before touching the writer. Keep all text, including explicit layout, and the node and token markers. Mark every retained token's exact characters, kind, start and end. Visible `@@` insertions count as retained tokens. Mark the remaining characters as discarded. For a [prepared fragment](Generation.md#preparing-the-ast), get these spans by lexing its complete spelling. A marker inside the fragment never creates a gap.

Number the editable positions from left to right. Allow insertion between output units, including on either side of fixed layout between them. Never split a terminal, a layout spelling or a prepared fragment. A gap owned by `@@!` still admits required separation. Keep its lexical default suppressed. Insert no leading or trailing padding. Every inserted character must be discarded in context. Adjacent discarded runs may merge or split.

First lex the unchanged text through EOF with the target lexer **before filtering discarded tokens**. Require recognition, completeness and positive progress. Each retained match must cover exactly its marked span with the requested kind and spelling. All remaining input must be covered by discarded matches. If it passes, use it immediately. If it fails and no separator is available, this plan fails.

For a fixed plan minimize the total number of separator copies. Break ties by comparing the lists of insertion positions lexicographically, repeating a position once per copy. For Workflow `INTEGER DOT INTEGER SEMICOLON` with digits `1` and `2`, both `1 .2;` and `1. 2;` cost one. Choose `1 .2;`. A plan requesting a `FLOAT` followed by a semicolon keeps `1.2;` unchanged.

### Search all insertion counts with finite state

Build a graph of the tagged text. Each fixed character advances to the next position at cost zero. At each editable position add a loop spelling one complete separator, with cost one for the whole loop. Give intermediate characters private positions so the path cannot exit halfway through a copy. The graph represents all insertion counts, including zero.

For ordinary tokens, combine this graph with the target lexer's DFA. Use the same Unicode scalar transitions and winning token kind at each accepting state as the lexer. A search state contains the following.

| Component | Meaning |
| --- | --- |
| Text position | The next fixed character or a position within a separator loop. |
| Current match | Idle, or the DFA state for the token being read and its required role (a particular retained span or discarded text). |
| Set `S` | DFA states reached by continuing to scan from the starts of tokens whose ends the path has already chosen. |

Start idle with `S` empty. For each character `c` apply the following steps in order.

1. Advance every state in `S` on `c`. Drop failed transitions without restarting the DFA. If any transition reaches **any accepting state**, reject this path. A previous token could have matched more characters, even if its kind would have stayed the same. Merge equal surviving states. They have identical future transitions.
2. Advance the current match on `c`, starting at the DFA start state if idle. Reject a failed transition or a match crossing between roles. Each retained span must start and end exactly where marked.
3. At the last character of a retained span require an accepting state whose winning kind is the requested one. Inside discarded text try every possible end where the winning kind is discarded. Also keep the path that continues the current match when more discarded text can follow.
4. On a chosen end, add the accepting state to `S` **after** processing `c` and reset the current match to idle. On the next character the new member of `S` will test for a longer match from the same start.

Accept at EOF only at the end of the text graph with no unfinished match. `S` may still contain live states. A possible extension beyond EOF does not change a completed token.

Use Dijkstra’s algorithm, retaining the best cost and insertion list per combined state and a predecessor for reconstruction. Reaching the same state with a worse prefix cannot improve any common continuation. There are finitely many text positions, current matches and subsets of DFA states. Exploring only reachable states terminates even for `a/s*b`. The set component can be exponential in the DFA size, which is why the unchanged-text check comes first.

For example, in `ab c` the scan from `a` stays in `S` after reading `b` and the space. On `c` it reaches `LONG` and kills this path. In `a b c` that same scan dies at the first space. For `FUSED:a/s*b` the scan from `a` loops on spaces and accepts on `b`. After the first space the discarded run and this older scan can revisit the same combined state. A costlier visit adds no new continuation.

**Why this works.** Every valid repair has a path that chooses exactly the real lexer's token ends. No later character can extend a chosen match to another accepting state on that path. Conversely each accepted path chooses the lexer's winner at every end, and `S` rules out every longer match from the same start. This establishes longest match and the lexer's tie breaking for each token in turn. The shortest accepting path therefore gives the required minimum. Exhausting the graph proves that this plan admits no repair with the selected separator.

### Extended tokens

[Extended tokens](../ToString/LexerFacts.md) have two decisions. The lexer first selects the longest opener and then consumes through the first corresponding closing delimiter. A missing delimiter fails the match. It cannot fall back to a shorter opener.

For a fixed retained spelling, determine the winning opener and its delimiter from that spelling. Check the first closing delimiter against the required end. Add the opener's DFA state to `S` at the **end of the opener**. Continue advancing `S` through the body, the closing delimiter and the following text. This detects even a longer competing opener extending past the token. Check positive progress on the complete token. An empty opener, if allowed, starts its extension check before consuming the first character.

For a discarded extended token, choose the opener end as above and track the closing delimiter in the current match. Consume through its first occurrence, staying within discarded text. A fixed delimiter needs only a prefix match length. A finite set of possible delimiters also works when the opener can select one using finite state. For an unbounded captured delimiter in variable discarded text, this finite-state proof no longer applies. If the generator cannot establish a finite check, report [`PrinterAnalysisIncomplete`](Diagnostics.md#when-to-ask-for-a-choice) for that dependency. An arbitrary insertion limit would give a false proof of failure.

### Commit text and ranges

Reconstruct the chosen edits and verify the final text and shifted spans with the real target lexer through EOF. A disagreement with the model is an implementation error. Only then replay the recorded text and [markers](Generation.md#markers-for-shared-text) once on `ParsingWriter`. Searching the graph never reruns an application override or invokes a recorder. Keep inserted layout between the neighboring token ranges.

The reference algorithm buffers the whole entry. One safe way to release search history is to find a cut that every path must cross. Suppose that just after a particular retained span all surviving paths are idle and `S` contains only the state for that span. They now have identical possible continuations. Keep the cheapest prefix with its tie break and markers and discard the other histories. The same reasoning works for any single common search state. `IsClosedToken` on one candidate cannot establish this condition. Keep the winning operations available for replay until the whole plan succeeds.

Failure eliminates this spelling. Consider the other eligible generated plans before reporting a [formatting conflict](Diagnostics.md#runtime-errors-for-unrepresentable-trees). Include the offending tokens, the editable gaps and the selected separator. Failure with one separator says nothing about whether the grammar itself can represent the AST. Apply [syntax preferences](#applying-printer-preferences) among plans with a valid completion. Compare separator counts only between repairs of the same plan.

## Where the author must decide

### Several safe spellings

| What the grammar forgets | Concrete evidence | What resolves it |
| --- | --- | --- |
| The preferred punctuation | Workflow `{a b}` and `{a; b;}` have the same two arguments. | Mark the [terminated arm](Workflow.md#constructor-separators) with `@prefer`. It also avoids the ambiguity of `{a -b}` for two items `a` and `-b`. |
| The short or long form of an empty XML element | The raw AST distinguishes `<p/>` and `<p></p>` by `closingName`. The redirection `Element.closingName <- Element.name;` removes this evidence. | Mark [`@prefer "/>"`](Examples.md#xml). A nonempty child list rules out the short form before preference. |
| The order between two arrays | In a Workflow state machine, moving `$state_input Tick();` across `$state default() {}` leaves the same `inputs` and `states`. | Mark the input arm for a canonical order, or store one ordered list if the original order matters. |
| The split point within a single array | In the illustrative rule below, `(a;b,c)` and `(a,b;c)` both store `[a,b,c]`. | Store two lists, record a split index, or let C++ select a split. Each spelling contains the same `";"`. |

The following is a deliberately constructed example, separate from the Workflow grammar.

```text
Split
    ::= "(" {Item:items ; ","} ";" {Item:items ; ","} ")" as Partition
    ;
```

Both repetitions append to the same field. With three items the rule has four possible outputs for one `Partition` with `items = [a,b,c]`.

```text
(;a,b,c)
(a;b,c)
(a,b;c)
(a,b,c;)
```

In general there are `n + 1` split points. All belong to the same clause, with two consecutive repetitions and no alternative arm or optional that distinguishes their counts. There is no choice here where `@prefer` could specify the split.

### Missing information

An uncaptured variable token can lose even more. In the illustrative clause `"let" NAME "=" Expr:value as Binding`, the name could be any identifier. Capture it or ask the application for it. A fixed spelling for `"let"` gives no information about the identifier.

Choosing a split can be delegated to the application. A [lone `Increment`](#after-the-application-selects-a-candidate) has no representation in this grammar. Moving an `else` across an exposed `if` requires [an available grouping form](#what-grouping-can-repair) or a change to the tree. A C++ printer is subject to those same constraints.

## What the generator should report

Generate a decision for a **family** of trees, with a concrete witness when a family is problematic.

1. Follow only reachable rules from the declared entries. Propagate result classes through reuse to a fixed point, retaining distinct assignment paths and source locations. Collapse effect-free forwarding cycles. Keep productive edges that descend into a child or advance a list. Reject unexplained cycles that can repeatedly emit output on the same data.
2. Partition paths by class, enum, presence and token tests. For a single cursor, intersect the alternatives' element-sequence tests. Two accepting paths over the same input with different output operations give a [candidate witness](Diagnostics.md#finding-a-witness). For independent cursors check whether two enabled steps can exchange order. Keep correlated tests together.
3. For each remaining spelling, check its entry and boundary conditions, including visible `@@` tokens and parser priorities. Apply the [preferred optional test](#deriving-the-test-from-a-preferred-optional) or the [infix algorithm](#a-finite-algorithm-for-the-infix-fragment) when their conditions hold. Check for shared spellings at reachable `ToResolve` nodes. Distinguish a proven conflict from a situation the generator does not yet understand. Apply `@prefer` and the optional default only to eligible paths.
4. Emit C++ tests and child calls for the resolved cases. Account for [lexical formatting](Generation.md#lexical-formatting) and [automatic separation](#automatic-separation) before committing a plan. Send the final text and all node and token markers to the same `ParsingWriter` in order. The writer's range policy never changes plan selection or marker placement. Rejected plans produce no writes or recorder callbacks.

The infix proof assumes that formatting preserves the planned visible tokens. Discarded layout is safe under the lexer boundary checks. When proving the plan, account for visible insertions from [scoped lexical rules](Generation.md#lexical-formatting) and any `@@!` overrides. Keep the emitting rule invocation on each token until `local` matching is settled. Identical token spellings can acquire different spacing or even different visible insertions when they come from different calls. For example, enclosing an argument in parentheses can trigger the [constructor conflict](#adding-parentheses-can-introduce-ambiguity) even when all token boundaries are correct. If the proof cannot cover such a rule, report the affected rule and gap at generation time.

The [printer validation pass](Diagnostics.md) reports each unresolved choice at its original source location before generating C++. For example, the [constructor arguments](Diagnostics.md#two-spellings-of-a-list) need a single decision at their alternative, while the [empty base list](Diagnostics.md#an-optional-with-no-evidence) needs none. Distinguish a genuine tie from [a missing representation or an incomplete analysis](Diagnostics.md#when-to-ask-for-a-choice).

At print time guard against malformed input outside the supported domain, such as a missing required operand, an inadmissible token spelling, a cyclic child graph or an edited `ToResolve` with incompatible candidates. A node shared by two parents can be printed twice under different rules. Cache by occurrence and relevant context, never by the node pointer alone.

## Checking the algorithm

### Checking automatic separation

An independent JavaScript model compared the [finite search](#search-all-insertion-counts-with-finite-state) with direct longest-match lexing of complete strings. The checks used ordinary tokens and ASCII spaces. They did not run the native VlppRegex lexer or test extended delimiters.

- For `LONG:ab/s+c` the search chose one space at each gap. Locking either gap made the target impossible. Direct replay checked zero through forty spaces per editable gap under all four combinations of locked gaps.
- For `FUSED:ab|a b` the search chose two spaces at the only gap. For `FUSED:a/s*b` it exhausted the search with no solution.
- Start with `A:a`, `B:b` and `discard SPACE:/s+`. Add every subset of seven retained patterns (`aa`, `ab`, `bb`, `a b`, `ba b`, `ab/s+a`, `b/s*a`) and one discarded pattern (`␠b`, with a literal leading space). For each of these 256 lexers, try all 28 sequences of two through four `A` or `B` tokens. Compare the chosen insertion list with replay of zero, one or two spaces per gap. For this family, extra spaces beyond two cannot change which boundaries survive.

The two methods agreed on all 7,168 cases across 132,096 trial strings. There were 5,120 repairable inputs including unchanged spellings and 2,048 with no solution. The replay bound belongs only to this test family.

### Checking preferred optionals

A separate experiment at `8d551c17` tested the [two-state decision](#deriving-the-test-from-a-preferred-optional) against the generated `IfElsePriority` parser. Use one leaf `D` (`do;`). Enumerate every tree with up to six total occurrences of `I(t,-)`, `I(t,e)` and single-statement `Block([t])`. Emit the literal grammar tokens for each target, with braces only for an actual block. Deduplicate the resulting strings and parse each through `Module`. Compare every returned tree recursively against every target that produced its string.

| What was checked | Result |
| --- | ---: |
| Target trees | 11,971 |
| Distinct strings | 6,439 |
| Strings shared by multiple targets before priority | 2,042 |
| Targets predicted to round-trip exactly | 6,439 |
| Targets predicted to lose an `else` to a descendant | 5,532 |
| Disagreements with `IfElsePriority` | **0** |

Every string returned one AST. The rejected targets are different trees that would print the same tokens as a winning tree. The [switch and manual grammar comparison](Facts.md#three-grammars-for-dangling-else) uses the same inputs. This bounded check covers the stated fragment and makes no claim about arbitrary preferred optionals.

### Checking infix expressions

A standalone model tested the infix algorithm against exhaustive enumeration and the existing [Workflow parser](../../../Test/Source/BuiltIn-Workflow) at `ef3b1dff`. This is a design experiment. The proposed printer generator has yet to be implemented.

1. Fix the leaves in order as `a`, `b`, `c` and so on. Enumerate every full binary shape with `n` operations and every labeling from the row's alphabet, allowing repetitions. The full alphabet is the 21 ordinary binary infix operators in [Expressions.txt](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt) plus `in` and `not in`.
2. For each target, try a pair or no pair on each non-root operation. This gives `2^(n-1)` combinations. A pair around a name, the entire entry or an already grouped subtree cannot settle any of the remaining conflicts in this fragment. Separate operators and operands with spaces.
3. Independently enumerate the derivations allowed by the operand rules and grouping clause, without the three-state pruning. Map each distinct string to **all** the trees that derive it. A string with exactly one tree is a candidate for that tree alone. Find each target's minimum pair count and enclosed size by exhaustive comparison.
4. Parse each distinct string through the C++ `_Expression` entry. Compare node kinds, `op` or `test`, child order and identifier names. Record ambiguity and exceptional exits separately. For every target check both the dynamic program's cost against the exhaustive minimum and its chosen spelling against the parser.

| Operations | Operator alphabet | Target trees | Distinct strings | One tree | Multiple trees |
| --- | --- | ---: | ---: | ---: | ---: |
| 2 | All 23 | 1,058 | 1,587 | 1,541 | 46 |
| 3 | `+` `-` `*` `^` `and` `=` `in` `not in` | 2,560 | 5,632 | 4,768 | 864 |
| 4 | `+` `-` `*` `=` `in` | 8,750 | 28,125 | 23,170 | 4,955 |
| **Total** | | **12,368** | **35,344** | **29,479** | **5,865** |

In the first row the 46 ambiguous strings are exactly the ungrouped chains whose first operator is `in` or `not in`. There are two choices for that operator and 23 for the next one.

**All 12,368 selected spellings** parsed back to their target trees and matched both minimum costs. For 348 trees several spellings tied on the minimum number of pairs. The enclosed-size comparison settled all those ties in this sample.

The last two columns come from derivation enumeration. The parser returned the expected tree on all 29,479 single-tree strings. Of the other 5,865 strings, 5,844 took an ambiguity error path and 21 raised an unexpected [`TraceException`](Facts.md#workflow-ambiguity-probes). An internal exception provides no evidence of ambiguity by itself. None of these strings was selected.

These checks cover a bounded set of infix trees. Keep separate regressions for accidental token merging, explicit hints, postfix calls, type syntax, priority, lost fields and application-defined normalizations. The proof for the fragment depends on its grammar restrictions.

## Related work

- [Rendel and Ostermann, *Invertible Syntax Descriptions*](https://www.informatik.uni-marburg.de/~rendel/unparse/) describe a relation between abstract and concrete syntax. Here the existing capture and assembly operations supply that relation. The optional colon shows why its inverse can have multiple answers.
- [SDF3 pretty-printer generation](https://link.springer.com/chapter/10.1007/978-3-030-58768-0_1) uses grammar disambiguation information and designated bracket productions to insert parentheses. ParserGen can recognize an identity grouping candidate from the effect of `"(" !R ")"` and infer precedence from operand rules.
- [Pottier, *Correct, Fast LR(1) Unparsing*](https://cambium.inria.fr/~fpottier/publis/pottier-unparsing-2024.pdf) retains concrete alternatives until parser context can select a viable one. That is useful here too. In a GLR grammar one viable derivation can coexist with another that builds a different tree.
- [Lean's parenthesizer](https://lean-lang.org/doc/api/Lean/PrettyPrinter/Parenthesizer.html) accounts for a following parser that could be absorbed by a subexpression. Workflow's membership examples show why we also check whether part of the intended right operand can escape it.
