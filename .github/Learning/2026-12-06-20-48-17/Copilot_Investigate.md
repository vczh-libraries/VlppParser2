# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

Introduce `VlppRegex`'s extended token to `VlppParser2`.

`LexerSymbolManager::Create(Discarded)?ExtendedToken(const WString& _name, const WString& _regex, const WString& _replacer, ParsingTextRange codeRange = {});`
- Use `STRING` in `ParserTest_AstGen`'s `BuildAst.app`'s `GenerateCalculatorAst` function.
  - Add a `StringExpr` with `Value` whose type will be a token, inheriting from `Expr`.
  - `TestCreateCalculatorAst.cpp` will generate a C++ file for calculator ast.
- Test this function in `ParserGen_AstParserGen`'s `BuildLexer.cpp`'s `GenerateCalculatorLexer` function.
  - `COMMENT`: a C++ `/*...*/` comment as a discarded extended token, match `///*` and then look for `/*//`.
  - `STRING`: a C++ raw string literal as a token, match `R"(?[^(]*)/(` and then look for `/)(<$*>)"`.
  - `TestCreateCalculatorLexer.cpp` will generate a C++ file for calculator lexer.
- Use `STRING` in `ParserTest_LexerAndParser`'s `BuildSyntax.cpp`'s `GenerateCalculatorSyntax` function.
  - Add `STRING:value as StringExpr` to `_exp0`.
  - `TestCreateCalculatorSyntax.cpp` will generate a C++ file for calculator syntax.
- Actual parser running will be in `ParserTest_LexerAndParser_Generated`:
  - `TestSyntax.cpp`: In "Test Generated Utilities" and "Test CodeRange", add one line for 1 raw string literal, change "abs((sin(x) + cos(y)))" to append multiplication with a raw string literal.

`Test\Source\Calculator\Syntax\` calculator parser
- `Source\ParserGen\CompileLexer.cpp` needs to be updated to support the new extended token syntax.
- We will add `begin NAME` with `end NAME` for an extended token, and `discard begin NAME` with `discard end NAME` for an extended discard token:
  - begin and end takes two lines in total. begin will lead the regex, end will lead the replacer.
  - a begin NAME requires an end NAME to exist, an end NAME requires a begin NAME to exist.
  - two lines form an extended token or an extended discard token, such token should have an unique name, just like how NAME and discard NAME can't use the same name.
  - Use `ParserTest_ParserGen` to test against lexer errors in `TestError_Lexer.cpp`:
    - Basically add 2 new errors about, can't find matching end NAME, can't find matching begin NAME.
    - Check duplication in different combinations.
    - Report begin regex and end replacer syntax error, this will be offered from `VlppRegex`. When you see an -1 position reported from `ParseReplacerExpression`, use the first character of the replacer code, that is, the character after `:`.
- Update the calculator parser to match the manual built one above.
- Add test input to `Test\Source\Calculator\Input`.
- Add assertion output to `Test\Source\Calculator\Output`, the point is that, you are not just going to save the result here, you are going to write what you expected to see in the parsed AST here, and the parser test will check if they match.
- `ParserTest_ParserGen_Compiler` will generate the calculator parser and `ParserTest_ParserGen_Generated` will launch the test.
- In generated lexer C++ code:
  - we need a new `*TokenEnding` function, returns null when it is not an extended token, returns the replacer string when it is, no matter discard or not.
  - `*TokenDisplayText` will always return null for extended tokens, no matter discard or not. The meaning of this function is that, it returns non-null if there is only one possible match for a token. Extended token is naturally going to have infinite matches because the text between regex and replacer could be anything that does not contain the replacer.

## DETAILS

### Calculator definitions

Use the following definitions in both Calculator lexers. The opener captures one tag, so `(<$0>)` copies it. For `R"tag(` the delimiter is `)tag"`. The `(<$*>)` in the original example is a list anchor. VlppRegex reports position `-1` when that anchor appears outside an expansion body.

```text
begin STRING:R"(?[^(]*)/(
end STRING:/)(<$0>)"
discard begin COMMENT:///*
discard end COMMENT:/*//
```

The manual AST definition is `<VlppParser2 repo>/Test/Source/Calculator/BuildAst.cpp`. Use the lowercase field `StringExpr.value` in both ASTs to match `STRING:value`. The project that runs `GenerateCalculatorLexer` is `ParserTest_AstParserGen`. Append the new tokens after `SPACE` in both definitions to preserve existing Calculator token IDs.

### Lexer compilation and generation

- Pair declarations by name and discard status. The proposed reading of “requires ... to exist” allows separated lines in either order. The `begin` line determines the token ID and tie-breaking priority relative to ordinary tokens and other openers. Each pair contributes one token. A repeated half or an ordinary definition claiming the same name is a duplicate. A discard mismatch leaves each half without its required partner.
- Keep the existing line grammar for ordinary tokens and fragments, including ordinary token names `begin` and `end` followed directly by a colon. Expand earlier `{$fragment}` references in the opener at its declaration. Pass the entire text after the closing declaration's colon to the replacer parser, including spaces. Require a nonempty replacer expression for explicit extended tokens because VlppRegex uses empty source to select an ordinary rule. A valid expression can still format to an empty delimiter.
- Return `TokenSymbol*` from both new creation functions. Use `HasNoExtension()` for ordinary regexes. Use VlppRegex's `CanTreatAsPure()` for extended openers so captures are accepted, and validate the closing expression with `ParseReplacerExpression`. Keep the source row and the column after each colon when pairing declarations. This lets the compiler report an error on either line while preserving the public API's single optional range.
- Supply ordered `vl::regex::RegexTokenDefinition` values to all four consumers that currently take only `TokenSymbol::regex`. These are `WriteLexerCppFile`, `VisitorContext::GetCachedLexer`, and the two assembler tests in `<VlppParser2 repo>/Test/UnitTest/ParserTest_AstParserGen/TestAstAssembler.cpp` and `<VlppParser2 repo>/Test/UnitTest/ParserTest_AstParserGen/TestAstAssemblerExceptions.cpp`. Both tests hard-code 23 as the discarded token ID. Use the symbol's discard flag when filtering so they also handle `COMMENT`.
- Leave extended tokens out of `TokensByDisplayText()` even for the fixed opener `/*`. Generate `*TokenRegex` from the resolved opener and `*TokenEnding` from the original replacer expression, using the existing C++ string escaping and enum bounds check. Document the grammar and metadata in `<VlppParser2 repo>/doc/GrammarCompilation.md`, `<VlppParser2 repo>/doc/CodeGeneration.md`, and the GlrParserGen knowledge-base entry.

## VERIFICATION

1. In `ParserTest_ParserGen`, exercise missing halves, mismatched discard flags, repeated begins and ends, and collisions with ordinary or discarded names in both declaration orders. Use separated pairs and equal-length competing openers to check that priority follows the begin line. Cover a fragment in an opener, a forbidden regex extension, and an empty ending.
2. Assert each diagnostic's type, token name, row, and column. The existing `AssertError` checks only the first error's type and arguments. Use these examples with a valid partner on a different row.

   | Failing line | Expected position on that line (zero-based) |
   | --- | --- |
   | `begin STRING:/q` | Column 14, the invalid regex escape `q` |
   | `end STRING:/q` | Column 12, the invalid replacer escape `q` |
   | `end STRING:/)(<$*>)"` | Column 11, the first slash, because VlppRegex reports `-1` |

3. Compile a syntax rule with the conditional literal `'R"tag(x)tag"'` and verify it resolves to `STRING` through the cached lexer. A rule with `'/*skip*/'` should report `ConditionalLiteralIsDiscardedToken`. In the generated lexer, check the exact `TokenRegex` and `TokenEnding` strings, null display text for both extended tokens, and the discard flag for each. Check that `MUL` still displays as `*` and that ordinary tokens and invalid enum values return a null ending.
4. In the generated-utilities test, append a multiplication by a tagged raw string to `abs((sin(x) + cos(y)))`. Update the expected JSON, builder tree, traversed token values, and expression ranges. The existing call is the left operand and retains its range. The right operand's `StringExpr.value` includes both delimiters, and the outer `Binary` range spans the entire product.
5. Give both Calculator parser paths the same hand-written JSON baseline. For example, `export 2 /*skip*/ * R"tag(a)other"/*kept*/)tag"` yields a `Module` whose exported `Binary` has `op` equal to `Multiply`, a left `NumExpr` with value `2`, and a right `StringExpr` with value `R"tag(a)other"/*kept*/)tag"`. Also cover an empty tag and a multiline body. For unterminated input, check the lexer produces an unrecognized token at the opener. Keep invalid inputs in lexer tests because the Calculator fixture runners expect every input to parse as a module.
6. Run the ordered C++ projects and intermediate rebuilds in `<VlppParser2 repo>/Project.md` so each consumer uses freshly generated files. Then run `<VlppParser2 repo>/Test/TypeScript/prepare.ps1` and `npm run build` from `<VlppParser2 repo>/Test/TypeScript`.

## REVIEW COMMENTS

# UPDATES

# TEST [CONFIRMED]

Compile separated begin and end declarations with an ordinary token between them. Check the error list, opener order, and absence of fixed display text. The existing compiler should reject these lines before implementation.

Verify declaration pairing, collisions, source positions and conditional literals in the grammar compiler. Exercise the generated metadata, lexer failure on unterminated input, AST utilities, inclusive source ranges, and both Calculator parsers against hand-written expected JSON. Run the ordered C++ bootstrap and TypeScript verification described in the task.

The Debug x64 solution built successfully. In `ParserTest_ParserGen`, “Extended token order follows the opener” failed at `global.Errors().Count() == 0`. The lexer-definition reader rejects the new declaration forms before it can assign token IDs.

# PROPOSALS

- No.1 Carry the opener and ending through lexer compilation and generation [CONFIRMED]

## No.1 Carry the opener and ending through lexer compilation and generation

The imported VlppRegex lexer already accepts, serializes and restores ordered opener/replacer definitions. The grammar compiler, symbol manager, generated metadata and assembler tests currently represent each token with its regex alone.

### CODE CHANGE

Pair declarations by name and discard status, expand fragments at the opener, and emit one symbol at the opener's position in declaration order. Keep the source positions of both expressions for diagnostics. Validate ordinary regexes and capturing openers with their respective VlppRegex predicates, and validate the ending with the VlppRegex replacer parser. Share the ordered token definitions between the grammar compiler, C++ generator and assembler tests. Generate the ending lookup and exclude extended tokens from fixed display text.

Add the raw string and discarded block comment to both Calculator definitions. Verify both grammar paths, generated utilities and source ranges against explicit expectations, and document the lexer grammar and metadata.

Fragment expansion can change the length of the opener before an invalid escape. Map the regex parser's offset back to the original declaration and check the column after a shortened fragment. A syntax error within inserted text points to the fragment reference. Match the existing Calculator fixture format at end of file and keep the multiline input's literal line feed stable across checkouts.

### CONFIRMED

The compiler tests verified opener priority with equal-length matches, declaration pairs in both orders, duplicate names, missing halves, discard mismatches, and ordinary tokens named `begin` and `end`. The invalid opener escape pointed to column 14, the invalid ending escape to column 12, and the misplaced list anchor to column 11. Errors after fragment expansion retained their original source columns.

The conditional raw-string literal compiled to a transition for `STRING`. A conditional block comment produced `ConditionalLiteralIsDiscardedToken`. Both Calculator definitions generated identical lexer headers and implementations. The generated metadata tests checked the opener, ending, discard flag, fixed display text and enum bounds. Unterminated strings and comments produced an unrecognized token at the opener.

Both Calculator parsers matched the hand-written ASTs for the tagged string with a false delimiter and embedded comment text, and for the empty-tag multiline string. The generated JSON reader, writer, builder, copy and traversal tests passed. Source-range checks covered the original call, the entire raw string, and the enclosing product.

All 2,829 test cases passed across the 12 Windows Debug x64 C++ projects in the required order, including the five intermediate solution rebuilds. The generated-parser runner matched all 415 discovered inputs against their baselines. TypeScript preparation and `npm run build` also passed.
