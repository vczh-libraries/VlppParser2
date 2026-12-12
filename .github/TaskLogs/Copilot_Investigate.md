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

- No.1 Locate the shared branch across instruction-free continuations

## No.1 Locate the shared branch across instruction-free continuations

An input transition can consume a token while a continuation performs all of its AST instructions. A candidate starting at instruction zero may therefore have a chain of empty steps between the actual branch and its first instruction. Follow that chain only while each step has exactly one predecessor, one successor and zero instructions. Stop at any branch, merge or AST work. Require the same branch for every distinct start. Keep the original instruction for objects beginning in a single trace and keep nonempty prefixes on immediate siblings. Use the common branch to schedule execution without removing traces or changing recognition.

### CODE CHANGE
