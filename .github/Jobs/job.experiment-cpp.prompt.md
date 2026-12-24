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
- File `FullOrg.i` in a virtual project `FullOrg` should be included above.
- commit and push.
- Update git tracked file `REPO-ROOT/.github/Jobs/Experiment/Cpp/FullOrg/FullOrg.cpp`:
  - It includes all cpp files to preprocess using `#include <FileName>`, which means while preprocessing it to git untracked file `FullOrg.i` in the same folder, you should offer include directory correctly.
  - Reference to the order of project lists above:
    - `*.cpp` files belong to a former project should appear formar.
    - `*.cpp` files in the same project are ordered alphabetical case insensitive.
    - `*.Linux.*` files are omitted.
    - `*.Windows.*` files should appear globally after non-`*.Windows.*` files, but order between them remain.
  - Preprocess `FullOrg.i`.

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
- [x] **FullOrg** Project
  - [x] FullOrg.i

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

## Current Progress: Vlpp.i

### Coroutines [FIXED]

Described in [coroutine expressions and operator names](../../doc/cpp/SyntaxDesign.md#coroutines) and [statement rules](../../doc/cpp/SyntaxDesign.md#statementstxt) in `<VlppParser2 repo>/doc/cpp/SyntaxDesign.md`. The old lexer treated the coroutine keywords as identifiers, so the parser could interpret a yield as the start of a declaration.

Release x64 `Experiment_Cpp` stopped at the first member access in each of these statements. Removing only `co_yield` at each stop exposed the next one.

- Line 36003, column 19 (`->`) in `co_yield state->values.Get(index++)->Value();`
- Line 39763, column 19 (`.`) in `co_yield view.array->Get(j);`
- Line 39782, column 21 (`->`) in `co_yield snapshot->Get(i - 1);`

With those three keywords removed, all 44,398 lines parsed with the other 16 `co_yield` and six `co_return` spellings still present. Removing all 19 `co_yield` and six `co_return` keywords also gave exit code 0.

The original `Vlpp.i` reproduced the first failure with exit code 1. Its SHA-256 remained `1336EA5D3608EE9C32FFEF78DADFE3ACFE4C5BCCB65E107D85895DAB55072618`.

Release x64 `Experiment_Cpp` now returns 0 on all 44,398 lines. The original and freshly preprocessed inputs matched the recorded SHA-256 before and after parsing. AST assembly produced six coroutine returns and covered all 19 yield sites. Lines 39799 and 39845 each retain two yield ranges because a comma can separate either template arguments or expressions.
