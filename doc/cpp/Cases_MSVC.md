# Microsoft C++ Extensions

The syntax guide describes how the parser handles Microsoft extensions in [class heads and linkage](SyntaxDesign.md#class-heads-and-linkage), [typedef declarations](SyntaxDesign.md#typedef-declarations-and-aliases-reach-the-same-type-shape-differently) and [statements](SyntaxDesign.md#pragmas-within-statements).

## MSVC Pragmas at the End of a Block

When `__pragma(warning(pop))` follows a statement's semicolon, `_Stat` treats it as a prefix of the next statement. If the block ends there, the parser stops at `}`. The existing trailing-pragma rule only covers pragmas before the semicolon.

### Case No.1

```C++
void increment(int& value)
{
    __pragma(warning(push))
    ++value;
    __pragma(warning(pop))
}
```

**Implementation suggestion — Additive:** Let `_BlockStat` in [Statements.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt) retain a final sequence of `_MSVC_StatementPragma` nodes on the block. Keep pragmas that precede another statement attached to that statement.
