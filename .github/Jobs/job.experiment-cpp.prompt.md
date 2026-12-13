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
- [ ] **VlppOS** Project
  - [ ] VlppOS.i
  - [ ] VlppOS.Linux.i
  - [ ] VlppOS.Windows.i
- [ ] **VlppRegex** Project
  - [ ] VlppRegex.i
- [ ] **VlppReflection** Project
  - [ ] VlppReflection.i
- [ ] **VlppParser2** Project
  - [ ] VlppGlrParser.i
  - [ ] VlppGlrParserCompiler.i
- [ ] **Workflow** Project
  - [ ] VlppWorkflowCompiler.i
  - [ ] VlppWorkflowLibrary.i
  - [ ] VlppWorkflowRuntime.i
- [ ] **GacUI** Project
  - [ ] GacUI.i
  - [ ] DarkSkin.i
  - [ ] DarkSkinReflection.i
  - [ ] GacUI.UnitTest.i
  - [ ] GacUI.UnitTest.UI.i
  - [ ] GacUI.UnitTest.UIReflection.i
  - [ ] GacUI.Windows.i
  - [ ] GacUICompiler.i
  - [ ] GacUIReflection.i
  - [ ] Test.RemotingHelpers.i
  - [ ] TuiSkin.i
  - [ ] TuiSkinReflection.i

## Pick the first File

Unless explicitly required, no need to revert the progress even when a `*.i` file is changed.
Delete the file name to revert the last section title to `## Current Progress:`, and wipe out everything below it.
Pick the first unchecked `*.i` in `## Files for Experimentation`. If every single file is checked, stop.
Feed the file to `Experiment_Cpp` built from `Release|x64`.
When debugging is needed you are recommended to use `Debug|x64`.
If it works, tick the check box for the file. If every file under a project is checked, check the project. Commit, push, stop.
Otherwise continue to execute `## Recognize Unsupported Syntax`, DO NOT tick the file. A tick means the input file is accepted by the C++ parser.

**NOTE**: You only need to process one `*.i` per task, no matter if it is accepted or not.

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

## Current Progress: Vlpp.Windows.i

Release x64 first stopped at line 57769, column 1. Each of the five failures below reproduced independently. Tokenization failed before the parser could report earlier grammar errors. After temporary edits to 19 lines, `Experiment_Cpp` parsed all 351,880 lines and exited with code 0. The original file was restored.

After the five fixes, Release x64 `Experiment_Cpp` parsed the unchanged 351,880 lines and exited with code 0. All eleven form feeds were whitespace. The complete conditional occupies line 135464, lines 135465 and 135466 are empty, and line 135467 keeps its original position.

### Form Feed as Whitespace [FIXED]

Described in [doc/cpp/SyntaxDesign.md](../../doc/cpp/SyntaxDesign.md#file-input-attachments-and-lookup).

Eleven lines contain only a form feed (U+000C). The original lexer rejected it at column 1.

- Line 57769 follows the `ATTRIBUTES_AND_SID` typedef.
- Lines 58361 and 263650 contain the same byte `0C`.

### Translation-Phase Line Splicing Requires a Scanner [FIXED]

Described in [doc/cpp/SyntaxDesign.md](../../doc/cpp/SyntaxDesign.md#file-input-attachments-and-lookup).

- Line 135464 ends the condition in `HRESULT_FROM_SETUPAPI` with a backslash at column 147 before the next line's `?`.
- Line 135465 ends the true operand with another backslash before the next line's `:`.

### MSVC Pragmas in Class Heads [FIXED]

Described in [doc/cpp/SyntaxDesign.md](../../doc/cpp/SyntaxDesign.md#class-heads-and-linkage).

Three struct heads wrap `__declspec(no_init_all)` in warning push, disable and pop pragmas. Removing just the pragmas preserves both `__declspec` specifiers.

- Line 51509 declares `_CONTEXT`. Parsing originally stopped at the first `__pragma` in column 38, just after `__declspec(align(16))`.
- Line 54016 declares `_ARM64_NT_CONTEXT` with the same sequence.
- Line 54100 declares `_ARM64EC_NT_CONTEXT` with the same sequence.

### Unnamed Bit-Fields [FIXED]

Described in [doc/cpp/SyntaxDesign.md](../../doc/cpp/SyntaxDesign.md#reuse-from-declarations).

- Line 69887 declares `int :7;` after `AmaskValue` in `_ImageArchitectureHeader`. Parsing originally stopped at the colon.
- Line 69889 declares `int :16;` after `AmaskShift`.

### MSVC Declaration Specifiers After Typedef [FIXED]

Described in [doc/cpp/SyntaxDesign.md](../../doc/cpp/SyntaxDesign.md#typedef-declarations-and-aliases-reach-the-same-type-shape-differently).

- Line 246180 starts `typedef __declspec(dllimport) BOOL (__stdcall *PFN_CERT_IS_WEAK_HASH)(`. The original parser accepted this declaration only after moving `__declspec(dllimport)` before `typedef`.
