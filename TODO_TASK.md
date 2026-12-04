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
