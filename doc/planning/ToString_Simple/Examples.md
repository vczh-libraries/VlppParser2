# Writing a printer

This is an alternative to the [Mini Haskell examples](../ToString/Examples.md). All printer syntax and generated APIs on this page are proposals. The examples start with the existing AST, lexer and syntax files. Only the additions are shown.

## JSON

The smallest printer that accepts every JSON value, including a single number, is

```text
@public @printer JValue;
```

The [grammar](../../../Source/Json/Syntax/Syntax.txt) already supplies the brackets, commas, child order and literal spellings. Use `JValue` as the entry because `JsonPrint` accepts scalars as well as the objects and arrays accepted by `JRoot`.

### Choosing a layout

For a configurable printer, replace the one-line entry with the following `Printer.txt`.

```text
enum MultilineOption
{
    SingleLine,
    MultiLine,
    Auto,
}

@format JsonFormatting
{
    var spaceAfterColon : bool = false;
    var spaceAfterComma : bool = false;
    var multilineOption : MultilineOption = SingleLine;
    var indentation : string = "  ";

    @internal var multiline : bool = false;
    @internal var commaSpace : bool = false;
}

@predicate IsEmpty;
@predicate IsCompact;

@public @printer JValue;

@printer JObject, JArray
{
    newline "\r\n";
    indent indentation if multiline;
    multiline = false;
    commaSpace = spaceAfterComma;
}
!IsEmpty && (multilineOption == MultiLine || (multilineOption == Auto && !IsCompact))
{
    multiline = true;
    commaSpace = false;
}
```

Only `JValue` has `@public`, so the visitor exposes `WriteJValue`. Each call to `JObject` or `JArray` inherits the caller's formatting and runs the first, unconditional block. This common block sets CRLF and the indentation unit, then starts the container on one line with the caller's preferred comma spacing.

The printer tests the guard **after** the common block. A match turns on line breaks and turns off comma spaces. Otherwise the common settings stand. Each indentation hint reads `multiline` when it runs, so the guarded block can enable all three hints even though `indent` appears earlier. The two private fields return to their previous values when the call finishes.

`@predicate` declares a boolean member of the [generated printer visitor](Generation.md#the-generated-printer-visitor). Use its name directly in a condition. Override `IsEmpty` to test the current container. Override `IsCompact` to test whether every immediate item or field value is a scalar or an empty container. It can reuse [`JsonIsCompactVisitor`](../../../Source/Json/GlrJson.cpp). Only a nonempty container in `Auto` mode needs that test.

The proposed `multilineOption` represents the three combinations that affect the output of today's [`JsonFormatting`](../../../Source/Json/GlrJson.h).

| Existing options | `multilineOption` |
| --- | --- |
| `crlf` off, either value of `compact` | `SingleLine` |
| `crlf` on, `compact` off | `MultiLine` |
| Both on | `Auto` |

### Placing spaces and line breaks

Only three rules in `Syntax.txt` need layout hints. Each still has a single production for all layouts.

```text
JField
    ::= STRING:name ":" @@" "(spaceAfterColon) JValue:value as ObjectField
    ;

JObject
    ::= "{" @indent_push
            {@indent JField:fields ; "," @@" "(commaSpace)}
        @indent_pop @indent "}" as Object
    ;

JArray
    ::= "[" @indent_push
            {@indent JValue:items ; "," @@" "(commaSpace)}
        @indent_pop @indent "]" as Array
    ;
```

For a multiline array, `@indent_push` adds one level. The `@indent` at the start of the repeated item begins a new line at that depth. It runs before the first item and **after** the comma for every subsequent item. The final `@indent` runs after `@indent_pop`, so the closing bracket aligns with the enclosing line.

For a single-line array, `multiline` is false. All three [indentation hints](Generation.md#layout-in-syntax) do nothing and `commaSpace` controls the space after each comma. The same rules keep empty containers as `[]` and `{}` even in `MultiLine` mode.

This printer needs no `@lexical` block. If a shared style later adds a space after every colon, the [explicit hint](Generation.md#local-overrides) in `JField` still decides that gap. With `spaceAfterColon` off it gives `"a":1`, and with the option on it gives `"a": 1` with exactly one space.

### Nested containers

With the defaults the output is `{"a":[1,2],"b":[3,{"x":4,"y":5}],"c":[]}`. With both space options enabled, `Auto` and the default two-space indentation, it is

```json
{
  "a": [1, 2],
  "b": [
    3,
    {"x": 4, "y": 5}
  ],
  "c": []
}
```

The array in `a` inherits `multiline = true` from the outer object. Its common block resets that field to `false`, and the guard fails because the array is compact. The [formatting stack](Generation.md#formatting-scope) restores the outer decision as soon as the array returns. The object inside `b` fits on one line but its presence makes `b` multiline.

| Active scope | `multiline` | `commaSpace` | Indent depth |
| --- | --- | --- | --- |
| Root fields | true | false | 1 |
| Items of `a` | false | true | 1 |
| Back at the root comma after `a` | true | false | 1 |
| Items of `b` | true | false | 2 |
| Fields of the object inside `b` | false | true | 2 |
| Closing `]` of `b`, after `@indent_pop` | true | false | 1 |
| Back at the root comma after `b` | true | false | 1 |
| Closing `}` of the root, after `@indent_pop` | true | false | 0 |

The [two `JsonPrint` overloads](Specification.md#provide-both-public-writer-overloads) share the same [escape pass](Specification.md#escape-the-edited-values-before-printing). The `ParsingWriter&` overload prepares the caller's nodes and invokes `WriteJValue`. The `TextWriter&` overload delegates with `ParsingWriter(output, false)`. `JsonToString` follows the latter path. Editing a decoded string to empty prints `""`. An ordinary number token such as `1.00` keeps its spelling.

## XML

These three [rules](../../../Source/Xml/Syntax/Syntax.txt) together cover every concrete `XmlNode` accepted by `XmlPrint`. The attribute rule is reached through both elements and processing instructions.

```text
@public @printer XDocument, XInstruction, XSubNode;

@printer XElement
{
    use Element.name for Element.closingName;
    prefer Element "/>";
}
```

In `Syntax.txt`, add the leading space to each attribute.

```text
XAttribute
    ::= @@" " NAME:name "=" ATTVALUE:value as Attribute
    ;
```

Put `use` and `prefer` in the common block of `XElement` so the compiler can account for them when choosing a production. `use` makes the opening name the source of both spellings. A stale or missing `closingName` no longer influences the branch choice. When there are children, only the long form can consume them. With no children both forms work and `prefer` selects the short one.

| Operation | Text |
| --- | --- |
| Parse | `<p id='1'>a &amp; <b></b> c</p>` |
| Print | `<p id="1">a &amp; <b/> c</p>` |
| Change `name.value` to `section` and print | `<section id="1">a &amp; <b/> c</section>` |
| Print only the children | `a &amp; <b/> c` |

Both `XmlPrint` and `XmlPrintContent` accept a [`ParsingWriter&` or a `TextWriter&`](Specification.md#provide-both-public-writer-overloads). The plain overload wraps the output with `ParsingWriter(output, false)` once. `XmlToString` uses that path. The `ParsingWriter&` overload updates the raw spellings on the original nodes. After printing this example, the attribute's raw value is `"1"`.

`XmlPrint` uses the common `Write` entry. `XmlPrintContent` prepares the entire element once and emits only its children under `XSubNode` in the same output session. For `a &amp; <b/> c` the child element starts at index 8 on a fresh writer. The enclosing element gets no range. No layout operation runs between text and child elements. A processing instruction such as `<?p x='1' y='2'?>` prints as `<?p x="1" y="2"?>`.

## InstanceQuery

The [GacUI query printer](Facts.md#instancequery) surrounds every set operation with parentheses and spaces its operator. The following declarations reproduce that style.

```text
@public @printer QueryRoot
{
    infix SetQuery @@" ";
    wrap SetQuery;
}
```

`infix` applies to the literal between the two operands. It leaves the wildcard in `/*` alone. The grammar already distinguishes `/` from `//`, remembers the optional attribute qualifier and supplies the dot before a reference name.

| Tree described by input | With `wrap` | With the `wrap` line removed |
| --- | --- | --- |
| `/A + /B * /C` | `(/A + (/B * /C))` | `/A + /B * /C` |
| `(/A + /B) * /C` | `((/A + /B) * /C)` | `(/A + /B) * /C` |
| `/A - (/B - /C)` | `(/A - (/B - /C))` | `/A - (/B - /C)` |

Removing a style preference cannot remove parentheses required by the [operand's grammar rule](Generation.md#parentheses).

## Workflow

These excerpts illustrate expression and statement layout for [Workflow](Facts.md#workflow). The [complete Workflow sample](Workflow.md) includes all five syntax files, the printer declarations and a count of the annotations.

```text
@format WfFormatting
{
    var fullParentheses : bool = true;
    var printExpandedExpression : bool = true;
}

@predicate NeedParentheses;

@desugar VirtualCfeExpression.expandedExpression(printExpandedExpression);
@desugar VirtualCseExpression.expandedExpression(printExpandedExpression);
@desugar VirtualCseStatement.expandedStatement;

@lexical
{
    "return" @@! ";";
    "," @@" ";
    (":" | "=") @@" ";
    @@" " (":" | "=");
    ("not" | "return") @@" ";
    "if" @@" " "(";
}

@public @printer _Expression, _Statement
{
    newline "\r\n";
    indent "    ";

    infix BinaryExpression @@" ";
    wrap UnaryExpression if fullParentheses;
    wrap BinaryExpression if NeedParentheses;
    prefer ConstructorExpression ";";
}
```

`WfFormatting` is a proposed C++ type. Unary expressions use the `fullParentheses` flag directly. For binary expressions, the C++ predicate `NeedParentheses` requests an extra pair only when the flag is on and the operation is not indexing. The grammar always supplies required parentheses. Indexing has a closing bracket after the second operand, so the infix spacing rule skips it.

| AST | `fullParentheses = true` | `fullParentheses = false` |
| --- | --- | --- |
| `Sub(Sub(a,b),c)` | `((a - b) - c)` | `a - b - c` |
| `Sub(a,Sub(b,c))` | `(a - (b - c))` | `a - (b - c)` |
| `Assign(a,Assign(b,c))` | `(a = (b = c))` | `a = b = c` |
| `Index(a,Sub(b,c))` | `a[(b - c)]` | `a[b - c]` |
| `Not(a)` | `(not a)` | `not a` |

Use the grammar spelling of unary negation in both styles. The [existing spelling bug](Facts.md#workflow) is excluded from output compatibility. The [lexical rules](Generation.md#lexical-formatting) above cover these excerpts. The rule after `not` produces `not (a - b)` even though the lexer would accept the tokens touching. The unary clause stays unchanged.

```text
    ::= "not" _Exp0:operand as UnaryExpression {op = Not}
```

The two partial rules for a range normally select their delimiters independently. If a caller needs to reproduce the old range printer exactly, the same field substitution as in XML can express that choice.

```text
    use RangeExpression.beginBoundary for RangeExpression.endBoundary;
```

Omit this substitution to preserve mixed boundaries such as `range [a, b)` when reparsing.

### Layout inside a clause

Workflow specifies a literal four-space unit and omits the `if` condition, so all three indentation hints run unconditionally. The first lexical rule keeps `return;` tight. A return value gets a leading space from the later rule. The block starts each statement and the optional label on a new line. Its closing brace always starts a line, even for an empty block.

```text
    ::= "return" [_Expression:expression] ";" as ReturnStatement

@public _Block
    ::= "{" @indent_push
            {@indent _Statement:statements}
            [@indent NAME:endLabel @@! ":" @@! ";"]
        @indent_pop @indent "}" as BlockStatement
    ;

_ElseStat
    ::= @indent !_Block
    ::= !_If
    ;

_If
    ::= "if" "("
            ["var" NAME:name ":" _Type:type "="]
            _Expression:expression ")"
        @indent _Block:trueBranch
        +[@indent "else" _ElseStat:falseBranch] as IfStatement
    ;
```

`_If` puts a break before `else`. In `_ElseStat`, a standalone `@indent` starts the block on a new line at the caller's depth. The other alternative relies on the lexer to separate `else if`. In `_Block`, the two `@@!` hints cancel the usual colon spacing on both sides of the label's colon, giving `done:;`.

```text
if (a)
{
    return;
}
else if (b)
{
    return x;
}
else
{
}
```

### A space between terminated items

In `{a; b;}` each item ends in a semicolon. Write the space as a [printer-only separator](Generation.md#printer-only-separators). The `prefer` directive selects the second arm for printing. The first preserves the [other accepted spelling](Workflow.md#constructor-separators).

```text
_CtorFragment
    ::= _Expression:key [":" _Expression:value] as ConstructorArgument
    ;

    ::= "{" (
            _CtorFragment:arguments {_CtorFragment:arguments}
          | {_CtorFragment:arguments ";" ; @@" "}
        ) "}" as ConstructorExpression
```

The parser sees `{_CtorFragment:arguments ";"}` in the second arm. The printer adds the separator only when another argument follows. A key with a value gets the default colon spacing, giving `{a; b : c;}`.

### Printing an expanded expression

The field after the dot is an ordinary AST field. With no condition, follow it whenever it is non-null. For example, these declarations by themselves need no C++ overrides.

```text
@desugar VirtualCfeExpression.expandedExpression;
@desugar VirtualCseExpression.expandedExpression;
```

The [Workflow excerpt](#workflow) adds a switch to both declarations. Consider `a & $"hi $(name)"` with `fullParentheses` off. The analyzer can put the expression `"hi " & name` in the format string's `expandedExpression` field.

| `printExpandedExpression` | Field | Printed text |
| --- | --- | --- |
| False | Populated | `a & $"hi $(name)"` |
| True | Null | `a & $"hi $(name)"` |
| True | Populated | `a & ("hi " & name)` |

The right operand of `&` requests `_Exp2`. The original format string fits directly. Its expansion needs parentheses because `&` belongs to `_Exp3`. The [inverse selection algorithm](Algorithm.md#selecting-after-desugaring) sees the replacement before it makes that decision. The original node's range covers the entire parenthesized replacement.

### Expanding one item into several

```text
@desugar VirtualCfeDeclaration.expandedDeclarations(printExpandedDeclarations);
@desugar VirtualCseDeclaration.expandedDeclarations(printExpandedDeclarations);
```

Suppose a property between `A` and `D` expands to declarations `B` and `C`. The enclosing list prints `A, B, C, D` in that order using its usual layout. With the switch off or an empty expansion it prints `A, property, D`. No override is needed to join the lists. The [state machine example](Workflow.md#printing-declaration-lists) shows how the splice can change the choice of grammar rule.

## Python-style indentation

A block without a closing delimiter can end with just `@indent_pop`. The enclosing statement list puts `@indent` between statements. With four spaces per level, two nested blocks can end on the same line.

```python
if ready:
    if enabled:
        run()
finish()
```

Between `run()` and `finish()`, the printer executes `@indent_pop @indent_pop @indent` across three calls.

| Where | Hint | Depth | Text written |
| --- | --- | --- | --- |
| End of the inner block | `@indent_pop` | 2 → 1 | None |
| End of the outer block | `@indent_pop` | 1 → 0 | None |
| Before the next top-level statement | `@indent` | 0 → 0 | One line ending |

Each block balances its own push. If `run()` is the last statement in the file, the two pops alone leave the output untouched.

## A layout decision that requires C++

Suppose an application stores a column count for certain JSON arrays in a separate table. The AST for `[1,2,3,4]` has no way to tell a row of four numbers from a two-by-two matrix. The per-container `multiline` flag cannot select individual row breaks. Add one declaration alongside the JSON printer.

```text
// Use the application's column count for the items. JArray still prints both brackets.
@format Array.items;
```

Override `FormatArrayItems` on the generated visitor. It receives the current formatter and a `Ptr<JsonArray>` so the application can look up the owning array. In `MultiLine` mode it can break before each row and use the public `spaceAfterComma` option within rows. With a width of two and that option enabled, the result is

```json
[
  1, 2,
  3, 4
]
```

The enclosing `JArray` rule still supplies the brackets, the `@indent_push` before the repetition and the `@indent_pop @indent` before `]`. In the proposed C++ API the application implements just the repetition. Here `Columns` is an application lookup that returns zero for unlisted arrays.

```cpp
void TablePrinter::FormatArrayItems(const JsonFormatting& formatter, Ptr<JsonArray> node)
{
    auto width = Columns(node);
    if (width <= 0 || formatter.multilineOption != MultilineOption::MultiLine)
    {
        FormatArrayItemsDefault(node);
        return;
    }

    for (vint i = 0; i < node->items.Count(); i++)
    {
        if (i > 0) Literal(L",");
        if (i % width == 0) Indent();
        else if (formatter.spaceAfterComma) Space();
        PrintJValue(node->items[i]);
    }
}
```

`FormatArrayItemsDefault` runs the marked repetition once. `PrintJValue` reuses the generated child printer, including normal dispatch back to this override for nested arrays. Both calls use the active `ParsingWriter`. The override issues the same layout and child calls regardless of the writer's range policy.
