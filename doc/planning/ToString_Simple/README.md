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
- We will keep the DSL only serving `ToString`:
  - Support formatting.
  - Generated visitors always send node and token markers to `vl::glr::ParsingWriter`. The writer updates ranges by default. Plain `TextWriter` overloads delegate with updates disabled.
  - Reserve the ability to implement another switch feature but not in this plan yet: mark which AST should regenerate, formmatting only applies here, the rest will be copied from a user provided code and keep them exactly unchanged. This would help implementing editor features.
- Adding new features to ParserGen syntax is acceptable.
- It should be able to replace formatting and printers for current JSON/XML/Workflow/InstanceQuery implementation accurately, that is the output string should not change, considering allowing formatting for Workflow.
  - The printer visitor is able to optionally produce simplified code, e.g., reducing unnecessary paranthesis, such inaccuratecy to existing implementation is expected.
  - The existing printer visitor might miss something, due to syntax involving while forget to fix the print visitor, such fixing is reasonable.
- It should insert specified discard token automatically when needed.
  - Tokens emit to a string buffer, and will be kept until the first closed token is recognized, and then either fix the output by inserting a discard token, or remove the first token from the buffer.
- ParserGen generates a C++ visitor. Public string-returning functions collect its output through the plain writer overload.

## Known Issue

- Workflow compiler desugaring produces names like `<prop>Name`, which is actually illegal, it is not possible to presume the correctness of printed code.
- Still need to design how to print AST wich `ToResolve` node appeared.
- Consecutive text node in XML should print without anything between them, but it breaks the rule that auto discard token rule.
  - Solution: `@format` could be used here so users can handle the special case by themselves.

## Spec

[Writing and using a generated printer](Specification.md) covers the syntax extensions, the printer DSL in ParserGen notation, AST-to-text selection, diagnostics and the generated C++ interface. Start with the [syntax and printer reference](Specification.md#what-the-two-languages-add). See [public writer overloads](Specification.md#provide-both-public-writer-overloads), [range updates and recorders](Specification.md#record-output-positions) and [Workflow integration](Workflow.md#wfprint-overloads).

## Design

1. [Writing a printer](Examples.md) with examples for [JSON](Examples.md#json), [XML](Examples.md#xml), [InstanceQuery](Examples.md#instancequery) and [Workflow](Examples.md#workflow)
2. [Public printer entries](Generation.md#entry-rules), [declaring predicates](Generation.md#declared-predicates), [choosing a layout](Examples.md#choosing-a-layout) and [placing spaces and line breaks](Examples.md#placing-spaces-and-line-breaks)
3. [Running the common block before guards](Specification.md#run-the-common-block-before-testing-guards) and [formatting scope](Generation.md#formatting-scope) illustrated by [nested containers](Examples.md#nested-containers)
4. [Indentation hints](Generation.md#layout-in-syntax), [checking indentation balance](Generation.md#checking-indentation-balance), [Workflow blocks](Examples.md#layout-inside-a-clause) and [Python-style indentation](Examples.md#python-style-indentation)
5. [Generating a printer from syntax](Generation.md), including [clause selection](Generation.md#choosing-an-output), [parentheses](Generation.md#parentheses), [custom printing](Generation.md#custom-printing) and [output positions](Generation.md#output-and-positions)
6. [Global defaults](Specification.md#share-defaults-across-entries), [lexical formatting](Generation.md#lexical-formatting), [rule-local patterns](Specification.md#restrict-a-pattern-to-one-rule-invocation), [syntax overrides](Generation.md#local-overrides), [explicit output tokens](Generation.md#explicit-output-tokens) and [printer-only separators](Generation.md#printer-only-separators), plus [operator spacing and grouping](Specification.md#space-operators-and-request-parentheses)
7. [Complete Workflow printer](Workflow.md) with [spacing rules](Workflow.md#spacing), [constructor separators](Workflow.md#constructor-separators), [all five syntax files](Workflow.md#types), [application hooks](Workflow.md#what-still-needs-the-application) and [annotation counts](Workflow.md#size)
8. [Choosing syntax from an AST](Algorithm.md), including the [round-trip contract](Algorithm.md#what-counts-as-a-solution), [preserved ambiguities](Algorithm.md#printing-a-preserved-ambiguity), [optional punctuation](Algorithm.md#the-optional-colon), [local printing preferences](Algorithm.md#applying-printer-preferences) and [cases that need the author](Algorithm.md#where-the-author-must-decide)
9. [Checking a child in context](Algorithm.md#checking-a-child-in-context), [deriving precedence](Algorithm.md#deriving-precedence-from-operand-rules), [dangling `else` with `+[]`](Algorithm.md#dangling-else-with-a-preferred-optional) and [minimizing grouping](Algorithm.md#choosing-the-fewest-grouping-pairs)
10. [Diagnosing printer choices](Diagnostics.md), including [sample diagnostics](Diagnostics.md#what-the-author-sees), [finding a witness](Diagnostics.md#finding-a-witness) and [reporting each decision once](Diagnostics.md#reporting-each-decision-once)
11. [Desugaring](Generation.md#desugaring), [selecting syntax after replacement](Algorithm.md#selecting-after-desugaring), [the generated printer visitor](Generation.md#the-generated-printer-visitor) and [overriding one JSON repetition](Examples.md#a-layout-decision-that-requires-c)
12. [Splicing an expansion into its parent](Algorithm.md#splicing-an-array-into-its-parent), [checking array destinations](Diagnostics.md#checking-array-replacements) and [printing Workflow declaration lists](Workflow.md#printing-declaration-lists)

## Facts

- [Escaped fields and the JSON and XML printers](Facts.md#escaped-fields)
- [Workflow](Facts.md#workflow), [InstanceQuery](Facts.md#instancequery) and [position recording](Facts.md#positions)
- [Workflow ambiguity probes](Facts.md#workflow-ambiguity-probes) and [comparison with exhaustive enumeration](Algorithm.md#checking-infix-expressions)
- [Three grammars for dangling `else`](Facts.md#three-grammars-for-dangling-else) and [testing the preferred optional](Algorithm.md#checking-preferred-optionals)
- [Rule sets computed for recursive statements](Diagnostics.md#check-against-the-dangling-else-grammars)
- [Workflow expansion fields](Facts.md#workflow-expansion-fields)
