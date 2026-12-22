# ToString Planning

- Only the `Design` and `Facts` section can be updated to index other files in this folder.
- I am going to discuss with you about the design and implementation of the feature.
- When i agree with your idea, write them in other files and index them under `Design`.
- When you find important fact about the code that restricts the design, write them in ither files and index them under `Facts`.
- You are free yo organize materials in your preferred way in this folder.
- Respond me in Chinese meanwhile keeping terms in the source code in English words, keep all documents in English.

## Background

- This project is a GLR parser generator, this feature is about its reversing, turning AST back to code.
- Handling `@escaping token field;`.
  - Before calling the generated `ToString` algorithm we also call manual maintains to unescape from `field` to `fieldRaw`.
  - Users generated parser and `ToString` won't call these visitors automatically, their API maintainer is responsible to do this by themselves.
- Different rules and clauses could producr the same AST class, I expect the generated `ToString` to deal with such ambiguity automatically.
  - When it can't, an error should be generated during generating the `ToString` C++ algorithm unless users provide their implementation.
  - Implementation could be in DSL, that's how to help users express some complexity that can't simply inffered from syntax and AST/
  - Implementation could be in C++, we should generate code that directly call them instead of implementing any kind of runtime binding.
- We will keep the DSL only serving `ToString`:
  - Support formatting.
  - Generated code should offer a switch to AST/token's text range position during printing.
  - Reserve the ability to implement another switch feature but not in this plan yet: mark which AST should regenerate, formmatting only applies here, the rest will be copied from a user provided code and keep them exactly unchanged. This would help implementing editor features.
- Adding new features to ParserGen syntax is acceptable.
- It should be able to replace formatting and printers for current JSON/XML/Workflow/InstanceQuery implementation accurately, that is the output string should not change, considering allowing formatting for Workflow.
- `ToString` will be generated in C++ code.
