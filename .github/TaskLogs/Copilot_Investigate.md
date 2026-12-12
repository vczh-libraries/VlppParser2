# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

good, fix the bug and improve the first two, commit and push

# UPDATES

## UPDATE

> Fixing CheckMergeTraces would primarily improve grammar-writing freedom and parser robustness. It would not automatically improve trace counts or expand current C++ coverage.

Is this related to the bug to fix? If not explain this after you finish the work

# TEST [CONFIRMED]

Restore the three separate clauses of `_DeclaratorOptionalName` and `_DeclaratorWithoutName` in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt`. Keep the two remaining configurations and the direct ID for untyped functions. Regenerate, rebuild and run the traced `void(int(...))` case. The bug from `<VlppParser2 repo>/TODO.md` is a failure in `CheckMergeTraces` when a token continuation separates an object's first instruction from the branch.

Require exactly two local alternatives for the parameter declarator. One has a function suffix with an ellipsis, the other has a nested declarator with an ellipsis. Check that token positions, AST instructions and nested ambiguities survive. Compare the C++ trace maxima and recognition counts with `25a3c105`. Run the bootstrap, generated tests, built-in tests and TypeScript verification in `<VlppParser2 repo>/Project.md`.

Check `void(T(...))` too. The named and builtin bases select different `allow_global` variants. For each, require the ambiguity to stay on the parameter declarator with exactly one candidate of each shape, the parentheses covering the correct source range and both ellipses referring to the same input position.

The compiler passed 56/56 cases and the Debug x64 build succeeded. The C++ test failed at merge 32 for `void(int(...))`. Trace 15 branches to 18 and 20. Trace 18 executes `StackBegin` for the function suffix immediately. Trace 20 consumes the same opening parenthesis with no AST instructions. Its only successor, trace 21, executes `StackBegin` for the nested form. Both starts are at instruction 0. Their immediate predecessors are 15 and 20, so the runtime rejects them. The failure occurs after recognition, during ambiguity resolution.

# PROPOSALS

- No.1 Locate the shared branch across instruction-free continuations [CONFIRMED]
- No.2 Keep identical continuation labels in a reproducible order [CONFIRMED]

## No.1 Locate the shared branch across instruction-free continuations

An input transition can consume a token while a continuation performs all of its AST instructions. A candidate starting at instruction zero may therefore have a chain of empty steps between the actual branch and its first instruction. Follow that chain only while each step has exactly one predecessor, one successor and zero instructions. Stop at any branch, merge or AST work. Require the same branch for every distinct start. Keep the original instruction for objects beginning in a single trace and keep nonempty prefixes on immediate siblings. Use the common branch to schedule execution without removing traces or changing recognition.

### CODE CHANGE

In `<VlppParser2 repo>/Source/TraceManager/TmRa_CheckMergeTraces.cpp`, check the first instruction offset of each candidate. When the candidate traces differ, find their shared predecessor after skipping only linear steps with no instructions for an empty prefix. Keep the shared branch in the execution boundary. Compare nonempty prefixes with the incoming instruction list, which was previously compared with itself via the baseline. No change to the generated automaton or input loop is required for this runtime correction.

The two C++ cases now pass with the original source ranges. Also exercise the prefix and postfix comparisons used by the merge checker. A three-instruction path and a shorter path share their first and last instructions. They must match at length one and differ at length two. The postfix routine has the same baseline-only operand error as the prefix routine. Verify this guard before correcting the second operand.

The new comparison test failed at `!manager.ComparePostfix(&longer, &shorter, 2)`. Compare the second suffix from the end of its own instruction list, using its own length. This keeps the existing fallback for incompatible `StackEnd` continuations and tests actual instructions at both boundaries.

The full test run passed. A second generation of the C++ parser changed the compressed bytes in `CppParser.cpp` with the same uncompressed size. Check repeatability by regenerating and comparing the serialized tables and test outputs before finishing.

### CONFIRMED

The branch check now accepts both declarators in `void(int(...))` and `void(T(...))`. The execution log for the first case runs the shared prefix through 15@1, then the two branches from 18@0 and 20@0. Replay closes a single `DeclaratorCommon` ambiguity. Both candidates retain the parenthesis range and the ellipsis position. All previous C++ AST outputs match `25a3c105`. The instruction comparison regression also passes for different-length paths with matching and mismatching boundaries.

All 12 Debug x64 test projects passed, with 2,897 cases including 929 C++ tests. The TypeScript build passed. The compiler and C++ tests also passed on a repeat generation.

Of the 36 original traced C++ inputs, the maximum recognition trace ID stayed the same for 29. Five rose by one, the generic argument rose from 169 to 172 and `void(int(...))` rose from 39 to 46. The failing split grammar already reached 46 before the runtime fix. All 12 recognition measurements for chains and repeated declarations retained their peak, trace and stack counts. The cost comes from the separate clauses. The runtime correction resolves the resulting paths after recognition and leaves the accepted syntax unchanged.

Removed the resolved entry in `<VlppParser2 repo>/TODO.md` and updated the ambiguity and C++ grammar documentation. The existing compiler crash in `ExpandClauseVisitor::FixRuleName` is independent. A separate check of generator reproducibility follows because two builds of the same grammar assigned different numbers to duplicate continuation states.

## No.2 Keep identical continuation labels in a reproducible order

This is a follow-up to the split grammar, independent of the runtime correction. Three generations produced parser blobs `00f149ff`, `43decc14`, then `00f149ff`. Decoding the two tables found 26 differing bytes, all in `EdgeDesc::toState`. They permute the seven identically labelled `[pm-dup]` states under each `allow_global` variant of `_DeclaratorOptionalName`. The different entry paths have distinct labels. The compact graph currently discovers them through outgoing edges in insertion order, which can depend on rule pointer grouping. The subsequent sort by state label inherits this variation for ties.

### CODE CHANGE

Build the same two paths in opposite insertion orders in a regression test. Check whether two equal-labelled continuations behind different parents keep their relative state numbers. Discover outgoing targets in label order in `SyntaxSymbolManager::GetStatesInStableOrder` so the parent's insertion order cannot break the tie. Keep labels, transitions, AST instructions, compact-order reuse and recognition unchanged. Repeat generation and compare the tables and traces.

The small graph failed `getContinuationIndex(false) == getContinuationIndex(true)` before the ordering change. Sort outgoing edges by target label for the discovery walk only. The per-rule sort and the graph itself stay unchanged.

Sorting the epsilon graph also renumbered unrelated diagnostic logs for ParserGen, XML and Workflow. Restrict the walk to branching states in the compact NFA. Promote the regression to two token paths with identical final labels, run compaction and look up the continuation of the same parent. Check the compact version against the original walk first.

The compact test also failed against the original walk. Order the outgoing edges by target label only for compact states with multiple outgoing edges. The compact test checks that both paths survive and that the continuation reached from A keeps its index. Regenerate all parsers and repeat the C++ comparison.

### CONFIRMED

The compact test passes in both edge insertion orders. The final Debug x64 sequence passed all 2,898 cases across 12 projects and the TypeScript build succeeded. The extra generation passed all 56 compiler cases and 929 C++ cases. Hashes matched for all 19 generated C++ files and all 129 C++ log files between the last two runs. The generated parser blob was `665712e6` on both runs.

Compared with `00f149ff`, only destinations of 57 edges changed in the decoded executable. For every renumbered target, the owning rule, ending flag, outgoing transitions, instructions and return actions match after looking up the corresponding return descriptors. This includes copies for the required-name rule whose syntax did not change. The original epsilon NFA logs match again. Only state and return numbers changed in the six C++ traces for the ambiguous declaration and statement. The 37 recognition traces retained their maximum IDs and visible trace counts, and all 12 recognition measurements match the runtime fix alone.

Keep both changes. The runtime check fixes ambiguity replay for the separate clauses. The compact discovery order prevents variations in generated data when these clauses introduce duplicate continuations. The generator change has no effect on how many traces the parser allocates in the measured cases.
