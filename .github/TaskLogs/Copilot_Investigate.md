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

The [original switch instruction log](https://github.com/vczh-libraries/VlppParser2/blob/8fe81f1dc13d5d0e582af7abe41ada9a2b3de8e5/Test/ParserLog/Generated-IfElseSwitch/Instructions%5BIfElseSwitch4%5D.txt#L27-L113) preserves both placements. The [manual instruction log](https://github.com/vczh-libraries/VlppParser2/blob/8fe81f1dc13d5d0e582af7abe41ada9a2b3de8e5/Test/ParserLog/Generated-IfElseManual/Instructions%5BIfElseSwitch4%5D.txt#L27-L100) shows the same two paths.

A separate probe enumerated 11,971 trees built from `do;`, one-statement blocks and `if` with or without `else`, allowing up to six `if` and block nodes combined. The original switch and manual parsers agreed with the priority parser on 5,668 of 6,439 distinct inputs. The switch parser reported unsupported ambiguity on all 771 remaining inputs. The manual parser reported it on 770 and threw `TraceException` during `PrepareTraceRoute/EnsureInsExecContextCompatible` on the following input. The two traces had different object stack depths.

```text
if cond then if cond then do; else if cond then if cond then if cond then do; else if cond then do; else do;
```

# PROPOSALS

- No.1 Propagate the restriction through the else branch

## No.1 Propagate the restriction through the else branch

An `if` followed by its own `else` needs a closed then branch. A closed statement cannot consume an `else` appended by its caller. A matched `if` is closed only when its else branch is also closed. A block is closed regardless of its contents.

The switch grammar currently forces `allow_half_if` on whenever `Stat` calls `If`. This reopens C inside B. Let `Stat` inherit the switch, rely on its declared default at module entry and turn it on for the contents of a block. Keep coverage of the conditional empty alternative and the shared partial clause in the switch rewrite.

The manual grammar currently accepts any `Stat` as the else branch of `CompleteIf`. Require `CompleteStat` there. Let `HalfIf` also accept a complete then branch followed by an else branch that ends in another `HalfIf`. This keeps an open chain legal where no outer `else` needs protection.

### CODE CHANGE
