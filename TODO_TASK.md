# Preserve all candidates when building the ambiguity execution order

Fix two internal failures in `vl::glr::automaton::TraceManager` during `ResolveAmbiguity/BuildExecutionOrder`. An ambiguity-enabled parser must be able to assemble every surviving interpretation of both inputs. Keep the regression independent of future changes to Workflow's expression grammar.

## 1. Reproduce the two failures

The original inputs come from the [Workflow ambiguity probes](doc/planning/ToString_Simple/Facts.md#workflow-ambiguity-probes). Of 5,865 ambiguous strings in that experiment, 21 raised `TraceException`. The other strings reached type resolution or AST assembly and were rejected because the Workflow AST has no ambiguity wrapper.

| Input | Internal failure | Cases with this failure |
| --- | --- | ---: |
| `a in b * c + d * e` | `Execution range starts past its end.` | 16 |
| `a in (b in c in d) * e` | `Missing ambiguity branches.` | 5 |

- [ ] Reproduce both inputs using the original production in `<VlppParser2 repo>/Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt`. Use the built-in Workflow parser as a read-only reproducer. Keep the regression grammar and its fixtures separate from `BuiltIn-Workflow`. Record the failing trace and instruction boundaries for each. At Workflow `e973db3cc` both Debug and Release x64 also reproduced the exceptions with a fresh parser through `vl::workflow::ParseExpression` and `vl::workflow::ParseModule` in `<Workflow repo>/Source/Parser/WfExpression.cpp`. The module form is `module M; var x = ...;`. With `vl::glr::InstallDefaultErrorMessageGenerator` attached, the internal exception escaped before `OnError` received a diagnostic.
- [ ] Keep a small grammar in VlppParser2 that permits ambiguous expressions. Use the fixture below as a starting point. Confirm that the unmodified runtime exposes each failure. Simplifying the grammar can change the trace graph. If a failure disappears, restore the relevant original structure, including the partial `_SetTestingOperator` rule and forwarding layers, until the fixture exercises the failing path.
- [ ] Keep Workflow language changes and a possible new `OnError` diagnostic out of scope. The generic runtime must also work for grammars that intentionally preserve conflicting interpretations. Do not suppress `TraceException` or give a preferred parse to these inputs.

## 2. Build an ambiguity-enabled fixture

Follow `<VlppParser2 repo>/Test/Source/GenericAmbiguity/Syntax`. In `Ast.txt` declare `@ambiguous class Expr {}`. Derive `RefExpr` with a token field `name`, `InExpr` with `Expr` fields `element` and `collection`, and `BinaryExpr` with `Expr` fields `left` and `right` and an enum field `op` for `Mul` and `Add`. Give `Module` a single `expr : Expr` field. ParserGen generates `ExprToResolve`.

In `Lexer.txt` put `IN` before `ID` so the keyword wins the equal-length match.

```text
IN:in
OPEN_ROUND:/(
CLOSE_ROUND:/)
MUL:/*
ADD:/+
ID:[a-zA-Z_]/w*
discard SPACE:/s+
```

In `Syntax.txt` the membership result is an atom and its collection is a full expression. That asymmetry lets an operator after the collection belong to either the collection or the enclosing expression.

```text
Atom
    ::= ID:name as RefExpr
    ::= "(" !Exp ")"
    ::= Atom:element "in" Exp:collection as InExpr
    ;

Product
    ::= !Atom
    ::= Product:left "*" Atom:right as BinaryExpr {op = Mul}
    ;

Exp
    ::= !Product
    ::= Exp:left "+" Product:right as BinaryExpr {op = Add}
    ;

@parser Module
    ::= Exp:expr as Module
    ;
```

Register the parser in `<VlppParser2 repo>/Test/UnitTest/ParserTest_ParserGen_Compiler/TestParserGen.cpp`. Generate and rebuild it, then register the generated sources and tests in `ParserTest_ParserGen_Generated` following `GenericAmbiguity`. Use the existing generator and project file conventions. For file-based cases include both input and output sets in `<VlppParser2 repo>/Test/Linux/ParserTest_ParserGen_Generated/vbuild`.

## 3. Check the exact interpretations

Parse each ungrouped input once. Recursively expand local `ExprToResolve.candidates` in the test and compare complete trees by node class, operator, operand order and identifier. Use the grouped spellings below as unambiguous controls. Each must parse to the indicated tree without a remaining choice. Compare shapes independently of the added parentheses and source offsets.

For `a in b * c + d * e` the collection can stop after `b`, `c`, `d` or `e`. The third reading ends the collection after the addition and multiplies the membership result by `e`.

```text
(a in b) * c + d * e
(a in (b * c)) + d * e
(a in (b * c + d)) * e
a in (b * c + d * e)
```

For `a in (b in c in d) * e` the inner membership can associate either way. Independently, the last multiplication can belong to the outer collection or follow the outer membership.

```text
(a in ((b in c) in d)) * e
(a in (b in (c in d))) * e
a in (((b in c) in d) * e)
a in ((b in (c in d)) * e)
```

- [ ] Require exactly four complete interpretations per input, each appearing once. Count the expanded trees before deduplication. Local ambiguity can represent several interpretations under a single root candidate.
- [ ] Check that local choices and their candidates cover the correct token spans in the original input. Preserve the positions of operands and the enclosing expression. Include the simpler `a in b * c` with two readings and an ordinary unambiguous `b * c + d * e` as controls.
- [ ] Add direct AST assertions to `<VlppParser2 repo>/Test/UnitTest/ParserTest_ParserGen_Generated/TestParser_Generated.cpp` alongside the tests for shared starts and bypass paths. Review generated JSON against these independent expectations before accepting baselines.

## 4. Diagnose and fix the execution order

Read [Ambiguity and AST execution](doc/AmbiguityAndAstExecution.md#nested-ambiguities). Trace `CheckMergeTraces` in `<VlppParser2 repo>/Source/TraceManager/TmRa_CheckMergeTraces.cpp` and the step builder in `<VlppParser2 repo>/Source/TraceManager/TmRa_BuildExecutionOrder.cpp`. Locate the first incorrect boundary or branch selection for each case. The two guards identify symptoms and may have different causes.

- [ ] For `Execution range starts past its end.` inspect `BuildStepList` and its `appendRange` check. Record the current and final trace order, instruction offsets and the cursor after returning from each nested choice. An empty range can start exactly one instruction past its end on the same trace. Preserve the check for a reversed range.
- [ ] For `Missing ambiguity branches.` inspect `BuildStepListThroughAmbiguity`. Its candidate tree has fewer than two leaves after walking the region. Compare the surviving paths into the merge with the emitted `RA_Branch` steps. Check which paths `CollectAmbiguityPaths` includes or excludes for the enclosing and nested choices.
- [ ] For both cases compare `firstTrace`, `prefix`, `lastTrace`, `postfix` and `mergeTrace` with the actual paths. Distinguish peer candidates, nested choices and routes bypassing an inner merge. Preserve the shared prefix and resume at the correct instruction on every route. Keep the invariant checks and avoid duplicating or dropping a branch.
- [ ] Verify the existing `GenericAmbiguity` tests, especially the call that bypasses the first argument's merge and the two argument merges sharing a start and a fork. Update the runtime design document if the algorithm or its invariants change.

## Acceptance

1. Pass the regression cases above and the ordered Debug x64 tests and required rebuilds in `<VlppParser2 repo>/Project.md` using the repository wrappers. Verify that neither internal exception occurs on the original inputs wherever the grammar still admits the ambiguity. A grammar without `@ambiguous` can reject the ambiguity through its existing type or assembly checks.
2. Run `<VlppParser2 repo>/Test/TypeScript/prepare.ps1` followed by `npm run build` in `<VlppParser2 repo>/Test/TypeScript`. Review generated parser changes, AST baselines and trace logs. Repeat the focused cases to verify stable output.
3. Then pass `<Tools repo>/Tools/Build.ps1 -Project VlppParser2` without `-Fast`. Invoke the script with `&` and its resolved absolute path. Record the two root causes or their shared cause, the regression results and the full build result.
