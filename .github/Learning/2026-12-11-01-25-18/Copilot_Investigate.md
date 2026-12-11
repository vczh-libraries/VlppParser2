# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

extended token is just added to the parsergen, the feature could directly solve C++ tokenizer for raw string literals.
In [TypeOrExpr_PrimitiveExprs.txt](Test/Source/BuiltIn-Cpp/Input/TypeOrExpr_PrimitiveExprs.txt) there are 5 string types, add their raw string literal version as a new group under them.
In [TestTraced.cpp](Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp) . add an expr for function call `call(a,b,c,d,e)` while each argument is each kind of raw string literal. This test will leave parser logs. `d` and `e` should be multiple string literals together to form a single string literal, which is allowed by C++ syntax, check out the latest standard.
The parser syntax is in Test/Source/BuiltIn-Cpp/Syntax, fix the lexer to add the RAWSTRING token and use it in [Expressions.txt](Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt) , you can see there is a `_StringLiteralFragment` rule,&#x20;
commit and push once finishing.

# TEST [CONFIRMED]

- Parse five primitive expressions, one per raw string encoding. Exercise empty and named delimiters, a false terminator inside a tagged body, a backslash, a 16-character delimiter and C++26 delimiter punctuation.
- Trace a five-argument call and round-trip its AST through JSON. Each argument must be a string literal. The last two must each retain two source fragments in order, one raw/raw pair and one ordinary/raw pair. Check the token spellings in the trace and JSON output.
- Adjacent string literals may share one explicit encoding prefix, including when some fragments have no prefix. Rawness does not affect that choice. [C++ working draft, string literals](https://eel.is/c++draft/lex.string#7)
- The original lexer failed the token-count assertion for a multiline tagged raw string followed by a comma. Its body contains a mismatched terminator and comment markers. The traced call also failed before it could produce an AST.

# PROPOSALS

- No.1 Match raw strings with an extended token and reuse string literal fragments [CONFIRMED]
- No.2 Make prefix merging and state numbering reproducible [CONFIRMED]

## No.1 Match raw strings with an extended token and reuse string literal fragments

Define `RAWSTRING` with a `begin` expression that consumes the encoding prefix, `R"`, the captured delimiter and the opening parenthesis. Bound the delimiter to 0–16 permitted characters. Build the ending from a closing parenthesis, the captured text and a quote. ParserGen can then deliver the entire raw spelling through the generated parser's existing text entry point. [C++ working draft, raw string delimiters](https://eel.is/c++draft/lex.string#2)

### CODE CHANGE

Share the encoding prefix across character, ordinary string and raw string tokens. Give `RAWSTRING` and `STRING` one clause each in `_StringLiteralFragment` so each fragment writes `literal` once. The existing fragment sequence handles raw/raw and ordinary/raw concatenations. Exercise the delimiter boundaries in the lexer tests, regenerate the built-in parser and verify the five argument ASTs and parser logs.

### CONFIRMED

All 2,837 tests in the 12 ordered verification projects passed, including all 896 BuiltIn-Cpp cases. The TypeScript build passed. The trace and instruction log show six raw tokens and one ordinary string. The JSON AST preserves all seven original spellings in order, grouped into five `StringLiteral` arguments with 1, 1, 1, 2 and 2 fragments. The new AST, instructions and trace also matched byte for byte across repeated runs.

## No.2 Make prefix merging and state numbering reproducible

Two runs of the same generator on the original C++ grammar produced different parser tables. With the raw-string grammar, the epsilon and compact NFA logs matched, but cross-referenced left-recursion edges exchanged the numeric IDs of identically labeled `[pm-dup]` states. Cross-referencing adds edges between existing states. Rediscovering states over those new edges can change the tie order among equal labels and the numbers assigned to return descriptors.

A second difference appeared in compaction. Depending on which prefix-merge application ran first, `_ExprStat` received three additional token shortcuts. An application could follow shortcuts that a previous application had added while traversing the same grammar.

### CODE CHANGE

Keep new rule and token shortcuts inactive until every prefix-merge application has read the original paths and continuations. Retain the compact state order for cross-referencing, automaton packing and diagnostics. Compare the compact and final state lists by identity in the built-in generator tests.

### CONFIRMED

The state-order assertion reproduced the numbering change and now passes for all four built-in grammars. Before the prefix-merge fix, the Release generator switched parser tables on the seventh run. After both changes, 25 consecutive Release runs of the generator and C++ tests matched the Debug run byte for byte across 116 generated C++ parser files, recorded parser outputs and the rewritten grammar. The full ordered test suite and TypeScript build passed.
