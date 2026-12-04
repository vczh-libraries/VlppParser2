# VlppParser2 Developer's Projects

Run the following projects in order.

- `ParserTest_AstGen`
  - Generate Calculator AST C++ types from manual definitions.
  - Generate Parser AST C++ types from manual definitions.
- `ParserTest_AstParserGen`
  - Run Calculator lexer from manual definitions.
  - Assembly to AST Building.
  - Generate Calculator lexer C++ types from manual definitions.
  - Generate Parser lexer C++ types from manual definitions.
- `ParserTest_LexerAndParser`
  - Generate Calculator parser C++ types from manual definitions.
  - Generate Parser parser C++ types from manual definitions.
- `ParserTest_ParserGen`
  - ParserGen error detection.
- `ParserTest_ParserGen_Compiler`
  - Run generated Calculator parser from previous projects.
  - Run generated Parser parser from previous projects.
    - Build multiple parsers from external syntax definitions.
- `BuiltInTest_Compiler`
  - Generate the JSON, XML, Workflow, and C++ parsers, then rebuild the solution.
- `ParserTest_LexerAndParser_Generated`
  - Run the generated Calculator lexer and the parser from manual definitions, including the JSON round trips.
- `ParserTest_ParserGen_Generated`
  - Run the generated external parsers and round-trip their ASTs through the built-in JSON parser.
- `BuiltInTest_Json`
  - Run generated JSON parser against real world examples.
- `BuiltInTest_Xml`
  - Run generated XML parser against real world examples.
- `BuiltInTest_Workflow`
  - Run generated Workflow parser against real world examples.
- `BuiltInTest_Cpp`
  - Run generated C++ parser against real world examples.
