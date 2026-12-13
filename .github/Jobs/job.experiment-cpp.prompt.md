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
  - [x] VlppOS.i
  - [x] VlppOS.Linux.i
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

## Current Progress: VlppOS.i

Release x64 `Experiment_Cpp` first stopped at line 48783, column 30. The first ten entries below describe syntax errors. After bypassing those errors, five more patterns failed while building the execution order and two failed during AST assembly.

With temporary edits to 153 lines, `Experiment_Cpp` parsed all 193,945 lines and exited with code 0. The original file was restored byte for byte and remained unchecked during that investigation.

After the fixes below, Release x64 `Experiment_Cpp` parsed all 193,945 lines of the restored file and exited with code 0. Its SHA-256 remained `7003F4D93A699200B34F6CFE0EA5345C840EDA5998C062B28C53151858092C52`.

### Qualified Class Heads and Class Final [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#class-heads-and-linkage).

Six class definitions use `final`. Fifteen out-of-class definitions qualify the class or struct name. Each form failed independently.

- Line 48783 declares `class HttpRequestConnection final`. The first error was at `final` in column 30.
- Line 107103 uses `class _Compressed_pair<_Ty1, _Ty2, false> final`.
- Line 163351 declares `class SocketHttpClient::Impl : public Object`. The parser stopped at the base-clause colon in column 31.

### Defaulted Functions After a Trailing Requires-Clause [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_20.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#function-and-lambda-suffixes).

Eight special member definitions parsed as declarations after removing only `= default`.

- Lines 98186–98188 default `subrange()` after `requires default_initializable<_It>`. The parser stopped at `default` in column 11.
- Lines 118397–118399 default the constrained `~_Variantish()`.
- Lines 118401–118405 default a copy assignment operator after a three-part constraint.

### Trailing Commas in Braced Initializer Lists [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#braced-initializers).

- Lines 106447–106450 return two pointers in braces. The comma after the second cast caused the parser to stop at `}` on line 106450.
- Line 158241 ends the last entry of `_Known_leap_seconds` with a comma.
- Line 192075 ends the last color in `canonicalColor16` with a comma.

### Static Lambdas [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_23.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#function-and-lambda-suffixes).

- Line 110344 places `static` after the lambda parameter list in `_Reallocate_grow_by`.
- Line 117460 passes `[](_Ty _Val) static { return _Countr_zero_bsf(_Val); }` to `_Callback`.
- Line 158157 uses `[](const auto& _Tz, const auto& _Sv) static`.

### MSVC Pragmas at the End of a Block [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_MSVC.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#pragmas-within-statements).

- Line 126093 places `__pragma(warning(pop))` after the assignment's semicolon. The parser expected another statement at `}` on line 126094.
- Line 126391 ends another `_Getcat` block the same way. Removing just the two pop pragmas preserved the push and disable pragmas before both assignments.

### Structured Bindings [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#structured-bindings-and-loop-headers).

- Line 141756 binds `const auto [_Next, _Is_usv]` to the result of `_Decode_utf`. The parser stopped at `_Next`.
- Line 151426 binds `auto [_Ptr, _Size, _Actual_allocation_size]` to the result of `_Str._Release_to_buffer(_Al)`.

### User-Defined Literal Tokens [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_Tokenizer.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#literal-suffixes).

- Line 142858 returns `"0b"sv`. The parser stopped at the suffix `sv`.
- Lines 142862 and 142867 return `"0x"sv` and `"0"sv`.

### Designated Initializers [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_20.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#braced-initializers).

- Line 143873 initializes `_Arg_formatter` with `._Ctx` and `._Specs`. The parser stopped at the first dot.
- Line 144090 returns `{.out = _Buf._Out(), .size = _Buf._Count()}`.
- Line 192462 nests `.c` and `.style` inside the initializer for `.character`.

### Virtual Base Specifiers [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#class-heads-and-linkage).

- Line 146739 declares `class basic_ostream : virtual public basic_ios<_Elem, _Traits>`. The parser stopped at `public`.
- Line 147779 uses the same base for `basic_istream`.
- Line 48785 uses the accepted order `public virtual IHttpRequestConnection`.

### Over-Reserved Identifiers [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_Tokenizer.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#contextual-identifiers).

- Line 193629 declares the local variable `auto final = inputBytes[end];`. The parser stopped at `final`.
- Line 193630 compares `final == 'u'`.
- Line 193795 uses `switch (final)`.

### Ambiguity in Variable Template Partial Specializations [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#comparison-and-shift-tokens).

The debugger traced the first crash to an out-of-range trace index in [BuildStepListUntilFirstRawBranchTrace](../../Source/TraceManager/TmRa_BuildExecutionOrder.cpp). The temporary edits parenthesized the initializers of seven affected specializations.

- Line 92388 specializes `_Is_trivially_swappable_v<chrono::duration<_Rep, _Period>>` with initializer `_Is_trivially_swappable_v<_Rep>`. This declaration alone crashed the parser.
- Lines 102521–102522 specialize `_Is_implementation_handled_char_traits<char_traits<_Elem>>`. In isolation this reported `BuildStepList corrupted with a currentTrace after startIns.`
- Line 175484 specializes `_Is_trivially_ranges_swappable_v<_Ty[_Len]>` with initializer `_Is_trivially_ranges_swappable_v<_Ty>`.

### Nested Template-Ids in Initializer Lists and Calls [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#braced-initializers).

These arguments also failed during `ResolveAmbiguity/BuildExecutionOrder`.

- Line 98213 passes `bool_constant<_Store_size<_It, _Se, _Ki>>{}` to a delegating constructor. Parenthesizing that argument sufficed.
- Line 104533 passes `make_index_sequence<tuple_size_v<remove_reference_t<_Tpl>>>{}` to a `tuple` constructor. Removing the inner `remove_reference_t` layer let it parse.
- Line 160493 ends a braced initializer with `hh_mm_ss<duration<_Rep, _Period>>::fractional_width`. Parenthesizing just that expression let the function parse.

### Consecutive Defaulted Non-Type Template Parameters [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#lookup-dependent-choices).

- Line 123094 ends a `unique_ptr` constructor template header with `_Unique_ptr_enable_default_t<_Dx2> = 0, _Enable_ctor_reset<_Uty> = 0`. Lines 123094–123095 alone reproduced the stack overflow. The debugger showed [BuildStepListForAmbiguity](../../Source/TraceManager/TmRa_BuildExecutionOrder.cpp) repeatedly entering the same ambiguity.

### Local Declarations with Nested Template-Ids [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#lookup-dependent-choices).

- Lines 143864–143866 declare `_Specs_checker<_Specs_handler<basic_format_parse_context<_CharT>, _Context>> _Handler(...)`. [CollectNestedAmbiguities](../../Source/TraceManager/TmRa_BuildExecutionOrder.cpp) tried to insert a duplicate branch key. The temporary edit removed the inner `basic_format_parse_context` layer from both the declared type and the braced argument.

### Mixed Comparisons in a Logical OR Expression [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#comparison-and-shift-tokens).

- Line 192511 includes `x2 < clip.x1 || y2 < clip.y1 || x1 >= clip.x2 || y1 >= clip.y2`. The condition alone reproduced the execution-order error. Parenthesizing `y2 < clip.y1` let it parse.

### Ambiguous Classic-For Init-Statements [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#structured-bindings-and-loop-headers).

AST assembly failed because [ForStatLoopCondition](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt) cannot store both readings of a loop initializer. The temporary edits replaced the type with `auto` in four pointer, seven reference and three template-id declarations, keeping any `*` or `&`.

- Line 102338 starts with `for (_Elem* _Next = _First;`. The debugger showed a variable declaration and an assignment expression in the two candidates.
- Line 121848 uses `size_t& _Idx = _Guard._Index`. This reference initializer reproduced the same failure in isolation.
- Line 174009 uses `_Iter_diff_t<_FwdIt> _Inc = 0`. The expression candidate reads the angle brackets as comparisons.

### Function Bodies with Ambiguous Sizeof Conditions [FIXED]

Previously tracked in `<VlppParser2 repo>/doc/cpp/Cases_17.md`. See [Syntax Design](../../doc/cpp/SyntaxDesign.md#parenthesized-operands-of-sizeof).

- Line 106672 tests `sizeof(_Unsigned_type) > sizeof(_Size_type)` in `_Convert_size`. AST assembly tried to assign two alternatives for the block on lines 106667–106679 to [VarStatInit.stat](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt), which requires a single block.
- Line 117623 tests `sizeof(_Ty) < sizeof(unsigned int)` in `bit_ceil`. Both functions parsed after adding parentheses around their conditions.
