# Preserve all candidates when building the ambiguity execution order

Fix two internal failures in `vl::glr::automaton::TraceManager` during `ResolveAmbiguity/BuildExecutionOrder`. An ambiguity-enabled parser must assemble every surviving interpretation of both inputs. Keep the permanent regression independent of Workflow's expression grammar.

## 1. Reproduce the two failures

The [Workflow ambiguity probes](doc/planning/ToString_Simple/Facts.md#workflow-ambiguity-probes) used VlppParser2 `ef3b1dff`. Of 5,865 ambiguous strings, 21 raised `TraceException`. The rest reached type resolution or AST assembly and were rejected because the Workflow AST has no ambiguity wrapper. The release update in `45e851ee` removed the ambiguity from the built-in grammar. The table records the earlier behavior.

| Input | Internal failure | Cases with this failure |
| --- | --- | ---: |
| `a in b * c + d * e` | `Execution range starts past its end.` | 16 |
| `a in (b in c in d) * e` | `Missing ambiguity branches.` | 5 |

- [ ] Start with the [independent fixture](#2-build-an-ambiguity-enabled-fixture) and the unmodified runtime. Record the failing trace and instruction boundaries for each input. Simplifying the grammar can change the trace graph. If a failure disappears, bring the relevant structure back into the fixture, including the partial `_SetTestingOperator` rule and forwarding layers as needed.
- [ ] Keep the existing invariant checks. Do not suppress `TraceException`, introduce a preferred parse or change how Workflow reports errors through `OnError`.

### Optional comparison with the earlier parser

If the fixture misses a failure or you need the original trace, temporarily restore the [earlier membership clause](https://github.com/vczh-libraries/VlppParser2/blob/ef3b1dfff727bf0dd1a1fbaa3c84164649c8e4d4/Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt#L63) in `<VlppParser2 repo>/Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt`. Save the current contents first. Move the clause from `_Exp0` back to `_ExpPrimitive` and let `collection` take a full `_Expression` again. Leave `Decls.txt` and the Workflow repository untouched.

```text
    ::= _ExpPrimitive : element _SetTestingOperator _Expression : collection as SetTestingExpression
```

Run `BuiltInTest_Compiler` and rebuild `BuiltInTest_Workflow` following [Project.md](Project.md#projects-for-verification). Use a fresh [`vl::glr::workflow::Parser`](Test/Source/BuiltIn-Workflow/Generated/WorkflowParser.h#L98-L119) for each probe. Call `Parse_Expression` on each input and `Parse_Module` on `module M; var x = ...;`. Compare the failing traces with the fixture and adjust it until it exercises both failures.

For reference, Workflow `e973db3cc` reproduced both failures in Debug and Release x64 through `vl::workflow::ParseExpression` and `vl::workflow::ParseModule` in `<Workflow repo>/Source/Parser/WfExpression.cpp`. With `vl::glr::InstallDefaultErrorMessageGenerator` attached, the exception escaped before `OnError` received a diagnostic.

Restore the saved grammar after the comparison, even if a probe fails. Run `BuiltInTest_Compiler` again and rebuild with the current grammar before the full suite. Check the diff for temporary probes, generated tables and trace logs from the earlier grammar. Exclude them from the commit.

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

1. Verify all four interpretations of each input in the independent fixture without either internal exception. A grammar without `@ambiguous` can still reject ambiguity during type resolution or assembly.
2. Check the [current built-in Workflow grammar](Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt#L78-L84) through both expression and module entries. `a in b * c + d * e` must parse as `((a in b) * c) + (d * e)`. `a in (b in c in d) * e` must report a syntax error for the bare chain. Pass the ordered Debug x64 tests and required rebuilds in `<VlppParser2 repo>/Project.md` using the repository wrappers.
3. Run `<VlppParser2 repo>/Test/TypeScript/prepare.ps1` followed by `npm run build` in `<VlppParser2 repo>/Test/TypeScript`. Review generated parser changes, AST baselines and trace logs. Repeat the focused cases to verify stable output.
4. Then pass `<Tools repo>/Tools/Build.ps1 -Project VlppParser2` without `-Fast`. Invoke the script with `&` and its resolved absolute path. Record the two root causes or their shared cause, the regression results and the full build result.
