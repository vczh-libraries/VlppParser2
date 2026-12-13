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
Run this script. If anything is changed, commit and push.

## Experiment_Cpp.vcxproj

This project uses the same generated C++ parser for `BuiltInTest_Cpp`.
It accepts an absolute file path, which should point to any generated `*.i` file from `Preprocess.ps1`, but nothing needs to check.
Parse the whole file, return the first error, or exit with 0 for succeeding.

## Files for Experimentation

If `Preprocess.ps1` created any new files, update them in this list.

- [ ] **Vlpp** Project
  - [x] Vlpp.i
  - [ ] Vlpp.Linux.i
  - [ ] Vlpp.Windows.i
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

## Current Progress: Vlpp.i

Release x64 parsed the original 44,113 lines and returned exit code 0. All 18 previously edited lines are intact.

### MSVC Class-Head Declaration Specifiers [FIXED]

Described in [Class heads and linkage](../../doc/cpp/SyntaxDesign.md#class-heads-and-linkage).

- Line 22911 declares `extern "C++" class __declspec(dllimport) _Lockit`. The class head owns the import specifier.

### Attributes After a Linkage String [FIXED]

Described in [Class heads and linkage](../../doc/cpp/SyntaxDesign.md#class-heads-and-linkage).

Four declarations place an attribute immediately after `extern "C++"`. The child declaration owns the attribute.

- Line 24220 uses `[[nodiscard]]` on `uncaught_exceptions`.
- Line 24892 uses `[[noreturn]]` on `__ExceptionPtrRethrow`.

### MSVC Pragmas Within Statements [FIXED]

Described in [Pragmas within statements](../../doc/cpp/SyntaxDesign.md#pragmas-within-statements).

Twelve calls to `_ReadWriteBarrier()` have warning pragmas on both sides.

- Line 28672 has `__pragma(warning(push)) __pragma(warning(disable : 4996))` before the call and `__pragma(warning(pop))` before the semicolon.
- Line 29185 places the same sequence inside `if (_Order != memory_order_relaxed)`.

### A Semicolon After a Constructor Body [FIXED]

Described in [Untyped function-shaped declarators](../../doc/cpp/SyntaxDesign.md#untyped-function-shaped-declarators).

- Line 32601 defines `Ptr(std::nullptr_t) {};`. Both the constructor and object readings fit in a single declaration slot. The constructor reading keeps the following empty declaration.

### A Semicolon After an Empty Typed Function Body

Described in [doc/cpp/Cases_Improvement.md](../../doc/cpp/Cases_Improvement.md#a-semicolon-after-an-empty-typed-function-body).

A separate regression control, `struct X { void f() {}; };`, fails during AST replay in both the original and updated parsers. The typed declaration accepts `{}` as either a brace initializer or a function body. Only the body reading leaves a sibling empty declaration. This case occurs outside the accepted `Vlpp.i` input.
