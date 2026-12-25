# Writing a printer

This is an alternative to the [Mini Haskell examples](../ToString/Examples.md). All printer syntax and generated APIs on this page are proposals. The examples start with the existing AST, lexer and syntax files. Only the additions are shown.

## JSON

The smallest printer that accepts every JSON value, including a single number, is

```text
@public printer JValue;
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

class JsonFormatting
{
    var spaceAfterColon : bool = false;
    var spaceAfterComma : bool = false;
    var multilineOption : MultilineOption = SingleLine;
    var indentation : string = "  ";

    internal var multiline : bool = false;
    internal var commaSpace : bool = false;
}

predicate IsEmpty;
predicate IsCompact;

@public printer JValue;

printer JObject, JArray
{
    newline "\r\n";
    indent indentation(multiline);
    multiline = false;
    commaSpace = spaceAfterComma;
}
!IsEmpty && (multilineOption == MultiLine || (multilineOption == Auto && !IsCompact))
{
    multiline = true;
    commaSpace = false;
}
```

The `JsonFormatting` class holds the public options and the private fields shared by both container rules. Only `JValue` has `@public`, so the visitor exposes `WriteJValue`. Each call to `JObject` or `JArray` inherits the caller's formatting and runs the first, unconditional block. This common block sets CRLF and the indentation unit, then starts the container on one line with the caller's preferred comma spacing.

The printer tests the guard **after** the common block. A match turns on line breaks and turns off comma spaces. Otherwise the common settings stand. In `indent indentation(multiline);`, `indentation` supplies the unit and `multiline` names the default condition. Each indentation hint reads the flag when it runs, so the guarded block can enable all three hints. The two private fields return to their previous values when the call finishes.

`predicate` declares a boolean member of the [generated printer visitor](Generation.md#the-generated-printer-visitor). Use its name directly in a condition. Override `IsEmpty` to test the current container. Override `IsCompact` to test whether every immediate item or field value is a scalar or an empty container. It can reuse [`JsonIsCompactVisitor`](../../../Source/Json/GlrJson.cpp). Only a nonempty container in `Auto` mode needs that test.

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

For a multiline array, `@indent_push` adds one level. The `@indent` at the start of an item emits a line ending before the first item and **after** the comma for every subsequent item. The item gets its indentation at its first token. By the time `"]"` prints, `@indent_pop` has restored the enclosing depth.

For a single-line array, `multiline` is false. All three [indentation hints](Generation.md#layout-in-syntax) do nothing and `commaSpace` controls the space after each comma. The same rules keep empty containers as `[]` and `{}` even in `MultiLine` mode.

This printer needs no global spacing rules. If a shared style later adds a space after every colon, the [explicit hint](Generation.md#local-overrides) in `JField` still decides that gap. With `spaceAfterColon` off it gives `"a":1`, and with the option on it gives `"a": 1` with exactly one space.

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

These three [rules](../../../Source/Xml/Syntax/Syntax.txt) together reach every concrete `XmlNode` class accepted by `XmlPrint`, including standalone text. The attribute rule is reached through both elements and processing instructions. The same `XSubNode` entry lets [`XmlPrintContent`](Specification.md#print-xml-content) print just the children. No `format` override is needed.

```text
@public printer XDocument, XInstruction, XSubNode;

printer XElement
{
    local Element.closingName <- Element.name;
}
```

In `Syntax.txt`, add the leading space to each attribute, mark the short form and use `@@!` as the [printer-only separator](Generation.md#printer-only-separators) between children.

```text
XAttribute
    ::= @@" " NAME:name "=" ATTVALUE:value as Attribute
    ;

@parser XElement
    ::= "<" NAME:name {XAttribute:attributes}
        (@prefer "/>" | ">" {XSubNode:subNodes ; @@!} "</" NAME:closingName ">") as Element
    ;
```

The `local` arrow in the common block of `XElement` makes its direct `NAME:closingName` capture read this element's `name`. It leaves the field value untouched. The setting ends at the rule boundary. A nested `XElement` runs its own common block and uses its own opening name. A stale or missing `closingName` no longer distinguishes the branches. For an empty element, `@prefer` selects `<p/>` over `<p></p>`. With children, only the long form can consume them. The parser still accepts both spellings of an empty element.

| Operation | Text |
| --- | --- |
| Parse | `<p id='1'>a &amp; <b></b> c</p>` |
| Print | `<p id="1">a &amp; <b/> c</p>` |
| Change `name.value` to `section` and print | `<section id="1">a &amp; <b/> c</section>` |
| Print only the children | `a &amp; <b/> c` |

Both `XmlPrint` and `XmlPrintContent` accept a [`ParsingWriter&` or a `TextWriter&`](Specification.md#provide-both-public-writer-overloads). The plain overload wraps the output with `ParsingWriter(output, false)` once. `XmlToString` uses that path. The `ParsingWriter&` overload updates the raw spellings on the original nodes. After printing this example, the attribute's raw value is `"1"`.

For a complete element, `XmlPrint` uses the common `Write` entry. The handwritten [`XmlPrintContent` loop](Specification.md#print-xml-content) prepares the element once, then calls `WriteXSubNode` for each child on the same writer. It adds no separators and emits no tags or range for the parent. For `a &amp; <b/> c` the child element starts at index 8 on a fresh writer. A processing instruction such as `<?p x='1' y='2'?>` prints as `<?p x="1" y="2"?>`.

### Adjacent XML text

For standalone `XmlText`, the ordinary `XSubNode` entry reaches `XText`. Its four clauses all print `contentRaw.value` once. The printer [merges these clauses](Generation.md#choosing-an-output) and retains `NAME`, `EQUAL`, `ATTVALUE` and `TEXT` as acceptable kinds. `XmlPrint(Text("a b"))` writes `a b` even though the lexer sees two names. The [separator check](Generation.md#automatic-separation) cannot change the inside of a field. On a fresh writer the node and both token fields cover indices 0–2. `Text(" ")` writes one space and `Text("")` writes nothing and receives no new range.

Inside an element, the parser still sees `{XSubNode:subNodes}`. Between successive children the generated printer executes `@@!`. This forbids both lexical formatting and automatic separator insertion there. It leaves the end of one child directly against the start of the next, regardless of their classes. For `Text("a"), Text("b")` the [tokenization check](Algorithm.md#decide-what-can-change) sees one `NAME` spelling `ab`. In `<p>ab</p>` the first child and its token still cover `[3,3]` and the second covers `[4,4]`.

Printing content alone gives the same adjacency. Each child ends its own print call. The writer carries its position to the next call and no tokenization check spans the two calls.

| Children of `p` | `XmlPrint` | `XmlPrintContent` | Children after parsing the element |
| --- | --- | --- | --- |
| `Text("a"), Text("b")` | `<p>ab</p>` | `ab` | `Text("ab")` |
| `Text("a"), Text(""), Text("b")` | `<p>ab</p>` | `ab` | `Text("ab")` |
| `Text("&"), Text("b")` | `<p>&amp;b</p>` | `&amp;b` | `Text("&b")` |
| `Text("a"), Element("b"), Text("c")` | `<p>a<b/>c</p>` | `a<b/>c` | The same three children |
| `Text("")` | `<p></p>` | Empty | None |
| `Text(" ")` | `<p> </p>` | One space | None |

Use the original child count to select the element form. For the [round-trip comparison](Algorithm.md#what-counts-as-a-solution), merge adjacent text values and omit runs that produce no retained `XText` token, matching the [XML decoder](Facts.md#xml). Keep all spaces in a run containing a retained token. In `<p>&amp;b</p>` the first child's output range is `[3,7]` and the second's is `[8,8]`. The input list still has two children.

## InstanceQuery

The [GacUI query printer](Facts.md#instancequery) surrounds every set operation with parentheses and spaces its operator. The following declarations reproduce that style.

```text
@public printer QueryRoot
{
    wrap class SetQuery;
}

printer Query1, Query2
{
    local @@" " ("^" | "*" | "+" | "-") @@" ";
}
```

`Query1` writes `^` and `*`. `Query2` writes `+` and `-`. The actions on either side request spaces at two independent gaps. For example, intersection prints as if the grammar contained

```text
    ::= Query1:first @@" " "*" @@" " Query0:second as SetQuery {op = Intersect}
```

The wildcard in `/*` has the same token kind as intersection. It comes from `QPrimaryFragment`, so it falls outside the [local pattern](Specification.md#restrict-a-pattern-to-one-rule-invocation). In `/* * /B` only the second star requests spaces.

`wrap class SetQuery;` in `QueryRoot` requests parentheses around each `SetQuery` node, whether `Query1` or `Query2` created it. A plain `/A` passes through both rules and stays unparenthesized. `QPrimary` already admits `"(" !QueryRoot ")"`, which produces the same AST. If the operand position already needs a pair, the same pair satisfies both requirements.

| Tree described by input | With `wrap class` | Without `wrap class` |
| --- | --- | --- |
| `/A + /B * /C` | `(/A + (/B * /C))` | `/A + /B * /C` |
| `(/A + /B) * /C` | `((/A + /B) * /C)` | `(/A + /B) * /C` |
| `/A - (/B - /C)` | `(/A - (/B - /C))` | `/A - (/B - /C)` |

Removing a style preference cannot remove parentheses required by the [operand's grammar rule](Generation.md#parentheses).

### Cascade grouping

Under strict AST comparison, `/A(/B/C)` needs its parentheses because `Query0` is left-recursive. To reproduce [`GuiIqPrintVisitor`](Facts.md#instancequery), the application can additionally declare `format CascadeQuery;`. Its override prints the parent and child in order as `Query0` queries. This admits a further cascade on the right while retaining parentheses around a set operation. Emit the original occurrences with their markers.

Compare each uninterrupted cascade as an ordered sequence of steps. Thus `/A(/B/C)` prints as `/A/B/C`, with the original right child's range covering `/B/C`. Keep `/A(/B + /C)` grouped. Moving `/C` outside the group changes its input. This equivalence is specific to InstanceQuery. The generator cannot infer associativity from a recursive production alone.

## Workflow

These excerpts illustrate expression and statement layout for [Workflow](Facts.md#workflow). The [complete Workflow sample](Workflow.md) includes all five syntax files, the printer declarations and a count of the annotations.

```text
class WfFormatting
{
    var fullParentheses : bool = true;
    var printExpandedExpression : bool = true;
}

predicate NeedParentheses;

desugar VirtualCfeExpression.expandedExpression(printExpandedExpression);
desugar VirtualCseExpression.expandedExpression(printExpandedExpression);
desugar VirtualCseStatement.expandedStatement;

{
    newline "\r\n";
    indent "    ";
    wrap class UnaryExpression(fullParentheses);
    wrap class BinaryExpression(NeedParentheses);

    "return" @@! ";";
    "," @@" ";
    @@" " (":" | "=") @@" ";
    ("not" | "return") @@" ";
    "if" @@" " "(";
}

@public printer _Expression, _Statement;

printer _Exp3, _Exp11
{
    local @@" " ("+" | "-" | "=") @@" ";
}
```

The bare block sets shared defaults for both entries. This excerpt lists just the operators used below. The [complete declaration](Workflow.md#printertxt) lists all ten rules and 21 spellings once. The assignment token matches both the local and global patterns. The local match wins at each gap, so `a = b` still has only one space per side.

`WfFormatting` is the generated C++ options type. `wrap class UnaryExpression(fullParentheses);` reads the flag directly. For binary expressions, the C++ predicate `NeedParentheses` requests an extra pair only when the flag is on and the operation is not indexing. The grammar always supplies required parentheses. The brackets in `a[b]` belong to `_ExpPrimitive`. A subtraction inside the brackets enters `_Exp3` and receives its own spacing.

| AST | `fullParentheses = true` | `fullParentheses = false` |
| --- | --- | --- |
| `Sub(Sub(a,b),c)` | `((a - b) - c)` | `a - b - c` |
| `Sub(a,Sub(b,c))` | `(a - (b - c))` | `a - (b - c)` |
| `Assign(a,Assign(b,c))` | `(a = (b = c))` | `a = b = c` |
| `Index(a,Sub(b,c))` | `a[(b - c)]` | `a[b - c]` |
| `Not(a)` | `(not a)` | `not a` |
| `Not(Not(a))` | `(not (not a))` | `not not a` |

The default matches [handwritten `WfPrint`](Facts.md#workflow) for unary `not`. The syntax supplies the keyword. The [lexical rule](Generation.md#lexical-formatting) after `not` keeps a space before both an identifier and an opening parenthesis. For example, it produces `not (a - b)` even though the lexer would accept the tokens touching.

```text
    ::= "not" _Exp0:operand as UnaryExpression {op = Not}
```

The two partial rules for a range select their delimiters independently. The [complete sample](Workflow.md#output-examples) preserves both `range [a, b)` and `range (a, b]` when reparsing.

### Layout inside a clause

Workflow specifies a literal four-space unit with `indent "    ";`. Omitting the parenthesized condition enables all three indentation hints by default. The first lexical rule keeps `return;` tight. A return value gets a leading space from the later rule. The block starts each statement and the optional label on a new line. Its closing brace always starts a line, even for an empty block.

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

In `{a; b;}` each item ends in a semicolon. Write the space as a [printer-only separator](Generation.md#printer-only-separators). Put `@prefer` directly on the arm that owns the semicolons. The first arm preserves the [other accepted spelling](Workflow.md#constructor-separators).

```text
_CtorFragment
    ::= _Expression:key [":" _Expression:value] as ConstructorArgument
    ;

    ::= "{" (
            _CtorFragment:arguments {_CtorFragment:arguments}
          | @prefer {_CtorFragment:arguments ";" ; @@" "}
        ) "}" as ConstructorExpression
```

The parser sees `{_CtorFragment:arguments ";"}` in the second arm. The printer adds the separator only when another argument follows. A key with a value gets the default colon spacing, giving `{a; b : c;}`.

### Printing an expanded expression

The field after the dot is an ordinary AST field. With no condition, follow it whenever it is non-null. For example, these declarations by themselves need no C++ overrides.

```text
desugar VirtualCfeExpression.expandedExpression;
desugar VirtualCseExpression.expandedExpression;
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
desugar VirtualCfeDeclaration.expandedDeclarations(printExpandedDeclarations);
desugar VirtualCseDeclaration.expandedDeclarations(printExpandedDeclarations);
```

Suppose a property between `A` and `D` expands to declarations `B` and `C`. The enclosing list prints `A, B, C, D` in that order using its usual layout. With the switch off or an empty expansion it prints `A, property, D`. No override is needed to join the lists. The [state machine example](Workflow.md#printing-declaration-lists) shows how the splice can change the choice of grammar rule. When the caller passes just the property to [`WfPrint`](Workflow.md#print-a-standalone-declaration), the wrapper prints `B` and `C` with one blank line between them.

## Python-style indentation

A block without a closing delimiter can end with just `@indent_pop`. The enclosing statement list puts `@indent` between statements. With four spaces per level, two nested blocks can end on the same line.

```python
if ready:
    if enabled:
        run()
finish()
```

The enclosing list can request its break after both pops. Alternatively, the inner statement can request the break before either pop. Here is the second ordering with no base indentation.

| Where | Action | Depth | Text added |
| --- | --- | --- | --- |
| After `run()` | `@indent` | 2 → 2 | One line ending |
| End of the inner block | `@indent_pop` | 2 → 1 | None |
| End of the outer block | `@indent_pop` | 1 → 0 | None |
| Next top-level statement | Emit `finish` | 0 → 0 | `finish` at column zero |

Each block balances its own push. The pending indentation survives both returns. If `run()` ends the file, the requested line ending remains and EOF drops the pending indentation. With no requested break, the two pops alone leave the output untouched.

## A layout decision that requires C++

Suppose an application stores a column count for certain JSON arrays in a separate table. The AST for `[1,2,3,4]` has no way to tell a row of four numbers from a two-by-two matrix. The per-container `multiline` flag cannot select individual row breaks. Add one declaration alongside the JSON printer.

```text
// Use the application's column count for the items. JArray still prints both brackets.
format Array.items;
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
