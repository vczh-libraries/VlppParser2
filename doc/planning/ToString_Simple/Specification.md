# Writing and using a generated printer

Start with a grammar that already parses the text you want to produce. ParserGen uses its field captures, literals and rule calls to generate the reverse operation. You supply formatting and the choices the AST cannot express.

1. [Print a JSON value](#print-a-json-value)
2. [What the two languages add](#what-the-two-languages-add)
3. [Define the languages with ParserGen](#define-the-languages-with-parsergen)
4. [Use each construct](#use-each-construct)
5. [Select syntax from the shape of the AST](#select-syntax-from-the-shape-of-the-ast)
6. [Choose between equivalent spellings](#choose-between-equivalent-spellings)
7. [Resolve choices that need an author](#resolve-choices-that-need-an-author)
8. [Understand the limits of checking](#understand-the-limits-of-checking)
9. [Use the generated C++ interface](#use-the-generated-c-interface)

## Print a JSON value

Take the JSON [AST](../../../Source/Json/Syntax/Ast.txt), [lexer](../../../Source/Json/Syntax/Lexer.txt) and [syntax](../../../Source/Json/Syntax/Syntax.txt). Add a `Printer` element alongside `Syntax` in [`Parser.xml`](../../../.github/KnowledgeBase/KB_VlppParser2_Design_GlrParserGen.md). Paths are relative to that configuration file.

```xml
<Lexer file="Lexer.txt"/>
<Syntax name="Parser">
    <File file="Syntax.txt"/>
</Syntax>
<Printer file="Printer.txt"/>
```

Put this one line in `Printer.txt`.

```text
@public @printer JValue;
```

Run `GlrParserGen.exe Parser.xml` and compile the generated `Json_Printer.cpp` alongside the other generated files. With `Json` as the parser name and AST class prefix, the following code writes `[1.00,true]`.

```cpp
#include "JsonParser.h"
#include "Json_Printer.h"

void Example(vl::stream::TextWriter& output)
{
    vl::glr::json::Parser parser;
    auto root = parser.ParseJRoot(L"[ 1.00, true ]");
    vl::glr::ParsingWriter writer(output);
    vl::glr::json::printer::PrinterVisitor printer;
    printer.WriteJValue(root, writer);
}
```

The generated visitor always takes a `vl::glr::ParsingWriter&`. Here `writer(output)` also updates the nodes and tokens to point into the new text. The number moves from index 2 to index 1. Use `writer(output, false)` to keep the input ranges. Both calls write identical text.

`JRoot` parses objects and arrays. `JValue` also admits a single number, string or literal. You can expose it for printing without adding `@parser`. The grammar supplies both brackets and the comma. `Number.content` retains the spelling `1.00`. The enum value `True` supplies `true`. The input spaces were discarded.

If you omit the printer definition, ParserGen generates the usual parser API alone.

### Unescape keys and strings after parsing

Now parse `{"\u006b":"A\nB","clear":"x"}`. The first key decodes to `k` and its value is a three-character string with a line break in the middle. The [JSON AST](../../../Source/Json/Syntax/Ast.txt) marks two fields with `@escaping`. The grammar still captures `STRING:name` and `STRING:content`. The generated parser saves the complete quoted tokens in the raw members.

| Node | Raw spelling from `ParseJRoot` | Decoded value as a C++ literal |
| --- | --- | --- |
| `JsonObjectField` | `nameRaw.value` is `"\u006b"` | `name.value` is `L"k"` |
| `JsonString` | `contentRaw.value` is `"A\nB"` | `content.value` is `L"A\nB"` |

The API maintainer supplies the conversion in C++. The built-in [`JsonParse` wrapper](../../../Source/Json/GlrJson.cpp) runs `JsonUnescapeVisitor` on the tree returned by `ParseJRoot`. Its two overrides below decode keys and string values in place at any nesting depth.

Add `#include "JsonAst_Traverse.h"` to the includes above. Place the following three snippets together in `namespace vl::glr::json::example`.

```cpp
class JsonUnescapeVisitor : public traverse_visitor::AstVisitor
{
protected:
    WString Unescape(const WString& token)
    {
        for (vint i = 1; i < token.Length() - 1; i++)
        {
            if (token[i] < 0x20) throw Exception(L"Unescaped control character in JSON string.");
        }
        stream::MemoryStream buffer;
        stream::StreamWriter writer(buffer);
        JsonUnescapeString(token.Sub(1, token.Length() - 2), writer);

        collections::Array<wchar_t> chars(static_cast<vint>(buffer.Size() / sizeof(wchar_t)));
        if (!chars.Count()) return {};
        buffer.SeekFromBegin(0);
        buffer.Read(&chars[0], static_cast<vint>(buffer.Size()));
        return WString::CopyFrom(&chars[0], chars.Count());
    }

    void Traverse(JsonObjectField* node) override
    {
        node->name = node->nameRaw;
        node->name.value = Unescape(node->nameRaw.value);
    }

    void Traverse(JsonString* node) override
    {
        node->content = node->contentRaw;
        node->content.value = Unescape(node->contentRaw.value);
    }
};
```

Copying the token first preserves the source range, token kind and input index. Strip the two quotes before calling [`JsonUnescapeString`](../../../Source/AstBase.cpp#L220-L257). Read the result by length so `"A\u0000B"` keeps all three characters, including the [embedded NUL](../../../Test/UnitTest/BuiltInTest_Json/TestAPI.cpp#L9-L26).

### Escape the edited values before printing

Traverse the same tree in place before printing. For each key or string, write the opening quote, the output of [`JsonEscapeString`](../../../Source/AstBase.cpp#L169-L199) and the closing quote into the raw member's `value`. The generated printer reads this complete `STRING` token verbatim and supplies the colon, commas and braces.

```cpp
class JsonEscapeVisitor : public traverse_visitor::AstVisitor
{
protected:
    WString Escape(const WString& text)
    {
        return stream::GenerateToStream([&](stream::StreamWriter& writer)
        {
            writer.WriteChar(L'"');
            JsonEscapeString(text, writer);
            writer.WriteChar(L'"');
        });
    }

    void Traverse(JsonObjectField* node) override
    {
        node->nameRaw.value = Escape(node->name.value);
    }

    void Traverse(JsonString* node) override
    {
        node->contentRaw.value = Escape(node->content.value);
    }
};
```

Run this visitor once per public print, even when the raw members already have values. They can still contain the spelling from before the edit. An empty decoded string must produce the two quotes in `""`. The new raw spellings remain on the nodes. Assigning only `value` leaves token positions for the writer to manage.

### Parse, edit and print

Give the public wrapper two overloads. The `ParsingWriter&` overload prepares the tree and passes the writer through unchanged. The `TextWriter&` overload chooses the traditional text-only behavior and delegates. This example uses the one-line printer with its default formatting.

```cpp
void PrintJson(Ptr<JsonNode> root, ParsingWriter& writer)
{
    JsonEscapeVisitor().InspectInto(root.Obj());
    printer::PrinterVisitor visitor;
    visitor.WriteJValue(root, writer);
}

void PrintJson(Ptr<JsonNode> root, stream::TextWriter& output)
{
    ParsingWriter writer(output, false);
    PrintJson(root, writer);
}

WString EditAndPrint()
{
    Parser parser;
    auto root = parser.ParseJRoot(LR"({"\u006b":"A\nB","clear":"x"})");
    JsonUnescapeVisitor().InspectInto(root.Obj());

    auto object = root.Cast<JsonObject>();
    auto first = object->fields[0];
    first->name.value += L"1";
    first->value.Cast<JsonString>()->content.value += L"\t\"C\"";
    object->fields[1]->value.Cast<JsonString>()->content.value = L"";
    return stream::GenerateToStream([&](stream::StreamWriter& output)
    {
        PrintJson(root, output);
    });
}
```

`EditAndPrint()` returns the following text.

```json
{"k1":"A\nB\t\"C\"","clear":""}
```

After printing, `nameRaw.value` holds `"k1"` and `name.value` remains `k1`. The text-only call preserves the input positions, as in the [JSON editing test](../../../Test/UnitTest/BuiltInTest_Json/TestParser.cpp). When using the [built-in JSON API](../../../Source/Json/GlrJson.h), call `JsonParse(input, parser)` in place of both `ParseJRoot` and the unescape pass.

To retain `"\u006b"` on the original tree, include `"JsonAst_Copy.h"` and print a copy inside the callback. The [copy visitor](../../../Source/Json/Generated/JsonAst_Copy.cpp) copies both tokens, so the copy also carries the edit to `name.value`.

```cpp
auto copy = copy_visitor::AstVisitor().CopyNode(root.Obj());
PrintJson(copy, output);
```

To [record output positions](#record-output-positions), replace `PrintJson(root, output);` inside the callback with these two lines. The key's `name.codeRange` and `nameRaw.codeRange` now both cover `"k1"` at indices 1 through 4.

```cpp
ParsingWriter writer(output);
PrintJson(root, writer);
```

## What the two languages add

**In a syntax file**, a hint can occur wherever a primitive syntax expression can occur, including inside a separator. It describes output at that position in the selected path.

| Form | Example | Effect |
| --- | --- | --- |
| `@@` and a token name or quoted spelling | `@@COMMA`, `@@" "(spaceAfterColon)` | Emit one token, optionally controlled by a flag. |
| `@@!` | `NAME:key @@! ":"` | Cancel lexical formatting in this gap. |
| `@indent_push` and `@indent_pop` | `@indent_push(multiline)` | Change indentation depth without emitting text. |
| `@indent` | `@indent`, `@indent(multiline)` | Start a line at the current depth. |

**In the printer file**, declare the entries, options and policies for one printer. Names refer to the same rules, AST classes, fields and tokens as the grammar. A rule name and an AST class name have different roles even when they happen to be identical.

| Form | Meaning |
| --- | --- |
| `@public @printer Rule, Other;` | Expose `WriteRule` and `WriteOther` with the default layout. |
| `@public @printer Rule { ... }` | Expose `WriteRule` and apply the layout on every call to `Rule`. |
| `@printer Rule, Other { ... }` | Run a common block on every call to either rule. |
| `@printer Rule { ... } condition { ... } else { ... }` | Run the common block first, then select at most one branch. With guards, both the common block and the final `else` are optional. |
| `enum`, `@format Name { ... }`, `var`, `@internal` | Declare option types, public settings and private state. |
| `@predicate Name;` | Request a boolean member on the printer visitor. |
| `@lexical { ... }` | Set defaults for gaps selected by surrounding tokens. |
| `@desugar Class.field(flag);` | Follow a replacement field before selecting syntax. The flag is optional. |
| `@format Class;` or `@format Class.field;` | Request a C++ override for a node or one repetition. |

Parsing uses a copy of the syntax with the hints erased. A separator containing only hints loses its introducing `;` as well. All ordinary [syntax validation](../../SyntaxValidation.md) still applies. A hint cannot make an empty clause or loop legal, consume input or win a priority competition. Printing retains the hints, the original clause boundaries and the source locations of the choices.

## Define the languages with ParserGen

This section gives the grammar of the notation itself. If you are writing a printer for your own language, skip to [the layout example](#use-each-construct). The following definitions use ordinary [lexer](../../../.github/KnowledgeBase/manual/vlppparser2/lexer.md), [AST](../../../.github/KnowledgeBase/manual/vlppparser2/ast.md) and [syntax](../../../.github/KnowledgeBase/manual/vlppparser2/syntax.md) files. They require no printer annotations to parse the printer language.

### Extend the syntax definition language

Add these fixed tokens to the [definition lexer](../../../Source/Lexer/LexerSymbol_CreateParserGenLexer.cpp). They belong to ParserGen itself. Keep the JSON lexer unchanged.

```LEXER
SUPPRESS:@@!
EMIT:@@
INDENT_PUSH:@indent_push
INDENT_POP:@indent_pop
INDENT:@indent
```

Add one subclass to the [syntax AST](../../../Source/Ast/AstSymbol_CreateParserGenRuleAst.cpp). The spelling token retains the distinction between `ID` and `STRING`.

```AST
enum HintKind { Emit, Suppress, Push, Pop, BreakLine, }
class PrinterHint : Syntax
{
    var kind : HintKind;
    var spelling : token;
    var flag : token;
}
```

Add `::= !Hint` to the existing [`Syntax0` rule](../../../Source/Syntax/SyntaxSymbol_CreateParserGenRuleSyntax.cpp). Its sequence, alternative, optional and loop rules then accept hints without any other change.

```SYNTAX
Hint
    ::= "@@" (ID:spelling | STRING:spelling) +["(" ID:flag ")"] as PrinterHint {kind = Emit}
    ::= "@@!" as PrinterHint {kind = Suppress}
    ::= "@indent_push" +["(" ID:flag ")"] as PrinterHint {kind = Push}
    ::= "@indent_pop"  +["(" ID:flag ")"] as PrinterHint {kind = Pop}
    ::= "@indent"      +["(" ID:flag ")"] as PrinterHint {kind = BreakLine}
    ;
```

The preferred optional `+[]` matters. In `@indent (multiline)` the parenthesized identifier is the flag, even with a space before it. To follow a bare hint with the rule `Item`, write `@indent Item`. A group such as `(Item:a | Other:b)` cannot be a flag. The single token `@@!` also prevents the `!` before a group from being read as the start of a switch push.

### Lexer for Printer.txt

Use a separate lexer. In a guard, `!(a || b)` starts with negation and an opening parenthesis. The syntax language gives `!(` a different meaning. Fixed words precede `ID` so that `else` cannot become the name of another guard.

```LEXER
ATT_FORMAT:@format
ATT_INTERNAL:@internal
ATT_PREDICATE:@predicate
ATT_PUBLIC:@public
ATT_PRINTER:@printer
ATT_LEXICAL:@lexical
ATT_DESUGAR:@desugar
SUPPRESS:@@!
EMIT:@@
KW_ENUM:enum
KW_VAR:var
KW_IF:if
KW_ELSE:else
KW_NEWLINE:newline
KW_INDENT:indent
KW_INFIX:infix
KW_WRAP:wrap
KW_USE:use
KW_FOR:for
KW_PREFER:prefer
OPEN_ROUND:/(
CLOSE_ROUND:/)
OPEN_CURLY:/{
CLOSE_CURLY:/}
COMMA:,
COLON::
SEMICOLON:;
DOT:.
EQUAL:==
ASSIGN:=
NOT:!
AND:&&
OR:/|/|
BAR:/|
ID:[a-zA-Z_][a-zA-Z0-9_]*
STRING:("[^"]*")+
discard SPACE:/s+
discard COMMENT:////[^/r/n]*
```

The string token uses the definition language's doubled quote convention. For example, `"a""b"` denotes `a"b`. Decode `\r`, `\n`, `\t` and `\\` in printer string **values** such as `newline "\r\n";`. Quoted token spellings in patterns, actions and `prefer` use the same literal decoding as the syntax file. Token names in this lexer describe the printer language. A name such as `COMMA` written in `@@COMMA` is looked up in the target lexer.

### AST for Printer.txt

Use one AST file. Wrap each name in a list in a `Name` node because ParserGen arrays contain nodes. Scalar names and spellings can use `token` directly. `Layout.visibility` records the optional `@public` modifier. A single list in `Block` preserves the order of assignments and directives.

```AST
class PrinterFile { var declarations : Decl[]; }
class Decl {}
class Name { var value : token; }

class EnumDecl : Decl { var name : token; var items : Name[]; }
class Options : Decl { var name : token; var fields : Field[]; }
class Field
{
    var hidden : token;
    var name : token;
    var typeName : token;
    var initial : token;
}
class Predicate : Decl { var name : token; }
class Override : Decl { var owner : token; var field : token; }
class Desugar : Decl { var owner : token; var field : token; var flag : token; }

class Layout : Decl
{
    var visibility : token;
    var rules : Name[];
    var common : Block;
    var branches : Branch[];
    var fallback : Block;
}
class Branch { var test : Condition; var body : Block; }
class Block { var items : BlockItem[]; }

class Condition {}
class Test : Condition { var name : token; }
class Compare : Condition { var name : token; var item : token; }
class Negate : Condition { var operand : Condition; }
class Both : Condition { var first : Condition; var second : Condition; }
class Either : Condition { var first : Condition; var second : Condition; }

class BlockItem {}
class Assignment : BlockItem { var name : token; var value : token; }
class Newline : BlockItem { var text : token; }
class Indent : BlockItem { var unit : token; var flag : token; }
class Infix : BlockItem { var owner : token; var spelling : token; }
class Wrap : BlockItem { var owner : token; var test : token; }
class FieldRef { var owner : token; var field : token; }
class Use : BlockItem { var source : FieldRef; var target : FieldRef; }
class Prefer : BlockItem { var owner : token; var literal : token; }

class Lexical : Decl { var rules : Gap[]; }
class Gap { var left : Pattern[]; var action : Action; var right : Pattern[]; }
class Pattern { var choices : Word[]; }
class Word { var spelling : token; }
class Action { var spelling : token; }
```

### Syntax for Printer.txt

Use the following rules together in one syntax file. The partial rule `Head` fills the rule list on `Layout`. A brace immediately after the names opens the common block. A guard starts with an identifier, `!` or `(`.

```SYNTAX
@parser File
    ::= Declaration:declarations {Declaration:declarations} as PrinterFile
    ;

NameItem ::= ID:value as Name ;

FieldItem
    ::= [ATT_INTERNAL:hidden] "var" ID:name ":" ID:typeName "="
        (ID:initial | STRING:initial) ";" as Field
    ;

Head
    ::= "@printer" NameItem:rules {"," NameItem:rules} as partial Layout
    ;

Declaration
    ::= "enum" ID:name "{" NameItem:items {"," NameItem:items} [","] "}" as EnumDecl
    ::= "@format" ID:name "{" {FieldItem:fields} "}" as Options
    ::= "@format" ID:owner ["." ID:field] ";" as Override
    ::= "@predicate" ID:name ";" as Predicate
    ::= "@desugar" ID:owner "." ID:field ["(" ID:flag ")"] ";" as Desugar
    ::= "@lexical" "{" {GapRule:rules} "}" as Lexical
    ::= ATT_PUBLIC:visibility Head ";" as Layout
    ::= [ATT_PUBLIC:visibility] Head Body:common as Layout
    ::= [ATT_PUBLIC:visibility] Head [Body:common]
        Case:branches {Case:branches} ["else" Body:fallback] as Layout
    ;

Case ::= Guard:test Body:body as Branch ;
Body ::= "{" {Item:items} "}" as Block ;

Atom
    ::= ID:name as Test
    ::= ID:name "==" ID:item as Compare
    ::= "!" Atom:operand as Negate
    ::= "(" !Guard ")"
    ;

Conjunction
    ::= !Atom
    ::= Conjunction:first "&&" Atom:second as Both
    ;

Guard
    ::= !Conjunction
    ::= Guard:first "||" Conjunction:second as Either
    ;

Member ::= ID:owner "." ID:field as FieldRef ;

Item
    ::= ID:name "=" (ID:value | STRING:value) ";" as Assignment
    ::= "newline" STRING:text ";" as Newline
    ::= "indent" (ID:unit | STRING:unit) ["if" ID:flag] ";" as Indent
    ::= "infix" ID:owner "@@" (ID:spelling | STRING:spelling) ";" as Infix
    ::= "wrap" ID:owner ["if" ID:test] ";" as Wrap
    ::= "use" Member:source "for" Member:target ";" as Use
    ::= "prefer" ID:owner STRING:literal ";" as Prefer
    ;

MatchWord ::= (ID:spelling | STRING:spelling) as Word ;

Context
    ::= MatchWord:choices as Pattern
    ::= "(" MatchWord:choices {"|" MatchWord:choices} ")" as Pattern
    ;

Insert
    ::= "@@" (ID:spelling | STRING:spelling) as Action
    ::= "@@!" as Action
    ;

GapRule
    ::= {Context:left} Insert:action {Context:right} ";" as Gap
    ;
```

All three printer clauses build a `Layout`. The first exports a rule without adding any local settings. The second accepts a common block alone. The third requires at least one guard before `else`, so `@printer JArray {} else {}` is a syntax error. Empty blocks are legal. An empty matching branch still stops the search.

For `"return" @@! ";";`, `left` contains one word, `action.spelling` is absent and `right` contains one word. For `"," @@" ";` the right list is empty. A lexical action never takes a flag. Parentheses after it describe right context.

The grammar recognizes the structure. Binding checks names, types, reachability and the [semantic restrictions below](#use-each-construct). For example, `@@!;` parses as a gap rule but has no context and is rejected. A grammar for `Printer.txt` cannot decide by itself whether `JValue` exists in the target parser.

## Use each construct

[Entries](#export-entries-and-select-a-layout) · [Common blocks](#run-the-common-block-before-testing-guards) · [Options and guards](#declare-options-guards-and-predicates) · [Indentation](#place-line-breaks-and-indentation) · [Tokens](#emit-tokens-and-separators) · [Lexical defaults](#set-lexical-defaults-and-override-one-gap) · [Operators](#space-operators-and-request-parentheses) · [Field redirection](#redirect-a-field-and-prefer-a-spelling) · [Desugaring](#follow-an-expansion-before-choosing-a-rule) · [Overrides](#delegate-output-to-c)

### Export entries and select a layout

Replace the one-line JSON printer with this `Printer.txt`. It breaks nonempty arrays across lines on request. The rules for object fields stay unchanged.

```text
@format JsonFormatting
{
    var expandArrays : bool = false;
    var indentation : string = "  ";
    var spaceAfterComma : bool = true;

    @internal var multiline : bool = false;
    @internal var commaSpace : bool = false;
}

@predicate IsEmpty;

@public @printer JValue;

@printer JArray
{
    newline "\r\n";
    indent indentation if multiline;
    multiline = expandArrays;
    commaSpace = spaceAfterComma;
}
multiline && IsEmpty
{
    multiline = false;
}
multiline
{
    commaSpace = false;
}
```

`@public @printer JValue;` generates `WriteJValue` and the code for its reachable rules. A printing entry must produce a node. A partial rule only writes to its caller. `@printer JArray` configures every call to `JArray`, including nested arrays, without exporting `WriteJArray`. Add `@public` before that declaration to expose `WriteJArray` too. The modifier applies to every rule in a comma-separated list and leaves the layout unchanged.

The first block runs on every array. **Guards see the values just assigned by this block.** When `expandArrays` is false, both guards fail without calling `IsEmpty`. When it is true, an empty array takes the first branch and stays on one line. A nonempty array takes the second branch and drops the space after each comma because a line break follows.

Change only `JArray` in `Syntax.txt`.

```text
JArray
    ::= "[" @indent_push
            {@indent JValue:items ; "," @@" "(commaSpace)}
        @indent_pop @indent "]" as Array
    ;
```

The [C++ implementation of `IsEmpty`](#implement-a-predicate) checks `items.Count()`. With the defaults, `[1,[],[2,3]]` becomes `[1, [], [2, 3]]`. Set `expandArrays` to `true` for this output.

```json
[
  1,
  [],
  [
    2,
    3
  ]
]
```

The empty child temporarily sets `multiline` to false. Its caller recovers `multiline = true` before printing the next comma and line break. The [full JSON example](Examples.md#choosing-a-layout) shares a common block and a guard between `JObject` and `JArray`.

### Run the common block before testing guards

A layout can have a common block alone, guarded blocks alone or both. End every assignment and directive with `;`. A block can mix assignments with `newline`, `indent`, `infix` and `wrap`. Keep [`use` and `prefer`](#redirect-a-field-and-prefer-a-spelling) in the common block so the compiler can determine the field mapping and spelling preferences for that rule without evaluating guards.

1. Inherit the caller's formatting. At the root, start with the caller's options and the declared defaults of the internal fields.
2. Execute the common block in source order if present.
3. Test the guards in order. Run only the first matching block, or the final `else` if none match. Without a match or an `else`, keep the settings from step 2.
4. Print with the resulting settings. Children inherit them. Restore the caller's settings on return.

For example, replace both printer declarations above with the following to let the calling rule `JValue` decide whether a nonempty array spans lines.

```text
@public @printer JValue
{
    multiline = expandArrays;
}

@printer JArray
{
    indent indentation if multiline;
}
multiline && !IsEmpty
{
    commaSpace = false;
}
else
{
    multiline = false;
    commaSpace = spaceAfterComma;
}
```

Leaving `multiline` untouched in the `JArray` common block preserves the parent's decision. Assigning `multiline = false;` there would make the subsequent guard always fail. That is legal and needs no special diagnostic.

### Declare options, guards and predicates

- `enum` defines the possible values of a setting. `@format Name { ... }` defines the formatter. Each `var` has a type and a default. Use `bool`, `string` or a declared enum. Public fields are read-only during printing.
- Only `@internal var` fields can be assigned in a block. Assign a literal or copy a compatible field. A branch can override a value set in the common block. The public `spaceAfterComma` stays fixed while `commaSpace` can change at every array.
- A guard tests a boolean field, a declared predicate or an enum comparison such as [`multilineOption == Auto`](Examples.md#choosing-a-layout). Group with parentheses. Negation binds more tightly than `&&`, which binds more tightly than `||`. Both binary operators short-circuit from left to right.
- `@predicate Name;` asks the application to inspect the current node. Use the name without arguments. Keep the test deterministic and free of output or side effects. The compiler resolves the member's node type from all uses and rejects unknown or conflicting names.

### Place line breaks and indentation

`newline` sets the line ending. `indent` supplies one unit as a string literal or a string field. The defaults are CRLF and four spaces. The optional `if` names the default boolean flag for all three hints. The hint reads the flag when it runs, so `indent indentation if multiline;` can precede the assignment to `multiline`. Without `if` the hints run unconditionally. A flag on an individual hint replaces the default. The line ending and each nonempty unit used for indentation must be valid discarded whitespace in the target language.

| Hint | Change in depth | Characters written |
| --- | --- | --- |
| `@indent_push` | Save the current unit as a new level | None |
| `@indent_pop` | Remove the last saved unit | None |
| `@indent` | None | Current line ending, caller's base indentation, then the saved units from outermost to innermost |

In `JArray` the comma belongs to the separator. The next item's `@indent` runs after that comma. `@indent_pop @indent` puts the closing bracket at the previous depth. An independent `@indent` works at depth zero. Several consecutive pops followed by a single `@indent` produce just one line break.

Pair pushes and pops within each clause, alternative arm, optional body, loop body and separator. Each pair must have the same condition after defaults are expanded. The push evaluates it once for both ends. A pair may enclose a whole loop. `{@indent_push JValue:items ; ","} @indent_pop` fails because the two ends can run different numbers of times.

### Emit tokens and separators

`@@NAME` requires a lexer token with a fixed nonempty spelling. `@@"text"` requires the text to lex as one complete nonempty token. For `discard SPACE:/s+` use `@@" "` because the name alone gives no width. Both forms accept an optional boolean field in parentheses. Omitting the condition always emits the token.

A visible token must still produce a legal spelling of the target. For example, Workflow accepts `"(" !_Type ")"`. Write `@@"(" _Type:returnType @@")"` to always group a return type, or `@@"("(flag) _Type:returnType @@")"(flag)` to request that style conditionally. A false flag cannot remove grouping required by the grammar.

A separator runs once **between** items. For zero or one item it never runs.

| Annotated repetition | Parser sees | Two items print as |
| --- | --- | --- |
| `{E:items ; "," @@" "}` | `{E:items ; ","}` | `a, b` |
| `{E:items ";" ; @@" "}` | `{E:items ";"}` | `a; b;` |
| `{E:items ";" ; @@!}` | `{E:items ";"}` | `a;b;` |

The second row is the body of the [Workflow constructor](Workflow.md#constructor-separators) that prints `{a; b;}`. Moving the space into the repeated body would leave a trailing space.

### Set lexical defaults and override one gap

```text
@lexical
{
    ("return" | "raise") @@! ";";
    ("return" | "raise") @@" ";
    "," @@" ";
    ":" @@" ";
    @@" " ":";
    @@" " "not" "in";
}
```

For each gap between visible tokens, match the left pattern against the preceding suffix and the right pattern against the following prefix. A name matches a token kind. A quoted spelling matches one whole token. A parenthesized choice matches one token. Either side can be empty, with at least one context token overall. Patterns can cross rule boundaries.

**The first matching rule wins.** Here `return;` stays tight and `return (a + b);` gets a space. `@@!` wins by ending the search without inserting anything. Insertions do not trigger another pass. There is no gap before the first token or after the last one.

Local operations take precedence at the gap where they execute.

| In the selected syntax | What happens to the lexical default |
| --- | --- |
| `NAME:category @@! ":" @@! NAME:name` | Both defaults around the colon are suppressed. This prints `meta:id`. |
| `":" @@" "(spaceAfterColon)` | The hint owns the gap even when the flag is false. Other explicit output is retained. |
| `"new" @@"(" _Type:type @@")"` | Each visible insertion creates new gaps. A rule can still space `new (`. A disabled visible hint leaves the original gap available. |
| An enabled line break, `infix` spacing or explicit C++ layout | The explicit layout owns that gap. |
| A push, pop, disabled line break or skipped syntax | The gap remains available. |

The final lexer check also runs after `@@!`. For example, joining `var` and `x` would create one identifier. The printer keeps the still-undecided suffix until the lexer can settle its boundaries, including at EOF. In Workflow, `1`, `.` and `2` together can become a float even when each adjacent pair looks safe. The printer tries a legal discarded separator and checks the affected suffix again. If no separator preserves the tokens, printing fails. This check cannot repair a syntactically ambiguous sequence of otherwise correct tokens.

### Space operators and request parentheses

```text
@public @printer QueryRoot
{
    infix SetQuery @@" ";
    wrap SetQuery;
}
```

`infix` applies the action on both sides of a fixed operator between two child operands of the named class. It leaves a wildcard or an indexing clause with a closing bracket alone. `wrap` requests a legal grouping for that class. Use `wrap BinaryExpression if NeedParentheses;` to ask a predicate, or supply a boolean option. Without `if` the request is unconditional.

For the [InstanceQuery grammar](Examples.md#instancequery), these lines print `(/A + (/B * /C))`. Removing `wrap` gives `/A + /B * /C`. A different tree still requires `(/A + /B) * /C`.

### Redirect a field and prefer a spelling

```text
@public @printer XDocument, XInstruction, XSubNode;

@printer XElement
{
    use Element.name for Element.closingName;
    prefer Element "/>";
}
```

`use Source.field for Target.field;` reads the source wherever the target is requested on that node. The target's stored value no longer participates in branch selection. Use compatible token fields or fields of the same enum type. This is an explicit normalization. Renaming `p` to `section` now prints `<section>x</section>` even if `closingName` still contains `p`.

`prefer` selects the arm containing the given literal when it uniquely identifies an alternative in a remaining choice for that class. Here both `<p/>` and `<p></p>` can represent an empty element after redirection. Prefer the first. With a child, only the second form can consume the child. A preference cannot discard it.

### Follow an expansion before choosing a rule

```text
@desugar VirtualCfeExpression.expandedExpression(printExpandedExpression);
@desugar VirtualCseExpression.expandedExpression(printExpandedExpression);
@desugar VirtualCseStatement.expandedStatement;
@desugar VirtualCfeDeclaration.expandedDeclarations(printExpandedDeclarations);
@desugar VirtualCseDeclaration.expandedDeclarations(printExpandedDeclarations);
```

`@desugar` applies to the class and its subclasses. The application supplies the fields. The visitor follows them recursively in the inherited formatting scope before running the rule's common block, testing guards, choosing a clause or calling an override. Omit the boolean flag for unconditional expansion. A disabled declaration, null pointer or empty array leaves the original node in place.

- **Pointer.** Keep the requested rule and surrounding context. In `a & $"hi $(name)"`, the format string fits directly. If the analyzer expands it to `"hi " & name`, the right operand requires `a & ("hi " & name)`. A function body can similarly switch from the coroutine-provider arm to the block arm. A caller explicitly requiring `_CoProvider` alone cannot accept a block.
- **Array.** Splice the replacement into the parent's array at the original index. If `M` in `[A,M]` expands to `[B,C]`, match `[A,B,C]` against the whole rule. In `{_Declaration:declarations} [_StateMachine:declarations]` all three can now go to the repetition. The optional suffix disappears. The parent supplies separators, indentation and item order.

The compiler checks every possible destination of the **owner** of an array expansion, including derived instances, printer roots and chained replacements. Every destination must be an array accepting the replacement element type. A scalar `Header.member : Declaration` can hold an expandable property and would cause `InvalidDesugarContainer`. The optional state machine above writes to an array and is legal. To print a declaration on its own, use the [single-item list adapter](Workflow.md#printing-declaration-lists).

No expansion mutates the input tree. A cycle on the active path is invalid. A shared sibling is a new occurrence. If an enabled replacement does not fit, the printer tries the other legal parent plans. It cannot silently use the original node. The [container diagnostic](Diagnostics.md#checking-array-replacements) and [selection examples](Algorithm.md#selecting-after-desugaring) cover both cases.

### Delegate output to C++

```text
@format Module;
@format NamespaceDeclaration.declarations;
```

The semicolon distinguishes a formatting override from the options type declared with braces. The first declaration delegates the complete node, including derived instances. The second delegates the repetition identified by that field. Its caller still emits the surrounding syntax. If several repetitions share a field and the decision spans them, delegate the containing node. Both forms generate [typed virtual members](#implement-a-format-override). They apply only to nodes that survive desugaring.

## Select syntax from the shape of the AST

Work from the selected entry. A successful print must parse under that entry to the requested tree after lexing, parser priorities, AST assembly and public decoding. Compare concrete classes, enum and token values, absent fields, children and ordered lists. Ignore object identity, input positions and discarded layout. Apply declared `use` and `@desugar` transformations to the target first. Compiler caches have no grammar spelling of their own.

### Read a production backwards

Consider three clauses from the [JSON grammar](../../../Source/Json/Syntax/Syntax.txt).

```text
JLiteral
    ::= NUMBER:content as Number
    ::= "true" as Literal {value = True}
    ::= "false" as Literal {value = False}
    ;
```

For a `Number`, read the stored token. For a `Literal`, inspect `value`. The two literal clauses have the same class, but cannot match the same enum value. No spelling preference is necessary.

| Forward operation | Test or action when printing |
| --- | --- |
| `as C` | Match the concrete class. Include enum assignments, even those supplied by a partial rule. |
| `as partial C` and `!R` | Combine all writes to this object in assembler order. Reuse retains surrounding tokens and captures. `?=` fills only an unset enum. |
| `"true"` or a conditional literal such as `'a'` | Recover the known spelling without a field. |
| `NAME:f` | Read a spelling admissible in that position. For `@escaping` read the prepared raw member. |
| `R:f` | Match the child under `R` at this call site. The same child type can have different legal spellings under another rule. |
| `[S]` or alternatives | Test complete paths. A skipped path must explain every remaining field, including defaults. |
| `{A ; B}` | Consume each list in order. Match separators and later captures against the same cursors. Require every list to be exhausted. |

For example, `["=" Expr:value]` is determined by the presence of `value` if no other path writes it. In `{XInstruction:prologs | XComment:prologs}` the next child's class selects the arm. In [InstanceQuery](Algorithm.md#accumulate-the-whole-objects-writes), three nested rules collectively explain the tokens and options of one `PrimaryQuery`. Applying the tests to the innermost rule alone would lose `//@slot:` from `//@slot:Button.ok`.

A list split is automatic when **only one** partition satisfies all captures. A repeatable output path that advances no field or cursor, such as `{","}`, cannot obtain a count from the AST. The compiler reports it instead of generating a nonterminating loop.

### Keep the caller's rule and the tokens that can follow

A local fit is necessary but insufficient. Workflow has a membership expression whose collection accepts a full expression. The parser rejects `a in b and c` because the final operator could belong to the collection or to the caller.

| Requested tree | Safe output |
| --- | --- |
| `And(In(a,b),c)` | `(a in b) and c` |
| `In(a,And(b,c))` | `a in (b and c)` |

Enclosing the entire ambiguous string in parentheses preserves the ambiguity. The compiler keeps the information needed by the caller when choosing child plans. The [infix analysis](Algorithm.md#a-finite-algorithm-for-the-infix-fragment) distinguishes a shielded operand, an ordinary operator chain and a chain that ends in an exposed membership test.

A priority can also force **one wrong tree**. In the [preferred optional grammar](../../../Test/Source/IfElsePriority/Syntax/Syntax.txt), `+["else" Stat:elseBranch]` lets the inner `if` take the `else` in `if cond then if cond then do; else do;`. To attach it to the outer `if`, the inner statement must leave the suffix available. A grouping rule that returns the original statement can protect it. Braces that construct a `BlockStat` change a target that had no block.

## Choose between equivalent spellings

First keep only legal plans for the same effective AST, formatting and context. Include visible tokens introduced by hints and lexical rules. Merge alternatives with identical output operations, child requests, layout and range markers. Several grammar paths can then share one emitter. Apply `prefer` only to surviving alternatives. Distinct choices of punctuation or field mapping still need a policy.

### Minimize transparent grouping

A clause such as `"(" !Expr ")"` returns the same object with no new fields or assignments. This is the evidence that the printer can use it for grouping. A clause that creates a parenthesis node, or modifies the reused object, does not have that property.

For a fixed body and field mapping, satisfy required grouping, `wrap` and explicit output first. One legal pair around the same occurrence can meet more than one requirement. The compiler then ranks the remaining plans in this order.

1. Minimize the total number of additional transparent pairs.
2. Minimize the sum of the sizes of the subtrees enclosed by those pairs, counting AST occurrences including each grouped root.
3. At the first differing occurrence in preorder, leave it bare if possible.

| Tree with optional styling off | Output | Reason |
| --- | --- | --- |
| `Mul(Add(a,b),c)` | `(a + b) * c` | The sum needs protection in this operand. Extra pairs around `a` or `b` do nothing. |
| `Sub(Sub(a,b),c)` | `a - b - c` | The left rule admits another subtraction. |
| `Sub(a,Sub(b,c))` | `a - (b - c)` | The right rule requires grouping. |
| `Add(Add(a,In(b,c)),d)` | `a + (b in c) + d` | This pair encloses three occurrences. `(a + b in c) + d` encloses five. |

The cost never decides whether a colon, a semicolon or a missing token should be printed. Even an identity group can interact with its caller. Workflow's `{a (b)}` can be two arguments or a single call. `{a; b;}` keeps the boundary clear. [The grouping analysis](Algorithm.md#choosing-the-fewest-grouping-pairs) compares complete plans.

### Preserve a parser ambiguity when it belongs to the AST

In [GenericAmbiguity](../../../Test/Source/GenericAmbiguity/Syntax/Syntax.txt), the lexer reads two plus tokens. A postfix `+` can occur twice and `++` can also denote increment. The parser can return an [ambiguity node](Algorithm.md#printing-a-preserved-ambiguity).

| Target | Result |
| --- | --- |
| `ExprToResolve([Increment(a), Add(Add(a))])` | Print `a++` once. Reparsing must recover exactly this candidate list. |
| `Add(Add(a))` | Print `(a+)+` to keep only this interpretation. |
| `Increment(a)` alone | Every spelling with adjacent postfix plus tokens also allows two additions. There is no exact spelling. |

The printer must find one common token sequence for a preserved ambiguity. It cannot print each candidate separately or select the first. If your application has already resolved the ambiguity and accepts a weaker guarantee, verify that policy with your resolver. A derivation eliminated by parser priority is never a returned candidate.

## Resolve choices that need an author

Re-run ParserGen after adding an entry. It checks reachable decisions after switch specialization. A choice shared by several callers is reported at its original source location with the relevant callers. A report can include a small AST, the condition under which the alternatives compete and both possible outputs. Fix the indicated decision, then generate again.

### Remove an accidental choice in the grammar

```text
Syntax/Decls.txt(96,9) PrinterChoiceRequired
    [":" {_Type : baseTypes ; ","}]
    ^

Condition  ClassDeclaration.baseTypes.Count() == 0
Skip       class C {}
Take       class C : {}
```

The [optional colon](Diagnostics.md#an-optional-with-no-evidence) can be present even when the repetition is empty. If a bare colon should be illegal, require a first element.

```text
[":" _Type:baseTypes {"," _Type:baseTypes}]
```

Now zero elements select the skip path. Changing the parser language is a deliberate choice. To retain both input spellings and always omit an empty colon, implement `@format ClassDeclaration;`.

### Use a literal preference when it identifies the choice

Workflow's `{a b}` and `{a; b;}` store the same two arguments. Add `prefer ConstructorExpression ";";` to the entry block. Likewise, if `use` removes the distinction between two empty XML forms, add `prefer Element "/>";`. Clause order and the length of the output have no authority here.

### Supply a policy or retain more data

| Lost information | Why a literal preference fails | Remedy |
| --- | --- | --- |
| Relative order of `inputs` and `states` in a Workflow state machine | Both orders contain the same tokens. Each list preserves only its own order. | Use `@format StateMachineDeclaration;` to print inputs first, or store a single ordered sequence. |
| Split point in `"(" {Item:items ; ","} ";" {Item:items ; ","} ")"` | For `[a]` both `(;a)` and `(a;)` contain `;`. | Store the split or implement a whole-node override. |
| Uncaptured `NAME` in `"let" NAME "=" Expr:value` | The identifier could have any spelling. | Capture `NAME:name` or provide the name from application data. |

An override can establish a canonical output. Recovering the original order or spelling requires storing that information somewhere. A predicate by itself only returns a boolean.

## Understand the limits of checking

The compiler distinguishes a proven tie, a proven impossibility and an analysis it cannot complete. Each blocks generation of the affected automatic printer. The [diagnostic reference](Diagnostics.md#when-to-ask-for-a-choice) gives complete reports.

| Diagnostic | What the compiler has established | What to do |
| --- | --- | --- |
| `PrinterChoiceRequired` | One reachable input still has two distinct equally eligible plans. | Resolve the reported source choice with a preference, grammar edit or override. |
| `PrinterNoRepresentation` | Every spelling for a required target fails. A lone `Increment(a)` above is an example if the entry promises it. | Change the accepted syntax, stored tree or required contract. A custom writer cannot make a losing parse win. |
| `PrinterAnalysisIncomplete` | A reachable automatic decision depends on a test the compiler cannot prove. | Isolate that construct, delimit it explicitly or take responsibility for it with an override. |

### Where static analysis stops

Consider a recursive family with two possible trailing preferred optionals. One takes `"else" Block` and the other takes `"else" Stat`. The first token is identical. If the following statement is `do;`, the inner block-only alternative can fail after consuming `else`. A test based only on the first token cannot prove which site wins. When the compiler cannot establish the relationship between the suffix languages, it reports `PrinterAnalysisIncomplete`. A bounded search finding no counterexample is insufficient.

The same limit applies to arbitrary GLR continuations and unbounded relationships between lists. A check for a fixed set of infix operators does not automatically cover postfix calls. For example, `(a in b)(c)` and `a in (b(c))` need different protection. The compiler must prove the boundary, accept an explicit disambiguating form, or report the unresolved dependency. It never guesses a winner from rule order.

### What can escape a generation-time check

Suppose a C++ override prints two Workflow constructor arguments as `{a (b)}`. Every token is valid, but the parser can also read `a (b)` as one call. ParserGen can reject that spelling in a generated plan. It cannot see the same mistake inside the override. Test the override with this input and check that `{a; b;}` returns two arguments.

- The compiler cannot inspect a C++ predicate, override, encoder or resolver. It can generate both safe outcomes of a predicate. If safety depends on proving what the predicate returns, it cannot assume that result. An override owns its declared scope. Generated children and exposed default implementations still undergo validation.
- A program can construct a missing operand, an invalid enum, a cyclic expansion or an edited ambiguity node with incompatible candidates. These can fall outside the entry's promised input domain. Printing fails on invalid input even when the grammar passed validation.
- Actual spellings can interact at runtime. Boundary checks use the final tokens. They cannot verify the meaning of arbitrary C++ output or restore a forgotten source choice.

Test custom code by printing a complete example, parsing it under the same entry and comparing the effective tree after decoding. Also compare text when layout matters. Exercise both outcomes of each predicate, empty and singleton lists, nested overrides and the boundary between a custom child and its next sibling. There is no runtime search that repeatedly calls the parser to try different outputs.

## Use the generated C++ interface

### Include the visitor and choose an entry

For `<Parser name="Json">`, compile `Json_Printer.cpp` and include `Json_Printer.h`. The files use the parser-wide name. Every parser generates the same class name, `printer::PrinterVisitor`, inside its configured C++ namespace.

| Parser | Generated visitor |
| --- | --- |
| JSON | `vl::glr::json::printer::PrinterVisitor` |
| XML | `vl::glr::xml::printer::PrinterVisitor` |
| Workflow | `vl::workflow::printer::PrinterVisitor` |

The generated formatter has the name from `@format Name { ... }`. Without an options declaration it is an empty `<prefix>Formatting` type. The prefix is the entry AST group's `ClassPrefix`, or the parser name if there is no single nonempty prefix. Public fields keep their names and defaults. `string` maps to `vl::WString` and a DSL enum becomes a scoped C++ enum. Internal fields stay in the visitor.

Here is the relevant public surface for [the array example](#export-entries-and-select-a-layout), inside `vl::glr::json::printer`. The declaration omits implementation details.

```cpp
struct JsonFormatting
{
    bool expandArrays = false;
    vl::WString indentation = L"  ";
    bool spaceAfterComma = true;
};

class PrinterVisitor
{
public:
    void WriteJValue(vl::Ptr<JsonNode> node, vl::glr::ParsingWriter& writer,
        const JsonFormatting& formatter = {}, const vl::WString& baseIndentation = {});

protected:
    virtual bool IsEmpty(const JsonFormatting& formatter, vl::Ptr<JsonArray> node) = 0;
    void PrintJValue(vl::Ptr<JsonNode> node);
};
```

For every exported rule `R`, `WriteR` takes the inferred node type and a caller-owned `vl::glr::ParsingWriter&`. Rule names retain leading underscores, so `_Module` generates `Write_Module`. The last two arguments control layout. The writer owns the output position, code index, recorder and range policy. For disjoint entry results with a common base, `Write` also dispatches on that base with the same writer argument. For example, the three XML entries cover `XmlNode`. If two entries admit the same concrete class, call the desired rule explicitly.

The visitor selects the plan before calling overrides that write text. Child calls, default bodies and overrides continue with the same writer, depth, formatting scope, pending tokens and range markers. The entry flushes pending output before returning. Reusing the writer for another entry continues from its current position. The printer uses the core AST interfaces and works with optional AST utilities disabled. The AST's `Accept` and `Visit` signatures stay unchanged.

### Implement a predicate

With no predicates or overrides, instantiate the generated visitor directly as in the [first example](#print-a-json-value). For the array layout, derive a class and implement the one pure virtual member. The following code uses the same namespace as the generated visitor.

```cpp
class ArrayPrinter : public PrinterVisitor
{
protected:
    bool IsEmpty(const JsonFormatting&, vl::Ptr<JsonArray> node) override
    {
        return node->items.Count() == 0;
    }
};

void PrintArrays(vl::glr::ParsingWriter& writer)
{
    auto root = vl::glr::json::Parser().ParseJRoot(L"[1,[],[2,3]]");
    JsonFormatting formatter;
    formatter.expandArrays = true;
    ArrayPrinter printer;
    printer.WriteJValue(root, writer, formatter);
}
```

The predicate receives the most specific common AST base of its uses. Here `JArray` alone gives `JsonArray`. If `JObject` also uses `IsEmpty`, change the parameter to `vl::Ptr<JsonNode>` and handle both container classes. A missing override leaves the subclass abstract.

### Implement a format override

Add this line to the array printer definition and regenerate.

```text
@format Array.items;
```

`Format` followed by the class name and capitalized field name gives `FormatArrayItems`. It receives the owning array. With this addition `ArrayPrinter` still supplies `IsEmpty` but is now abstract. Instantiate the following subclass to put two values on each line.

```cpp
class PairPrinter : public ArrayPrinter
{
protected:
    void FormatArrayItems(const JsonFormatting& formatter, vl::Ptr<JsonArray> node) override
    {
        if (!formatter.expandArrays || node->items.Count() == 0)
        {
            FormatArrayItemsDefault(node);
            return;
        }

        for (vl::vint i = 0; i < node->items.Count(); i++)
        {
            if (i > 0) Literal(L",");
            if (i % 2 == 0) Indent();
            else if (formatter.spaceAfterComma) Space();
            PrintJValue(node->items[i]);
        }
    }
};
```

Use `PairPrinter` in place of `ArrayPrinter` in `PrintArrays` after regenerating. For `[1,2,3]` in expanded mode the output is

```json
[
  1, 2,
  3
]
```

The grammar still owns the brackets, push, pop and final line break. The override owns the repetition and its separators. Use protected operations to stay in the active session.

| Member | Contract |
| --- | --- |
| `Literal(text)`, `Space()`, `Indent()` | Submit a token, explicit space or line break at the current depth. These operations participate in boundary and position handling. |
| `PrintR(child)` | Print a child under the named rule. Normal dispatch applies, including this override for nested arrays. |
| `Format…Default(node)` | Execute the generated body in the current scope and open range, bypassing just this override. Available only when the compiler can derive a complete default. |
| `PrintModuleDeclarations(node)` and other generated list helpers | Print the planned sequence in the parent context. For custom gaps, use the selected item plans and their origins. |

A whole-node declaration such as `@format Module;` generates `virtual void FormatModule(const WfFormatting& formatter, vl::Ptr<WfModule> node) = 0;`. The [module example](Generation.md#the-generated-printer-visitor) calls `FormatModuleDefault` or writes the header and reuses `PrintModuleDeclarations`. Where a choice prevents generating a default, the usable child printers remain available. Calling the public entry again on the same node would restart dispatch.

The JSON override can walk `items` directly because the example has no replacements. A Workflow override receives the original owner pointer even when its declaration array has been expanded. Use the generated list plan to preserve the new item count, the selected rules and the original ranges. Each replacement prints its own attributes. A policy that also prints a removed declaration's attributes can use the origin of the first replacement.

### Prepare escaped fields

An [`@escaping var content : token;` field](../../../.github/KnowledgeBase/KB_VlppParser2_GeneratedApis.md#raw-and-processed-tokens) has two members. Your public parse wrapper decodes `contentRaw.value` into `content.value`. Your public print wrapper encodes the current value back into a complete `contentRaw.value` on every print. Neither generated entry runs these conversions automatically.

Both visitors operate in place on the same nodes. The [escape visitor](#escape-the-edited-values-before-printing) also prepares any printable expansion subtrees. The new raw strings remain on the nodes after the call, regardless of the writer's range settings. The recorder sees the caller's original node pointers. XML text can span several lexer tokens, so preserve the interior of the prepared fragment.

### Provide both public writer overloads

Keep the language-specific functions outside the generated visitor. The [JSON walkthrough](#parse-edit-and-print) shows the two overload bodies for a minimal grammar. These are the public signatures for the full [JSON](Examples.md#json) and [XML](Examples.md#xml) printers.

```cpp
namespace vl::glr::json
{
    void JsonPrint(Ptr<JsonNode> node, ParsingWriter& writer, JsonFormatting formatting = {});
    void JsonPrint(Ptr<JsonNode> node, stream::TextWriter& writer, JsonFormatting formatting = {});
    WString JsonToString(Ptr<JsonNode> node, JsonFormatting formatting = {});
}

namespace vl::glr::xml
{
    void XmlPrint(Ptr<XmlNode> node, ParsingWriter& writer);
    void XmlPrint(Ptr<XmlNode> node, stream::TextWriter& writer);
    void XmlPrintContent(Ptr<XmlElement> element, ParsingWriter& writer);
    void XmlPrintContent(Ptr<XmlElement> element, stream::TextWriter& writer);
    WString XmlToString(Ptr<XmlNode> node);
}
```

1. The `ParsingWriter&` overload runs the handwritten escape visitor once and calls the generated entry on the original nodes. Forward the caller's writer directly. The JSON wrapper [translates its public formatting options](Examples.md#choosing-a-layout) to `printer::JsonFormatting`.
2. The `TextWriter&` overload constructs `ParsingWriter writer(output, false)` and delegates with the same node and formatting. The escape pass runs only in the delegated call. The [Workflow overloads](Workflow.md#wfprint-overloads) follow the same pattern and forward the caller's base indentation.
3. `JsonToString` and `XmlToString` collect the text through the `TextWriter&` overload, for example with `vl::stream::GenerateToStream`. The generated visitor has a single writer interface.

For `XmlPrintContent`, prepare the entire element once and print its children in order using the same writer. Only the children get ranges. The enclosing element, its tags and its attributes have no output occurrence here.

### Record output positions

Choose the policy when constructing `vl::glr::ParsingWriter`. The default is `updateRanges = true`. The recorder and code index retain their argument positions in the longer form.

```cpp
// Inside vl::glr::ParsingWriter
ParsingWriter(stream::TextWriter& output,
    Ptr<IParsingPrintNodeRecorder> recorder = nullptr,
    vint codeIndex = -1, bool updateRanges = true);

ParsingWriter(stream::TextWriter& output, std::same_as<bool> auto updateRanges)
    : ParsingWriter(output, nullptr, -1, updateRanges) {}
```

The short form accepts a boolean directly. Constraining it to `bool` keeps a `Ptr` to a derived recorder from being interpreted as a flag.

| Construction | Update node and token `codeRange` | Notify the supplied node recorder |
| --- | --- | --- |
| `ParsingWriter writer(output);` | Yes | No recorder |
| `ParsingWriter writer(output, false);` | No | No recorder |
| `ParsingWriter writer(output, recorder, index);` | Yes | Yes |
| `ParsingWriter writer(output, recorder, index, false);` | No | Yes |

Every generated path calls `BeforePrint` and `AfterPrint` for nodes and captured tokens in all four cases. Only the writer tests the flag. A [node recorder](../../../Source/AstPrint.h) receives the new range before the writer overwrites the node's previous range. The flag controls the writer's own assignments. Use a read-only recorder when preserving the input positions.

Positions refer to the final text, use zero-based indices and inclusive ends, and carry the writer's `codeIndex`. With `{"k": 1}` the key occupies indices 1 through 3 and the number starts at 6. Removing the space moves the number to 5. Toggling range updates alone never changes the output text.

- A grouped node includes its parentheses. Reuse does not open a second range. A replaced node covers its replacement. An array expansion covers its first through last replacement, including their internal separators.
- For escaped tokens both members refer to the complete encoded spelling. With XML `use`, the opening occurrence belongs to `name` and the closing occurrence to `closingName`. A field without an output occurrence gets no new range. Input token kinds and token indices remain separate from positions.
- A shared node can be printed several times. With updates enabled its single `codeRange` retains the last occurrence. Use a recorder that accepts repeated nodes to keep every occurrence. The recorder receives nodes only. The writer handles the [token markers](Generation.md#output-and-positions) directly.
