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

- No.1 Factor the else branch out of IfElseSwitch

## No.1 Factor the else branch out of IfElseSwitch

Consume `"else"` once before choosing the branch. A partial `ElseBranch` assigns the field from either `OtherStat` or `If`. Their first tokens are disjoint. The `If` call inherits `allow_half_if`. Both specializations share the independent `OtherStat` clause. Keep both choices for a nested then branch when the caller allows an open conditional.

### CODE CHANGE
