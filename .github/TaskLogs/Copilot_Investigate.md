# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

I would like you to finish 2 tasks:



1. \> but the diagnostic information remains valuable. It should be adapted to the new algorithm. Removing it provided no performance benefit when logging was disabled
   1. complete this
2. Fix the `Compiler crashes` in TODO.md and remove that section. But it seems this particular example does not make sense in the C++ syntax anymore so do not actually use it in `BuiltInTest_Cpp`.

commit and push once finishing

# UPDATES

# TEST [CONFIRMED]

1. Enable `LOG_DECISION_MAKING` in the Debug x64 compiler. Run `ParserTest_ParserGen_Compiler` and inspect `MemberPointerScope`. The iteration log should show every outgoing rule and every inherited prefix, including their remaining start sets after a selection. Compare the generated files and restore the disabled default.
2. Reproduce the switch rewrite failure with a small grammar in `ParserTest_ParserGen` that has an unreferenced, switch-dependent caller. Check the rewritten rules and the behavior of reachable specializations. Leave the C++ grammar and tests alone.

Run the ordered native tests and the TypeScript build in `<VlppParser2 repo>/Project.md` after both changes.

# PROPOSALS

- No.1 Show inherited prefixes in every selection iteration [CONFIRMED]
- No.2 Skip switch-dependent rules with no reachable specialization [DENIED]
- No.3 Use declared switch defaults for rules with no callers [CONFIRMED]

## No.1 Show inherited prefixes in every selection iteration

With logging enabled, all 180 `ParserTest_ParserGen_Compiler` cases passed. The `MemberPointerScope` log showed `[SINGLE USED] Module`, followed by just the two outgoing sets in each iteration. The solver also checks the inherited `Named` set. The previous `[APPLIED REUSED]` label would incorrectly suggest this prefix had already been selected.

### CODE CHANGE

In `<VlppParser2 repo>/Source/Syntax/SyntaxSymbol_NFACompact_PrefixMergeCrossReference.cpp`, save labels for the outgoing rules and inherited prefixes before the solver clears its candidate list. Print each remaining set beside its label, including empty sets after a selection. Use `[INHERITED]` for the extra rows. Guard all label storage and output with `LOG_DECISION_MAKING`, including the console definitions, so enabling that single flag suffices.

### CONFIRMED

All 180 cases passed with the flag on and again with it off. The enabled run printed 64 inherited rows. In `MemberPointerScope`, the inherited `Named` row started with `Named`, `Name_SWITCH_1allow_global` and `Name_SWITCH_COMBINED`. It remained unchanged after selecting `Pointer` and became empty after selecting `Name_SWITCH_1allow_global`. Other fixtures showed multiple inherited rows in one iteration. No decision output appeared with the flag off, and neither run changed generated files or parser logs.

## No.2 Skip switch-dependent rules with no reachable specialization

A small grammar in `ParserTest_ParserGen` reproduces the crash without using the C++ grammar. `Unused` calls `Choice`, which tests `s`. Only `Root` calls `Choice` with an explicit value, and no rule calls `Unused`. In CDB the compiler stopped in `ExpandClauseVisitor::FixRuleName` while renaming `Choice` inside `Unused`. The generated-rule lookup returned -1 for `Unused`, and `workingSwitchValues` was null.

The dependency analysis knows that `Unused` needs a switch value. The discovery pass only records specializations reached from unaffected rules. Using the absence of a specialization to identify unaffected rules sends an unreachable rule through the wrong visitor path. A direct condition can also read a missing value when its rule is reachable only through a disabled branch.

### CODE CHANGE

Use `ruleAffectedSwitches` to classify rules in both discovery and rewriting. Emit a switch-dependent rule only for the value combinations discovered for it. Remove the original symbol of every affected rule once the rewrite finishes. Check the rewritten grammar and symbol count for both examples in `ParserTest_ParserGen`.

### DENIED

The existing `Default Switch Value 1` test failed. `Exp1` sets `t` and inherits `s` from its callee. The grammar expects `Exp1` to survive under its original name and use the declared default for `s`. Discarding every rule without a discovered specialization removes this valid entry point.

## No.3 Use declared switch defaults for rules with no callers

Distinguish rules with no callers from rules referenced only through disabled branches. A standalone rule needs its declared defaults during both discovery and copying. For example, if a separate caller only requests `Choice_SWITCH_0s`, the standalone caller also needs `Choice_SWITCH_1s`. Supplying a default only in `FixRuleName` would produce a reference to a missing rule.

### CODE CHANGE

Record which affected rules have incoming references during switch dependency analysis, including references inside conditional branches. Visit standalone rules with their declared defaults and keep their original names. Expand referenced rules only for reachable switch combinations and remove their original symbols. Check an inherited default, a direct condition with a false default, a disabled reference, and consistency between rewritten rules and their symbols.

The first targeted run passed the new cases and the existing default-value tests. A new blanket check for zero errors in `TestRewrite` conflicted with the existing `combined with _0s_0t invalid` fixture. Preserve its check of partial output and compare the rewritten rule names and count with the symbol table.

### CONFIRMED

All 152 `ParserTest_ParserGen` cases passed. `Unused` kept its name and called `Choice_SWITCH_1s`, while `Root` called `Choice_SWITCH_0s`. The direct test selected the false default. The disabled branch left no `Hidden` rule or symbol. Both existing default-value tests and the intentional invalid-variant test passed. The earlier approach lost a valid caller, so this change preserves standalone rules and removes only unreachable referenced variants.

The ordered Debug x64 run passed all 2,901 cases in 12 projects, including 180 compiler cases and 929 C++ cases. TypeScript preparation and `npm run build` passed. No generated parsers, test outputs, parser logs, C++ grammar, or C++ tests changed. Removed the resolved crash section from `<VlppParser2 repo>/TODO.md`.

A temporary Debug x64 build linked the original `GlrParserGen` driver against the updated compiler libraries. An independent grammar generated 19 files, both `Choice` variants, and all four expected entry points without a `Hidden` symbol. With a false default that disabled the only clause of a standalone rule, the driver reported `SwitchUnaffectedRuleExpandedToNoClause` at the source location and exited with code 1. The packaged release files were untouched.
