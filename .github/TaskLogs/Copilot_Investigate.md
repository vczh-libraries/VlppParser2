# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

这是个好发现，不如我们现在马上OPEN_PUSH在代码里给删了吧，然后再把按照我们上面说的，在"Lexer for Printer.txt"一节里面叙述一下三个parser都用**`CreateParserGenLexer`**  的这件事。

顺便做一件事，就是CreateParserGenLexer里面有
// Keep the existing definition-language token IDs stable.

我觉得完全没必要，你把下面的token挪到上面去。测试的时候除了VlppParser2自己，你把它release 进Workflow和GacUI然后重新生成parser，最后跑一下Debug|x64过了就算过。

# UPDATES

## UPDATE

什么编码警告

## UPDATE

你把它加上UTF8 BOM

## UPDATE

那感觉不用管他了

# TEST [CONFIRMED]

Parse a switch test with a space between negation and a parenthesized disjunction. Print it through SyntaxAstToCode and reparse the compact result. Both spellings must produce the same syntax. Check that a switch push can also contain whitespace before its opening parenthesis and still specialize a reused rule correctly.

Regenerate the definition parsers and run the VlppParser2 verification sequence. Use the rebuilt generator for Workflow and GacUI and verify Debug x64 in both consumers.

The original Debug x64 solution built successfully. In ParserTest_ParserGen, the initial parse and print succeeded. Reparsing the emitted text failed the assertion that the error list was empty.

# PROPOSALS

- No.1 Parse the two tokens of a switch push in the rule grammar [CONFIRMED]

## No.1 Parse the two tokens of a switch push in the rule grammar

Separate tokens let the rule grammar choose between reuse and a switch push by the following identifier or parenthesis. The existing condition grammar already handles negation followed by a group.

### CODE CHANGE

Removed `OPEN_PUSH` and grouped `ATT_SEALED` and `ATT_ESCAPING` with the other attributes. The rule grammar matches `USE` followed by `OPEN_ROUND` for a switch push. Regenerated the lexer and both definition parsers against the new token order. Documented how the planned printer grammar shares the lexer with the two existing grammars.

### CONFIRMED

The old lexer consumed `!(` as one token before the condition grammar could recognize negation. Now the grammar can distinguish `!Choice` from `!(s; !Choice)` and interpret `!(s || t)` inside a condition. Whitespace between the two tokens does not affect the result. The separate `?(` token is unchanged.

Both regression tests passed in Debug x64. The compact output of `SyntaxAstToCode` reparsed without errors and printed identically. The spaced push selected the false branch of the reused rule. All 3,198 tests across the 12 VlppParser2 test projects passed, as did the 430 AST baseline checks.

Rebuilt the release and imported it into Workflow and GacUI. The release also picked up the previously committed in-place JSON and XML escaping changes. Regenerating Workflow, InstanceQuery and RemoteProtocol produced no changes to their generated parser files. Both consumers built in Debug x64. Workflow passed its unit tests, both metadata runs and the RPC check with the standard skip list. The TypeScript builds passed in VlppParser2 and Workflow.

GacUI passed all 2,034 tests. The UTF-16 character event test passed despite two C4566 warnings. Its source already had a UTF-8 BOM and was left unchanged. The file dialog scenarios `CreateAndDelete` and `ScrollResetOnNavigation` produced different allocation and frame IDs. Comparing the rendered trees and referenced elements confirmed identical text and geometry. The incidental snapshot changes were excluded from the import.
