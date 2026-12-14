# TODO

## Current Release

### ToString

- AST `ToString`:
  - Escaping and Unescaping pairs (instead of only unescaping).
  - Calculate ambiguous **ToString** cases.
    - Decision is made only based on field (including indirect field) types.
  - Generate **ToString** algorithm.
  - Consider how to add formatting options.
- DSL syntax written in main class/function XML comment.

### Error Recovery

- Are hints needed in syntax?
- DSL syntax written in main class/function XML comment.

### AST Transformation

- `BuiltIn-Cpp`: After parsing, de-ambiguity and translate `Decorator` series AST to a better structure.
  - Is it possible to make a simple functional script with partial pattern matching?
- DSL syntax written in main class/function XML comment.

### File Groups

- AST file groups.
  - An AST file only sees:
    - [x] Types defined in this file.
    - [x] `@public` allow types to be used in other files in the same group.
    - [x] `@sealed` restricts a `@public` type to be used only as a field, it cannot be inherited in other files. It requires `@public` to exist on the same type.
    - [ ] `@extern` is `@public` plus a type can be used in other group, meanwhile `@sealed` still apply the same restriction.
    - The only valid combination will be `@public`, `@public @sealed`, `@extern`, `@extern @sealed`.
  - AST files are generated per group, `#include` depended file groups.
  - Per group visitor files are generated, leaving abstract function to call extern types.
    - Functions on tokens should be virtual.
  - When a parser has multiple ast groups, per parser visitor files are generated to use all per group visitors, implementing those abstract functions.
    - Functions on token should be overrided, but since all implementations for the same visitor are the same, just repeat the implementation here.

### Performance

- Try to make large AST not causing stack overflow while disposing.
  - Generate a helper function to flatten an AST tree to a node list, disconnect all fields.
- Add union type and remove `TypeOrExprOrOthers` in C++.
  - Consider what does `@ambiguous union` mean.
- When `XToResolve` is in another `XToResolve`, flatten them.

## Logging

- Render input text in Trace-3
  - Try to visualize ambiguity using input text
  - Built-in parsers: C++ Non-traced test cases save json files with extra field recording the input code at the beginning
- Refactor TraceTree logging and put together with WriteMonospacedEnglishTable
  - Reorganize log utilities for better dependency

## Test Cases

- Code Coverage
  - Collect uncovered code again by break points in executator (trace manager).
- Reconsider in new implementation:
  - Test `SyntaxSymbolManager::PrefixMergeCrossReference_Solve` firmly.
  - Test `TraceManager::BuildStepListForAmbiguity` with nested ambiguity firmly.
  - Create ambiguity test case caused by only one clause with alternative syntax.

## Issues (Glr)

- TODO in `CalculateRuleAndClauseTypes`.
- TODO in `ValidateDirectPrefixMergeRuleVisitor`.
- Optimize `CalculateFirstSet_IndirectStartRules` using partial ordering.
- TODO in `SyntaxSymbolManager::EliminateSingleRulePrefix`.
  - Deny `A ::= !B ::= B as Something ::= ...;`.
- TODO in `CalculateObjectLastInstruction`
- TODO in `CheckAmbiguityResolution`
- Print correct codeRange for:
  - `ParserErrorType::RuleIsIndirectlyLeftRecursive`
  - `ParserErrorType::LeftRecursiveClauseInsidePushCondition`
  - `ParserErrorType::LeftRecursiveClauseInsideTestCondition`
- `X ::= ([a] | [b]) c` fails because multiple optional syntax create multiple epsilon transition between the same pair of states.
  - Possible solution: if multiple combinations of consecutive epsilon transitions makes an epsilon transition between two states, treat them as one single epsilon transition.
    - Merge conditions in these epsilon transitions properly.
  - Or one more phase before generationg automaton for optimization to merge states and edges.
- Optimize `CrossReferencedNFA` to merge prefix (two states can be merged if their `InEdges` are identical, `FromState` in `InEdges` are replaced by merged states).
- `JsonEscapeString` `JsonUnescapeString` handle surrogate pairs correctly.
- Review all comments.

## Experiments

- Indirect and multiple left recursion.
- Twist slot number in alternative branches in a clause and see if it is possible to merge prefix
- Try to see if it is possible to
  - Remove `PushReturnStack` last argument.
  - Remove `ReturnDesc::ruleType`.
  - Move `ReturnRuleType` from automaton to symbol.
  - Share traces in different branches.
    - From a given state and a few tokens, the trace graph could be copied directly if:
      - none of state.returnStacks is reduced
      - competitions created before the first token are not attended
      - completitions created after the first token are closed
    - Do not copy, share it.
- Generate LL parser if possible (print error if failed but forced to do)
- Generate SLR parser if possible (print error if failed but forced to do)

## Work Items (enhancement)

- Use `@partial` on a rule instead of `partial` on a clause.
  - Currently a rule with a partial clause is a partial rule, and it restricts that there should be no non-partial clause and reuse clause.
  - The validation and syntax is not direct enough, using `@partial` to decorate a rule is much more obvious and clear.
- Switching lexical analyzer during parsing.
  - Refactor some properties in `LexerSymbolManager` into `LexerFile` with a name.
- Printing AST classes that created from a memory pool.
- All `token` property `X` becomes `X_`, paired with a string property `X` to access the text value in `X_`.
- New priority syntax
  - Priority in alternative syntax, but all branches must not consume empty input series (add compile error)
  - Priority in left recursive transition (which clause starts this competition?)
  - Priority in loop
- Custom error in syntax.
- Escaping and unescaping functions
  - Offer two options: experiment
  - Map positions between escaped and unescaped text
- Error if any condition is constantly evaluated to true or false

## Performance Profiling

One `Release|x64` run of `Experiment_Cpp` on `FullOrg.i` produced 4,727,509 tokens. The table covers parsing in `vl::glr::automaton::TraceManager`, declared in [`<VlppParser2 repo>/Source/TraceManager/TraceManager.h`](./Source/TraceManager/TraceManager.h).

| TraceManager phase | Seconds |
| --- | ---: |
| Token recognition and `EndOfInput` | 87.11 |
| `AllocateExecutionData` | 2.27 |
| `BuildAmbiguityStructures` | **194.53** |
| `PartialExecuteTraces` | 4.82 |
| `SummarizeInstructionRange` | 5.23 |
| `CheckMergeTraces` | 0.40 |
| `BuildExecutionOrder` | 0.32 |
| **Total parsing time** | **294.68** |

`BuildAmbiguityStructures` accounted for 66% of parsing time.

Tokenization (0.61 s) and AST construction (7.36 s) are fast enough. Destroying the AST adds a noticeable 1.55 s, about 21% of its construction time. Checking the AST type and releasing the trace manager took a separate 36.61 s.
