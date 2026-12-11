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
  - [ ] Vlpp.i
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

The original file stops at line 29, column 1. The Release x64 parser accepted a full working copy after reducing the 24 lexical, preprocessing and grammar cases and the six ambiguity cases below. Line numbers refer to the original file.

### Preprocessing Requires a Separate Component [WON'T FIX]

Described in [doc/cpp/Cases_Tokenizer.md](../../doc/cpp/Cases_Tokenizer.md#preprocessing-requires-a-separate-component-wont-fix).

- Line 29 is `#pragma once`. MSVC preserved the directive, and the file parser stopped at `#`.
- Line 3490 is `#pragma pack(push, 8)`.

### Inline MSVC Pragmas

Described in [doc/cpp/Cases_MSVC.md](../../doc/cpp/Cases_MSVC.md#inline-msvc-pragmas).

- Line 3716 places `__pragma(pack(push, 8))` before `extern "C"`.
- Line 4022 places `__pragma(pack(pop))` after the closing brace.

### Unaligned Type Qualifiers

Described in [doc/cpp/Cases_MSVC.md](../../doc/cpp/Cases_MSVC.md#unaligned-type-qualifiers).

- Line 3868 declares the parameter `__unaligned _CountofType (&_Array)[_SizeOfArray]`.

### MSVC Declaration Specifiers

Described in [doc/cpp/Cases_MSVC.md](../../doc/cpp/Cases_MSVC.md#msvc-declaration-specifiers).

- Line 4010 begins with `__declspec(noreturn)`.
- Line 4389 combines `__declspec(dllimport) __declspec(noreturn)`.

### Standard Attributes

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#standard-attributes).

- Line 15633 places `[[msvc::no_specializations(...)]]` between `struct` and `integral_constant`.
- Line 15643 places `[[nodiscard]]` before a member function.

### Fold Expressions

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#fold-expressions).

- Line 15779 uses `(is_same_v<_Ty, _Types> || ...)`.
- Line 19796 uses `(_Classify_category<_Types> | ... | _Comparison_category_strong)`.

### Requires Expressions

Described in [doc/cpp/Cases_20.md](../../doc/cpp/Cases_20.md#requires-expressions).

- Line 17575 tests a dependent type with `requires { typename _Conditional_type<const _Ty1&, const _Ty2&>; }`.
- Line 19401 gives the expression parameters in `requires(_Ty& __x, _Ty& __y)`.

### Concepts, Constraints, and Constrained Placeholders

Described in [doc/cpp/Cases_20.md](../../doc/cpp/Cases_20.md#concepts-constraints-and-constrained-placeholders).

- Line 17575 attaches a requires-clause to a template. Replacing only its inner requires-expression with `true` exposed the separate rejection of `requires true`.
- Line 30079 puts `requires (!is_const_v<_Ty>)` after `noexcept` on a member function.

### Dependent Template Names as Template Arguments

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#dependent-template-names-as-template-arguments).

- Line 17707 passes `_Add_qualifiers<_Ty1>::template _Apply` and its `_Ty2` counterpart as template arguments.

### If-Constexpr Statements

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#if-constexpr-statements).

- Line 17975 uses `if constexpr` to dispatch an invocation. Line 17977 continues with `else if constexpr`.

### Compiler Intrinsics with Type Operands

Described in [doc/cpp/Cases_MSVC.md](../../doc/cpp/Cases_MSVC.md#compiler-intrinsics-with-type-operands).

- Line 19280 passes `const volatile _Derived*` and `const volatile _Base*` to `__is_convertible_to`.

### Inline Namespaces

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#inline-namespaces).

- Line 19395 opens `inline namespace _Cpos`.

### Three-Way Comparison Operator Declarations

Described in [doc/cpp/Cases_20.md](../../doc/cpp/Cases_20.md#three-way-comparison-operator-declarations).

- Line 19606 declares `friend constexpr partial_ordering operator<=>`. The parser stops at the operator name.

### Consteval Declarations and Lambdas

Described in [doc/cpp/Cases_20.md](../../doc/cpp/Cases_20.md#consteval-declarations-and-lambdas).

- Line 19909 declares the immediate member function `static consteval _Choice_t<_St> _Choose() noexcept`.

### Conditional Explicit Specifiers

Described in [doc/cpp/Cases_20.md](../../doc/cpp/Cases_20.md#conditional-explicit-specifiers).

- Lines 20614–20615 put `explicit(!conjunction_v<...>)` before the `pair` constructor.

### Digit Separators in Numeric Literals

Described in [doc/cpp/Cases_Tokenizer.md](../../doc/cpp/Cases_Tokenizer.md#digit-separators-in-numeric-literals).

- Line 28347 initializes `__std_atomic_wait_no_timeout` with `0xFFFF'FFFF`. The lexer splits the literal at the apostrophe.

### Alignment Specifiers

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#alignment-specifiers).

- Line 28592 declares `alignas(_Ty) unsigned char _Storage[sizeof(_Ty)];`.
- Line 28701 puts `alignas(sizeof(_Ty))` before `mutable`.

### Empty Translation Units and Empty Declarations

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#empty-translation-units-and-empty-declarations).

- Lines 29938–29939 are consecutive empty member declarations inside `_Atomic_integral_facade`. The first bare semicolon stops the parser.

### Unqualified Conversion-Function and Pseudo-Destructor Names

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#unqualified-conversion-function-and-pseudo-destructor-names).

- Line 32163 explicitly destroys a dependent object with `object.~T();`. The parser stops at the tilde.

### Abstract Class Heads

Described in [doc/cpp/Cases_MSVC.md](../../doc/cpp/Cases_MSVC.md#abstract-class-heads).

- Line 33278 declares `class ArrayBase abstract : public EnumerableBase<T>`.
- Line 40034 declares `class Console abstract` immediately before its body.

### Complete Mem-Initializer-Ids and Pack Expansion

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#complete-mem-initializer-ids-and-pack-expansion).

- Line 33620 calls `ListBase<T>(std::move(container))` in a constructor initializer.
- Line 37203 expands the base initializer `TupleElement<Is, TArgs>(std::forward<UArgs&&>(xs)) ...`.
- Line 40364 has a second base initializer named `TConsumerRedirection<typename TReader::ConsumerType>`.

### Using-Declarator Lists and Pack Expansion

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#using-declarator-lists-and-pack-expansion).

- Line 37704 expands `using TCallbacks::operator()...;`.
- Line 37875 expands the member name in `using VariantElement<Is, TElements>::IndexOf...;`.

### Explicit Template Instantiations

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#explicit-template-instantiations).

- Line 38718 declares `extern template class ObjectString<char>;`.
- Line 40707 declares an extern instantiation of the function template `_utftoutf<wchar_t, char8_t>`.
- Line 42129 defines `template class ObjectString<char>;`.

### Complete New-Expression Type Syntax

Described in [doc/cpp/Cases_17.md](../../doc/cpp/Cases_17.md#complete-new-expression-type-syntax).

- Line 42008 uses the fundamental type `wchar_t` in `new wchar_t[bufferLength + 1]`.

### Nested Template-Ids in Qualified Names

Described in [doc/cpp/Cases_Improvement.md](../../doc/cpp/Cases_Improvement.md#nested-template-ids-in-qualified-names).

- Line 16726 initializes a variable with `_Is_memfunptr<remove_cv_t<_Ty>>::_Bool_type::value`.
- Line 16786 uses `_Is_member_object_pointer<remove_cv_t<_Ty>>::value`. Both expressions reach ambiguity resolution before the exception. Using a single template-id allows the corresponding isolated expressions to produce an AST.
- Line 17559 uses `typename _Select<is_array_v<_Ty1>>::template _Apply<...>::type`. In this type alias the resolver reports inconsistent trace ordering. Flattening the first template argument lets the isolated alias parse.

### Commas After Enumerator Initializers

Described in [doc/cpp/Cases_Improvement.md](../../doc/cpp/Cases_Improvement.md#commas-after-enumerator-initializers).

- Line 19552 contains `equal = 0, equivalent = equal`.
- Lines 19788–19791 initialize four adjacent enumerators in `_Comparison_category`. The debugger located the ambiguity at the first separator. The isolated declaration with four uninitialized enumerators and the same trailing comma succeeds.

### Three-Way Comparison Between Template Calls

Described in [doc/cpp/Cases_Improvement.md](../../doc/cpp/Cases_Improvement.md#three-way-comparison-between-template-calls).

- Line 19855 compares `::std:: forward<_Ty1>(_Left) <=> ::std:: forward<_Ty2>(_Right)` in a return statement. Parenthesizing each complete call lets the isolated comparison produce an AST.

### Local Declarations with a Function Type as a Template Argument

Described in [doc/cpp/Cases_Improvement.md](../../doc/cpp/Cases_Improvement.md#local-declarations-with-a-function-type-as-a-template-argument).

- Line 39333 declares a local `Func<Ptr<U>(T)> f`. It still fails in isolation without the lambda initializer. A local alias for `Ptr<U>` lets the declaration parse.

### Constructors with One Unnamed Parameter of a Named Type

Described in [doc/cpp/Cases_Improvement.md](../../doc/cpp/Cases_Improvement.md#constructors-with-one-unnamed-parameter-of-a-named-type).

- Line 32683 defines `ComPtr(std::nullptr_t) {}`. Of the 17 members in its `public` section, this constructor alone reproduces the class-member ambiguity. Giving the parameter a name lets it parse.

### Template Argument Commas in Constructor Member Initializers

Described in [doc/cpp/Cases_Improvement.md](../../doc/cpp/Cases_Improvement.md#template-argument-commas-in-constructor-member-initializers).

- Line 39256 initializes `enumeratorPrototype(new ContainerEnumerator<T, TContainer>(container))`. The debugger shows candidates with one and two initializer arguments. An extra pair of parentheses around the allocation gives a single argument and allows the file to parse.
