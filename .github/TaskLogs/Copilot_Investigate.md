# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

做做看

# UPDATES

## UPDATE

IfElseManual里面的HalfIf和IfWithOpenElse不会重叠吗？你把他都放在IfTail里面不会报ambiguity的错误？
IfElseSwitch的写法感觉很复杂，我做这个test case的原意是看看switch能不能沿着if-then-else递归传递下去，不需要再parsing过程中开那么多分叉。你觉得有什么更好的方法？

# TEST [CONFIRMED]

Inspect how `IfElseSwitch` consumes the `else` after an ordinary then branch. In a temporary C++ test, use the generated parser and a `TraceManager` to count transitions that actually read each `else`, peak concurrent traces and total allocated traces. Measure both switch settings on `if cond then do; else do;` and an else-if chain. Compare the results before and after the change.

Keep the unrestricted `Stat`, switch inheritance down an else branch, the closed then branch required before a following `else`, and the block boundary. Verify the specialized grammar and its shared partial clause. Compare three generated parsers with the independent nearest-else parser on 18,793 generated inputs and five shared cases. Require identical trees, no ambiguity resolution and unchanged JSON baselines. Keep the other grammars unchanged.

At `06468c20`, the generated automaton has two continuations at each of states 34 and 50. Both can consume `else` after an `OtherStat`. Only the next token distinguishes them. The final tree is unambiguous.

A temporary Debug x64 test inspected the allocated trace pool after recognition, including paths abandoned before AST execution. It counted traces whose input was the `ELSE` token. In both switch settings the simple case allocated two such traces for one `else`. The chain `if cond then do; else if cond then do; else do;` allocated four for two. The 18,793 generated inputs contained 25,207 occurrences of `else` and took 73,545 transitions on that token. Total trace allocations were 1,106,575 and peak `concurrentCount` was 33.

# PROPOSALS

- No.1 Factor the else branch out of IfElseSwitch [CONFIRMED]

## No.1 Factor the else branch out of IfElseSwitch

Consume `"else"` once before choosing the branch. A partial `ElseBranch` assigns the field from either `OtherStat` or `If`. Their first tokens are disjoint. The `If` call inherits `allow_half_if`. Both specializations share the independent `OtherStat` clause. Keep both choices for a nested then branch when the caller allows an open conditional.

### CODE CHANGE

- Extract the two alternatives into `ElseBranch` and restore the three `IfTail` clauses in `<VlppParser2 repo>/Test/Source/IfElseSwitch/Syntax/Syntax.txt`.
- Update the expected specialization in `SyntaxRewritten.txt` and the examples in `<VlppParser2 repo>/doc/planning/ToString_Simple`. Regenerate the parser and its trace logs using the compiler and generated parser tests.

### CONFIRMED

The two `ElseBranch` specializations share `ElseBranch_SWITCH_COMBINED`. Expanding all partial rules, optionals and alternatives in the old and new specialized tails produced the same four alternatives with the switch off and the same six with it on, including their field assignments. The remaining rules matched. The resulting automaton has 47 states and 65 edges, down from 53 and 71. All four `Leftrec` edges used to split the common prefix are gone. State 31 is the only state with two edges on the same token. A nested `if` in an unrestricted then branch can be tried with the switch either on or off.

In both switch settings, each `else` in the three focused inputs now takes one transition. The inputs covered a simple conditional, an else-if chain and a block containing an open conditional.

| Measurement on the 18,793 generated inputs | Before | After |
| --- | ---: | ---: |
| Transitions consuming `else` | 73,545 | 40,772 |
| `Leftrec` transitions | 65,546 | 0 |
| Allocated traces | 1,106,575 | 1,008,256 |
| Peak `concurrentCount` | 33 | 31 |
| Allocated return stack entries | 426,478 | 426,478 |

The 98,319 fewer traces consist of 65,546 continuations and 32,773 duplicate reads of `else`. The remaining reads can exceed the token count because earlier nested `if` choices still run in parallel. These measurements count parser work and do not estimate elapsed time.

All three generated C++ parsers agreed with the independent recursive parser on the 18,793 generated inputs and five shared cases. The temporary test also checked the individual rule results under both switch settings. No ambiguity resolution occurred. All 15 shared JSON outputs matched their original baselines byte for byte.

All 12 Debug x64 projects passed in order, with 3,196 passing cases. `ParserTest_ParserGen_Generated` also passed all 485 cases in Release x64. Both runs compared 430 inputs with their baselines. The 45 statement logs and five corresponding built-in JSON outputs had identical hashes after the two runs. TypeScript preparation and `npm run build` passed.
