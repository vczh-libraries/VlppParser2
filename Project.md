# Documentation entry points

- Begin with [`doc/Index.md`](./doc/Index.md) for the architecture, parser-generation pipeline, runtime parsing and ambiguity algorithms, generated-code contracts, source map, and bootstrap guidance.
- Begin with [`doc/cpp/Index.md`](./doc/cpp/Index.md) for BuiltIn-Cpp syntax design, C++26 parser capability, frontend boundaries, standard-coverage gaps, and de-ambiguation guidance.
- Before making a BuiltIn-Cpp syntax or coverage decision, read [`doc/cpp/Philosophy.md`](./doc/cpp/Philosophy.md). It defines the code-indexing goal and the priority order for historical compatibility, orthogonality, bounded over-acceptance, and avoiding unnecessary ambiguity.

Treat these documents as semantic companions to the code. When a related code change alters a documented behavior, invariant, public grammar contract, or responsibility boundary, update the owning document in the same change. Do not churn documentation for formatting, generated output, or mechanical code refactoring that leaves those semantics unchanged; reference repairs are still required when files move.

## BuildInTest_Cpp

- The C++ syntax is mainly a super heavy test case, it uses the parser generator to make a C++ syntax parser.
- The parser aims about parsing already validated C++ code, instead of being a component of an actual parser. In the future it could become part of a comment-to-document generator.
- The parser does not really care about telling what C++ input is wrong, error tolerance is welcome if it simplies the syntax without reducing the accuracy of recognizing the structure of valid C++ inputs.
- The parser is super heavy, the traced tests could easily give you a concept about how many transition occurs during parsing. It is very useful when a diff of log files occur, a massive change of state id would mean massive change of generated paraer performance.
- The parser uses every features of the parser generator, it is considered another full test coverage guarantee. But the unit test project should still do full coverage since small parsers are much easier to debug, and also provide clear repro of regression bugs.
- In the AST design, a decorator type or declaration only focus on the syntax itself, there will be a future pass to analyse them and eventually produce actual C++ concept. The current stage is about syntax structure only.

# General Instruction

## Maintaining Tools

- If the behavior of `REPO-ROOT/Tools/GlrParserGen` changes, update `REPO-ROOT/.github/KnowledgeBase/KB_VlppParser2_Design_GlrParserGen.md`.
- If the behavior of `REPO-ROOT/Tools/CodePack` changes, update `REPO-ROOT/.github/KnowledgeBase/KB_VlppParser2_Design_CodePack.md`.

## Solution to Work On

You are working on the solution `REPO-ROOT/Test/UnitTest/UnitTest.sln`,
therefore `SOLUTION-ROOT` is `REPO-ROOT/Test/UnitTest`.

## Files not Allowed to Modify

Files in these folders (recursively) are not allowed to modify.
You can only change them using what is described in the `Projects for Verification` section.
If you encounter any error that prevent these files from being generated,
always fix the root cause.
- `REPO-ROOT/Source/ParserGen_Generated`
- `REPO-ROOT/Source/Json/Generated`
- `REPO-ROOT/Source/Xml/Generated`
- `REPO-ROOT/Test/Source/<PARSER-NAME>/Generated`

Files in `REPO-ROOT/Import` and `REPO-ROOT/Release` (recursively) are also not allowed to modify.
These files are prepared for foreign dependencies.

When files here are modified, they should be included in a dedicated commit, aka manually udpated files and generated files should be included in different commits:
- The commit title for files in `REPO-ROOT/Source/ParserGen_Generated` or `REPO-ROOT/Source/PARSER-NAME/Generated` should be the original commit appending `[parser]`.
- The commit title for files in `REPO-ROOT/Test/Source/<PARSER-NAME>/Generated` should be the original commit appending `[test-parser]`.
- The commit title for files in `REPO-ROOT/Test/Source/<PARSER-NAME>/Output` should be the original commit appending `[test-output]`.
  - These folder stores parsed ASTs.
  - There is no hard requirement that they cannot change.
  - Unexpected changes here usually means introducing regression, you must carefully take a look into them to make sure everything is expected, otherwise it is a bug to fix.
  - Based on the above usage you are strictly forbidden to introduce unstable outout across multiple unit test runs.
- The commit title for files in `REPO-ROOT/Test/ParserLog` should be the original commit appending `[parser-log]`.

## Projects for Experimentation

- `Experiment_Cpp`: This is an experiment only project which will never be used for any validation unless explicitly required.
  - Check out `REPO-ROOT/.github/Jobs/job.experiment-cpp.prompt.md` for details.

## Projects for Verification

Here is a list of unit test projects in `REPO-ROOT/Test/UnitTest/{NAME}/{NAME}.vcxproj` folder, you are required to run all of them in order.
Each project must be executed in the correct order because most of them generate files for following projects.
- `ParserTest_AstGen`: Generate Calculator AST C++ types from manual definitions. Generate Parser AST C++ types from manual definitions.
  - **Rebuild the solution after execution**.
- `ParserTest_AstParserGen`: Run Calculator lexer from manual definitions. Assembly to AST Building. Generate Calculator lexer C++ types from manual definitions. Generate Parser lexer C++ types from manual definitions.
  - **Rebuild the solution after execution**.
- `ParserTest_LexerAndParser`: Generate Calculator parser C++ types from manual definitions. Generate Parser parser C++ types from manual definitions.
  - **Rebuild the solution after execution**.
- `ParserTest_ParserGen`: ParserGen error detection.
- `ParserTest_ParserGen_Compiler`: Run generated Calculator parser from previous projects. Run generated Parser parser from previous projects. Build multiple parsers from external syntax definitions.
  - **Rebuild the solution after execution**.
- `BuiltInTest_Compiler` generates the JSON, XML, Workflow, and C++ parsers.
  - **Rebuild the solution after execution**.
- `ParserTest_LexerAndParser_Generated` tests the generated Calculator lexer and manually defined parser, including AST round trips through the built-in JSON parser.
- `ParserTest_ParserGen_Generated` runs the generated external parsers, reads their serialized ASTs with the built-in JSON parser, and compares the output with baselines.
- `BuiltInTest_Json`: Run generated JSON parser against real world examples.
- `BuiltInTest_Xml`: Run generated XML parser against real world examples.
- `BuiltInTest_Workflow`: Run generated Workflow parser against real world examples from `Workflow` repo directly. It assumes `Workflow` repo is cloned as a sibiling folder.
- `BuiltInTest_Cpp`: Run generated C++ parser against real world examples.

In `REPO-ROOT/Test/TypeScript` there is a TypeScript package, it will becomes available after running `BuiltInTest_(Compiler|Json|Xml|Workflow)`. You need to run `prepare.ps1` followed by `npm run build` and ensure you don't see any error. This project verifies if JSON schema of ASTs is properly generated.

When any *.h or *.cpp file is changed, unit test is required to run.
When any test case fails, you must fix the issue immediately, even those errors are unrelated to the issue you are working on.

## Verifying Generated .d.ts Files

All C++ unit test projects have to be successfully completed first.
Run `REPO-ROOT/Test/TypeScript/prepare.ps1`, and it copies all generated .d.ts files to this folder.
Generated .d.ts files are JSON representation of AST, creating from the parser with inputs.
All inputs will also be copied here, becoming .ts files matching ASTs with AST type definitions.
Build `REPO-ROOT/Test/TypeScript/package/json` to make sure all generated .d.ts files are valid.

## Linux/macOS Specific

`REPO-ROOT/Test/Linux` stores linux configurations for:
- `BuiltInTest_Json`: `BuiltInTest_Json.vcxproj`.
- `BuiltInTest_Xml`: `BuiltInTest_Xml.vcxproj`.
- `BuiltInTest_Workflow`: `BuiltInTest_Workflow.vcxproj`.
- `ParserTest_ParserGen_Compiler`: `ParserTest_ParserGen_Compiler.vcxproj`, `ParserTest_ParserGen.vcxproj`.
- `ParserTest_ParserGen_Generated`: `ParserTest_ParserGen_Generated.vcxproj`.

There are many MSBuild test projects that are not included in this folder.
Linux supports only the five configurations listed above and does not provide the full Windows bootstrap and generator sequence.

You need to build, test and debug in that specific folder, otherwise the unit test will not function properly.
On Linux, only configuration "debug x64" is available, no need to build or run projects with other configurations.
Unlike Windows, building have to be done in each folder separately.

## WebAssembly

The following unit test projects could be built to web assembly and run with a browser:
- `REPO-ROOT/Test/Linux/ParserTest_ParserGen_Generated`
