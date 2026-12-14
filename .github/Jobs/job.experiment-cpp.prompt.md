# C++ Source Parser Experiment

You should deny running this job on any OS other than Windows.

## Preprocess.ps1

`REPO-ROOT/.github/Jobs/Experiment/Cpp/Preprocess.ps1` is a script to preprocess source code of all released source code from all repos:
- Vlpp
- VlppOS
- VlppRegex
- VlppReflection
- VlppParser2
- Workflow
- GacUI

It should not use the current working directory value, it should use `$PSScriptRoot`.
It calls each function for each repo, e.g., `Preprocess-Vlpp` to preprocess all *.cpp files in `REPO-ROOT/../Vlpp/Release/IncludeOnly` to `REPO-ROOT/.github/Jobs/Experiment/Cpp/Vlpp/*.i`.
It only works on Windows, call MSBuild in the same way like `copilotBuild.ps1`.
Delete any previously generated `*.i` files and run this script. if the file list has changed:
- Update `## Files for Experimentation` section
- Update `Test.ps1`, keep the file list the same order with `## Files for Experimentation` section.
- commit and push.

## Test.ps1

Unless explicitly requested, DO NOT run this script.
It builds `Experiment_Cpp.vcxproj` with `copilotBuild.ps1` and then run it against all files.
When a file parses, print "FILENAME: SUCCEEDED"
When a file fails to parse, print "FILENAME: FAILED" and exit 1.
If all files succeed, exit 0.

## Experiment_Cpp.vcxproj

This project uses the same generated C++ parser for `BuiltInTest_Cpp`.
It accepts an absolute file path, which should point to any generated `*.i` file from `Preprocess.ps1`, but nothing needs to check.
Parse the whole file, return the first error, or exit with 0 for succeeding.

## Files for Experimentation

- [x] **Vlpp** Project
  - [x] Vlpp.i
  - [x] Vlpp.Linux.i
  - [x] Vlpp.Windows.i
- [x] **VlppOS** Project
  - [x] VlppOS.i
  - [x] VlppOS.Linux.i
  - [x] VlppOS.Windows.i
- [x] **VlppRegex** Project
  - [x] VlppRegex.i
- [x] **VlppReflection** Project
  - [x] VlppReflection.i
- [x] **VlppParser2** Project
  - [x] VlppGlrParser.i
  - [x] VlppGlrParserCompiler.i
- [x] **Workflow** Project
  - [x] VlppWorkflowCompiler.i
  - [x] VlppWorkflowLibrary.i
  - [x] VlppWorkflowRuntime.i
- [x] **GacUI** Project
  - [x] GacUI.i
  - [x] DarkSkin.i
  - [x] DarkSkinReflection.i
  - [x] GacUI.UnitTest.i
  - [x] GacUI.UnitTest.UI.i
  - [x] GacUI.UnitTest.UIReflection.i
  - [x] GacUI.Windows.i
  - [x] GacUICompiler.i
  - [x] GacUIReflection.i
  - [x] Test.RemotingHelpers.i
  - [x] TuiSkin.i
  - [x] TuiSkinReflection.i

## Pick the first File

Unless explicitly required, no need to revert the progress even when a `*.i` file is changed.
Delete the file name to revert the last section title to `## Current Progress:`, and wipe out everything below it.
Pick the first unchecked `*.i` in `## Files for Experimentation`. If every single file is checked:
- Uncheck all projects and files.
- Run `Test.ps1` instead.
- Check all succeeded projects and files.
- If every file succeeded, stops.
- Otherwise, run `## Recognize Unsupported Syntax` for the first failed file, stop after processing it, no need to run any other file.
Feed the file to `Experiment_Cpp` built from `Release|x64`.
When debugging is needed you are recommended to use `Debug|x64`.
If it works, tick the check box for the file. If every file under a project is checked, check the project. Continue the next file until the first failed file or all files are checked.
For the first failed file, execute `## Recognize Unsupported Syntax`, DO NOT tick the file. A tick means the input file is accepted by the C++ parser. Stops after processing it, no need to run any other file.
commit and push.

## Recognize Unsupported Syntax

When `Experiment_Cpp` fails on parsing the input file:
- Figure out what C++ feature is not supported and add it to `## Current Progress:`, append the file name (not including folder) to the title.
- Delete every same instances of the current feature properly and reparse the file.
- Until it no longer report any error, revert the updated `*.i` file, commit and push. I would expect only `job.experiment-cpp.prompt.cpp` is changed.
- **DO NOT** change the C++ parser, this task is only for figuring out what is missing, fixing the C++ parser is non-scope.

To maintain `## Current Progress:`:
- The same C++ feature should only appear once. Sometimes you might not being able to "delete every same instances", if an recognized unsupported syntax stops `Experiment_Cpp` again, no need to add more.
- The format should be:
  - `### Feature Name`.
  - "Described in doc/cpp/Cases_*.md".
    - The feature name title should appear in that file.
    - If it is not a recorded feature, you will have to add one. Figour out the current file to add according to `REPO-ROOT/doc/cpp/Index.md`.
  - No more than 3 samples in the `*.i` file with line number.
- Every section title should followed by an empty line.

<!--
KEEP THIS COMMENT
Only the file list and content below are subjest to change by this task.
The "Current Progress" section is for recording recognized unsupported syntax in the input file, it is not part of the instruction.
-->

## Current Progress: GacUI.i

### Complete Friend Type Forms [FIXED]

Described in [`<VlppParser2 repo>/doc/cpp/SyntaxDesign.md`](../../doc/cpp/SyntaxDesign.md#declaration-keywords-participate-in-the-shared-declarator-grammar).

Release x64 `Experiment_Cpp` originally stopped at the semicolon on line 104263, column 55 of `GacUI.i`. The parser could not read the leading `::` after `friend class` or `friend struct`.

- Line 104263 declares `friend class ::vl::presentation::AutomationService;`.
- Line 122532 declares `friend struct ::vl::reflection::description::CustomTypeDescriptorSelector<ColorComponentControlConstructor>;`.

Removing only the leading `::` from the 300 `friend class` declarations moved the failure to the first `friend struct ::` declaration on line 122527, column 176. Removing the leading `::` from the 486 `friend struct` declarations as well let the full 348,107-line file parse with exit code 0.

[`_RootClassIdentifier`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt) now consumes the leading `::` and keeps the class key on the first identifier. Its enclosing name records `Root`. [`_FriendTypeDecl`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt) also accepts built-in types and dependent `typename` forms.

Release x64 `Experiment_Cpp` now returns 0 on all 348,107 original lines, including all 786 global qualifiers. The SHA-256 before and after parsing was `DC65357DE86FAFE027DABA760D62CC1497F08E228AA5BA0BEE602AE128AA2DDC`.

## Current Progress: GacUI.Windows.i

### MSVC Declspec After a Leading Const Qualifier [FIXED]

Described in [`<VlppParser2 repo>/doc/cpp/SyntaxDesign.md`](../../doc/cpp/SyntaxDesign.md#declaration-keywords-participate-in-the-shared-declarator-grammar).

Release x64 `Experiment_Cpp` originally stopped at `__declspec` on line 438277, column 14. Both declarations parsed in isolation when `__declspec(selectany)` preceded `const`.

- Line 438277 declares `extern const __declspec(selectany) CD3D11_DEFAULT D3D11_DEFAULT;`.
- Line 447221 declares `extern const __declspec(selectany) CD3D11_VIDEO_DEFAULT D3D11_VIDEO_DEFAULT;`.

Removing only the first `__declspec(selectany)` moved the failure to line 447221, column 14. Removing both let the full 594,375-line file parse with exit code 0. Restoring the original bytes reproduced the first failure with exit code 1. The restored SHA-256 was `36E80263DA23249CC26EE9B835F0146CD13806B879DB41FB2FB7B39D06608AC3`.

The [leading qualifier rules](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt) now keep the specifier and its balanced payload inside the qualified type. Release x64 `Experiment_Cpp` returned 0 on all 594,375 original lines with both specifiers in place. The SHA-256 matched the restored input before and after parsing.

## Current Progress: TuiSkin.i

### Source Decoding and Normalization Require a Source Layer [FIXED IN EXPERIMENT]

Described in [`<VlppParser2 repo>/doc/cpp/Cases_Tokenizer.md`](../../doc/cpp/Cases_Tokenizer.md#source-decoding-and-normalization-require-a-source-layer), case No.1.

Release x64 `Experiment_Cpp` originally reported an unrecognized token at line 184466, column 160. MSVC produced UTF-8 without a byte-order mark. [`ReadAllLinesByBom`](../../Test/UnitTest/Experiment_Cpp/Main.cpp) fell back to Windows thread code page 936, which consumed the closing quotes of two wide string literals before tokenization.

- Line 183282 contains `L"▶"`, the first non-ASCII literal.
- Line 184466 contains `L"•"` at the first reported error.
- Line 185730 contains `L"▼"` at column 125, where the error moved when either earlier glyph was removed alone.

Removing all 12 non-ASCII glyphs let the file parse. Adding only the UTF-8 byte-order mark also gave exit code 0 on all 196,280 lines with every glyph intact. Restoring the original bytes reproduced the first error with exit code 1. The restored SHA-256 was `BF1178265E7F35414B5CC7BA6491035C182BE06B808FC3762DAD5B8C25F08C01`.

Both `<GacUI repo>/Release/IncludeOnly/TuiSkin.cpp` and `<GacUI repo>/Source/Skins/TuiSkin/Source/TuiSkinPartialClasses.cpp` use UTF-8 with a BOM. The latter contains all 12 glyphs. MSVC `cl /utf-8 /P` preserved those glyphs and began every preprocessed file with `#line`.

[`Preprocess.ps1`](Experiment/Cpp/Preprocess.ps1) now validates every staged file as UTF-8 before MSBuild writes it with `WriteLinesToFile` and `Encoding="UTF-8"`. All 25 files gained exactly one BOM and retained their original SHA-256 after excluding those three bytes. Release x64 `Experiment_Cpp` returned 0 on `TuiSkin.i`, `TuiSkinReflection.i` and `GacUI.i`. The reader and grammar are unchanged.
