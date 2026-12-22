# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

可以，干吧

# UPDATES

## UPDATE

我有一个疑问。首先是IfElseSwitch，`Stat`的原意是匹配所有合法的语句，你改成 `!If` 会不会让他的意思变了？然后是IfElseManual，`HalfIf`的意思就是匹配出来的 `IfStat` 没有elseBranch的意思，这个意思好像也变了。

你觉得有其他的修改方法吗？

## UPDATE

有没有可能用ClosedIf完全代替CompleteIf，感觉我当初想的其实也是类似的事情，这样我们就可以还是用CompleteIf的名字来做ClosedIf的事情

## UPDATE

当然我不是让你降低parser的能力

# TEST [CONFIRMED]

Check the individual rules in addition to whole modules. Use a temporary test subclass of each generated C++ parser to call `ParseWithString` with the named rule as its start state. Keep the public parser entries unchanged.

- In `IfElseSwitch`, `Stat` must accept `if cond then do;` regardless of the caller's switch setting. Only the restricted `If` should reject it.
- In `IfElseManual`, `if cond then do; else if cond then do;` has an outer `elseBranch`. It must remain a legal `If` and must fail as `HalfIf`. With the updated meaning of `CompleteIf`, it must also fail as `CompleteIf` because a further `else` can still bind to the inner statement. Braces around the inner statement close that path and make it a `CompleteIf`.
- Compare the five shared `TestCase_IfElse` inputs and 18,793 generated strings against `IfElsePriority` and an independent nearest-else parser. Require equal ASTs and no ambiguity resolution, including the earlier three-if and six-if witnesses. Check the rule classifications on the same inputs and verify the expected switch rewrite.
- Regenerate the test parsers, run the repository's ordered unit tests and check the TypeScript declarations.

### Before the changes

At `0d7acfe0`, a temporary Debug x64 test called the generated rules directly. Both tests in the scratch runner passed, including the following assertions that reproduce the unwanted behavior.

| Input | Rule | Observed result |
| --- | --- | --- |
| `if cond then do;` | `Stat_SWITCH_1allow_half_if` and `Stat_SWITCH_0allow_half_if` | Accepted with the switch on, rejected with it off |
| `if cond then do; else if cond then do;` | `HalfIf` | Accepted and returned a non-null outer `elseBranch` |
| Same nested input | `CompleteIf` | Rejected, as desired for a rule that requires closure |
| `if cond then do; else { if cond then do; }` | `CompleteIf` | Accepted |

The module-level baselines pass at this revision. They cannot expose either change in the meaning of an individual rule.

# PROPOSALS

- No.1 Keep Stat unrestricted and distinguish missing and nested else branches [CONFIRMED]

## No.1 Keep Stat unrestricted and distinguish missing and nested else branches

In `IfElseSwitch`, make `Stat` turn on `allow_half_if` again. Only blocks and the module need this unrestricted entry. Use `OtherStat` or the inherited `If` directly in the else branch of a nested conditional. The switch controls the exposed path to the end of the statement. Braces close that path.

In `IfElseManual`, keep the name `CompleteIf` for a conditional with two complete branches. Reserve `HalfIf` for an absent root `else`. The remaining case has an `else` whose branch can still take a following `else`. Name it `IfWithOpenElse` and let that branch be a `HalfIf` or another `IfWithOpenElse`. A then branch in either open category excludes an outer `else`. These three categories are disjoint and cover all legal conditionals.

A bounded derivation check on the generated corpus found 3,411 roots without an `else`, 4,353 closed conditionals, 1,492 conditionals with an open else branch and 9,537 other statements. Omitting the third case from the then alternatives would lose nested inputs such as `if cond then if cond then do; else if cond then do;`.

### CODE CHANGE

- Restore `Stat` and `Block` in `<VlppParser2 repo>/Test/Source/IfElseSwitch/Syntax/Syntax.txt`. Split the else operand after a closed conditional into `OtherStat` or `If`. Check both inherited switch cases and the single unrestricted `Stat` in `SyntaxRewritten.txt`.
- Restore the original `HalfIf` in `<VlppParser2 repo>/Test/Source/IfElseManual/Syntax/Syntax.txt`, keep both children of `CompleteIf` complete and handle `IfWithOpenElse` in the partial `IfTail`. Keep one clause per rule and use ordinary alternatives.
- Exercise the three manual rules directly in `ParserTest_ParserGen_Generated`. Check both an inner `else` below a root with no `else` and a chain with two nested else branches. Leave the public entry point, shared AST baselines, preferred optional grammar and intentional ambiguity examples unchanged.
- Regenerate the test parsers and logs. Update the examples and explanation in `<VlppParser2 repo>/doc/planning/ToString_Simple`.

### CONFIRMED

The specialized switch grammar has one `Stat`. Previously the module and blocks requested the enabled form, which is exactly what this single rule accepts. At the remaining call site, expanding the old switch-dependent `Stat` yields `OtherStat` or `If` with the inherited setting. I applied these substitutions to the rewrite from `0d7acfe0` and compared the result to the regenerated rewrite. They matched. Both specialized tails still use `IfTail_SWITCH_COMBINED`.

The manual grammar keeps all the statements accepted at `0d7acfe0`. In that version `HalfIf` meant any open conditional. Its first alternative becomes the new `HalfIf`. Its second becomes `IfWithOpenElse`, whose else branch again accepts either open form. Each recursion consumes another `if`, so every finite chain has the same ending in both versions. I expanded these alternatives in the old and new syntax trees and compared the resulting clauses, including their AST fields. They agreed, and the other rules were unchanged.

The temporary C++ test checked three switch rules and six manual rules on each of the 18,793 generated inputs and five shared inputs. It used the priority AST to classify each root, checked all accepted subrule ASTs, and rejected any ambiguity event. The counts for the generated inputs matched the derivation check above. Three independently generated C++ parsers and a recursive nearest-else parser agreed on every whole input, including the two earlier failures. The test is bounded. The rule substitutions above explain why the language is preserved at greater depths.

- All 12 projects passed in the prescribed Debug x64 order, with 3,196 passing test cases. After adding the nested and recursive cases to the rule test I rebuilt and reran `ParserTest_ParserGen_Generated` in Debug and Release x64. Both passed 485 cases and compared all 430 inputs with their baselines.
- All 15 statement outputs matched the five shared JSON files byte for byte. No statement input produced a `ResolveAmbiguity` instruction or a second trace phase. The 45 statement parser files and five corresponding built-in JSON outputs had the same hashes before and after both reruns.
- The original seven grammar examples retain their syntax node kinds. The manual grammar still has one clause per rule. The four deliberate ambiguity grammars and the priority grammar are unchanged.
- TypeScript preparation and `npm run build` passed. Local documentation links, anchors and pinned examples were checked. Generated NFA logs retain the generator's spaces after `BEGIN`.
