# Generating a printer from syntax

Start with the [printer definitions](Examples.md). The generator follows the grammar to select clauses and traverse children. Put common token spacing in the global block, mark exceptions in the syntax and choose a layout on entry to a rule. A printer can use application-defined decisions without defining functions or traversals in the DSL.

## Entry rules

`@public printer JValue;` requests a public `WriteJValue` method and implementations of the rules reachable from `JValue`. Printing and parsing have independent roots. JSON parses from `JRoot` and prints from `JValue` so the printer can accept a scalar. A parser with no printer definition keeps its current API.

The first version targets [ParserGen's three definition printers](Specification.md#print-parsergens-own-definitions) (`TypeAstToCode`, `SyntaxAstToCode` and `PrinterAstToCode`), JSON, XML, InstanceQuery and Workflow. Reject printer generation for an AST definition containing an `@ambiguous class`, even when the entry does not reach that class. This restriction leaves ordinary parser generation unchanged. See [errors in printer definitions](Specification.md#errors-in-printer-definitions).

Bind printer rule names to the source grammar before rewriting it. Start each public printer entry with the declared switch defaults, including entries that are internal rules of the parser. Carry printer hints, preference sites and source locations through each grammar transformation. During switch specialization record which generated rules came from each source rule. Rewrite rule references in the parsed `Printer.txt` AST using this map. A layout on a rule applies to each surviving specialization. Calls use the specialization selected by their switch context. Only the default entry gets the public method under the original name. No generated rule names appear in the user's files.

Generate `WriteR(node, writer, formatter, baseIndentation, indentFirstLine)` for each entry `R`. The writer is always a caller-owned `vl::glr::ParsingWriter&`. Formatting and base indentation have defaults. The optional final argument initializes [pending indentation](#layout-in-syntax). It defaults to `false` so a print can start in the middle of a line. The [Workflow module wrapper](Workflow.md#wfprint-overloads) passes `true` to prefix the header without a leading line break. For disjoint entry results, also generate `Write` over their shared base. The XML wrapper can pass any `XmlNode` to it. If the same class can start at two different roots, the caller can choose a rule explicitly. Use the core AST visitor interfaces so the printer works when optional utilities are disabled, as in [InstanceQuery](Facts.md#instancequery).

## Rule layouts

`printer` resolves every name against syntax rules. Prefix `printer` with `@public` to export every listed rule. In Workflow, `BinaryExpression` names an AST class only. Resolve the [ten rules](Workflow.md#printertxt) that emit its binary operators by their own names. A public declaration can end in `;` if it needs no local settings. With a layout, the same blocks run on calls from the public API and from other rules. In the [XML example](Examples.md#xml), three public entries share the policy declared on `XElement`. Adding that policy does not expose `WriteXElement`.

Write an unconditional common block, a sequence of guarded blocks, or both. An optional `*` block comes last and requires at least one guard. It runs when every guard fails. Every block holds one ordered list of assignments, directives and lexical rules, each ending in `;`. The [grammar](Specification.md#syntax-for-printertxt) uses the same `Block` for the global defaults, common block, guarded branches and fallback.

| Statement | Meaning |
| --- | --- |
| `multiline = false;`, `commaSpace = spaceAfterComma;` | Set an internal field to a literal or the current value of a compatible field. |
| `newline "\r\n";` | Use CRLF for each line break emitted by `@indent`. |
| `indent indentation(multiline);` | Read one indentation unit from `indentation`. Use the current `multiline` as the default condition for all three [indentation hints](#layout-in-syntax). |
| `indent "    ";` | Use four spaces per new level and enable the hints unconditionally by default. |
| `"," @@" ";` | Request a space after a comma in this scope and its descendants. |
| `local @@" " ("+" \| "-") @@" ";` | Request spaces around these tokens only when the current rule emits them directly. |
| `wrap class SetQuery;` | Request a legal grouping pair around each occurrence of this class. |
| `local Element.closingName <- Element.name;` | Use the opening name for a closing name captured directly by this rule. Ignore the old closing name as evidence for choosing a branch. |

Field redirection requires `local` and belongs only in a rule's common block. Apply it only to direct captures by that source rule. Require compatible token fields or fields of the same enum type on the current node. Read the original right-hand value. Reject repeated targets and chained redirections, including cycles. Calls to child, partial or reused rules inherit no redirection, even when they operate on the same node. A recursive call runs its own common block.

Lexical rules can still use `local` in common and guarded blocks or the `*` fallback. Reject `local` in the global block because it has no producing rule. A branch can replace common settings for its invocation. Bind [`@prefer`](Algorithm.md#applying-printer-preferences) to its original choice in `Syntax.txt` before transforming the grammar.

## Declared predicates

Declare each application-defined boolean test once. At every use site the predicate is an ordinary name.

```text
predicate IsEmpty;
predicate IsCompact;

printer JObject, JArray
{
    newline "\r\n";
    indent indentation(multiline);
    multiline = false;
    commaSpace = spaceAfterComma;
}
multilineOption == SingleLine || IsEmpty {}
multilineOption == MultiLine            { multiline = true; commaSpace = false; }
IsCompact                               {}
*                                       { multiline = true; commaSpace = false; }
```

This version of the [JSON layout](Examples.md#choosing-a-layout) spells out the cases in order. An empty matching block keeps the common settings and ends the search. An empty container stays inline even under `MultiLine`. Only a nonempty container in `Auto` reaches `IsCompact`.

A predicate tests the current AST node and can consult the formatting options. It returns `bool` and emits no text. For instance, `wrap class BinaryExpression(NeedParentheses);` uses the [Workflow predicate](Examples.md#workflow) to request an extra pair of parentheses. A false result always leaves required grouping intact.

ParserGen resolves predicate names from declarations and rejects unknown or ambiguous names. Each predicate becomes a pure virtual `bool` member of the [printer visitor](#the-generated-printer-visitor). Use the most specific common AST base of all its uses. For example, both JSON predicates take `Ptr<JsonNode>` because they apply to `JsonObject` and `JsonArray`. Workflow's `NeedParentheses` takes `Ptr<WfBinaryExpression>`. Require a common type and report incompatible uses at their declarations.

## Formatting scope

Use at most one `class Name { ... }` per printer to declare the formatter for all entries. With no class declaration, generate an empty formatter. Reject a second class or a nested class. Each [format override](#custom-printing) such as `format Module;` refers to an AST class or one of its fields. Ordinary fields are visible to callers and remain unchanged throughout the print. An `internal` field is private to the generated printer. It starts with its declared default at the root.

Collect top-level declarations in any order, then resolve their names. Accept at most one [global block](Specification.md#share-defaults-across-entries) per printer. Run it once for each public entry call after initializing the fields, before resolving replacements at the root. Its position among the declarations has no effect. Directives such as `wrap class BinaryExpression(NeedParentheses);` install a policy. Evaluate the predicate later on the matching node.

1. Inherit the caller's fields, directives and lexical rules except those marked `local`. At a new node occurrence [follow enabled replacements](#desugaring) using these values.
2. Run the rule's common block in source order. Assignments take effect immediately. A rule that needs a value from its parent can simply leave the field untouched.
3. Test guards in order against the updated fields and the resulting node. Apply the first matching block. If none matches, apply the fallback when present. Missing blocks have no effect.
4. Select and emit the clause with the resulting settings. Child calls inherit them and can make their own decisions.
5. On return, restore the caller's fields, directives and lexical rules before printing a separator, sibling or closing delimiter.

The common block and the selected branch share **one scope**. A branch may override any local setting from the common block. If the common block sets `multiline = false;`, a subsequent `multiline` guard fails even when the caller passed down `true`. See [both ways to control a nested array](Specification.md#run-the-common-block-before-testing-guards).

The evaluator can treat a missing branch list as an empty search. Even a manually constructed `Layout` with no branches and a fallback would then run the common block followed by the fallback, exactly as if their statements formed one block. The source grammar excludes this redundant spelling.

The recursive calls form a stack. In the [nested JSON example](Examples.md#nested-containers), the array in field `a` temporarily changes `multiline` from true to false and `commaSpace` from false to true. When it returns, the comma after the array belongs to the outer object again. The public `spaceAfterComma` option remains true throughout.

### Conditions

Guards support boolean fields, declared predicates, comparisons of enum options with their values, parentheses and the logical operators `!`, `&&` and `||`. Evaluate conjunction and disjunction left to right with short-circuiting. Assignments copy a compatible field or set a literal value. AST inspection and list traversal for a predicate belong in the application.

The ordering follows the idea of [grammar switches](../../../.github/KnowledgeBase/manual/vlppparser2/syntax.md#switches). Formatting decisions happen at print time, once per invocation of the selected rule. They have no effect on parser acceptance or ambiguity resolution.

## Lexical formatting

Write lexical rules alongside directives and assignments. The bare block below supplies defaults for all entries. A lexical rule inside `printer` follows its [formatting scope](#formatting-scope). The [complete Workflow sample](Workflow.md#printertxt) shares a single operator pattern across ten rules.

```text
{
    ("return" | "raise" | COROUTINE_OPERATOR) @@! (";" | ")");
    "," @@" ";
    @@" " ":" @@" ";
    ("return" | "raise" | COROUTINE_OPERATOR) @@" ";
    ("if" | "new") @@" " "(";
    @@" " "not" "in";
}

printer _Exp2, _Exp3
{
    local @@" " ("*" | "/" | "%" | "+" | "-") @@" ";
}
```

### Compile patterns into gap rules

- At the start of a lexical rule, prefer the `local` modifier with `+['local':local]`. A one-choice pattern such as [`(local)`](Specification.md#restrict-a-pattern-to-one-rule-invocation) matches the token kind named `local` without changing the rule's scope.
- A single action divides a pattern into left and right context. `@@NAME` or `@@"text"` inserts one [output token](#explicit-output-tokens). `@@!` ends the search with no insertion.
- Two actions surround one nonempty pattern. Expand `local @@" " "+" @@" ";` in place into `local @@" " "+";` and `local "+" @@" ";` in that order. Both keep the same scope and source location. Evaluate the gaps independently.
- Each context is a sequence of token names, quoted spellings or alternatives such as `("if" | "new")`. A group consumes one token. Match the left side against the preceding suffix and the right side against the following prefix. Either side may be empty. Require at least one context token overall.
- A name matches a lexer token kind. A quoted spelling matches one complete token, so `":"` cannot match part of `"::"`. Context can include parentheses produced by grouping. Patterns never inspect AST fields, split a token or match inside a prepared fragment.
- Match against the stream **before** lexical insertions. Inserted tokens never trigger another rule. The longest right side bounds the lookahead needed for formatting. There is no gap before the first token or after the last one.

### Resolve a gap in its scope

Keep the invocation that directly emitted each visible token, including those from a repetition or separator. Use the original rule boundaries even when the generator inlines a call. A child, a recursive call and a reuse such as `!_Exp2` each have their own invocation. The owner of a gap is the innermost invocation containing both neighboring tokens. A gap between sibling calls therefore belongs to their caller.

1. Apply [explicit syntax overrides](#local-overrides) first.
2. At the gap's owner, try the selected branch's lexical rules, then the common block's rules.
3. Continue through enclosing invocations from nearest to outermost, taking inherited rules in the same order. Finish with the global block.

Within each block use source order. **The first eligible match wins**, including `@@!`. The exception above keeps `return;` tight even though a later rule requests a space after `return`. An assignment operator covered by two blocks still gets at most one insertion per gap.

A rule marked `local` is eligible only at its own invocation, and every token mentioned in the pattern must come directly from that invocation. Unmentioned neighbors may be child tokens. In `a - -b`, `_Exp3` emits the first minus. Its local actions can insert spaces on both sides, but neither can match the unary minus emitted by `_Exp0`. A nested binary expression gets a fresh invocation with its own local rules. The modifier adds no priority within a block.

A delayed decision may outlive the call that emitted a token. Retain the relevant scope and token origins until the right context is available. Looking only at the active scope when the writer flushes would allow a returned child to change its caller's formatting.

### Local overrides

Resolve a position by looking at what the selected syntax emits there. Two adjacent grammar symbols can produce many tokens, or none.

| What the syntax does | Effect on lexical formatting |
| --- | --- |
| Reaches `@@!` | Suppress every lexical insertion at this gap, including a visible token. Keep all explicit output. |
| Reaches a discarded token hint such as `@@" "(spaceAfterColon)` | Reserve the gap even when the condition is false. Turning off the space must keep the default from putting it back. |
| Emits a visible token such as `@@"("` | Replace the old gap with two new gaps. Each has its own token context and can have its own override. A disabled visible hint leaves the original gap intact. |
| Emits a line break or explicit layout from a custom printer | Keep the requested layout without adding lexical output in the same gap. |
| Pushes or pops indentation, skips a disabled `@indent` or skips an entire optional branch | Leave the gap available. |

For example, `"new" @@"(" _Type:type @@")" "(" ")"` prints `new (Button)()` for the type `Button`. Disabling the formatter on both sides of every explicit token would lose the space after `new`. To request tight spacing on the left alone, write `"new" @@! @@"("`. For `@meta:id`, use `"@" NAME:category @@! ":" @@! NAME:name` to override both colon defaults.

Keep multiple explicit hints in execution order. Once lexical formatting finishes, [automatic separation](#automatic-separation) respects every executed `@@!` and every emitted `@@` token, whether from syntax or a winning lexical rule. It cannot insert at that join or on either side of the insertion. For example, `"var" @@! NAME:name` with `name = x` gives `varx`. Omit `@@!` to let the lexer check supply the space.

A false condition emits no token, so it creates no restriction on automatic separation. The discarded hint in `"var" @@" "(flag) NAME:name` still suppresses the lexical default when `flag` is false. The lexer check may then supply a necessary space. Use `@@!` for a mandatory join.

## Layout in syntax

The current layout supplies the line ending and indentation unit. The output session shares an indentation stack and a boolean `pendingIndent` across generated rules, C++ overrides and returns. Initialize the stack empty and `pendingIndent` from `indentFirstLine`. Neither operation emits text.

| Hint | Effect when enabled |
| --- | --- |
| `@@" "` | Emit one space at this position. |
| `@@" "(spaceAfterColon)` | Emit the space when the named flag is true. |
| `@@!` | Suppress [lexical formatting](#local-overrides) at this position. Write nothing. |
| `@@"(" _Type:returnType @@")"` | Always put the return type in parentheses. |
| `@@"("(flag) _Type:returnType @@")"(flag)` | Add those parentheses when `flag` is true. Always print the type. |
| `@indent_push` | Immediately push the current indentation unit. Write nothing. |
| `@indent_pop` | Immediately pop the last unit. Write nothing. |
| `@indent` | Append the current line ending to the plan and set `pendingIndent = true`. Leave the stack unchanged. |

Just before emitting the next token, if `pendingIndent` is set, append the caller's base indentation followed by the units on the stack **at that moment**, from outermost to innermost. Clear the flag. The same rule applies to a visible `@@` token and the first character of a nonempty prepared fragment. Keep each fragment intact. A marker, a rule boundary, a skipped hint or an empty fragment leaves the flag alone.

Each enabled `@indent` appends one line ending even if the flag is already set. Consecutive breaks leave intervening lines empty. At the end of the entry, discard the flag without writing any indentation. Preserve explicit whitespace and whitespace inside tokens. Only automatic indentation is deferred.

Each push saves its own unit. If an object pushes two spaces and its child array pushes four, the array items start six spaces in. Both `@indent_pop @indent "]"` and `@indent @indent_pop "]"` put the closing bracket two spaces in. Even after a line break, a push or pop changes the indentation of the next token.

In `Printer.txt`, `indent unit(flag);` sets the indentation unit and the default flag for the three hints. Omit `(flag)` to enable them unconditionally by default. In `Syntax.txt`, each hint can override that default with a condition in parentheses. Resolve the flag in the current [formatting scope](#formatting-scope) when the hint runs. A false condition skips only that hint.

For example, expanding the default in [`JArray`](Examples.md#placing-spaces-and-line-breaks) gives the following equivalent clause.

```text
    ::= "[" @indent_push(multiline)
            {@indent(multiline) JValue:items ; "," @@" "(commaSpace)}
        @indent_pop(multiline) @indent(multiline) "]" as Array
```

The [repetition](../../../.github/KnowledgeBase/manual/vlppparser2/syntax.md#syntax-definition) prints the separator before the next item. Putting `@indent` at the start of the item keeps the comma on the previous line. The closing bracket uses the restored depth. An `@indent` can also stand alone, as in [Workflow's `_ElseStat`](Examples.md#layout-inside-a-clause).

Consecutive pops can span several rule returns after a break. The next token sees the resulting depth, as in [Python-style indentation](Examples.md#python-style-indentation). In [Workflow declaration lists](Workflow.md#printing-declaration-lists), the separator and the next item each request a break. Only the next item receives indentation.

Erase all printer hints when building the parser. Hints cannot consume input, satisfy a nonempty loop or change a parser priority.

### Printer-only separators

In `{A ; B}`, keep `B` in the print plan even if it consists entirely of printer hints. When erasing the hints leaves an empty separator, remove the separator **and** its introducing `;` from the parser grammar. Validate the remaining `{A}` normally. The repeated body must still consume input.

| Syntax | Parser sees | Two items print as |
| --- | --- | --- |
| `{E:items ; "," @@" "}` | `{E:items ; ","}` | `a, b` |
| `{E:items ";" ; @@" "}` | `{E:items ";"}` | `a; b;` |
| `{E:items ";" ; @@!}` | `{E:items ";"}` | `a;b;` |
| `{@indent D:items ; @indent}` | `{D:items}` | Each item starts on a new line with one empty line between them. |

Execute the separator only between successive items, exactly once per gap. Empty and singleton lists execute it zero times. Putting the space in the body instead would leave a trailing space in [Workflow constructors](Workflow.md#constructor-separators).

### Explicit output tokens

`@@` followed by a name or quoted spelling emits one token at the marked position. With no condition after the token, it always runs. In `@@"("(flag)`, the quoted `"("` is the spelling to print and the following `(flag)` is the condition. In syntax, resolve this condition in the current formatting scope. Lexical rules use token context alone.

`@@NAME` requires a token with one fixed, nonempty spelling. `@@"text"` supplies a nonempty spelling that the lexer must recognize as one complete token. This works for discarded whitespace and for visible tokens such as parentheses. With [Workflow's](../../../Test/Source/BuiltIn-Workflow/Syntax/Lexer.txt) `discard SPACE:/s+`, write `@@" "`. Validate line endings and nonempty indentation units as discarded whitespace. Preserve whitespace inside tokens and prepared fragments.

Visible tokens participate in lexical boundary checks and output positions. The author is responsible for choosing insertions that preserve the intended syntax, including insertions from lexical rules. In [Workflow](Workflow.md#types), `"(" !_Type ")"` already accepts a grouped type. The author can therefore force parentheses on a particular field without changing the input grammar or adding a `wrap class` directive. A false condition leaves [required grouping](#parentheses) intact.

### Checking indentation balance

Pair each `@indent_pop` with the innermost unmatched `@indent_push` at generation time. Check each clause, alternative arm, optional body, repetition body and separator independently. Every path must leave the depth as it found it. A pop cannot consume a push from outside that path. A pair can surround a whole repetition, as in `JArray`.

After expanding defaults, require both ends of a pair to use the same condition. Evaluate it once at the push and reuse the result at the pop. This keeps the depth balanced even when a child selects a different layout. An independent `@indent` can use any condition.

For example, `{@indent_push JValue:items ; ","} @indent_pop` must fail generation. The push would run once per item while the pop would run once per array. Report the unmatched hint and the boundary it crosses.

## Desugaring

```text
desugar VirtualCfeExpression.expandedExpression(printExpandedExpression);
desugar VirtualCseExpression.expandedExpression(printExpandedExpression);
desugar VirtualCseStatement.expandedStatement;
desugar VirtualCfeDeclaration.expandedDeclarations(printExpandedDeclarations);
desugar VirtualCseDeclaration.expandedDeclarations(printExpandedDeclarations);
```

Each declaration names an AST class and an AST field. It applies to instances of that class and its subclasses. The field name comes directly from the AST definition. A grammar with a field named `Expand` could write `desugar VirtualCfeExpression.Expand;`. Workflow calls its field [`expandedExpression`](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast/ExpressionsVirtual.txt).

The optional argument names a boolean formatting field. Omit it to enable the declaration unconditionally. When disabled, leave the node alone. When enabled, the field type determines what happens.

| Field type | No expansion | Populated field |
| --- | --- | --- |
| AST pointer | Null keeps the original node. | Use the replacement in the [same slot](Algorithm.md#selecting-after-desugaring). |
| Array of AST nodes | An empty array keeps the original node. | [Splice the elements](Algorithm.md#splicing-an-array-into-its-parent) in order at the original index of the parent's array. |

The application prepares the expansion. ParserGen follows the links recursively without changing the input AST. Supply an ordinary tree, including the expansions used for printing. The printer assumes distinct nodes and performs no cycle or sharing checks. The enclosing list supplies the grammar, separators and indentation for all resulting elements. In particular, the empty array convention preserves unexpanded Workflow declarations. It cannot express deletion.

Resolve the field and condition at generation time. Reject conflicting selectors for the same concrete class, unknown fields, non-boolean flags and token or enum targets. For an array, [check all possible parent fields](Diagnostics.md#checking-array-replacements). Each must be an array accepting the replacement element type. Check the resulting sequence against the parent's grammar.

Allow a public entry for the owner. If an enabled array expansion at the root is nonempty, report `PrinterNoRepresentation` before emitting anything, even for one element. A [handwritten wrapper](Workflow.md#print-a-standalone-declaration) can visit the elements separately. Child lists within each call still use the generated expansion logic.

## Choosing an output

Work on [validated grammar rules](../../SyntaxValidation.md) after switch specialization, while the generator can still identify each source alternative and field capture. Keep the original repetition and separator together. Do this before automaton optimizations erase the structure needed for printing.

Start with **the requested rule and the node selected by desugaring**. Retain [the surrounding syntax](Algorithm.md#checking-a-child-in-context) when a child can take tokens from its parent. Derive the possible concrete results of each rule by following reuse clauses to a fixed point. Keep the field assignments and literals along each path. For example, `QPrimary`, `QPrimaryAttributed` and `QPrimaryFragment` contribute the child, attribute and type options of the same `PrimaryQuery`.

1. Filter by concrete class and enum assignments, including assignments in partial rules. A bare `!Rule` forwards the current node. A reference `Rule:field` passes the child to that particular rule.
2. Require each path to account for its captured data. Check optional children for presence and consume list fields in their planned order after expansion and [placement of a distinct suffix](Algorithm.md#a-list-with-a-distinct-final-item). An optional `NAME` capture is absent when its spelling is empty because the lexer requires at least one character. For escaped fields, test the prepared spelling. In a heterogeneous list such as `Document.prologs`, select the branch for the current element after desugaring. A branch cannot drop nonempty children. Exclude compiler caches from the grammar's field writes, including the links already consulted by `desugar`.
3. Reconstruct fixed literals and read each [stored spelling](#printing-a-stored-spelling), including prepared escaped fields. Apply the supported context checks for grouping and parser priorities. Keep the decisions made at each source choice until its preferences have been applied. A tokenization mismatch cannot disqualify a structural choice.
4. Among safe completions of each choice, apply [`@prefer` and the optional default](Algorithm.md#applying-printer-preferences) from the outside in. A marked clause wins when available. One arm marker can select a [subset of a connected alternative](Specification.md#mark-the-choice-in-syntaxtxt). Keep all safe completions in the subset if any survive. Otherwise consider the remaining arms. An unmarked optional disappears when both paths are safe and their effective fields and list positions agree at the exit. `[@prefer ...]` requests presence. Parser priorities `+[]` and `-[]` still govern parsing.
5. Collapse equivalent output plans, including their layout, field origins and range markers. Four clauses emitting the same prepared `Text.contentRaw` need only one body. Keep their token kinds as a set for the final lexer check. Within each surviving form, [choose grouping from the requested rules](Algorithm.md#choosing-the-fewest-grouping-pairs).

The [selection algorithm](Algorithm.md) combines field writes, partitions lists and handles the grammar patterns needed by the target printers. Its checks cover those patterns. They do not establish round trips for arbitrary GLR grammars. The generated printer never runs the parser to choose a plan.

A lost token spelling or two ways to split one list across consecutive repetitions can still require an author decision. Fail generation for that reachable case unless the author resolves it or supplies a [custom printer](#custom-printing). Include the entry, requested rule, AST shape and competing source locations. Grammar order and GLR parsing priorities give no general answer to this question.

In [XML](Examples.md#xml), `local Element.closingName <- Element.name;` leaves two eligible forms of an empty element. The [diagnostic](Diagnostics.md#a-printer-directive-can-create-the-tie) points to the redirection and both alternatives. Write `(@prefer "/>" | ...)` at the choice in `XElement`. The long form remains mandatory when it has children to consume.

Generate a [runtime error branch](Diagnostics.md#runtime-errors-for-unrepresentable-trees) when no structural match exists for the effective AST under the requested entry. A missing required child, an invalid enum value or a bare return statement in a required block slot can reach that branch. Resolve structural alternatives before emitting any tokens. [Automatic separation](#automatic-separation) cannot reopen that decision.

### Parentheses

In a layered expression grammar, follow bare reuse edges to find the clauses directly available in each operand position. Treat a grouping production such as `"(" !_Expression ")"` as a separate way to reach the inner rule. It produces no new AST node.

For example, Workflow declares subtraction with `_Exp3:first` and `_Exp2:second`. The selected clause emits the operands and their separator.

```cpp
Print_Exp3(node->first);
Literal(L"-");
Print_Exp2(node->second);
```

The [local lexical rule](Workflow.md#spacing) recognizes the minus emitted by this `_Exp3` call and requests a space in each adjacent gap. Operator precedence comes from the two operand rules.

`_Exp3` can produce a subtraction directly. `_Exp2` can reach that subtraction only through grouping. The same `second` field in an index goes through `_Expression` and needs no grouping. Assignment uses `_Exp11` on the right, which admits another assignment directly.

Resolve the name in `wrap class C;` against AST classes. A block sets the scope of the request. Any rule in that scope can produce the matching node. In [InstanceQuery](Examples.md#instancequery), the request on `QueryRoot` covers `SetQuery` instances from both `Query1` and `Query2`.

For this ladder, choose the direct path when available. If the position requires grouping or a `wrap class` condition requests it, use one legal wrapper and continue with the inner rule's direct body. A single pair satisfies both reasons. Consume the wrap request once per occurrence and reject cycles of reuse or wrapping that make no progress. Descending into a child starts a fresh decision.

The [Workflow sample](Workflow.md#expressions) constructs `SetTestingExpression` in `_Exp0` and requests `_ExpPrimitive` for both `element` and `collection`. With extra grouping off, `And(In(a,b),c)` prints as `a in b and c`. For `In(a,And(b,c))`, the collection needs the grouping path and prints as `a in (b and c)`. The [same operand rule check](Algorithm.md#grouping-by-operand-rule) handles `not in`. The two `wrap class` directives for tests and conditionals give `(x in (ok ? xs : ys))` with the default options.

The same [context check for a preferred optional](Algorithm.md#dangling-else-with-a-preferred-optional) asks whether a nested statement will take a following `else`. With `+[]` this can produce a unique tree with the wrong binding. An identity wrapper can protect the statement. A block that creates a node requires that node in the target tree.

## Custom printing

An application with its own module header or namespace layout can add either of the following overrides. The [complete Workflow example](Workflow.md#printertxt) handles its blank lines in the grammar and needs neither.

```text
format Module;
format NamespaceDeclaration.declarations;
```

Each `format` declaration ending in `;` asks for one application override. The selector determines the C++ member name and argument type.

- `format Class;` delegates the node's output to `FormatClass`. It covers derived nodes. The visitor retains the incoming rule, indentation and formatting scope, and places the writer's node markers around the override.
- `format Class.field;` delegates the repetition for that array to `FormatClassField`. Pass the owning node so the application can inspect siblings or consult a side table. The containing clause retains its other tokens and hints. For example, [`format Array.items;`](Examples.md#a-layout-decision-that-requires-c) leaves both brackets to `JArray`.

Resolve selectors against the effective node after `desugar`. Diagnose ambiguous overrides, collisions in generated names and fields that cannot identify a repetition. One choice such as the [split across two loops](Algorithm.md#several-safe-spellings) can require a whole-node override.

### The generated printer visitor

The application derives from [`printer::PrinterVisitor`](Specification.md#include-the-visitor-and-choose-an-entry) and implements its pure virtual members. These excerpts in `vl::workflow::printer` illustrate adding `format Module;` to the [Workflow printer](Workflow.md#wfprint-overloads) for a custom header. The additional declaration generates `FormatModule` and its default helper.

```cpp
class PrinterVisitor
{
public:
    void Write_Module(Ptr<WfModule> node, glr::ParsingWriter& writer,
        const WfFormatting& formatter = {}, const WString& baseIndentation = {},
        bool indentFirstLine = false);

protected:
    virtual bool NeedParentheses(const WfFormatting& formatter, Ptr<WfBinaryExpression> node) = 0;
    virtual void FormatModule(const WfFormatting& formatter, Ptr<WfModule> node) = 0;

    void FormatModuleDefault(Ptr<WfModule> node);
    void PrintModuleDeclarations(Ptr<WfModule> node);
    // Other generated members omitted.
};
```

```cpp
class CustomHeaderPrinter : public PrinterVisitor
{
protected:
    bool NeedParentheses(const WfFormatting& formatter, Ptr<WfBinaryExpression> node) override
    {
        return formatter.fullParentheses && node->op != WfBinaryOperator::Index;
    }

    void FormatModule(const WfFormatting& formatter, Ptr<WfModule> node) override
    {
        if (CanUseModuleLayout(formatter, node))
        {
            FormatModuleDefault(node);
            return;
        }
        WriteHeaderAndImports(formatter, node);
        PrintModuleDeclarations(node);
    }

    // Application helpers omitted.
};
```

`CanUseModuleLayout` and `WriteHeaderAndImports` belong to the application. The read-only formatter exposes the public options. The visitor supplies the base indentation, token and layout operations and generated rule calls. Use these operations in overrides so that all text and markers reach the same `ParsingWriter` in order, including when a token boundary is still pending. The [JSON example](Examples.md#a-layout-decision-that-requires-c) shows a complete repetition override.

The owner pointer still refers to the original AST. Use a protected list helper such as `PrintModuleDeclarations` to consume the effective sequence after splicing. For custom layout the visitor also exposes the selected item plans with their origins and a way to emit each item using its selected rule. This lets an override control gaps without walking the unexpanded array, losing range events or expanding an item twice.

Generate a protected `Format…Default` helper whenever the corresponding body has a valid generated plan. It bypasses only the current override, reusing the current scope and open range. Child calls dispatch normally, even to another occurrence of the same override. Calling the public entry on the current node would re-enter the override. Where a decision such as an unknown split between two repetitions of one field blocks the default, expose the usable child printers and let the override supply the missing decision.

Select a structural plan before calling output overrides. Treat their declared scope as application-owned and require their output to respect the caller's syntax and boundaries. Each selected override contributes its output once. The final lexer check never calls it again. Predicates may guide planning and must be free of output and side effects. An enabled `desugar` link requires no application method. Printers with no predicates or format overrides are concrete. Otherwise C++ checks for missing implementations when the application instantiates its subclass.

Keep the existing AST `Accept` and `Visit` signatures. The printer can hold the owning pointer while dispatching through those interfaces. A standalone class such as [`WfModule`](../../../Test/Source/BuiltIn-Workflow/Generated/WorkflowAst.h#L1419) needs only the generated entry to reach `FormatModule`.

## Preparing the AST

Both [conversion visitors](Facts.md#escaped-fields) operate in place. The public parse wrapper unescapes `fieldRaw` into `field` on the newly parsed node. Before each print, the public print wrapper escapes the current `field.value` into a complete `fieldRaw.value` on that same node, including quotes or delimiters. The generated printer reads that spelling verbatim. Neither generated entry invokes a conversion visitor.

For example, the API prepares JSON string values and keys with `JsonEscapeString` and double quotes. It prepares XML attribute values with `XmlEscapeValue` and double quotes, text with `XmlEscapeValue` alone and the two delimited bodies with `XmlEscapeCData` and `XmlEscapeComment`. The raw spelling can be a fragment containing several lexer tokens. Empty decoded data is valid.

The [public wrappers](Specification.md#provide-both-public-writer-overloads) share one path. The `TextWriter&` overload constructs `ParsingWriter writer(output, false)` and delegates to the `ParsingWriter&` overload. The latter runs the escape visitor on the original nodes, including any replacement subtrees, before calling the generated entry. A caller-supplied writer passes through unchanged. Child calls reuse the same prepared tree. The string-returning APIs collect the text through the plain overload.

Follow the [Workflow pattern](Workflow.md#wfprint-overloads) for JSON and XML. Each print leaves the new `fieldRaw.value` on the node. Callers that need the input spelling can [print a copy](Specification.md#parse-edit-and-print). The recorder and node-keyed overrides such as `FormatArrayItems` receive the original pointers.

The [XML grammar](Examples.md#adjacent-xml-text) uses `{XSubNode:subNodes ; @@!}`. Generate the ordinary repetition and its separator. Retain the child and field markers even if the lexer reads several children as a single token. A [content-only wrapper](Specification.md#print-xml-content) can use the public child entry once per item on the same writer.

### Printing a stored spelling

For each captured token use its stored spelling, or the prepared raw spelling for an escaped field. Keep the entire spelling together. Layout and automatic separation can act only at its outer gaps. Preserve the expected token kind or set of kinds from the selected syntax. A field always follows this rule, regardless of who constructed the node.

A compiler can put `"2"` in a floating-point node, `"-7"` in an integer node or `"<prop>Name"` in a name field. The [Workflow examples](Workflow.md#printing-compiler-built-trees) use the ordinary grammar clauses. For example, the floating node selects `FLOAT:value` even though the lexer reads `2` as `INTEGER`. No declaration, predicate or origin check is needed. Keep any required grouping outside the stored spelling. A mismatch reaches the same best-effort check as [standalone XML text](Examples.md#adjacent-xml-text).

Emit one pair of token markers around the complete stored text. Preserve the node pointer, field value, token kind and input index. For `return -7;`, the integer node and its token both cover offsets 7–8. The two lexer tokens introduce no extra callbacks.

## Output and positions

Use one output session per print. Every generated call and C++ override appends to it. Resolve [pending indentation](#layout-in-syntax) in the plan, before [automatic separation](Algorithm.md#automatic-separation). Place the prefix before the opening markers of the token and any child starting at that token. Keep already open enclosing ranges intact. After [lexical formatting](#lexical-formatting), freeze the planned text, intended token spans and markers together. Never regenerate indentation during writer replay.

### Automatic separation

Use the specified spelling for automatic separation. Validate it with the target lexer before generation. It must produce one complete, nonempty discarded token in isolation. In the examples a single space satisfies `discard SPACE:/s+`. A token name alone cannot specify the width of that match.

1. [Form the reference spans](Algorithm.md#decide-what-can-change) after lexical formatting. Read each contiguous run joined by `@@!` or an emitted `@@` token as a single piece of text. Its interior may lex as one or several tokens. Check the surrounding boundaries and keep all marker offsets. Outside these runs, preserve the planned token kinds and extents.
2. If necessary, [search the editable gaps](Algorithm.md#search-all-insertion-counts-with-finite-state) for the fewest copies of the separator. A repair can revisit an earlier gap or use several copies at one gap. `IsClosedToken` alone cannot justify releasing a prefix.
3. Use the insertions only if the full result verifies through EOF. Otherwise drop all tentative insertions and write the original plan, including its layout and markers. This is a best-effort check. It never selects another clause, changes grouping, retries formatting, calls application code again or reports a structural error. Replay the final operations to the writer once.

For Workflow `1.2;`, the semicolon closes a `FLOAT`. If the plan requested `INTEGER DOT INTEGER` followed by the semicolon, a space after the first digit gives `1 .2;`. If the plan requested `FLOAT`, preserve `1.2;`.

### Nested range markers

On an ordinary tree, pair each opening event with its closing event in stack order. The first version has no `ToResolve` output. [Spliced list items](Algorithm.md#a-list-with-a-distinct-final-item) need one additional rule. Record the original node from its first replacement to its last in final output order, including intervening siblings. If these origin intervals cross, pair their markers by the original node pointer. Each node occurs only once. Run the same checks with a recorder, with range updates, with both and with neither.

Queue range markers alongside pending text. A later space belongs **between** tokens. When the characters are final, replay every marker as a call on the supplied `ParsingWriter`. Extend the node overloads `BeforePrint(ParsingAstBase*)` and `AfterPrint(ParsingAstBase*)` with corresponding `ParsingToken&` overloads. For example, the committed operations for a JSON string are the same in every [writer mode](Specification.md#record-output-positions).

```cpp
writer.BeforePrint(node.Obj());
writer.BeforePrint(node->content);
writer.BeforePrint(node->contentRaw);
writer.WriteString(node->contentRaw.value);
writer.AfterPrint(node->contentRaw);
writer.AfterPrint(node->content);
writer.AfterPrint(node.Obj());
```

The generated code never checks `updateRanges` or the recorder. Fixed punctuation and layout also pass through the writer so they advance its position even without a stored token. Flush all pending text and markers before returning to the wrapper. A subsequent call on the same writer continues at that position.

The writer owns the following decisions.

1. Track characters when `updateRanges` is true (the default) or a node recorder is present. Only the writer can skip range bookkeeping when both are absent. Always forward the text.
2. Match each closing marker to its opening position. Use the final characters, inclusive ends and the writer's `codeIndex`. Notify the node recorder before replacing the node's previous range, so [`ParsingOriginalLocationRecorder`](Facts.md#positions) can read it. Token markers require no recorder callback.
3. With updates enabled, assign the completed range to the node or token. With updates disabled, preserve the input ranges. The escape pass refreshes raw spellings in either mode. Preserve token kind and input token index in either case. An empty spelling has no inclusive range. Consume its markers without updating a range or notifying a recorder.

Mark a node once across reuse and grouping, including its parentheses. For `@escaping`, map both members to the full encoded spelling. For XML's `local Element.closingName <- Element.name;`, record the opening occurrence on `name` and the closing occurrence on `closingName`. A field with no output occurrence has no new range.

For example, printing `{"k": 1}` puts the key at indices 1–3 and the number at 6. Turning off the colon space moves the number to 5. Toggling range updates alone must leave the text identical. Preserve the existing [Workflow node recorder](Facts.md#positions) even when the caller chooses to keep original AST ranges.

Reserve the point before each node is emitted for a future decision to copy an unchanged source slice. This version defines no edit marks, copying algorithm or additional formatting syntax for it.
