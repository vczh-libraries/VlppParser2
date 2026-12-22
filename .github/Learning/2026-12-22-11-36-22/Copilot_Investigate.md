# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

那你可以顺便把IfElseSwitch改了，在那之前把你认为能触发歧义的输入写进TestCase_IfElse，把他repro出来改掉。我也正好看看是怎么回事

# UPDATES

## UPDATE

提醒一下那么多if else的测试都是在测试某一个具体的feature，所以你改语法的时候不要“超纲”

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

In the [original switch instructions](https://github.com/vczh-libraries/VlppParser2/blob/8fe81f1dc13d5d0e582af7abe41ada9a2b3de8e5/Test/ParserLog/Generated-IfElseSwitch/Instructions%5BIfElseSwitch4%5D.txt#L27-L113), token 14 is the last `else`. At line 27 the parser consumes it inside C. At line 98 it has finished C and B and consumes it inside A. Line 113 asks the assembler to resolve the two `IfStat` trees. A temporary receiver inspected both candidates before the normal assembler rejected them.

```text
I(I(D,I(D,D)),-)    B and C take the two else tokens
I(I(D,I(D,-)),D)    B and A take the two else tokens
```

Here `D` means `do;`, `I(t,e)` gives the two branches, and `-` means an absent branch. The [original manual instructions](https://github.com/vczh-libraries/VlppParser2/blob/8fe81f1dc13d5d0e582af7abe41ada9a2b3de8e5/Test/ParserLog/Generated-IfElseManual/Instructions%5BIfElseSwitch4%5D.txt#L27-L100) show the same two paths and the same `ResolveAmbiguity(IfStat, 0)` request.

A separate probe enumerated 11,971 trees built from `do;`, one-statement blocks and `if` with or without `else`, allowing up to six `if` and block nodes combined. The original switch and manual parsers agreed with the priority parser on 5,668 of 6,439 distinct inputs. The switch parser reported unsupported ambiguity on all 771 remaining inputs. The manual parser reported it on 770 and threw `TraceException` during `PrepareTraceRoute/EnsureInsExecContextCompatible` on the following input. The two traces had different object stack depths.

```text
if cond then if cond then do; else if cond then if cond then if cond then do; else if cond then do; else do;
```

# PROPOSALS

- No.1 Propagate the restriction through the else branch [CONFIRMED]

## No.1 Propagate the restriction through the else branch

An `if` followed by its own `else` needs a closed then branch. A closed statement cannot consume an `else` appended by its caller. A matched `if` is closed only when its else branch is also closed. A block is closed regardless of its contents.

The original switch grammar forced `allow_half_if` on whenever `Stat` called `If`. This reopened C inside B. Let `Stat` inherit the switch, rely on its declared default at module entry and turn it on for the contents of a block. Keep coverage of the conditional empty alternative and the shared partial clause in the switch rewrite.

The original manual grammar accepted any `Stat` as the else branch of `CompleteIf`. Require `CompleteStat` there. Let `HalfIf` also accept a complete then branch followed by an else branch that ends in another `HalfIf`. This keeps an open chain legal where no outer `else` needs protection.

### CODE CHANGE

- In `<VlppParser2 repo>/Test/Source/IfElseSwitch/Syntax/Syntax.txt`, move the switch reset from `Stat` into `Block`. Keep the conditional empty branch. Separate the case where both branches are `OtherStat` so it remains independent of the switch and still generates the shared partial rule `IfTail_SWITCH_COMBINED`. Update `SyntaxRewritten.txt` to check the two inherited `Stat` variants.
- In `<VlppParser2 repo>/Test/Source/IfElseManual/Syntax/Syntax.txt`, separate complete and open else branches in `CompleteIf` and `HalfIf`. Keep one clause per rule as in `a192503f`. Put the two continuations after `"then"` inside one parenthesized alternative. Keep the existing partial `IfTail`. The manual grammar uses neither switches nor preferred optionals.
- Keep `IfElsePriority` unchanged. Add `IfElseSwitch5` to the same shared folder to cover an open chain, three matched conditionals and a block that prevents the innermost conditional from taking the final `else`.
- Regenerate both parsers and their traces. Check all shared JSON comparisons and repeat the bounded enumeration, including the six-conditional input.

### CONFIRMED

For [IfElseSwitch4](../../Test/Source/TestCase_IfElse/Input/IfElseSwitch4.txt), C must take token 14 whenever B must be closed. No token remains for A. The [new switch instructions](../../Test/ParserLog/Generated-IfElseSwitch/Instructions%5BIfElseSwitch4%5D.txt) consume that token once inside C. All three parsers return [the same tree](../../Test/Source/TestCase_IfElse/Output/IfElseSwitch4.json). No `ResolveAmbiguity` instruction or second or third trace phase remains for this case.

[IfElseSwitch5](../../Test/Source/TestCase_IfElse/Input/IfElseSwitch5.txt) distinguishes three neighboring cases. With one `else`, A and C are open. With three, each conditional has its own `else`. With C inside braces, A can take the second `else` while C remains open. The block appears in the [expected tree](../../Test/Source/TestCase_IfElse/Output/IfElseSwitch5.json).

- Compared the grammar ASTs with `8d551c17`. The seven examples retain their rule names and syntax node kinds. All ten manual rules have one clause each. The two switch variants still call `IfTail_SWITCH_COMBINED` as a partial rule. The expected switch rewrite matches the generated rewrite. The four intentional ambiguity grammars and the priority grammar are unchanged.
- Verified all 15 JSON outputs against the five shared baselines byte for byte. The three existing baselines are unchanged.
- Repeated the 6,439-input experiment. A second enumeration allowed blocks containing zero or more statements and counted every statement node toward a bound of seven. It added 12,354 distinct inputs. For all 18,793 inputs, all three generated parsers matched an independent recursive parser that consumes an available `else` before returning to the caller. The probe also checked `OnReadyToExecute` for every parse. No parse reported `ambiguityInvolved`. The six-conditional input now follows a single path. This verifies the grammar change only. The trace manager is unchanged.
- Ran all 12 Debug x64 projects in the order in `<VlppParser2 repo>/Project.md` with the required rebuilds. All 3,195 test cases passed. TypeScript preparation and `npm run build` passed.
- Ran `ParserTest_ParserGen_Generated` and `BuiltInTest_Json` in Release x64. All 484 and 146 cases passed, respectively. The five shared cases produced identical parser instructions, traces and JSON outputs in both configurations. Only the new cases contribute new built-in JSON logs.
