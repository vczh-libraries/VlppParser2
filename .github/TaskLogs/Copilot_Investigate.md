# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

I would like you to finish 2 tasks:



1. \> but the diagnostic information remains valuable. It should be adapted to the new algorithm. Removing it provided no performance benefit when logging was disabled
   1. complete this
2. Fix the `Compiler crashes` in TODO.md and remove that section. But it seems this particular example does not make sense in the C++ syntax anymore so do not actually use it in `BuiltInTest_Cpp`.

commit and push once finishing

# UPDATES

# TEST

1. Enable `LOG_DECISION_MAKING` in the Debug x64 compiler. Run `ParserTest_ParserGen_Compiler` and inspect `MemberPointerScope`. The iteration log should show every outgoing rule and every inherited prefix, including their remaining start sets after a selection. Compare the generated files and restore the disabled default.
2. Reproduce the switch rewrite failure with a small grammar in `ParserTest_ParserGen` that has an unreferenced, switch-dependent caller. Check the rewritten rules and the behavior of reachable specializations. Leave the C++ grammar and tests alone.

Run the ordered native tests and the TypeScript build in `<VlppParser2 repo>/Project.md` after both changes.

# PROPOSALS

- No.1 Show inherited prefixes in every selection iteration [CONFIRMED]

## No.1 Show inherited prefixes in every selection iteration

With logging enabled, all 180 `ParserTest_ParserGen_Compiler` cases passed. The `MemberPointerScope` log showed `[SINGLE USED] Module`, followed by just the two outgoing sets in each iteration. The solver also checks the inherited `Named` set. The previous `[APPLIED REUSED]` label would incorrectly suggest this prefix had already been selected.

### CODE CHANGE

In `<VlppParser2 repo>/Source/Syntax/SyntaxSymbol_NFACompact_PrefixMergeCrossReference.cpp`, save labels for the outgoing rules and inherited prefixes before the solver clears its candidate list. Print each remaining set beside its label, including empty sets after a selection. Use `[INHERITED]` for the extra rows. Guard all label storage and output with `LOG_DECISION_MAKING`, including the console definitions, so enabling that single flag suffices.

### CONFIRMED

All 180 cases passed with the flag on and again with it off. The enabled run printed 64 inherited rows. In `MemberPointerScope`, the inherited `Named` row started with `Named`, `Name_SWITCH_1allow_global` and `Name_SWITCH_COMBINED`. It remained unchanged after selecting `Pointer` and became empty after selecting `Name_SWITCH_1allow_global`. Other fixtures showed multiple inherited rows in one iteration. No decision output appeared with the flag off, and neither run changed generated files or parser logs.
