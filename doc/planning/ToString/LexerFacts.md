# Lexer behavior at print boundaries

## Fixed text and discarded tokens

[`<VlppParser2 repo>/Source/Lexer/LexerSymbol.cpp`](../../../Source/Lexer/LexerSymbol.cpp) computes `TokenSymbol::displayText` for sequences of single-character choices. A singleton character set such as `[ ]` has fixed text. A repetition such as `/s+` has no fixed text.

These four lexers declare `SPACE` as their first discarded token. All four definitions accept a single space and longer runs of whitespace. Their generated token display tables have no literal text for `SPACE`.

- [`<VlppParser2 repo>/Source/Json/Syntax/Lexer.txt`](../../../Source/Json/Syntax/Lexer.txt)
- [`<VlppParser2 repo>/Source/Xml/Syntax/Lexer.txt`](../../../Source/Xml/Syntax/Lexer.txt)
- [`<VlppParser2 repo>/Test/Source/BuiltIn-Workflow/Syntax/Lexer.txt`](../../../Test/Source/BuiltIn-Workflow/Syntax/Lexer.txt)
- [`<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt`](../../../Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt)

[`<VlppParser2 repo>/Source/ParserGen/CompileSyntax_ResolveName.cpp`](../../../Source/ParserGen/CompileSyntax_ResolveName.cpp) already uses the target lexer's unfiltered token stream to validate conditional literals. The check requires one recognized, complete token. Ordinary syntax literals and conditional literals both reject discarded tokens.

## A token can extend across two boundaries

The lexer in `<VlppRegex repo>/Source/Regex/RegexTokens.cpp` keeps the last accepting state while the input can still extend a match. Lexing each neighboring pair in isolation can miss a longer match.

| Lexer | First pair | Second pair | All three pieces |
| --- | --- | --- | --- |
| BuiltIn-Workflow | `1.` gives `INTEGER DOT` | `.2` gives `DOT INTEGER` | `1.2` gives `FLOAT` |
| BuiltIn-Cpp | `..` gives two `MEMBER` tokens | `..` gives two `MEMBER` tokens | `...` gives `VARIADIC` |

In `<VlppRegex repo>/Source/Regex/RegexLexerWalker.cpp`, `IsClosedToken(text, true)` checks whether more input can still affect the first token, including an extended token's delimiter. It does not compare the matched token's ID and length with the intended token. The lookahead test in `<VlppRegex repo>/Test/Source/TestLexerExtended.cpp` shows a prefix whose tokenization is known at end of input but can still change when more text arrives.

## XML character data

In [`<VlppParser2 repo>/Source/Xml/GlrXml.cpp`](../../../Source/Xml/GlrXml.cpp), each `XmlElementWriter::Text` call appends a separate child. Calling `Text(L"a").Text(L"b")` writes `ab` with the current printer. The XML lexer recognizes `ab` as one `NAME`. Inserting a space between these two children would change the character data.
