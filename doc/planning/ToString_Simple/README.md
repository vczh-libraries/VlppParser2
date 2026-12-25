# ToString Planning

- Only the `Spec`, `Design` and `Facts` sections can be updated to index other files in this folder.
- I am going to discuss with you about the design and implementation of the feature.
- When i agree with your idea, write them in other files and index them under `Design`.
- When you find important fact about the code that restricts the design, write them in ither files and index them under `Facts`.
- You are free yo organize materials in your preferred way in this folder.
- Respond me in Chinese meanwhile keeping terms in the source code in English words, keep all documents in English.

## Background

- This project is a GLR parser generator, this feature is about its reversing, turning AST back to code.
- For `@escaping var field : token;`, the public API decodes `fieldRaw` into `field` after parsing and prepares `fieldRaw.value` from `field.value` before printing. Both handwritten visitors operate in place. The new raw spellings remain on the tree. [Print a copy](Specification.md#parse-edit-and-print) to keep the input spellings.

## Goal of the Feature

- Generate a C++ visitor that chooses syntax from an AST and supports formatting. Resolve choices from the grammar and fields whenever possible. If a decision still belongs to the author, report it during generation and accept a DSL policy or a typed C++ override.
- The [tokenization check](Algorithm.md#automatic-separation) can only add discarded separators at gaps left open by the chosen output. An emitted `@@` token or an executed `@@!` fixes that position. If separation fails, emit the original plan unchanged. Never reconsider a clause, change a field or rerun user code.
- Send node and token markers to `vl::glr::ParsingWriter`. It updates ranges by default. Plain `TextWriter` overloads delegate with updates disabled. String-returning functions collect their output through the plain overload.

## Acceptance

The first version targets **ParserGen itself, JSON, XML, InstanceQuery and Workflow**. Start from a tree and produce the simplest input that expresses it under the requested rule and formatting. Preserve the existing printers' output where appropriate, correcting stale spellings and removing redundant grouping. In particular, derive the parentheses of binary expressions from the grammar.

| Target | Examples to cover |
| --- | --- |
| ParserGen | Cover [all three definition printers](Specification.md#print-parsergens-own-definitions) together. Test `TypeAstToCode` for `Ast.txt`, `SyntaxAstToCode` for `Syntax.txt` including printer annotations, and `PrinterAstToCode` for `Printer.txt` including its own printer definition. |
| JSON | Exercise scalar and container entries, escaping, empty lists and nested layout settings. |
| XML | Exercise short and long elements, local closing-name redirection and [adjacent text](Examples.md#adjacent-xml-text) with `{XSubNode:subNodes ; @@!}`. Check the handwritten [`XmlPrintContent` loop](Specification.md#print-xml-content) on the same children. |
| InstanceQuery | Distinguish the wildcard from intersection. Check cascades and set-operation grouping with and without forced parentheses. |
| Workflow | Exercise all eight printer entries, operator precedence and associativity, types and declaration lists. Compare expansion in a parent list with [standalone `WfPrint`](Workflow.md#print-a-standalone-declaration), including nested and single-item expansions, raw state machines, indentation and ranges. |

Use ordinary parser-shaped trees. Each node has one occurrence. Assume no cycles or shared subtrees, including in expansions. Neither escaping nor printing needs a graph check. Reject printer generation if **any** input AST definition declares an `@ambiguous class`. None of the five targets needs `ToResolve`. ParserGen can still print an AST definition *describing* such a class. The definition parser's own node types determine eligibility.

Enumerate many inputs for each entry and exercise the generated printer with the real parser. Fix the formatting options for each test. Hardcode the expected strings in the unit tests, including predictable simplifications.

| Input | Expected output | Assertion |
| --- | --- | --- |
| `a - (b - c)` | `a - (b - c)` | `input == print(parse(input))` |
| `(((a) + b)) * c` | `(a + b) * c` | `simplified == print(parse(input))` |
| `(a - b) - c` | `a - b - c` | `simplified == print(parse(input))` |

These examples turn optional wrapping off. Also reparse ordinary output and compare the [effective tree](Algorithm.md#what-counts-as-a-solution) so an unambiguous but different interpretation fails the test. Vary nesting, operator pairs, optional parts, list lengths and surrounding syntax. Minimize each failure, keep it as a regression and fix the grammar, policy or selection algorithm. Coverage of these five printers is the goal. We do not require a proof for every GLR grammar.

Report impossible **structure** at print time, for example a bare `return` in a `try` slot that requires a block. For stored text outside the source grammar, test the expected spelling and ranges directly. [Workflow literals and synthetic names](Workflow.md#printing-compiler-built-trees) such as `-7`, `2` in a floating node and `<prop>Name` need no special declaration or provenance test. Likewise `XmlPrint(Text("a b"))` writes `a b` even though [`XText`](../../../Source/Xml/Syntax/Syntax.txt#L5) accepts one token. Neither case promises a source round trip.

## Manually Exposing APIs

ParserGen generates `PrinterVisitor` and one `WriteR` method per exported rule `R`. Implement the following public functions by hand. For JSON, XML and Workflow, escape the tree once in the `ParsingWriter&` overload and reuse that writer for every generated call. [Plain writer overloads](Specification.md#provide-both-public-writer-overloads) delegate with `ParsingWriter(output, false)`.

| Handwritten API | How to implement it |
| --- | --- |
| `TypeAstToCode`, `SyntaxAstToCode`, `PrinterAstToCode` | Wrap the output in `ParsingWriter(output, false)` and call [`WriteFile` on the corresponding visitor](Specification.md#print-parsergens-own-definitions). |
| `JsonPrint` | [Map `crlf` and `compact` to `multilineOption`](Examples.md#choosing-a-layout), copy spacing and indentation, then call `WriteJValue` on a visitor implementing `IsEmpty` and `IsCompact`. |
| `XmlPrint`, [`XmlPrintContent`](Specification.md#print-xml-content) | For a node, call `Write`. For content, call `WriteXSubNode` on each child in order. Add no separators, tags or range for the parent. |
| `JsonToString`, `XmlToString` | Capture the plain writer overload's output with `GenerateToStream`. |
| `GuiIqPrint` | Call `WriteQueryRoot` with a `ParsingWriter` over the stream writer. To retain [cascade flattening](Examples.md#cascade-grouping), implement `FormatCascadeQuery` to print both sides in order. |
| [`WfPrint`](Workflow.md#wfprint-overloads) | Forward `indent` to each entry. Set `indentFirstLine` only for `Write_Module`. Pass the original statement to `Write_CoProvider` for a surviving coroutine provider or `Write_Statement` otherwise. |
| [`WfPrint` for one declaration](Workflow.md#print-a-standalone-declaration) | Recursively walk enabled, nonempty `expandedDeclarations`. Bracket each origin with `BeforePrint` and `AfterPrint`. Write a blank line and `indent` between items. Call `Write_StateMachine` or `Write_Declaration` for each surviving node. |

## Future Versions

- **Preserved ambiguity (`ToResolve`).** The first version temporarily rejects AST definitions with `@ambiguous class`. Revisit whether to ask the application to supply a policy or to generate a [shared spelling for all candidates](Algorithm.md#printing-a-preserved-ambiguity). Keep the [crossing range example](Facts.md#crossing-ranges-in-ambiguity-candidates) for the writer design.
- **Selective regeneration for editors.** Let the caller mark the subtrees to regenerate. Format those subtrees and copy untouched source slices verbatim, preserving comments and whitespace. Leave a decision point before [emitting each node](Generation.md#output-and-positions).

## Spec

[Writing and using a generated printer](Specification.md) covers the syntax extensions, the printer DSL in ParserGen notation, AST-to-text selection, diagnostics and the generated C++ interface. Start with the [syntax and printer reference](Specification.md#what-the-two-languages-add). See [public writer overloads](Specification.md#provide-both-public-writer-overloads), [range updates and recorders](Specification.md#record-output-positions) and [Workflow integration](Workflow.md#wfprint-overloads).

## Design

1. [Writing a printer](Examples.md) with examples for [JSON](Examples.md#json), [XML](Examples.md#xml), [InstanceQuery](Examples.md#instancequery) and [Workflow](Examples.md#workflow)
2. [Public printer entries](Generation.md#entry-rules), [declaring predicates](Generation.md#declared-predicates), [choosing a layout](Examples.md#choosing-a-layout) and [placing spaces and line breaks](Examples.md#placing-spaces-and-line-breaks)
3. [Running the common block before guards](Specification.md#run-the-common-block-before-testing-guards) and [formatting scope](Generation.md#formatting-scope) illustrated by [nested containers](Examples.md#nested-containers)
4. [Deferred indentation](Generation.md#layout-in-syntax), [checking indentation balance](Generation.md#checking-indentation-balance), [blank lines between declarations](Workflow.md#printing-declaration-lists), [Workflow blocks](Examples.md#layout-inside-a-clause) and [Python-style indentation](Examples.md#python-style-indentation)
5. [Generating a printer from syntax](Generation.md), including [clause selection](Generation.md#choosing-an-output), [parentheses](Generation.md#parentheses), [custom printing](Generation.md#custom-printing) and [output positions](Generation.md#output-and-positions)
6. [Global defaults](Specification.md#share-defaults-across-entries), [lexical formatting](Generation.md#lexical-formatting), [rule-local patterns](Specification.md#restrict-a-pattern-to-one-rule-invocation), [syntax overrides](Generation.md#local-overrides), [explicit output tokens](Generation.md#explicit-output-tokens) and [printer-only separators](Generation.md#printer-only-separators), plus [operator spacing and grouping](Specification.md#space-operators-and-request-parentheses)
7. [Complete Workflow printer](Workflow.md) with [spacing rules](Workflow.md#spacing), [constructor separators](Workflow.md#constructor-separators), [all five syntax files](Workflow.md#types), [the application predicate](Workflow.md#what-still-needs-the-application) and [annotation counts](Workflow.md#size)
8. [Choosing syntax from an AST](Algorithm.md), including the [round-trip contract](Algorithm.md#what-counts-as-a-solution), [optional punctuation](Algorithm.md#the-optional-colon), [local printing preferences](Algorithm.md#applying-printer-preferences) and [cases that need the author](Algorithm.md#where-the-author-must-decide)
9. [Checking a child in context](Algorithm.md#checking-a-child-in-context), [deriving precedence](Algorithm.md#deriving-precedence-from-operand-rules), [dangling `else` with `+[]`](Algorithm.md#dangling-else-with-a-preferred-optional) and [grouping by operand rule](Algorithm.md#grouping-by-operand-rule)
10. [Diagnosing printer choices](Diagnostics.md), including [generation diagnostics](Diagnostics.md#what-the-author-sees), [runtime errors for unrepresentable trees](Diagnostics.md#runtime-errors-for-unrepresentable-trees), [finding a witness](Diagnostics.md#finding-a-witness) and [reporting each decision once](Diagnostics.md#reporting-each-decision-once)
11. [Desugaring](Generation.md#desugaring), [selecting syntax after replacement](Algorithm.md#selecting-after-desugaring), [the generated printer visitor](Generation.md#the-generated-printer-visitor) and [overriding one JSON repetition](Examples.md#a-layout-decision-that-requires-c)
12. [Splicing an expansion into its parent](Algorithm.md#splicing-an-array-into-its-parent), [checking array destinations](Diagnostics.md#checking-array-replacements), [placing a distinct final item](Algorithm.md#a-list-with-a-distinct-final-item) and [an implicit constructor after a state machine](Workflow.md#an-implicit-constructor-after-a-state-machine)
13. [Automatic separation](Algorithm.md#automatic-separation), [separation checks](Algorithm.md#checking-automatic-separation), [buffering and marker replay](Generation.md#automatic-separation), [specifying the separator](Specification.md#choose-a-discarded-separator) and [adjacent XML text](Examples.md#adjacent-xml-text)
14. [Errors in printer definitions](Specification.md#errors-in-printer-definitions) and [binding source rules through switch specialization](Specification.md#bind-rules-before-switch-specialization)
15. [InstanceQuery cascade grouping](Examples.md#cascade-grouping), [compiler-built Workflow trees](Workflow.md#printing-compiler-built-trees) and [Workflow membership and grouping](Algorithm.md#membership-operands-in-workflow)
16. [Printing a stored spelling](Generation.md#printing-a-stored-spelling), [signed literals and synthetic identifiers](Workflow.md#printing-compiler-built-trees) and [the limits of round-trip checking](Specification.md#print-compiler-built-spellings)

## Facts

- [Escaped fields and the JSON and XML printers](Facts.md#escaped-fields)
- [Workflow](Facts.md#workflow), [`WfPrint` callers](Facts.md#wfprint-callers), [InstanceQuery](Facts.md#instancequery) and [position recording](Facts.md#positions)
- [Workflow ambiguity probes by grammar revision](Facts.md#workflow-ambiguity-probes), [empty lists and missing clauses](Facts.md#empty-lists-and-missing-clauses) and [exhaustive comparison of the earlier and current membership rules](Algorithm.md#checking-infix-expressions)
- [Three grammars for dangling `else`](Facts.md#three-grammars-for-dangling-else) and [testing the preferred optional](Algorithm.md#checking-preferred-optionals)
- [Rule sets computed for recursive statements](Diagnostics.md#check-against-the-dangling-else-grammars)
- [Workflow expansion fields](Facts.md#workflow-expansion-fields), [implicit constructors](Facts.md#implicit-constructors), [compiler-generated spellings](Facts.md#compiler-generated-spellings) and [RPC wrapper output](Facts.md#compiler-generated-statements)
- [Why preserved ambiguity needs crossing ranges](Facts.md#crossing-ranges-in-ambiguity-candidates) (outside the first version)
- [Workflow AST construction inventory in Workflow and GacUI](Facts.md#workflow-ast-construction-inventory)
