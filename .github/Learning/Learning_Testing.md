# !!!LEARNING!!!

# Orders

- Run Parser2 generator test projects in dependency order [14]
- Compare BuiltIn-Cpp recognition cost on matched inputs [12]
- Verify generated JSON schemas with a TypeScript type-checking package [12]
- Verify the original C++ experiment input before marking it complete [11]
- Limit C++ grammar alternatives to their attachment sites [9]
- Keep lookup choices on the smallest complete C++ syntax node [8]
- Preserve source provenance in preprocessed C++ fixtures [4]
- Keep reduced compiler regressions independent of BuiltIn-Cpp [3]
- Check generator stability with repeated and reordered inputs [3]
- Exercise both Calculator parser paths against independent baselines [1]
- Test raw assembly separately from wrapper decoding [1]

# Refinements

## Verify generated JSON schemas with a TypeScript type-checking package

For generated AST JSON schemas, add a small `Test\TypeScript` package that copies generated `.d.ts` files and creates TypeScript files from real generated JSON outputs. `npm run build` should run `tsc --noEmit` in strict mode so schema drift is caught by type checking, in addition to the normal C++ generator/unit-test sequence.

Check the input list in `<VlppParser2 repo>/Test/TypeScript/prepare.ps1`. It prepares JSON, XML and Workflow. For BuiltIn-Cpp schema changes, separately assign the traced JSON trees to the matching root types in the regenerated `CppAst_Json.d.ts` from `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Generated` and check them in strict mode.

## Run Parser2 generator test projects in dependency order

For Parser2 public header, parser, printer, or serializer changes, run the generator-style unit projects in the documented order and rebuild after the projects that generate code. Finish with the built-in JSON, XML, Workflow, and C++ tests, then run `Test\TypeScript\prepare.ps1` followed by `npm run build` so generated declarations and real JSON examples are checked together.

Follow `<VlppParser2 repo>/Project.md` for the rebuild points. When generated types change, update assertions against the regenerated API before building consumers. Review authored changes, generated sources, expected output and parser logs separately. Keep each generated group in its designated commit.

## Compare BuiltIn-Cpp recognition cost on matched inputs

Capture unchanged baselines and pairs differing at the disputed token before regenerating. Scan every trace header in each `Trace-1` log under `<VlppParser2 repo>/Test/ParserLog/BuiltIn-Cpp`. A jump in the maximum ID can expose speculation even when one tree survives. Use `CppTestParser::MeasureRecognition` in `<VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTypeExpr.cpp` for peak live paths, allocated traces and return stacks, including discarded paths. Log size and state renumbering alone tell little about that cost.

Compare the same complete inputs and double the length of repeated constructs. Follow large jumps through later traces, instructions and JSON. For timing, warm the Release x64 parser and measure full parses of prebuilt inputs without I/O or logging. Report failed replay separately. Prefer the cheaper equivalent grammar, then use clarity and compactness to decide close results.

## Keep lookup choices on the smallest complete C++ syntax node

BuiltIn-Cpp indexes compiler-checked source. Accept historical forms and limited invalid spellings when they simplify the grammar without changing the structure of valid input. Preserve distinct structures that require lookup and collapse duplicate routes to the same tree. When competing parses assign a comma to different lists, preserve both complete lists. When only one argument differs, keep the choice on that argument. Give alternatives equal outer spans and a single owner for separators so independent choices stay local.

Assert the exact candidate shapes, ranges and unaffected neighbors after replay and JSON round trips. Match candidates by structure when order is unspecified. If a control requires one concrete node, fail on an unexpected ambiguity wrapper. See `<VlppParser2 repo>/doc/cpp/Philosophy.md` and `<VlppParser2 repo>/doc/cpp/SyntaxDesign.md`.

## Limit C++ grammar alternatives to their attachment sites

Match the style of neighboring alternatives. Inline short spellings beside inline peers, use named rules for named families and give separate MSVC rules the `_MSVC_` prefix. Share a rule when it owns a list item, precedence level or common structure. Prefer disjoint starts and restrict a switch to the context that needs it. Check the rewritten entry points and ordinary callers for extra paths.

Move one token across a boundary in paired tests. For example, `__declspec` before `const` belongs to the declaration prefix. Immediately after `const` it belongs to the qualified type. Verify payload order, exact ranges and the neighboring declarator. Preserve required terminators and distinguish discarded declaration separators from empty statements in blocks.

## Verify the original C++ experiment input before marking it complete

Follow `<VlppParser2 repo>/.github/Jobs/job.experiment-cpp.prompt.md` when the experiment is requested. Isolate failures on a copy, keep original line numbers and pair each reduction with a passing control. Distinguish tokenization, recognition, execution order and assembly. Check the original file's hash and require a successful Release x64 parse of the full input before ticking it.

In a syntax fix, preserve the requested progress history and file limit. Mark verified cases `[FIXED]`, update the design links and remove resolved gap entries and their index links. Mark significant performance regressions `[PENDING]`. Record newly exposed gaps separately and leave them for their own task.

## Preserve source provenance in preprocessed C++ fixtures

Use each dependency's `<dependency repo>/Release/IncludeOnly` directory in order and check that the line markers lead back to the original source headers. Verify the encoding at the reader, especially for non-ASCII input. Join continuations before filtering residual directives, keep consumed rows empty and protect raw-string content. Exercise the same preparation path as the experiment and assert the next declaration's physical row. Macro expansion belongs to the compiler preprocessor.

Build the combined input in `<VlppParser2 repo>/.github/Jobs/Experiment/Cpp/Preprocess.ps1` by preprocessing the include list once with every include directory available. Keep individual inputs, including the Linux wrappers. For the combined input, omit Linux wrappers and put Windows wrappers last, preserving project and filename order within each group. Compare the include list, compiler line markers, runner and checklist against the release inventory.

## Check generator stability with repeated and reordered inputs

Reproduce order sensitivity with a small graph built in opposite insertion orders. Compare state identities at compaction and cross-referencing, then repeat generation with unchanged input and compare the tables, instructions, traces and JSON. If compressed bytes differ, inspect the decoded targets and return descriptors to separate renumbering from changed behavior.

## Exercise both Calculator parser paths against independent baselines

Write expected JSON by hand for the same input in the manual and grammar-defined Calculator suites. Check token spellings, discard behavior and inclusive source ranges, including a false terminator inside a tagged string. Keep unterminated tokens in lexer tests because the positive file runners expect complete modules.

## Keep reduced compiler regressions independent of BuiltIn-Cpp

Use a small grammar to trigger the original compiler or replay failure even if the current C++ grammar avoids it. Check the rewrite, symbols and the exact failing path there. Keep the realistic C++ input only when it remains relevant to indexing valid code.

## Test raw assembly separately from wrapper decoding

Inspect a generated receiver before post-processing and assert the spelling, unassigned processed token and rejection of a repeated assignment. Then check the public wrapper with a known decoded value and compare token kind, index and source range, including an empty result. Check text merging, edits and printing before a round trip. For mirrored grammars, compare the meaning of the same token in the downstream parser.
