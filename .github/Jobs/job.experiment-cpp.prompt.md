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

## Current Progress: VlppRegex.i

### Historical Template-Ids in Constructor Declarators [FIXED]

Described in [`<VlppParser2 repo>/doc/cpp/SyntaxDesign.md`](../../doc/cpp/SyntaxDesign.md#untyped-function-shaped-declarators).

Release x64 `Experiment_Cpp` first stopped at `&` on line 70834, column 39. Each of three `NOT_COPYABLE` expansions spells both the copy and move constructors with `<T>` before the parameter list.

- Line 70834 contains `RegexMatch_<T>(const RegexMatch_<T>&) = delete;`.
- Line 71122 contains `Regex_<T>(Regex_<T>&&) = delete;`.
- Line 72646 contains `RegexLexer_<T>(const RegexLexer_<T>&) = delete;`.

Removing only those six `<T>` argument lists let the full file parse with exit code 0. The parameter types and assignment operators stayed intact. The original file was restored byte for byte.

With the updated grammar, Release x64 `Experiment_Cpp` parsed the unmodified `VlppRegex.i` with all six constructor template-ids and returned exit code 0.
