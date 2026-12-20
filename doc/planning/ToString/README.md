# ToString Planning

- Only the `Design` and `Facts` section can be updated to index other files in this folder.
- I am going to discuss with you about the design and implementation of the feature.
- When i agree with your idea, write them in other files and index them under `Design`.
- When you find important fact about the code that restricts the design, write them in ither files and index them under `Facts`.
- You are free yo organize materials in your preferred way in this folder.
- Respond me in Chinese meanwhile keeping terms in the source code in English words, keep all documents in English.

## Background

- This project is a GLR parser generator, this feature is about its reversing, turning AST back to code.
- Escaping is current implemented in a way where we don't know if a token in AST has been escaped or not, I am proposing a change to address this.
  - Support `@escaping token field;`.
  - It generates a token field `fieldRaw` and string field `field` in C++ AST classes.
  - Currently XML and JSON parsers have manually written visitors to escape things after parsing.
  - We will keep them manually maintained but instead of changing the token in place, we should escape from `fieldRaw` to `field`.
  - Before calling the generated `ToString` algorithm we also call manual maintains to unescape from `field` to `fieldRaw`.
  - This makes `field` always stores escaped content and `fieldRaw` stores the original token from the text to parse.
  - Users generated parser and tostring won't call these visitors automatically, their API maintainer is responsible to do this by themselves.
- We may need to support coroutine on `LazyList`, rewriting all operators with coroutine if apprioriate, and eventually removing `Clone` and `Reset`.
  - Callers of `Clone` and `Reset` are all verified and can be refactored easily.
- Different rules and clauses could producr the same AST class, I expect the generated tostring to deal with such ambiguity automatically.
  - When it can't, an error should be generated during generating the tostring C++ algorithm unless user provides its implementation or hint with our DSL.
- The same DSL is going to handle AST transform (no side effect) but this feature is non-scope, we just need to be prepared when designing the DSL.
- I am fine with adding hints in syntax directly.
- The DSL is expected to be function with pattern matching.
- Generated tostring algorithm should support formatting and eventually replace the JSON and XML formattable printers.
- The design should be able to handle syntax in BuiltIn-Cpp and BuiltIn-Workflow.

## Design

1. [JSON and XML printer examples](Examples.md)
2. [Mini Haskell and the Prelude](MiniHaskell.md)
3. [Printer generation and rendering](PrinterHints.md)

## Facts

- [JSON and XML printer behavior](PrinterFacts.md)
- [Lexer behavior at print boundaries](LexerFacts.md)
- [LazyList enumeration and evaluation](LazyListFacts.md)
