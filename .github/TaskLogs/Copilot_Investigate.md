# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

Looks like it does not technically “clearer”. Just revert the syntax, and see if trace id decreases, then keep the revert if yes. Commit and push if anything is changed.

# UPDATES

# TEST [CONFIRMED]

Compare the maximum trace ID in every C++ `Trace-1` log with the split grammar at `ab0f33b1`. Use the same runtime, generator and tests for both runs. Check all AST outputs, the 12 recognition measurements and both traced ambiguous parameter cases. Keep the factored rules only if the trace IDs decrease and the tests pass. Run the ordered verification sequence in `<VlppParser2 repo>/Project.md`.

The split grammar passed 929 C++ tests. All 37 trace logs matched the committed baseline. The highest trace IDs were 46 for `void(int(...))` and 61 for `void(T(...))`.

# PROPOSALS

- No.1 Share the optional suffix in both declarator rules [CONFIRMED]

## No.1 Share the optional suffix in both declarator rules

### CODE CHANGE

Restore only `_DeclaratorWithoutName` and `_DeclaratorOptionalName` in `<VlppParser2 repo>/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt` from `25a3c105`. Regenerate the parser and compare the traces using the fixes already in `ab0f33b1`. Keep the ambiguity assertions and update the grammar description if the revert is retained.

### CONFIRMED

Keep the factored grammar. Eight maximum recognition trace IDs decreased, 29 stayed the same and none increased. Both ambiguous parameter tests saved seven IDs. The rewritten grammar no longer calls the two `_SWITCH_COMBINED` helpers. In `void(int(...))`, both alternatives start their AST instructions on the opening parenthesis.

| Traced case | Separate clauses | Factored |
| --- | ---: | ---: |
| `File_AmbiguousGenericArgument` | 172 | 169 |
| `File_AmbiguousGenericParameter` | 92 | 91 |
| `TypeOrExpr_AmbiguousArgument` | 46 | 39 |
| `TypeOrExpr_AmbiguousNamedArgument` | 61 | 54 |
| `Type_MemberParameter` | 54 | 53 |
| `Type_NestedMemberFunction` | 46 | 45 |
| `Type_NestedMember` | 54 | 53 |
| `Type_PointerParameter` | 52 | 51 |

All 36 traced AST outputs matched. The 12 recognition measurements for qualified types and repeated declarations retained their peak, trace and return stack counts. The compressed parser table grew from 873,683 to 882,046 bytes. The runtime and generator fixes remain unchanged. The ordered Debug x64 suite passed all 2,898 cases including 929 C++ cases, and the TypeScript build passed.
