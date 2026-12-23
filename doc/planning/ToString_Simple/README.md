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

- Different rules and clauses could producr the same AST class, I expect the generated `ToString` to deal with such ambiguity automatically.
  - Some rule could be designed to pick the best option from ambiguous candidates, but it should be intuitive.
  - When it can't, an error should be generated during generating the `ToString` C++ algorithm unless users provide their implementation.
  - Implementation could be in DSL, that's how to help users express some complexity that can't simply inffered from syntax and AST.
  - Implementation could be in C++, we should generate code that directly call them instead of implementing any kind of runtime binding.
  - Report a runtime error if no input can produce the target. The [compiler-built spellings](Workflow.md#printing-compiler-built-trees) below have a separate contract for inspection output.
- We will keep the DSL only serving `ToString`:
  - Support formatting.
  - Generated visitors always send node and token markers to `vl::glr::ParsingWriter`. The writer updates ranges by default. Plain `TextWriter` overloads delegate with updates disabled.
  - Reserve the ability to implement another switch feature but not in this plan yet: mark which AST should regenerate, formmatting only applies here, the rest will be copied from a user provided code and keep them exactly unchanged. This would help implementing editor features.
- Adding new features to ParserGen syntax is acceptable.
- It should be able to replace formatting and printers for current JSON/XML/Workflow/InstanceQuery implementation accurately, that is the output string should not change, considering allowing formatting for Workflow.
  - The printer visitor is able to optionally produce simplified code, e.g., reducing unnecessary paranthesis, such inaccuratecy to existing implementation is expected.
  - The existing printer visitor might miss something, due to syntax involving while forget to fix the print visitor, such fixing is reasonable.
- [Insert a discarded separator](Algorithm.md#automatic-separation) only where the target lexer needs it. A later insertion can change an earlier match. Verify the repaired output before committing text or ranges.
- ParserGen generates a C++ visitor. Public string-returning functions collect its output through the plain writer overload.

## Known Issue

- **Compiler-built Workflow spellings**. Let the [generated printer](Generation.md#printing-a-stored-spelling) keep the original text of a selected field even when the lexer reads it differently. The same mechanism covers numeric literals and synthetic identifiers. The declaration and the way to recognize compiler-generated occurrences remain open.
  - Accept `WfFloatingExpression("2")` from GacUI, `WfFloatingExpression("0")` from `CreateDefaultValue` and `WfIntegerExpression("-7")` from RPC `CreateInt`. Keep the [existing producers](Facts.md#compiler-generated-spellings). A producer need not add a decimal point or split off a unary operator.
  - [Print the stored spelling](Workflow.md#printing-compiler-built-trees) as one field. Preserve its range and check the boundaries with surrounding tokens. A reparse can yield a different literal class, a unary expression, or no source tree for a synthetic name.
  - Expansion can introduce `<prop>Name` and `<state>stateMachineObject`. Disabling expansion still leaves names built directly into the input tree.
  - Before `Rebuild`, `<Workflow repo>/Source/Analyzer/Rpc/WfAnalyzer_GenerateRpc.cpp` creates `Value<Cached>` and `Value<Available>` for a cached property `Value`.
  - GacUI builds `<this>` and `<…>Initialize` in `<GacUI repo>/Source/Compiler/WorkflowCodegen/GuiInstanceLoader_WorkflowModule.cpp`. Even a module name can be synthetic. `<GacUI repo>/Source/Compiler/GuiInstanceLoader_PredefinedTypeResolvers.cpp` prefixes class names with `<constructor>`.
  - Keep the exception local to the selected occurrence. Angle brackets alone cannot identify an internal name. Ordinary user tokens, missing operands and invalid statement shapes still require their usual checks.
- Still need to design how to print AST with `ToResolve` node appeared.
- **Missing fragment entries**. A `format` override runs inside a print session started by an entry rule. It can join [adjacent XML text](Examples.md#adjacent-xml-text) in `format Element.subNodes;`. A protected helper alone cannot start a session with the right grammar context, supply the writer and formatting, and finish the lexer and pending ranges at EOF.
  - **Standalone XML text**. `XmlPrint(Text("a b"))` emits two `NAME` tokens. Empty or whitespace-only text emits none. [`XText`](../../../Source/Xml/Syntax/Syntax.txt#L5) consumes exactly one token. There is no enclosing element to collect and decode a run of children.
  - **XML content**. `XmlPrintContent(element)` must print just the children, including an empty list, with no tags, attributes or range for the element. The ordinary element entry owns all of those.
  - **Standalone Workflow declarations**. [`WfPrint(Ptr<WfDeclaration>, ...)`](Workflow.md#printing-declaration-lists) needs a member list at the caller's indentation. One input can expand to several siblings or remain a raw final state machine. A scalar entry cannot consume the siblings, and printing a class would add a header, braces and an owner range.
- Fixing Code Generation
  - Keep the [RPC fixes](Workflow.md#remaining-rpc-producer-fixes) in `<Workflow repo>/TODO_TASK1.md`. The [source inventory](Facts.md#workflow-ast-construction-inventory) separates input-dependent checks from confirmed issues. The analyzer bug for parsed `(-7) of Int8` remains in `<Workflow repo>/TODO_TASK2.md`.
  - **Workflow RPC wrappers** in `<Workflow repo>/Source/Analyzer/Rpc/`
    - `WfAnalyzer_RpcAstHelpers.cpp` at 440–463 and 561–566. Check `CreateIf`, `CreateTry`, `CreateTryCatch` and `AddSwitchCase` against the [required block slots](Facts.md#compiler-generated-statements). Preserve legal `else if` chains.
    - `WfAnalyzer_GenerateRpc.cpp`. Wrap bare statements in `if`, `case` and `default` at 794–801, 839–848, 867–878, 1245–1251, 1284, 1616–1617, 1710 and 1739–1741. Wrap the dispatch switches directly under `try` at 904 and 963.
    - `WfAnalyzer_GenerateRpc_JsonSerialization.cpp`. Wrap bare assignments, raises and returns at 295–298, 338–344, 797–825 and 1121–1124. Wrap the dispatch switches under `try` at 1170 and 1229.
    - In the same file the local `object` collides with `TYPE_OBJECT`. Rename it to `jsonObject` and update its references at 663–678, 690–715, 767–773, 824, 831, 844 and 879–894. Preserve JSON field names.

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
8. [Choosing syntax from an AST](Algorithm.md), including the [round-trip contract](Algorithm.md#what-counts-as-a-solution), [preserved ambiguities](Algorithm.md#printing-a-preserved-ambiguity), [optional punctuation](Algorithm.md#the-optional-colon), [local printing preferences](Algorithm.md#applying-printer-preferences) and [cases that need the author](Algorithm.md#where-the-author-must-decide)
9. [Checking a child in context](Algorithm.md#checking-a-child-in-context), [deriving precedence](Algorithm.md#deriving-precedence-from-operand-rules), [dangling `else` with `+[]`](Algorithm.md#dangling-else-with-a-preferred-optional) and [grouping by operand rule](Algorithm.md#grouping-by-operand-rule)
10. [Diagnosing printer choices](Diagnostics.md), including [generation diagnostics](Diagnostics.md#what-the-author-sees), [runtime errors for unrepresentable trees](Diagnostics.md#runtime-errors-for-unrepresentable-trees), [finding a witness](Diagnostics.md#finding-a-witness) and [reporting each decision once](Diagnostics.md#reporting-each-decision-once)
11. [Desugaring](Generation.md#desugaring), [selecting syntax after replacement](Algorithm.md#selecting-after-desugaring), [the generated printer visitor](Generation.md#the-generated-printer-visitor) and [overriding one JSON repetition](Examples.md#a-layout-decision-that-requires-c)
12. [Splicing an expansion into its parent](Algorithm.md#splicing-an-array-into-its-parent), [checking array destinations](Diagnostics.md#checking-array-replacements), [placing a distinct final item](Algorithm.md#a-list-with-a-distinct-final-item) and [an implicit constructor after a state machine](Workflow.md#an-implicit-constructor-after-a-state-machine)
13. [Automatic separation](Algorithm.md#automatic-separation), [separation checks](Algorithm.md#checking-automatic-separation), [buffering and marker replay](Generation.md#automatic-separation), [specifying the separator](Specification.md#choose-a-discarded-separator) and [adjacent XML text](Examples.md#adjacent-xml-text)
14. [Checking a common spelling for `ToResolve`](Algorithm.md#checking-a-common-spelling) and [recording ranges in shared text](Generation.md#markers-for-shared-text)
15. [InstanceQuery cascade grouping](Examples.md#cascade-grouping), [compiler-built Workflow trees](Workflow.md#printing-compiler-built-trees) and [the planned Workflow membership rules](Algorithm.md#membership-operands-in-workflow)
16. [Printing a stored spelling](Generation.md#printing-a-stored-spelling), [signed literals and synthetic identifiers](Workflow.md#printing-compiler-built-trees) and [the limits of round-trip checking](Specification.md#print-compiler-built-spellings)

## Facts

- [Escaped fields and the JSON and XML printers](Facts.md#escaped-fields)
- [Workflow](Facts.md#workflow), [InstanceQuery](Facts.md#instancequery) and [position recording](Facts.md#positions)
- [Ambiguity probes on the built-in Workflow parser](Facts.md#workflow-ambiguity-probes) and [exhaustive comparison of both membership grammars](Algorithm.md#checking-infix-expressions)
- [Three grammars for dangling `else`](Facts.md#three-grammars-for-dangling-else) and [testing the preferred optional](Algorithm.md#checking-preferred-optionals)
- [Rule sets computed for recursive statements](Diagnostics.md#check-against-the-dangling-else-grammars)
- [Workflow expansion fields](Facts.md#workflow-expansion-fields), [implicit constructors](Facts.md#implicit-constructors), [compiler-generated spellings](Facts.md#compiler-generated-spellings) and [statements](Facts.md#compiler-generated-statements)
- [Crossing ranges in ambiguity candidates](Facts.md#crossing-ranges-in-ambiguity-candidates)
- [Workflow AST construction inventory in Workflow and GacUI](Facts.md#workflow-ast-construction-inventory)
