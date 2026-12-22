# Generating a printer from syntax

Start with the [printer definitions](Examples.md). The generator follows the grammar to select clauses and traverse children. Put common token spacing in `@lexical`, mark exceptions in the syntax and choose a layout on entry to a rule. A printer can use application-defined decisions without defining functions or traversals in the DSL.

## Entry rules

`@printer JValue;` exposes a printing entry for the inferred AST type of `JValue` and requests implementations of its reachable rules. A declaration can name several entries and include directives in braces. The [XML example](Examples.md#xml) uses three entries and two directives. A parser with no printer declaration keeps its current API.

For disjoint entry results, also generate a common dispatch entry over their shared base. The XML wrapper can pass any `XmlNode` to it. If the same class can start at two different roots, the caller can choose a rule explicitly. Use the core AST visitor interfaces so the printer works when optional utilities are disabled, as in [InstanceQuery](Facts.md#instancequery).

| Directive | Meaning |
| --- | --- |
| `newline "\r\n";` | Use CRLF for each line break emitted by `@indent`. |
| `indent indentation if multiline;` | Read one indentation unit from the `indentation` field. Use the current `multiline` as the default condition for all three [indentation hints](#layout-in-syntax). |
| `indent "    ";` | Use four spaces per level and enable the hints unconditionally by default. |
| `infix SetQuery @@" ";` | Put the same hint on both sides of the operator in clauses of the form child, fixed operator, child. |
| `wrap SetQuery;` | Use the grouping production for this class even when grouping is optional. |
| `use Element.name for Element.closingName;` | Read the first field wherever the second is requested. Ignore the second as evidence for choosing a branch. Both fields must be compatible tokens or members of the same enum type. |
| `prefer Element "/>";` | Resolve a tie in favor of the alternative containing this literal. |

A rule name followed by a sequence of guarded assignments has a different purpose. It selects formatting for each invocation of that rule, including recursive calls. For example, the [JSON printer](Examples.md#choosing-a-layout) exposes `JValue` and selects formatting at `JObject` and `JArray`.

## Declared predicates

Declare each application-defined boolean test once. At every use site the predicate is an ordinary name.

```text
@predicate IsEmpty;
@predicate IsCompact;

@printer JObject, JArray
    multilineOption == SingleLine || IsEmpty { multiline = false, commaSpace = spaceAfterComma }
    multilineOption == MultiLine            { multiline = true,  commaSpace = false }
    IsCompact                               { multiline = false, commaSpace = spaceAfterComma }
    else                                    { multiline = true,  commaSpace = false }
```

This is the longer, equivalent form of the JSON example. The first matching branch wins. An empty container stays inline even under `MultiLine`. Only a nonempty container in `Auto` reaches `IsCompact`.

A predicate tests the current AST node and can consult the formatting options. It returns `bool` and emits no text. For instance, `wrap BinaryExpression if NeedParentheses;` uses the [Workflow predicate](Examples.md#workflow) to request an extra pair of parentheses. A false result always leaves required grouping intact.

ParserGen resolves predicate names from declarations and rejects unknown or ambiguous names. Generated C++ declares the external functions with `extern` and calls them directly. The application supplies the definitions at link time. The C++ naming and signature conventions remain open.

## Formatting scope

`@format` declares the printer's options. Ordinary fields are visible to callers and remain unchanged throughout the print. An `@internal` field is private to the generated printer. It starts with its declared default at the root.

1. On entry to a rule, inherit the current formatting values.
2. Test the rule's guards in source order against the inherited values and current node. Apply the first matching set of assignments to the local `@internal` fields. A final `else` supplies a fallback. Unassigned fields keep their inherited values.
3. Emit the selected clause. Child calls inherit this local formatting and may make their own decisions.
4. On return, restore the caller's values before printing any following separator, sibling or closing delimiter.

The recursive calls form a stack. In the [nested JSON example](Examples.md#nested-containers), the array in field `a` temporarily changes `multiline` from true to false and `commaSpace` from false to true. When it returns, the comma after the array belongs to the outer object again. The public `spaceAfterComma` option remains true throughout.

### Conditions

Guards support boolean fields, declared predicates, comparisons of enum options with their values, parentheses and the logical operators `!`, `&&` and `||`. Evaluate conjunction and disjunction left to right with short-circuiting. Assignments copy a compatible field or set a literal value. AST inspection and list traversal for a predicate belong in the application.

The ordering follows the idea of [grammar switches](../../../.github/KnowledgeBase/manual/vlppparser2/syntax.md#switches). Formatting decisions happen at print time, once per invocation of the selected rule. They have no effect on parser acceptance or ambiguity resolution.

## Lexical formatting

An optional `@lexical` block in `Printer.txt` supplies defaults for all entries. Write the desired insertion between the tokens that select it. Here is a subset of the [Workflow rules](Workflow.md#printertxt).

```text
@lexical
{
    ("return" | "raise" | COROUTINE_OPERATOR) @@! (";" | ")");
    "," @@" ";
    ":" @@" ";
    @@" " ":";
    ("return" | "raise" | COROUTINE_OPERATOR) @@" ";
    ("if" | "new") @@" " "(";
    @@" " "not" "in";
}
```

For each gap between consecutive visible tokens, try the rules in source order. **The first match wins.** The first rule above keeps `return;`, `$Await;` and `$switch (return)` tight. The later rule gives `return (x + y);`. Two matching rules still produce at most one insertion.

- Each rule has one action. `@@NAME` or `@@"text"` inserts one [output token](#explicit-output-tokens). `@@!` ends the search with no insertion.
- Each side is a sequence of token names, quoted spellings or groups of alternatives such as `("if" | "new")`. Each group matches one token. Match the left side against the suffix before the gap and the right side against the prefix after it. Either side may be omitted. Require at least one token of context overall.
- A name matches a lexer token kind. A quoted spelling matches one complete token with that spelling. For example, `":"` cannot match part of `"::"`. Patterns see visible tokens across rule calls, including parentheses added by the printer. They never inspect AST fields, split a token or match inside a prepared fragment.
- Match against the stream **before** lexical insertions. Inserted tokens never trigger another rule. The longest right side bounds the lookahead needed for formatting. At the start and end of the stream there is no gap to format.

### Local overrides

Resolve a position by looking at what the selected syntax emits there. Two adjacent grammar symbols can produce many tokens, or none.

| What the syntax does | Effect on lexical formatting |
| --- | --- |
| Reaches `@@!` | Suppress every lexical insertion at this gap, including a visible token. Keep all explicit output. |
| Reaches a discarded token hint such as `@@" "(spaceAfterColon)` | Reserve the gap even when the condition is false. Turning off the space must keep the default from putting it back. |
| Emits a visible token such as `@@"("` | Replace the old gap with two new gaps. Each has its own token context and can have its own override. A disabled visible hint leaves the original gap intact. |
| Emits a line break or explicit layout from `infix` or a custom printer | Keep the requested layout without adding lexical output in the same gap. |
| Pushes or pops indentation, skips a disabled `@indent` or skips an entire optional branch | Leave the gap available. |

For example, `"new" @@"(" _Type:type @@")" "(" ")"` prints `new (Button)()` for the type `Button`. Disabling the formatter on both sides of every explicit token would lose the space after `new`. To request tight spacing on the left alone, write `"new" @@! @@"("`. For `@meta:id`, use `"@" NAME:category @@! ":" @@! NAME:name` to override both colon defaults.

Keep multiple explicit hints in execution order. The [lexer safety check](#output-and-positions) always runs last. Even `"var" @@! NAME:name` needs a separator if joining the spellings would produce one identifier.

## Layout in syntax

The printer definition supplies the line ending and indentation unit once for its entries and all reachable rules. The syntax marks where to change depth and where to write whitespace. A child starts at the depth of its call site.

| Hint | Effect when enabled |
| --- | --- |
| `@@" "` | Emit one space at this position. |
| `@@" "(spaceAfterColon)` | Emit the space when the named flag is true. |
| `@@!` | Suppress [lexical formatting](#local-overrides) at this position. Write nothing. |
| `@@"(" _Type:returnType @@")"` | Always put the return type in parentheses. |
| `@@"("(flag) _Type:returnType @@")"(flag)` | Add those parentheses when `flag` is true. Always print the type. |
| `@indent_push` | Increase the depth by one without writing text. |
| `@indent_pop` | Decrease the depth by one without writing text. |
| `@indent` | Emit the configured line ending, the caller's base indentation and one indentation unit per active level. Leave the depth unchanged. |

Each indentation hint can supply its own condition in parentheses. An explicit condition replaces the default. A bare hint uses the `if` condition on `indent`, or `true` when the directive omits `if`. Resolve the names in the current [formatting scope](#formatting-scope). A false condition skips only that hint. The default on `indent` applies only to the three indentation hints.

For example, expanding the default in [`JArray`](Examples.md#placing-spaces-and-line-breaks) gives the following equivalent clause.

```text
    ::= "[" @indent_push(multiline)
            {@indent(multiline) JValue:items ; "," @@" "(commaSpace)}
        @indent_pop(multiline) @indent(multiline) "]" as Array
```

The [repetition](../../../.github/KnowledgeBase/manual/vlppparser2/syntax.md#syntax-definition) prints the separator before the next item. Putting `@indent` at the start of the item keeps the comma on the previous line. The final `@indent` uses the restored depth. An `@indent` can also stand alone at any depth, as in [Workflow's `_ElseStat`](Examples.md#layout-inside-a-clause).

Consecutive pops can span several rule returns. Only the next enabled `@indent` writes a line ending and indentation at the resulting depth. This gives [Python-style indentation](Examples.md#python-style-indentation) without inserting blank lines or spaces at intermediate depths.

Erase all printer hints when building the parser. Hints cannot consume input, satisfy a nonempty loop or change a parser priority.

### Printer-only separators

In `{A ; B}`, keep `B` in the print plan even if it consists entirely of printer hints. When erasing the hints leaves an empty separator, remove the separator **and** its introducing `;` from the parser grammar. Validate the remaining `{A}` normally. The repeated body must still consume input.

| Syntax | Parser sees | Two items print as |
| --- | --- | --- |
| `{E:items ; "," @@" "}` | `{E:items ; ","}` | `a, b` |
| `{E:items ";" ; @@" "}` | `{E:items ";"}` | `a; b;` |
| `{E:items ";" ; @@!}` | `{E:items ";"}` | `a;b;` |

Execute the separator only between successive items, exactly once per gap. Empty and singleton lists execute it zero times. Putting the space in the body instead would leave a trailing space in [Workflow constructors](Workflow.md#constructor-separators).

### Explicit output tokens

`@@` followed by a name or quoted spelling emits one token at the marked position. With no condition after the token, it always runs. In `@@"("(flag)`, the quoted `"("` is the spelling to print and the following `(flag)` is the condition. In syntax, resolve this condition in the current formatting scope. Lexical rules use token context alone.

`@@NAME` requires a token with one fixed, nonempty spelling. `@@"text"` supplies a nonempty spelling that the lexer must recognize as one complete token. This works for discarded whitespace and for visible tokens such as parentheses. With [Workflow's](../../../Test/Source/BuiltIn-Workflow/Syntax/Lexer.txt) `discard SPACE:/s+`, write `@@" "`. Validate line endings and nonempty indentation units as discarded whitespace. Preserve whitespace inside tokens and prepared fragments.

Visible tokens participate in lexical boundary checks and output positions. Include them in the [choice of a safe spelling](Algorithm.md#what-the-generator-should-report), even when they come from a lexical rule. In [Workflow](Workflow.md#types), `"(" !_Type ")"` already accepts a grouped type. The author can therefore force parentheses on a particular field without changing the input grammar or adding a class-wide `wrap` preference. A false condition leaves [required grouping](#parentheses) intact.

### Checking indentation balance

Pair each `@indent_pop` with the innermost unmatched `@indent_push` at generation time. Check each clause, alternative arm, optional body, repetition body and separator independently. Every path must leave the depth as it found it. A pop cannot consume a push from outside that path. A pair can surround a whole repetition, as in `JArray`.

After expanding defaults, require both ends of a pair to use the same condition. Evaluate it once at the push and reuse the result at the pop. This keeps the depth balanced even when a child selects a different layout. An independent `@indent` can use any condition.

For example, `{@indent_push JValue:items ; ","} @indent_pop` must fail generation. The push would run once per item while the pop would run once per array. Report the unmatched hint and the boundary it crosses.

## Choosing an output

Work on [validated grammar rules](../../SyntaxValidation.md) after switch specialization, while the generator can still identify each source alternative and field capture. Keep the original repetition and separator together. Do this before automaton optimizations erase the structure needed for printing.

Start with **the requested rule and the current node**. Retain [the surrounding syntax](Algorithm.md#checking-a-child-in-context) when a child can take tokens from its parent. Derive the possible concrete results of each rule by following reuse clauses to a fixed point. Keep the field assignments and literals along each path. For example, `QPrimary`, `QPrimaryAttributed` and `QPrimaryFragment` contribute the child, attribute and type options of the same `PrimaryQuery`.

1. Filter by concrete class and enum assignments, including assignments in partial rules. A bare `!Rule` forwards the current node. A reference `Rule:field` passes the child to that particular rule.
2. Require each path to account for its captured data. Check optional children for presence and consume list fields in order. An optional `NAME` capture is absent when its spelling is empty because the lexer requires at least one character. For escaped fields, test the prepared spelling. In a heterogeneous list such as `Document.prologs`, select the branch for the current element. A branch cannot drop nonempty children. Fields outside the grammar, such as a compiler's cached expansion, contribute no constraints.
3. Reconstruct fixed literals, ordinary token spellings and prepared escaped fields. Check the [round-trip contract](Algorithm.md#what-counts-as-a-solution) in context after competing parses and priorities have been accounted for. Collapse equivalent output plans, including their layout and field origins. Four clauses emitting the same prepared `Text.contentRaw` need only one body.
4. Apply `prefer` only to remaining ties. The literal must identify one arm of a single choice for that class. In the [Workflow constructor](Workflow.md#constructor-separators), only the repeated argument in the second arm contains the literal `";"`. A preference cannot make an unsafe spelling eligible. Within the chosen form, [minimize grouping](Algorithm.md#choosing-the-fewest-grouping-pairs).

The [selection algorithm](Algorithm.md) details how to combine field writes, partition lists and establish safety for supported grammar fragments. The generated printer can choose between proven plans without running the parser at print time.

An optional without recoverable presence, a lost token spelling, or two incompatible ways to split one list can make a decision impossible. Fail printer generation for that reachable case unless the author resolves it or supplies a [custom printer](#custom-printing). Include the entry, requested rule, AST shape and competing source locations. Grammar order and GLR parsing priorities give no general answer to this question.

For example, removing `prefer Element "/>"` after redirecting `closingName` gives a useful diagnostic.

```text
XSubNode -> XElement, Element with empty subNodes
Both "/>" and ">" ... "</" NAME ">" can print the same fields.
Choose a spelling with prefer or implement Element in C++.
```

A [`ToResolve` node](Algorithm.md#printing-a-preserved-ambiguity) can be an ordinary parser result. Print one spelling that reproduces its full candidate list. For an application that has already selected one candidate, [candidate membership](Algorithm.md#after-the-application-selects-a-candidate) is a weaker, explicit contract. An alternative eliminated by parser priority is unavailable under either contract.

Report malformed input at print time. A missing required child, an invalid enum value or an edited ambiguity node with incompatible candidates must fail explicitly if no hook handles it.

### Parentheses

In a layered expression grammar, follow bare reuse edges to find the clauses directly available in each operand position. Treat a grouping production such as `"(" !_Expression ")"` as a separate way to reach the inner rule. It produces no new AST node.

For example, Workflow declares subtraction with `_Exp3:first` and `_Exp2:second`. The generated body with infix spacing amounts to

```cpp
Print_Exp3(node->first.Obj());
Space();
Literal(L"-");
Space();
Print_Exp2(node->second.Obj());
```

`_Exp3` can produce a subtraction directly. `_Exp2` can reach that subtraction only through grouping. The same `second` field in an index goes through `_Expression` and needs no grouping. Assignment uses `_Exp11` on the right, which admits another assignment directly.

For this ladder, choose the direct path when available. If the position requires grouping or a `wrap` condition requests it, use one legal wrapper and continue with the inner rule's direct body. A single pair satisfies both reasons. Consume the wrap request once per occurrence and reject cycles of reuse or wrapping that make no progress. Descending into a child starts a fresh decision.

Keep competing placements when direct reachability leaves a forward ambiguity. The Workflow grammar admits two trees for `a in b and c` and the parser rejects the ambiguity. The [infix algorithm](Algorithm.md#a-finite-algorithm-for-the-infix-fragment) chooses `(a in b) and c` or `a in (b and c)` from the target tree. Enclosing the whole expression helps neither.

The same [context check for a preferred optional](Algorithm.md#dangling-else-with-a-preferred-optional) asks whether a nested statement will take a following `else`. With `+[]` this can produce a unique tree with the wrong binding. An identity wrapper can protect the statement. A block that creates a node requires that node in the target tree.

## Custom printing

A predicate chooses between layouts that the DSL already describes. An `@custom` declaration gives an application-defined printer responsibility for a particular repetition or node. The selector and the external name occur together in the declaration.

- [`@custom Array.items = Rows;`](Examples.md#a-layout-decision-that-requires-c) controls the repetition inside the brackets. The surrounding indentation and closing break still belong to `JArray`.
- [`@custom VirtualCfeExpression, VirtualCseExpression = Expanded;`](Examples.md#printing-an-expanded-expression) controls a whole node. If an expansion replaces it, preserve the incoming grammar rule and keep the original node's range around the replacement.

Custom printing shares the enclosing printer's formatting scope, lexical boundaries and range tracking. The application can delegate to a generated default where the grammar and hints determine one. External printers follow the same direct-call model as [declared predicates](#declared-predicates).

## Preparing the AST

Keep the [two directions](Facts.md#escaped-fields) explicit. The public parse wrapper decodes `fieldRaw` into `field`. Before printing, the API maintainer runs a handwritten visitor in the opposite direction. It encodes the current `field.value` into a complete `fieldRaw.value`, including quotes or delimiters, on every print. The generated printer only reads that spelling. Neither generated entry invokes a conversion visitor.

For example, the API prepares JSON string values and keys with `JsonEscapeString` and double quotes. It prepares XML attribute values with `XmlEscapeValue` and double quotes, text with `XmlEscapeValue` alone and the two delimited bodies with `XmlEscapeCData` and `XmlEscapeComment`. The raw spelling can be a fragment containing several lexer tokens. Empty decoded data is valid.

If the public API must preserve source spellings, prepare a working copy or temporarily save and restore the raw values. A working copy needs a mapping back to the caller's objects for range reporting and for hooks keyed by node identity, such as `Rows`. The XML wrapper can combine consecutive text children into one prepared run so that `Text("a")` followed by `Text("b")` emits `ab`. Keep the original child spans within that run when recording ranges.

## Output and positions

Use one output session per print. Every generated call and C++ hook appends to it. Once [lexical formatting](#lexical-formatting) has decided a gap, buffer the intended token boundaries until the target lexer can settle them. At end of input finish with the lexer's EOF rules. For instance, `1`, `.` and `2` can become one Workflow float even though both neighboring pairs look safe. See [lexer behavior](../ToString/LexerFacts.md).

If a retained token would change, try a separating space validated as one discarded token, or a fixed discarded spelling provided by the grammar. Recheck the affected suffix. Report a conflict if no legal separator works. Preserve the interior of prepared fragments.

With `updateRanges` off, leave original positions alone. With it on, commit node and token `codeRange` values against the final characters, including inserted separators, indentation and the configured line endings. Queue range markers alongside pending text. A later space belongs **between** tokens. Mark a node once across reuse and grouping, including its parentheses. Use inclusive ends and the caller's `codeIndex`. Keep token kind and input token index separate from the new output positions.

For `@escaping`, map both members to the full encoded spelling. For XML's `use`, record the opening occurrence on `name` and the closing occurrence on `closingName`. A field with no output occurrence has no new range. Multiple occurrences of a shared node need a recorder that accepts each occurrence if the caller wants all of them. An AST member alone can hold only one range.

For example, printing `{"k": 1}` puts the key at indices 1–3 and the number at 6. Turning off the colon space moves the number to 5. Toggling range updates alone must leave the text identical. Preserve the existing [Workflow node recorder](Facts.md#positions) even when the caller chooses to keep original AST ranges.

Reserve the point before each node is emitted for a future decision to copy an unchanged source slice. This version defines no edit marks, copying algorithm or additional formatting syntax for it.
