# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

这是个好发现，不如我们现在马上OPEN_PUSH在代码里给删了吧，然后再把按照我们上面说的，在"Lexer for Printer.txt"一节里面叙述一下三个parser都用**`CreateParserGenLexer`**  的这件事。

顺便做一件事，就是CreateParserGenLexer里面有
// Keep the existing definition-language token IDs stable.

我觉得完全没必要，你把下面的token挪到上面去。测试的时候除了VlppParser2自己，你把它release 进Workflow和GacUI然后重新生成parser，最后跑一下Debug|x64过了就算过。

# UPDATES

# TEST [CONFIRMED]

Parse a switch test with a space between negation and a parenthesized disjunction. Print it through SyntaxAstToCode and reparse the compact result. Both spellings must produce the same syntax. Check that a switch push can also contain whitespace before its opening parenthesis and still specialize a reused rule correctly.

Regenerate the definition parsers and run the VlppParser2 verification sequence. Use the rebuilt generator for Workflow and GacUI and verify Debug x64 in both consumers.

The original Debug x64 solution built successfully. In ParserTest_ParserGen, the initial parse and print succeeded. Reparsing the emitted text failed the assertion that the error list was empty.
