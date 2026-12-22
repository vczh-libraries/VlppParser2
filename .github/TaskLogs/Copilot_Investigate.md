# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

那你可以顺便把IfElseSwitch改了，在那之前把你认为能触发歧义的输入写进TestCase_IfElse，把他repro出来改掉。我也正好看看是怎么回事

# UPDATES

# TEST [CONFIRMED]

Add `IfElseSwitch4.txt` to `<VlppParser2 repo>/Test/Source/TestCase_IfElse/Input` and run `ParserTest_ParserGen_Generated` against the existing parsers before editing their grammars.

```text
if cond then if cond then do; else if cond then do; else do;
```

Label the three `if` tokens A, B and C from left to right. B is A's then branch. The first `else` belongs to B and introduces C. The last `else` belongs to C. Only A has a null `elseBranch`. The shared JSON baseline checks every branch. The input contains no blocks.

Success requires `IfElsePriority`, `IfElseManual` and `IfElseSwitch` to parse this input, round-trip the AST through JSON and match the same baseline. Keep all previous baselines unchanged. Check that removing the final `else do;` still accepts an open C and that a block can enclose an open conditional.

## Reproduction before the grammar changes

The Debug x64 runner stopped at the first exception. I ran it in its normal order, then temporarily put `IfElseSwitch` before `IfElseManual` and ran it again. The test driver was restored byte for byte. Both runs used the original generated parsers.

| Parser | Result on `IfElseSwitch4` |
| --- | --- |
| `IfElsePriority` | The JSON comparison passed in both runs. |
| `IfElseManual` | `Type "ifelsemanual::IfStat" is not configured to allow ambiguity.` |
| `IfElseSwitch` | `Type "ifelseswitch::IfStat" is not configured to allow ambiguity.` |

In the original `<VlppParser2 repo>/Test/ParserLog/Generated-IfElseSwitch/Instructions[IfElseSwitch4].txt`, token 14 is the last `else`. At line 27 the parser consumes it inside C. At line 98 it has finished C and B and consumes it inside A. Line 113 asks the assembler to resolve the two `IfStat` trees. A temporary receiver inspected both candidates before the normal assembler rejected them.

```text
I(I(D,I(D,D)),-)    B and C take the two else tokens
I(I(D,I(D,-)),D)    B and A take the two else tokens
```

Here `D` means `do;`, `I(t,e)` gives the two branches, and `-` means an absent branch. The original manual parser also reaches `ResolveAmbiguity(IfStat, 0)` on the same input.
