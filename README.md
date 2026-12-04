# VlppParser2

**General-LR Parser Generator (version 2)**

## License

This project is licensed under [the License repo](https://github.com/vczh-libraries/License).

Source code in this repo is for reference only, please use the source code in [the Release repo](https://github.com/vczh-libraries/Release).

You are welcome to contribute to this repo by opening pull requests.

## Document

For **Gaclib**: click [here](http://vczh-libraries.github.io/doc/current/home.html)

For **VlppReflection**: click [here](http://vczh-libraries.github.io/doc/current/vlppparser2/home.html)

## Unit Test

### Windows

Build `Test/UnitTest/UnitTest.sln`, then run these projects in order. Rebuild the solution at every explicit rebuild barrier because the preceding project generates C++ consumed by later projects.

1. **ParserTest_AstGen**: Test AST support and generate Calculator and parser-definition AST types.
2. **Rebuild the solution.**
3. **ParserTest_AstParserGen**: Test the manual Calculator lexer and AST assembler, then generate Calculator and parser-definition lexer types.
4. **Rebuild the solution.**
5. **ParserTest_LexerAndParser**: Test basic parsing and generate Calculator and parser-definition parser types.
6. **Rebuild the solution.**
7. Run **ParserTest_ParserGen** to test parser-definition error detection.
8. Run **ParserTest_ParserGen_Compiler** to test the generated Calculator and parser-definition parsers and generate the external parsers.
9. **Rebuild the solution.**
10. Run **BuiltInTest_Compiler** to generate the JSON, XML, Workflow, and C++ parsers.
11. **Rebuild the solution.**
12. Run **ParserTest_LexerAndParser_Generated** to test the generated Calculator lexer, the manually defined parser, and JSON round trips.
13. Run **ParserTest_ParserGen_Generated** to verify AST round trips with the built-in JSON parser and compare the external parsers' results with baselines.
14. Run **BuiltInTest_Json**, **BuiltInTest_Xml**, **BuiltInTest_Workflow**, and **BuiltInTest_Cpp**, in that order.

`BuiltInTest_Workflow` expects the [Workflow repository](https://github.com/vczh-libraries/Workflow) to be cloned as a sibling of this repository.

The repository-provided command-line wrappers can be run from `Test/UnitTest` as follows. The build wrapper requires `VLPP_VSDEVCMD_PATH` to point to Visual Studio's `VsDevCmd.bat`.

```powershell
cd Test\UnitTest
& (Resolve-Path ..\..\.github\Scripts\copilotBuild.ps1)
& (Resolve-Path ..\..\.github\Scripts\copilotExecute.ps1) -Mode UnitTest -Executable PROJECT-NAME
```

After all native projects pass, use Node.js and npm to verify the generated TypeScript declarations. From the repository root:

```powershell
cd Test\TypeScript
npm ci
& (Resolve-Path .\prepare.ps1)
npm run build
```

`npm ci` is needed on a fresh checkout or after the lock file changes.

### Linux

Linux currently has configurations for **ParserTest_ParserGen_Compiler**, **ParserTest_ParserGen_Generated**, **BuiltInTest_Json**, **BuiltInTest_Xml**, and **BuiltInTest_Workflow**. It does not contain the full Windows bootstrap sequence or BuiltIn-Cpp test. Run the two ParserGen projects in that order; the built-in parser projects can then be verified individually.

From each `Test/Linux/PROJECT-NAME` directory, use the repository build wrapper and then run the produced unit test:

```bash
../../../.github/Ubuntu/build.sh
./Bin/UnitTest /C
```

Do not invoke the generated `makefile` directly. Only Debug x64 is supported. The Workflow sibling-repository prerequisite also applies to **BuiltInTest_Workflow**.
