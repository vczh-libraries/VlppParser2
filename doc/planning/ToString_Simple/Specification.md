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
10. [Errors in printer definitions](#errors-in-printer-definitions)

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
@public printer JValue;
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

If you omit the printer definition, ParserGen generates the usual parser API alone. A printer requires an AST without `@ambiguous class` declarations. The [acceptance suite](README.md#acceptance) covers ParserGen itself, JSON, XML, InstanceQuery and Workflow.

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

Use this index to look up a spelling. The [ParserGen definitions](#define-the-languages-with-parsergen) come next, followed by the [tutorial](#use-each-construct).

### Syntax.txt

Place output hints at the point where text belongs, including inside a separator. Put a preference on the choice it resolves.

| Form | Effect | Learn more |
| --- | --- | --- |
| `@@COMMA`, `@@" "` | Emit a fixed token by name or spelling. Automatic separation leaves the insertion intact. | [Output tokens](#emit-tokens-and-separators) |
| `@@" "(spaceAfterColon)`, `@@"("(flag)` | Emit a discarded or visible token when a flag is set. | [Conditional output](#emit-tokens-and-separators) |
| `@@!` | Suppress lexical formatting and automatic separation at this gap. | [Fixed gaps](#give-explicit-syntax-hints-priority) |
| `{E:items ";" ; @@" "}` | Print a separator that consumes no input. | [Separators](#emit-tokens-and-separators) |
| `@indent_push`, `@indent_push(flag)` | Save an indentation unit. | [Push](#place-line-breaks-and-indentation) |
| `@indent_pop`, `@indent_pop(flag)` | Remove the matching unit. | [Pop](#place-line-breaks-and-indentation) |
| `@indent`, `@indent(flag)` | Write a line ending now and indent the next token at its eventual depth. | [Line breaks](#place-line-breaks-and-indentation) |
| `::= @prefer ...` | Prefer a clause of the current rule. | [Clauses](#mark-the-choice-in-syntaxtxt) |
| `(A \| @prefer B)`, `{@prefer A \| B}` | Prefer one arm of the whole alternative, including at each iteration of a loop. | [Alternatives](#mark-the-choice-in-syntaxtxt) |
| `(@prefer (A \| B) \| C)` | Prefer the subset containing `A` and `B` when either can complete safely. | [Preferred subsets](#mark-the-choice-in-syntaxtxt) |
| `[@prefer A]`, `[@prefer (A \| B)]` | Prefer presence when omission would preserve the AST. | [Optionals](#choose-whether-to-print-an-optional) |

Parsing erases the printer annotations. A printer-only separator also loses its introducing `;`. All ordinary [syntax validation](../../SyntaxValidation.md) still applies. A hint cannot make an empty clause or loop legal, consume input or win a parser priority competition. Check for [empty arms and bodies](#check-the-syntax-before-erasing-hints) on the annotated source so the diagnostic can point at the offending hint.

### Printer.txt

In `Printer.txt`, keep `@public` on exported entries and use `@@` and `@@!` for lexical actions. Write `indent` here to configure the `@indent` hints in `Syntax.txt`. Each name after `printer` refers to a syntax rule. The `format`, `desugar` and `wrap class` directives select AST classes.

| Declaration or block | Effect | Learn more |
| --- | --- | --- |
| `@public printer R, S;` | Export `WriteR` and `WriteS`. | [Entries](#export-entries-and-select-a-layout) |
| `printer R, S { ... }` | Apply a common block on each call. Prefix with `@public` to export the rules too. | [Common blocks](#run-the-common-block-before-testing-guards) |
| `printer R { ... } test { ... } other { ... } * { ... }` | Select the first matching branch after the optional common block. The fallback is optional. | [Branches](#run-the-common-block-before-testing-guards) |
| `enum Mode { Inline, Auto, }` | Define an option type. | [Enums](#declare-options-guards-and-predicates) |
| `class F { ... }` | Declare the optional formatter shared by all entries. | [Formatter](#declare-options-guards-and-predicates) |
| `var mode : Mode = Auto;` | Expose a read-only setting to the printer. | [Options](#declare-options-guards-and-predicates) |
| `internal var multiline : bool = false;` | Give a private field its root default. | [Private fields](#assign-a-local-field) |
| `predicate IsCompact;` | Request a boolean member on the visitor. | [Predicates](#implement-a-predicate) |
| `{ ... }` at file scope | Supply shared defaults for every entry. The block is optional. | [Global block](#share-defaults-across-entries) |
| `desugar C.field;`, `desugar C.field(flag);` | Replace one node or splice an array before syntax selection. | [Expansion](#follow-an-expansion-before-choosing-a-rule) |
| `format C;`, `format C.field;` | Delegate a node or a repetition to C++. | [Overrides](#delegate-output-to-c) |
| `discard " ";` | Specify a spelling for automatic separation at file scope. | [Token boundaries](#choose-a-discarded-separator) |

| Statement or expression | Effect | Learn more |
| --- | --- | --- |
| `multiline = false;`, `commaSpace = spaceAfterComma;` | Assign a literal or copy a field into an internal field. | [Assignments](#assign-a-local-field) |
| `mode == Auto && !IsCompact` | Test fields, predicates and enum values with `!`, `&&`, `\|\|` and grouping. | [Guards](#declare-options-guards-and-predicates) |
| `newline "\r\n";` | Set the line ending. | [Line endings](#place-line-breaks-and-indentation) |
| `indent "  ";`, `indent indentation(multiline);` | Set the unit and optional default condition for indentation hints. | [Indentation](#place-line-breaks-and-indentation) |
| `local @@" " ("+" \| "-") @@" ";` | Match only tokens emitted directly by the current rule invocation. | [Local matching](#restrict-a-pattern-to-one-rule-invocation) |
| `(local) "," @@" ";` | Match a token named `local` followed by a comma. | [Token names](#restrict-a-pattern-to-one-rule-invocation) |
| `wrap class SetQuery;`, `wrap class BinaryExpression(NeedParentheses);` | Request one legal grouping pair around a node of the named AST class, optionally by flag or predicate. | [Grouping](#request-grouping-with-wrap-class) |
| `local Element.closingName <- Element.name;` | Read another field for this rule's own capture. | [Field redirection](#redirect-a-field-and-prefer-a-spelling) |
| `"," @@" ";`, `("return" \| "raise") @@! ";";` | Insert or suppress output at the matching gap. The winning action fixes that gap for tokenization. | [Patterns and actions](#set-lexical-defaults-and-override-one-gap) |
| `@@" " "=" @@" ";` | Request separate actions before and after a pattern. | [Two actions](#write-a-pattern-once-for-both-sides) |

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
ATT_PREFER:@prefer
```

Extend the [syntax AST](../../../Source/Ast/AstSymbol_CreateParserGenRuleAst.cpp). Add `var attPrefer : token;` to `Clause` and `OptionalSyntax`. Keep the existing optional priority for parsing. The spelling token retains the distinction between `ID` and `STRING`.

```AST
enum HintKind { Emit, Suppress, Push, Pop, BreakLine, }
class PrinterHint : Syntax
{
    var kind : HintKind;
    var spelling : token;
    var flag : token;
}
class PreferredArm : Syntax { var marker : token; var syntax : Syntax; }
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

#### Bind a preference to its choice

Use the existing `Syntax1` for a sequence. Replace `Syntax2` with the first two rules below and keep `Syntax ::= !Syntax2 ;`. The third rule leaves a leading marker for its caller. Thus `[@prefer A | B]` prefers presence, while `[(@prefer A | B)]` prefers the first arm inside an ordinary optional.

```SYNTAX
Arm
    ::= !Syntax1
    ::= ATT_PREFER:marker Syntax1:syntax as PreferredArm
    ;

Syntax2
    ::= !Arm
    ::= Syntax2:first "|" Arm:second as AlternativeSyntax
    ;

BodySyntax
    ::= !Syntax1
    ::= BodySyntax:first "|" Arm:second as AlternativeSyntax
    ;

OptionalBody
    ::= "[" [ATT_PREFER:attPrefer] BodySyntax:syntax "]" as partial OptionalSyntax
    ;
```

In each create, partial and reuse clause, replace the initial `Syntax:syntax` with `[ATT_PREFER:attPrefer] BodySyntax:syntax`. Keep the existing `as` and assignment suffixes. Use `OptionalBody` for `[]`, `+[]` and `-[]`. A repeat body still goes through `Syntax`, so `{@prefer A | B}` chooses an arm per iteration. A marker on a lone sequence inside a repeat cannot decide how often to repeat it.

Keep the [existing grouping production](../../../Source/Syntax/SyntaxSymbol_CreateParserGenRuleSyntax.cpp#L145) in `Syntax0`.

```SYNTAX
    ::= "(" !Syntax ")"
```

Parentheses return the enclosed syntax directly. Keep the binary `AlternativeSyntax` with its `first` and `second` fields. A grammar without printer annotations keeps its existing syntax tree shape.

Bind **one choice per maximal tree of connected `AlternativeSyntax` nodes**. Follow both children and look through `PreferredArm` when counting markers. Each such choice admits at most one arm marker. The wrapper still identifies exactly which subtree the author prefers. A sequence, optional, repetition or rule reference ends the traversal. Clause and optional preferences belong to their own `attPrefer` fields.

[Check the markers](Diagnostics.md#invalid-or-insufficient-markers) on the source tree before rewriting it. Keep each choice and its preferred arms in the printer's view. Unwrap `PreferredArm` and erase the annotations for parsing. Keep switch tests and their ordered branches unchanged.

### Lexer for Printer.txt

The parsers for `Ast.txt`, `Syntax.txt` and `Printer.txt` share the definition lexer built by [**`CreateParserGenLexer`**](../../../Source/Lexer/LexerSymbol_CreateParserGenLexer.cpp). Each parser supplies its own grammar. The target language still has its own `Lexer.txt`, which `CompileLexer` reads separately.

The printer reuses `@public` and the punctuation in the definition lexer. Of the six planned [syntax extensions](#extend-the-syntax-definition-language), `@@` and `@@!` also appear in printer rules. Add four more fixed tokens for `Printer.txt`.

```LEXER
STAR:/*
REDIRECT:<-
DOT:.
EQUAL:==
```

The lexer reads `!(` as two tokens, `USE` and `OPEN_ROUND`. In `Syntax.txt`, `!(A; !Expr)` sets a switch for the enclosed syntax. In a switch condition or a printer guard, `!(A || B)` negates a group. Both grammars also accept whitespace between `!` and `(`. The lexer still recognizes `?(` as one `OPEN_TEST` token and `|` as `ALTERNATIVE`.

The shared lexer reserves `class`, `enum`, `var`, `switch`, `token`, `as` and `partial`. Prefer uppercase token names to avoid these keywords. In `@@COMMA` the printer resolves `COMMA` in the target lexer. A quoted `"as"` in a pattern matches the exact spelling of a target token.

The string token uses the definition language's doubled quote convention. For example, `"a""b"` denotes `a"b`. Decode `\r`, `\n`, `\t` and `\\` in printer string **values** such as `newline "\r\n";`. Quoted token spellings in patterns and actions use the same literal decoding as the syntax file.

The lexer returns `ID` for `printer`, `internal`, `predicate`, `format`, `desugar`, `discard`, `newline`, `indent`, `wrap` and `local`. The [grammar below](#syntax-for-printertxt) uses [conditional literals](../../SyntaxValidation.md#literal-tokens) such as `'printer'` to test the spelling of an `ID` where a keyword is expected. The single quotes belong to the grammar. Write `printer wrap { local use.for <- use.if; }` in `Printer.txt` to refer to a rule called `wrap` and fields called `for` and `if`. A bare `*` introduces a fallback and leaves `else` available as a guard name. A quoted `"*"` in a pattern matches the target language's asterisk token.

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
class Discard : Decl { var spelling : token; }

class Global : Decl { var body : Block; }
class Layout : Decl
{
    var visibility : token;
    var rules : Name[];
    var common : Block;
    var branches : Branch[];
    var fallback : Block;
}
class Branch { var test : GuardCondition; var body : Block; }
class Block { var items : BlockItem[]; }

class GuardCondition {}
class Test : GuardCondition { var name : token; }
class Compare : GuardCondition { var name : token; var item : token; }
class Negate : GuardCondition { var operand : GuardCondition; }
class Both : GuardCondition { var first : GuardCondition; var second : GuardCondition; }
class Either : GuardCondition { var first : GuardCondition; var second : GuardCondition; }

class BlockItem {}
class SettingAssignment : BlockItem { var name : token; var value : token; }
class Newline : BlockItem { var text : token; }
class Indent : BlockItem { var unit : token; var flag : token; }
class Wrap : BlockItem { var owner : token; var test : token; }
class FieldRef { var owner : token; var field : token; }
class Redirect : BlockItem { var target : FieldRef; var source : FieldRef; }

class Gap : BlockItem
{
    var local : token;
    var left : Pattern[];
    var action : Action;
    var right : Pattern[];
    var trailing : Action;
}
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
    ::= ['internal':hidden] "var" ID:name ":" ID:typeName "="
        (ID:initial | STRING:initial) ";" as Field
    ;

Head
    ::= 'printer' NameItem:rules {"," NameItem:rules} as partial Layout
    ;

Declaration
    ::= "enum" ID:name "{" NameItem:items {"," NameItem:items} [","] "}" as EnumDecl
    ::= "class" ID:name "{" {FieldItem:fields} "}" as Options
    ::= 'format' ID:owner ["." ID:field] ";" as Override
    ::= 'predicate' ID:name ";" as Predicate
    ::= 'desugar' ID:owner "." ID:field ["(" ID:flag ")"] ";" as Desugar
    ::= 'discard' STRING:spelling ";" as Discard
    ::= Body:body as Global
    ::= ATT_PUBLIC:visibility Head ";" as Layout
    ::= [ATT_PUBLIC:visibility] Head Body:common as Layout
    ::= [ATT_PUBLIC:visibility] Head [Body:common]
        Case:branches {Case:branches} ["*" Body:fallback] as Layout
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
    ::= ID:name "=" (ID:value | STRING:value) ";" as SettingAssignment
    ::= 'newline' STRING:text ";" as Newline
    ::= 'indent' (ID:unit | STRING:unit) ["(" ID:flag ")"] ";" as Indent
    ::= 'wrap' "class" ID:owner ["(" ID:test ")"] ";" as Wrap
    ::= 'local' Member:target "<-" Member:source ";" as Redirect
    ::= +['local':local] {Context:left} Insert:action {Context:right} ";" as Gap
    ::= +['local':local] Insert:action Context:right {Context:right} Insert:trailing ";" as Gap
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
```

All three printer clauses build a `Layout`. The first exports a rule without adding any local settings. The second accepts a common block alone. The third permits one final `*` block after at least one guard. Both `printer JArray * {}` and `printer JArray {} * {}` are syntax errors. Empty blocks are legal. An empty matching branch still stops the search.

A standalone `Body` builds a `Global`. The same `Item` rule accepts assignments, directives and lexical rules at file scope and in every layout block. For `"return" @@! ";";`, `left` contains one word, `action.spelling` is absent and `right` contains one word. For `"," @@" ";` the right list is empty. For `local @@" " "+" @@" ";`, `local` is present, `right` holds the operator, and `action` and `trailing` describe the two insertions. A lexical action never takes a flag. Parentheses after it describe token context.

The grammar accepts `class`, `enum`, standalone blocks and `printer` declarations in any order, including repetitions. Binding collects the declarations before resolving references. It checks for duplicate definitions, a second formatter class or global block, unknown rule names, incompatible types and unreachable targets. Workflow defines an AST class named `BinaryExpression` but no rule of that name. Binding accepts `wrap class BinaryExpression;` inside a block and rejects `printer BinaryExpression {}`. It also rejects `@@!;` on its own because the pattern lacks context. The [scope rules](#share-defaults-across-entries) also require binding. See [errors in printer definitions](#errors-in-printer-definitions) for the checks after parsing.

### Print ParserGen's own definitions

The [bootstrap](../../Bootstrapping.md) gains a third definition parser. Register its AST alongside the [type and rule ASTs](../../../Test/UnitTest/ParserTest_LexerAndParser/TestCreateParserGenSyntax.cpp#L26-L41) and include it in the shared assembler, build and parser tests. All three use the definition lexer. The AST groups share the `Glr` prefix. Use `GuardCondition` and `SettingAssignment` in the printer group because the [rule AST](../../../Source/ParserGen_Generated/ParserGenRuleAst.h#L16-L18) already defines `GlrCondition` and `GlrAssignment`.

| Definition | Parser and root | Printing API | Round-trip examples |
| --- | --- | --- | --- |
| `Ast.txt` | `TypeParser`, `GlrAstFile` | `TypeAstToCode` | Attributes, enums, inheritance and field types |
| `Syntax.txt` | `RuleParser`, `GlrSyntaxFile` | `SyntaxAstToCode` | Switches, grouping, `@prefer`, hints and printer-only separators |
| `Printer.txt` | `PrinterParser`, `GlrPrinterFile` | `PrinterAstToCode` | Ordered declarations, guards, fallback, local redirections and lexical actions |

Keep a separate syntax manager and printer definition for each `File` root. The [manual syntax factories](../../../Source/Syntax/SyntaxSymbol_CreateParserGenRuleSyntax.cpp) build automata directly. Bootstrap the parsers first, then parse equivalent annotated grammars for the three languages to supply the source trees needed for reverse analysis. Check that erasing annotations preserves the parser behavior of the manual definitions. The bootstrap must run without first calling any generated printer.

Scope generated files and visitor internals by definition parser. For example, generate `ParserGenTypeParser_Printer.cpp` with its visitor in `vl::glr::parsergen::type_parser::printer` and use corresponding `RuleParser` and `PrinterParser` names for the other two outputs. The three visitors can then each use `WriteFile`. Add `PrinterAstToCode` alongside the [existing two functions](../../../Source/ParserGen_Printer/AstToCode.h) in `vl::glr::parsergen`.

Print the author's trees when checking source round trips. `SyntaxAstToCode` must retain the placement of preferences even when that requires parentheses. `PrinterAstToCode` must retain the author's rule names. Pass the rewritten trees explicitly when printing compiler transformations. For each language check parsing, printing and reparsing, including the printer definition used to print `Printer.txt` itself.

For instance, `Context` builds the same one-item `Pattern` from `NAME` and `(NAME)`. In the annotated grammar prefer the bare clause with `::= @prefer MatchWord:choices as Pattern`. Test these two cases with a target lexer that defines tokens named `NAME` and `local`.

| Input fragment | Expected spelling | Reason |
| --- | --- | --- |
| `(NAME) @@" ";` | `NAME @@" ";` | The parenthesized and bare patterns have the same meaning. |
| `(local) @@" ";` | `(local) @@" ";` | A bare leading `local` becomes the modifier and removes the only context word. |

Run these fragments inside a rule layout. The second case tests [parser priority](#restrict-a-pattern-to-one-rule-invocation) during selection. The tokenization check cannot repair a lost context word.

## Use each construct

[Entries](#export-entries-and-select-a-layout) · [Global block](#share-defaults-across-entries) · [Common blocks](#run-the-common-block-before-testing-guards) · [Options and guards](#declare-options-guards-and-predicates) · [Assignments](#assign-a-local-field) · [Indentation](#place-line-breaks-and-indentation) · [Tokens](#emit-tokens-and-separators) · [Lexical defaults](#set-lexical-defaults-and-override-one-gap) · [Local matching](#restrict-a-pattern-to-one-rule-invocation) · [Operators](#space-operators-and-request-parentheses) · [Field redirection](#redirect-a-field-and-prefer-a-spelling) · [Preferences](#mark-the-choice-in-syntaxtxt) · [Optionals](#choose-whether-to-print-an-optional) · [Desugaring](#follow-an-expansion-before-choosing-a-rule) · [Overrides](#delegate-output-to-c)

### Export entries and select a layout

Replace the one-line JSON printer with this `Printer.txt`. It breaks nonempty arrays across lines on request. The rules for object fields stay unchanged.

```text
class JsonFormatting
{
    var expandArrays : bool = false;
    var indentation : string = "  ";
    var spaceAfterComma : bool = true;

    internal var multiline : bool = false;
    internal var commaSpace : bool = false;
}

predicate IsEmpty;

@public printer JValue;

printer JArray
{
    newline "\r\n";
    indent indentation(multiline);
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

`@public printer JValue;` generates `WriteJValue` and the code for its reachable rules. A printing entry must produce a node. A partial rule only writes to its caller. `printer JArray` configures every call to `JArray`, including nested arrays, without exporting `WriteJArray`. Add `@public` before that declaration to expose `WriteJArray` too. The modifier applies to every rule in a comma-separated list and leaves the layout unchanged.

The first block runs on every array. **Guards see the values just assigned by this block.** When `expandArrays` is false, both guards fail without calling `IsEmpty`. When it is true, an empty array takes the first branch and stays on one line. A nonempty array takes the second branch and drops the space after each comma because a line break follows.

#### Bind rules before switch specialization

Bind names in the parsed `Printer.txt` to **source rules** before [switch rewriting](../../SyntaxValidation.md#discovering-switch-dependence). Treat each public printer entry as an additional root for printer analysis. A direct entry uses the declared switch defaults. Calls inside a rule use the values at the call site. Leave the parser's own roots and API unchanged.

Consider the [switch regression](../../../Test/UnitTest/ParserTest_ParserGen/TestRewrite_Condition.cpp#L54-L69) with `@public printer Choice;`.

```text
switch s;
Choice ::= ?(s: "a":id | !s: "b":id) as IdNode;
Root ::= !(!s; !Choice);
```

The parser needs only `Choice_SWITCH_0s` through `Root`. The printer also needs `Choice_SWITCH_1s` for `WriteChoice`. Under the default `s` that entry accepts the `"a"` capture. Printing through `Root` still requests the `"b"` capture.

1. During each grammar transformation, record which rules and call sites each source rule produced, including the switch values. Carry source spans, preferences, hint positions, separator boundaries and the original emitting rule along with them.
2. Rewrite the **parsed printer AST** using that mapping. Expand a layout's rule references to the corresponding implementations. Preserve one public method per exported source rule and route it to the default specialization. An internal forwarding rule must not apply the same layout twice.
3. Keep the source invocation boundary for `local` actions even after partial expansion or inlining. Report errors against the author's names and locations. This transformation is separate from following `desugar` fields on a user's tree at print time.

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

### Share defaults across entries

A bare block in `Printer.txt` supplies defaults to all public entries. A block with only lexical rules sets token spacing for the entire printer. It can also hold indentation settings, assignments to private fields and `wrap class`. Here the same settings apply to both a complete Workflow expression and a standalone statement.

```text
@public printer _Expression, _Statement;

{
    newline "\r\n";
    indent "    ";
    "return" @@! ";";
    "return" @@" ";
    "," @@" ";
}
```

The semicolon ends the entry declaration. The following braces form a separate declaration. Moving this block above the entries has the same effect. Declare at most one such block in the file. It runs once per public print call, after initializing the formatter and before the root rule. A child call inherits its settings and never reruns it. A rule layout can override a setting for the duration of that invocation.

### Run the common block before testing guards

A layout can have a common block alone, guarded blocks alone or both. End every assignment, directive and lexical rule with `;`. Each block can mix [assignments](#assign-a-local-field), lexical rules, `newline`, `indent` and `wrap class`. Put [field redirections](#redirect-a-field-and-prefer-a-spelling) only in a rule's common block so the compiler can determine the field mapping without evaluating guards.

1. Inherit the caller's formatting. At the root use the settings prepared by the global block.
2. Execute the common block in source order if present.
3. Test the guards in order. Run only the first matching block. If no guard matches, run the final `*` block if present or keep the settings from step 2.
4. Print with the resulting settings. Children inherit them except for `local` rules. Restore the caller's settings on return.

For example, replace both printer declarations above with the following to let the calling rule `JValue` decide whether a nonempty array spans lines.

```text
@public printer JValue
{
    multiline = expandArrays;
}

printer JArray
{
    indent indentation(multiline);
}
multiline && !IsEmpty
{
    commaSpace = false;
}
*
{
    multiline = false;
    commaSpace = spaceAfterComma;
}
```

Leaving `multiline` untouched in the `JArray` common block preserves the parent's decision. Assigning `multiline = false;` there would make the subsequent guard always fail. That is legal and needs no special diagnostic.

### Declare options, guards and predicates

A printer can declare **at most one** `class`. It defines the formatter shared by all entries. Omit it to use the generated empty formatter. The compiler rejects nested classes and a second class even under a different name. The following is an alternative to the array example.

```text
enum Mode { Inline, Auto, }

class JsonFormatting
{
    var mode : Mode = Auto;
    var indentation : string = "  ";
    internal var multiline : bool = false;
}

predicate IsCompact;

printer JObject, JArray
    mode == Auto && !IsCompact { multiline = true; }
    *                          { multiline = false; }
```

Each `var` has a type and a default. Use `bool`, `string` or a declared enum. The public fields are read-only during printing. Here the guard tests an enum setting and a predicate. A boolean field also works as a guard. Group with parentheses. Negation binds more tightly than `&&`, which binds more tightly than `||`. Both binary operators short-circuit from left to right. In `Inline` mode the printer never calls `IsCompact`.

`predicate Name;` asks the application to inspect the current node. Use the name without arguments. Keep the test deterministic and free of output or side effects. The compiler resolves the [member's node type](#implement-a-predicate) from all uses and rejects unknown or conflicting names.

### Assign a local field

In the [array printer](#export-entries-and-select-a-layout), `multiline = expandArrays;` copies a public option into a private field and `multiline = false;` overrides it for an empty array. The left side must be a field declared with `internal var`. The right side is a compatible field or a literal of the declared type. Each assignment reads the current values and takes effect immediately. The next assignment or guard sees the change. The caller recovers its own values on return.

A [field redirection](#redirect-a-field-and-prefer-a-spelling) such as `local Element.closingName <- Element.name;` controls which AST value supplies a spelling. It never assigns to the node.

### Place line breaks and indentation

In `Printer.txt`, `newline "\r\n";` sets the line ending. `indent "  ";` selects two spaces per new level. `indent indentation(multiline);` reads the unit from a string field and supplies a default boolean condition for all three hints in `Syntax.txt`. The built-in defaults are CRLF, four spaces and an unconditional break when requested. Line endings and nonempty units must lex as discarded whitespace.

A bare hint reads its default flag when it runs. This lets the common block declare `indent indentation(multiline);` before assigning `multiline`. Omitting `(multiline)` enables the hints unconditionally by default. A flag on an individual hint replaces the default.

| Enabled hint | Immediate change | Text added to the plan |
| --- | --- | --- |
| `@indent_push` | Push the current unit | None |
| `@indent_pop` | Pop the last saved unit | None |
| `@indent` | Set `pendingIndent = true` | The configured line ending |

Before the next token, check `pendingIndent`. If set, write the caller's base indentation followed by the **current** stack of units, outermost first, then clear the flag. A child call or return preserves the flag. Disabled hints have no effect. The line ending comes from the layout at the break. The depth comes from the stack at the token.

In `JArray` the comma belongs to the separator. The next item's `@indent` runs after that comma. Both `@indent_pop @indent "]"` and `@indent @indent_pop "]"` align the closing bracket with the enclosing line. Several pops after one break still produce just one break.

To leave a blank line between declarations, put one break in the repeated body and another in its separator.

```text
{@indent _Declaration:declarations ; @indent}
```

The first item gets one break. Between items, `@indent @indent` emits two line endings and just one indentation prefix before the next token. The blank line stays empty even inside a [namespace](Workflow.md#declarations). At EOF keep every requested line ending and drop any pending indentation. See the [session rules](Generation.md#layout-in-syntax) for markers and prepared fragments.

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
| `{XSubNode:subNodes ; @@!}` | `{XSubNode:subNodes}` | `ab` for [two text children](Examples.md#adjacent-xml-text) |

The second row is the body of the [Workflow constructor](Workflow.md#constructor-separators) that prints `{a; b;}`. Moving the space into the repeated body would leave a trailing space.

### Set lexical defaults and override one gap

Write lexical rules directly in a block. Here a global block sets the defaults and a rule block changes them in a subtree.

```text
{
    ("return" | "raise") @@! ";";
    ("return" | "raise") @@" ";
    "," @@" ";
    @@" " ":" @@" ";
    @@" " "not" "in";
}

printer _Type
{
    "," @@!;
}
```

For each gap between visible tokens, match the left pattern against the preceding suffix and the right pattern against the following prefix. A name matches a token kind. A quoted spelling matches one whole token. A parenthesized choice matches one token. Either side can be empty, with at least one context token overall. Patterns can cross rule calls.

**The first matching rule wins.** Start with the innermost invocation containing both neighbors. Try its selected branch before its common block, then inherited rules from the nearest caller outwards, then the global block. Within a block, try rules in source order. Here `return;` stays tight and `return (a + b);` gets a space. The comma rule inside `_Type` suppresses the global space in the type and its nested calls. Returning to the caller restores the previous rules. A rule in a guarded block is active only if that branch ran.

`@@!` wins by ending the search without inserting anything. Insertions do not trigger another pass. There is no gap before the first token or after the last one.

#### Write a pattern once for both sides

A statement with two actions places them at opposite ends of one nonempty pattern. In the global example, `@@" " ":" @@" ";` expands in place to these two rules.

```text
@@" " ":";
":" @@" ";
```

Each action competes independently at its own gap. A suppression or line break on one side leaves the other side available. Both rules keep the original scope, including any `local` modifier. No formatter needs to recognize an operator or infer how many operands a clause has.

#### Restrict a pattern to one rule invocation

By default, a lexical rule applies throughout the subtree. Prefix it with `local` to require that **every token in its pattern** come directly from this invocation of the named syntax rule. The token across the gap can come from an operand when the pattern does not mention that token. `local` changes eligibility only. Source order within the block still decides priority.

```text
printer _Exp3
{
    local @@" " ("+" | "-") @@" ";
}
```

In [Workflow](Workflow.md#spacing), `_Exp3` writes a binary minus and `_Exp0` writes a unary minus. A child call, including `!_Exp2`, never inherits this local rule. Even another invocation of `_Exp3` starts its own scope. With optional parentheses disabled, the following gaps show the difference.

| Output | Decision |
| --- | --- |
| `a - b` | The matched minus comes from `_Exp3`. The two operands can come from child rules. |
| `a - -b` | The first minus requests both spaces. The second belongs to `_Exp0` and stays next to `b`. |
| `a[-b]` | Neither indexing nor unary negation writes a binary minus. |
| `a[b - c]` | The nested `_Exp3` applies its own local rule. |

Use `local` for lexical rules in a rule layout and for [field redirections](#redirect-a-field-and-prefer-a-spelling) in its common block. The compiler rejects `local` in the global block because it has no rule invocation of its own to supply tokens. The [full Workflow declaration](Workflow.md#printertxt) lists the ten relevant rules together and the 21 operator spellings once.

At the beginning of a lexical rule, `+['local':local]` prefers the modifier when both readings parse. To match a token named `local` in that position, write `(local)`. The `Context` production allows zero repetitions of `{"|" MatchWord:choices}`, so `(NAME)` and `NAME` both build a `Pattern` with one choice. Compare these two alternatives for a rule layout.

```text
local "," @@" ";
(local) "," @@" ";
```

The first rule adds a space after a comma emitted directly by this invocation. The second adds a space after a comma preceded by a token of kind `local` and follows the usual inheritance rules. The parentheses group the pattern and consume no input tokens of their own.

The parser settles this choice before binding. In `local @@" ";` the modifier leaves the pattern empty, so binding reports the missing context. Write `(local) @@" ";` to request a space after that token.

#### Give explicit syntax hints priority

Local operations take precedence at the gap where they execute.

| In the selected syntax | What happens to the lexical default |
| --- | --- |
| `NAME:category @@! ":" @@! NAME:name` | Both defaults around the colon are suppressed. This prints `meta:id`. |
| `":" @@" "(spaceAfterColon)` | The hint owns the gap even when the flag is false. Other explicit output is retained. |
| `"new" @@"(" _Type:type @@")"` | Each visible insertion creates new gaps. A rule can still space `new (`. A disabled visible hint leaves the original gap available. |
| An enabled line break or explicit C++ layout | The explicit layout owns that gap. |
| A push, pop, disabled line break or skipped syntax | The gap remains available. |

**Formatting runs before tokenization.** Once the layout is final, the tokenization check must respect every `@@!` and every token actually inserted by `@@NAME` or `@@"text"`. This includes the winning lexical actions from `Printer.txt`. No automatic separator can appear at an explicit join or on either side of an inserted token. The space in `new (Button)()` above comes from the lexical rule for `new`, before this restriction takes effect.

With a false flag no token is inserted. A discarded hint still suppresses the lexical default, but the tokenization check can separate words if needed. Choose `@@!` when adjoining spellings must stay together.

### Choose a discarded separator

The proposed file-level declaration `discard " ";` selects the spelling used for [automatic separation](Generation.md#automatic-separation) across every entry. A concrete spelling works even for `SPACE:/s+`. Reject a second declaration or a value that fails to lex as one complete, nonempty discarded token. When omitted, use a single space if it passes the same test. Otherwise no automatic separator is available.

The [tokenization check](Algorithm.md#decide-what-can-change) can insert separators only at the remaining gaps. With `name = x`, `"var" NAME:name` can become `var x` while `"var" @@! NAME:name` must give `varx`. The latter can change what the parser reads. In XML, this is exactly how `Text("a")` followed by `Text("b")` becomes `ab` with no added character.

In Workflow, `1`, `.` and `2` together can become a float even when each adjacent pair looks safe. For editable gaps try the fewest additional copies of the separator. Earlier gaps win ties, giving `1 .2` here.

Once the syntax, formatting and C++ output have supplied their tokens, the plan is fixed. Only discarded separators may be added. If the check cannot find and verify a repair, emit the original plan with its explicit layout and markers. For example, with `FUSED:a/s*b` and a space separator, even `a b` fuses. A plan requesting `a` followed immediately by `b` still prints `ab`. Never retry a different arm, re-evaluate `@prefer` or invoke an override again.

### Space operators and request parentheses

The [InstanceQuery printer](Examples.md#instancequery) can specify spacing and grouping independently. `printer` lists the **syntax rules** that write the operators. `wrap class` names the **AST class** to group.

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

| Active settings | Union of `/A` and an intersection | Intersection of a union and `/C` |
| --- | --- | --- |
| Neither | `/A+/B*/C` | `(/A+/B)*/C` |
| Local spacing | `/A + /B * /C` | `(/A + /B) * /C` |
| `wrap class` | `(/A+(/B*/C))` | `((/A+/B)*/C)` |
| Both | `(/A + (/B * /C))` | `((/A + /B) * /C)` |

In `/* * /B` the wildcard comes from `QPrimaryFragment` and the intersection operator comes from `Query1`. Both are the same token kind. Only the second star matches the local pattern. The two spaces follow from the selected rule and token spelling alone.

#### Request grouping with wrap class

In `wrap class C;`, `class` is required and `C` must name an AST class. The enclosing block controls where the request applies. In this example, `QueryRoot` installs the request and both `Query1` and `Query2` construct `SetQuery`. Each set operation gets one pair, while `/A` passes through both rules unchanged. A bare `wrap;` or `wrap SetQuery;` is a syntax error.

ParserGen finds a grouping production such as `"(" !QueryRoot ")"` that returns the same node in the incoming position. A direct path and a grouped path can therefore represent the same tree. The directive chooses the grouped spelling even for the outermost expression. Consume the request once at this occurrence. Following the reuse edge back to `QueryRoot` cannot request another pair for the same node.

Use `wrap class UnaryExpression(fullParentheses);` for a boolean field or `wrap class BinaryExpression(NeedParentheses);` for a predicate on the particular binary node. The [Workflow predicate](Generation.md#the-generated-printer-visitor) excludes indexing. A false test leaves all required parentheses intact. In the last column above, the inner union always needs parentheses because intersection binds more tightly. A true test adds only the outer pair. If the grammar provides no legal grouping for a requested occurrence, report the unsatisfied request. The directive cannot invent a grouping production.

### Redirect a field and prefer a spelling

Use `local` and put the destination on the left. The redirect belongs to the common block of a named rule.

```text
@public printer XDocument, XInstruction, XSubNode;

printer XElement
{
    local Element.closingName <- Element.name;
}
```

Read the original `name` for a direct `closingName` capture in this invocation of `XElement`. Ignore the saved closing spelling as evidence for choosing a clause. Both fields must be compatible tokens or members of the same enum on the current node. Renaming `p` to `section` now prints `<section>x</section>` even if `closingName` still contains `p`.

The mapping ends at the source rule boundary. A child, partial or reused rule has its own settings. A recursive `XElement` applies its own declaration to its own node. A short arm need not capture `closingName` at all. The `local` prefix is mandatory. Global and conditional redirections, repeated targets and chains such as `local N.a <- N.b; local N.b <- N.c;` are [errors](#check-local-field-redirection).

After redirection both empty forms are possible. Put `@prefer` directly on the short arm in `Syntax.txt`.

```text
@parser XElement
    ::= "<" NAME:name {XAttribute:attributes}
        (@prefer "/>" | ">" {XSubNode:subNodes ; @@!} "</" NAME:closingName ">") as Element
    ;
```

An empty element prints as `<p/>`. With children, only the long arm can consume the list. The same marker cannot drop those children. The [diagnostic](Diagnostics.md#a-printer-directive-can-create-the-tie) shows what happens without the marker.

### Follow an expansion before choosing a rule

```text
desugar VirtualCfeExpression.expandedExpression(printExpandedExpression);
desugar VirtualCseExpression.expandedExpression(printExpandedExpression);
desugar VirtualCseStatement.expandedStatement;
desugar VirtualCfeDeclaration.expandedDeclarations(printExpandedDeclarations);
desugar VirtualCseDeclaration.expandedDeclarations(printExpandedDeclarations);
```

`desugar` applies to the class and its subclasses. The application supplies the fields. The visitor follows them recursively in the inherited formatting scope before running the rule's common block, testing guards, choosing a clause or calling an override. Omit the boolean flag for unconditional expansion. A disabled declaration, null pointer or empty array leaves the original node in place.

- **Pointer.** Keep the requested rule and surrounding context. In `a & $"hi $(name)"`, the format string fits directly. If the analyzer expands it to `"hi " & name`, the right operand requires `a & ("hi " & name)`. A function body can similarly switch from the coroutine-provider arm to the block arm. A caller explicitly requiring `_CoProvider` alone cannot accept a block.
- **Array.** Splice the replacement into the parent's array at the original index. If `M` in `[A,M]` expands to `[B,C]`, match `[A,B,C]` against the whole rule. In the [class member list](Workflow.md#printing-declaration-lists) all three can now print as ordinary declarations. The optional suffix disappears. The parent supplies separators, indentation and item order.

For an array expansion the compiler checks every possible parent field of the **owner**, including derived instances and chained replacements. Each field must be an array accepting the replacement element type. A scalar `Header.member : Declaration` can hold an expandable property and would cause `InvalidDesugarContainer`. The optional state machine above writes to an array and is legal.

You can export a rule for one declaration. A disabled or empty array expansion lets the rule print the original declaration. If the root would expand to a nonempty array, the generated method reports `PrinterNoRepresentation` before writing anything, even for one element. There is no parent to supply a list. The [standalone `WfPrint` wrapper](Workflow.md#print-a-standalone-declaration) handles the expansion first and calls the generated methods on the individual declarations.

No expansion mutates the input tree. Supply a tree with distinct nodes, including its expansion subtrees. The visitor assumes this precondition and performs no graph validation. If an enabled replacement does not fit, consider the legal parent forms before committing to one. Never silently use the original node. The [container diagnostic](Diagnostics.md#checking-array-replacements) and [selection examples](Algorithm.md#selecting-after-desugaring) cover both cases.

### Delegate output to C++

For a custom header or a different namespace layout, an application can extend the [Workflow example](Workflow.md#printertxt) with these declarations.

```text
format Module;
format NamespaceDeclaration.declarations;
```

`format` always requests a C++ override. The first declaration delegates the complete node, including derived instances. The second delegates the repetition identified by that field. Its caller still emits the surrounding syntax. If several repetitions share a field and the decision spans them, delegate the containing node. Both forms generate [typed virtual members](#implement-a-format-override). They apply only to nodes that survive desugaring.

## Select syntax from the shape of the AST

Work from the selected entry. For ordinary parser-produced trees, test that printing and parsing under that entry recovers the [effective target](Algorithm.md#what-counts-as-a-solution) after lexing, parser priorities, AST assembly and public decoding. Compare concrete classes, enum and token values, absent fields, children and ordered lists. Ignore object identity, input positions and discarded layout. Account for declared `<-` redirections, `desugar` transformations and any uniquely determined list suffix. Compiler caches have no grammar spelling of their own.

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
| `NAME:f` | Emit the stored spelling. For `@escaping` read the prepared raw member. Keep the entire [field](#print-compiler-built-spellings) intact even if it spans several tokens. |
| `R:f` | Match the child under `R` at this call site. The same child type can have different legal spellings under another rule. |
| `[S]` or alternatives | Test complete paths. A skipped path must explain every remaining field, including defaults. |
| `{A ; B}` | Consume each list in order. Match separators and later captures against the same cursors. Require every list to be exhausted. |

For example, `["=" Expr:value]` is determined by the presence of `value` if no other path writes it. In `{XInstruction:prologs | XComment:prologs}` the next child's class selects the arm. In [InstanceQuery](Algorithm.md#accumulate-the-whole-objects-writes), three nested rules collectively explain the tokens and options of one `PrimaryQuery`. Applying the tests to the innermost rule alone would lose `//@slot:` from `//@slot:Button.ok`.

A list split is automatic when **only one** partition satisfies all captures. For `{A:items} [B:items]` with disjoint classes and [a unique suffix position](Algorithm.md#a-list-with-a-distinct-final-item), reserve the surviving `B` for the end after expansion. Compare the reparsed list with this planned order. For example, an [implicit constructor](Workflow.md#an-implicit-constructor-after-a-state-machine) can follow a raw state machine in memory. Preserve the order of all ordinary declarations. A move required by the grammar still happens when it separates the replacements of a single origin.

A repeatable output path that advances no field or cursor, such as `{","}`, cannot obtain a count from the AST. The compiler reports it instead of generating a nonterminating loop.

### Print compiler-built spellings

A compiler can construct `WfFloatingExpression("2")` directly. Keep `2 of (::system::Double)` when printing GacUI's typed value. The parser will read `2` as an integer literal, and `of` supplies its expected type. Likewise, `WfIntegerExpression("-7")` can print as `return -7;` even though the source grammar gives the sign its own operator.

Emit the [stored spelling](Generation.md#printing-a-stored-spelling) as one field, including names such as `<prop>Name`. No opt-in, origin test or special declaration is needed. Choose grouping from the AST. For example, a [unary minus](Workflow.md#printing-compiler-built-trees) under `of` needs parentheses. A sign stored inside an integer token does not create a unary node. Tokenization cannot supply the missing parentheses or correct the resulting binding.

The four [`XText` clauses](../../../Source/Xml/Syntax/Syntax.txt#L5) differ only in the token kind of the same field. Merge their identical output actions. `XmlPrint(Text("a b"))` writes `a b` once, even though the lexer reads two names. Empty and whitespace-only text also pass through unchanged. Use `WriteXSubNode` to print the text on its own.

Test the requested spelling and ranges for these cases. Reparsing a number can change its AST class and a synthetic name can prevent parsing altogether. A lexer mismatch never licenses a different syntax plan.

### Keep the caller's rule and the tokens that can follow

In the [Workflow sample](Workflow.md#expressions), `_Exp0` builds `SetTestingExpression`. Its element and collection each require `_ExpPrimitive`. Test the body against the rule at the call site. The same membership test fits as the left operand of `and` but needs parentheses as the element of another test.

| Requested tree | With optional grouping off | Reason |
| --- | --- | --- |
| `And(In(a,b),c)` | `a in b and c` | The left operand of `and` reaches `_Exp0`. |
| `In(a,And(b,c))` | `a in (b and c)` | The collection cannot take a bare `and`. |
| `In(In(a,b),c)` | `(a in b) in c` | A bare test cannot supply a primitive. |
| `In(a,Call(f,b))` | `a in f(b)` | A call already supplies a primitive. |

This [operand rule check](Algorithm.md#grouping-by-operand-rule) suffices for an isolated precedence ladder. The enclosing syntax still matters when the same token can serve as a delimiter, as in [`let ... in (...)`](Algorithm.md#beyond-that-fragment).

A priority can also force **one wrong tree**. In the [preferred optional grammar](../../../Test/Source/IfElsePriority/Syntax/Syntax.txt), `+["else" Stat:elseBranch]` lets the inner `if` take the `else` in `if cond then if cond then do; else do;`. To attach it to the outer `if`, the inner statement must leave the suffix available. A grouping rule that returns the original statement can protect it. Braces that construct a `BlockStat` change a target that had no block.

## Choose between equivalent spellings

First keep only legal plans for the same effective AST, formatting and context. Include visible tokens introduced by hints and lexical rules. Apply [local preferences](#mark-the-choice-in-syntaxtxt) and the [optional default](#choose-whether-to-print-an-optional) while the source choices are still known. Merge plans with identical output operations, child requests, layout and range markers. Distinct surviving choices of punctuation or field mapping still need a policy.

### Minimize transparent grouping

A clause such as `"(" !Expr ")"` returns the same object with no new fields or assignments. This is the evidence that the printer can use it for grouping. A clause that creates a parenthesis node, or modifies the reused object, does not have that property.

First account for explicit output and `wrap class`. For a [precedence ladder](Algorithm.md#grouping-by-operand-rule), follow bare reuse edges from the requested rule. Use a direct body if reachable and no group was requested. Otherwise, take one legal grouping path that admits the body inside. One pair satisfies both a style request and a grammatical need. Repeat with the operand rules of that body.

| Tree with optional styling off | Output | Reason |
| --- | --- | --- |
| `Mul(Add(a,b),c)` | `(a + b) * c` | The sum needs protection in this operand. Extra pairs around `a` or `b` do nothing. |
| `Sub(Sub(a,b),c)` | `a - b - c` | The left rule admits another subtraction. |
| `Sub(a,Sub(b,c))` | `a - (b - c)` | The right rule requires grouping. |
| `And(And(ready,In(x,xs)),enabled)` | `ready and x in xs and enabled` | Both occurrences of `and` admit their operands directly. |

Grouping an ancestor cannot change a child's operand rule. This is why the [local decision](Algorithm.md#choosing-the-fewest-grouping-pairs) minimizes the number of pairs in the ladder. Outside it, even an identity group can interact with its caller. Workflow's `{a (b)}` can be two arguments or a single call. `{a; b;}` keeps the boundary clear.

### Recognize the supported AST domain

The [first version](README.md#future-versions) rejects printer generation for any input AST containing an `@ambiguous class`, even one unreachable from the chosen entry. For example, [GenericAmbiguity](../../../Test/Source/GenericAmbiguity/Syntax/Ast.txt) can return an `ExprToResolve` for `a++`. This check happens at generation time. No candidate is chosen or printed.

Several clauses can still construct the same ordinary class. Use the choices below to decide which spelling to emit. A grammar without ambiguity nodes can also accept competing interpretations of a proposed spelling. Exercise those cases in the [acceptance tests](README.md#acceptance).

## Resolve choices that need an author

Re-run ParserGen after adding an entry. It checks reachable decisions after switch specialization. A choice shared by several callers is reported at its original source location with the relevant callers. A report can include a small AST, the condition under which the alternatives compete and both possible outputs. Fix the indicated decision, then generate again.

### Mark the choice in Syntax.txt

Put `@prefer` at the choice that admits several safe spellings. It survives in the printer's view of the grammar and disappears before parser construction. For example, if both keywords create the same node, mark the preferred clause.

```text
StopRule
    ::= "stop" as Stop
    ::= @prefer "end" as Stop
    ;
```

Both keywords parse as `Stop`. Printing `Stop` emits `end`. The marker immediately after `::=` covers the entire clause, including any alternatives it contains. Group a choice with parentheses to mark its first arm, as in `(@prefer "end" | "stop")`.

For a [Workflow constructor](Workflow.md#constructor-separators), the choice is inside one clause. Here `A` stands for `_CtorFragment:arguments`.

```text
"{" [A ({A} | @prefer {";" A} ";")] "}"
```

For two arguments the marked arm selects the spelling with semicolons. The [printer-only separator](#emit-tokens-and-separators) in the full example supplies the space in `{a; b;}`. The enclosing optional still disappears for an empty list.

A repeated choice such as `{@prefer _StateInput:inputs | _StateDecl:states}` makes a fresh decision on each iteration. It prints all available inputs before states when both orders are legal. The preference supplies an order, never an iteration count.

**One connected tree of `|` operators allows at most one arm marker.** Parentheses can change the shape of the tree. They do not start another choice. The examples use `A`, `B`, `C` and `D` as shorthand for syntax expressions.

| Syntax | Result |
| --- | --- |
| `A \| @prefer B \| C` | Prefer `B` over both `A` and `C`. |
| `(A \| @prefer B) \| C` | Same choice and preference. |
| `A \| (@prefer B \| C)` | Same choice and preference, even with a different binary tree. |
| `((A \| @prefer B) \| @prefer C)` | Invalid. Both markers belong to one choice. |
| `(A \| @prefer B) D \| @prefer C` | Valid. The sequence with `D` separates the two choices. Prefer `C` outside and `B` inside. |
| `(@prefer (A \| B) \| C)` | Prefer the subset `A` and `B`. Use `C` only if neither can complete safely. |

A preference gives no order within a subset. In the last example, if `A` and `B` still give distinct equally eligible plans, ParserGen reports [`PrinterChoiceRequired`](Diagnostics.md#invalid-or-insufficient-markers). Adding another marker inside the subset would violate the same one-marker rule. When the grammar permits it, put `A | B` in a separate rule to give it an independent preference.

Resolve independent choices from the outside in. A rule can have at most one preferred clause. A marker immediately after `[` controls the optional. Neither counts as an arm marker. A preference cannot override a required field or change a parser priority. See the [selection algorithm](Algorithm.md#applying-printer-preferences).

### Choose whether to print an optional

For `[S]`, **omit the optional by default** when both paths are safe and taking it leaves the same effective fields and list positions as skipping it. This test applies to the actual node. A body that captures data on other nodes may have no effect on this one.

| Syntax | No base types | One base type `B` |
| --- | --- | --- |
| `[":" {_Type:baseTypes ; ","}]` | `class C {}` | `class C : B {}` |
| `[@prefer ":" {_Type:baseTypes ; ","}]` | `class C : {}` | `class C : B {}` |
| `[":" _Type:baseTypes {"," _Type:baseTypes}]` | `class C {}` | `class C : B {}` |

The first two rows illustrate the [earlier Workflow grammar](Algorithm.md#the-optional-colon) with and without a printer preference. They accept the same inputs. The third row is the [current `_ClassBody`](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt#L95-L97). Workflow also requires a first call after the colon in [`_Constructor`](Workflow.md#declarations). Both `class C : {}` and `new () : {}` fail during parsing. Adding `@prefer` cannot bring back either spelling. See [why neither grammar needs a printer diagnostic](Diagnostics.md#an-optional-with-no-evidence).

`[@prefer (";" | ",")]` prefers presence and leaves the punctuation choice open. Write `[@prefer (";" | @prefer ",")]` to prefer both presence and the comma. In `[(";" | @prefer ",")]` the inner marker alone cannot force the outer optional to appear. The parser's `+[]` and `-[]` still rank competing parses. They supply no printing preference.

### Supply a policy or retain more data

| Lost information | What a preference cannot recover | Remedy |
| --- | --- | --- |
| Relative order of `inputs` and `states` in a Workflow state machine | Both orders contain the same tokens. Each list preserves only its own order. | Mark the input arm with `@prefer` for canonical order. Store a single ordered sequence to recover the original interleaving. |
| Split point in `"(" {Item:items ; ","} ";" {Item:items ; ","} ")"` | For `[a]` both `(;a)` and `(a;)` are legal. The two loops share a field with no alternative arm to mark. | Store the split or implement a whole-node override. |
| Uncaptured `NAME` in `"let" NAME "=" Expr:value` | The identifier could have any spelling. | Capture `NAME:name` or provide the name from application data. |

An override can establish a canonical output. Recovering the original order or spelling requires storing that information somewhere. A predicate by itself only returns a boolean.

## Understand the limits of checking

ParserGen reports unresolved printer definitions during generation. The generated visitor reports an [impossible AST](Diagnostics.md#runtime-errors-for-unrepresentable-trees) when the caller supplies it. Even a static proof that a particular shape can never occur translates into a runtime check for that shape.

| Diagnostic | Phase | Reason |
| --- | --- | --- |
| `PrinterChoiceRequired` | Generation | A reachable target still has two distinct equally eligible plans. Resolve the choice with a preference, grammar edit or override. |
| `PrinterAnalysisIncomplete` | Generation | The compiler cannot establish a required automatic decision. Isolate the construct or provide an override. |
| `PrinterNoRepresentation` | Runtime | The supplied fields and children cannot fit the requested grammar position. Report the occurrence and its context. |

### Where static analysis stops

Consider a recursive family with two possible trailing preferred optionals. One takes `"else" Block` and the other takes `"else" Stat`. The first token is identical. If the following statement is `do;`, the inner block-only alternative can fail after consuming `else`. A test based only on the first token cannot prove which site wins. When the compiler cannot establish the relationship between the suffix languages, it reports `PrinterAnalysisIncomplete`. A bounded search finding no counterexample is insufficient.

The analysis covers supported structural decisions. For example, in Workflow, [`func () : T*`](Algorithm.md#beyond-that-fragment) can attach the star to the result type or to the function type. Use explicit disambiguating forms in the [type grammar](Workflow.md#types) and test both results. Generation does not certify every GLR continuation. Keep minimized counterexamples from the five target printers as regression tests.

### What can escape a generation-time check

Suppose a C++ override prints two Workflow constructor arguments as `{a (b)}`. Every token is valid, but the parser can also read `a (b)` as one call. ParserGen can reject that spelling in a generated plan. It cannot see the same mistake inside the override. Test the override with this input and check that `{a; b;}` returns two arguments.

- The compiler cannot inspect a C++ predicate, override, encoder or resolver. It can generate both safe outcomes of a predicate. If safety depends on proving what the predicate returns, it cannot assume that result. An override owns its declared scope. Generated children and exposed default implementations still undergo validation.
- A missing operand, an invalid enum or a bare `return` where `try` requires a block can trigger `PrinterNoRepresentation` at runtime. Cycles and shared nodes violate the input precondition. Neither the escape pass nor the printer checks for them.
- Actual spellings can interact at runtime. Tokenization can add discarded separators to a fixed plan. An unrepairable spelling is written as requested, even when it cannot be parsed again.

Test custom code by printing a complete example, parsing it under the same entry and comparing the effective tree after decoding. Also compare text when layout matters. Exercise both outcomes of each predicate, empty and singleton lists, nested overrides and the boundary between a custom child and its next sibling. There is no runtime search that repeatedly calls the parser to try different outputs.

## Use the generated C++ interface

### Include the visitor and choose an entry

For `<Parser name="Json">`, compile `Json_Printer.cpp` and include `Json_Printer.h`. The files use the parser-wide name. Every parser generates the same class name, `printer::PrinterVisitor`, inside its configured C++ namespace. The [three bootstrap printers](#print-parsergens-own-definitions) each have their own output scope.

| Parser | Generated visitor |
| --- | --- |
| JSON | `vl::glr::json::printer::PrinterVisitor` |
| XML | `vl::glr::xml::printer::PrinterVisitor` |
| Workflow | `vl::workflow::printer::PrinterVisitor` |

The generated formatter has the name from `class Name { ... }`. Without an options declaration it is an empty `<prefix>Formatting` type. The prefix is the entry AST group's `ClassPrefix`, or the parser name if there is no single nonempty prefix. Public fields keep their names and defaults. `string` maps to `vl::WString` and a DSL enum becomes a scoped C++ enum. Internal fields stay in the visitor.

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
        const JsonFormatting& formatter = {}, const vl::WString& baseIndentation = {},
        bool indentFirstLine = false);

protected:
    virtual bool IsEmpty(const JsonFormatting& formatter, vl::Ptr<JsonArray> node) = 0;
    void PrintJValue(vl::Ptr<JsonNode> node);
};
```

For every exported rule `R`, `WriteR` takes the inferred node type and a caller-owned `vl::glr::ParsingWriter&`. Rule names retain leading underscores, so `_Module` generates `Write_Module`. The optional arguments select formatting, base indentation and whether to indent the first line. Set `indentFirstLine` to start with [indentation pending](#place-line-breaks-and-indentation) without writing a newline. The default allows inline output. Subsequent breaks use the same base indentation in either mode. The writer owns the output position, code index, recorder and range policy. For disjoint entry results with a common base, `Write` also dispatches on that base with the same writer and layout arguments. For example, the three XML entries cover `XmlNode`. If two entries admit the same concrete class, call the desired rule explicitly.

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
format Array.items;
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
| `Literal(text)`, `Space()`, `Indent()` | Submit a token, explicit space or line break. `Indent()` has the same deferred indentation semantics as an enabled `@indent`. |
| `PrintR(child)` | Print a child under the named rule. Normal dispatch applies, including this override for nested arrays. |
| `Format…Default(node)` | Execute the generated body in the current scope and open range, bypassing just this override. Available only when the compiler can derive a complete default. |
| `PrintModuleDeclarations(node)` and other generated list helpers | Print the planned sequence in the parent context. For custom gaps, use the selected item plans and their origins. |

A whole-node declaration such as `format Module;` generates `virtual void FormatModule(const WfFormatting& formatter, vl::Ptr<WfModule> node) = 0;`. The [custom header example](Generation.md#the-generated-printer-visitor) calls `FormatModuleDefault` or writes the header and reuses `PrintModuleDeclarations`. Where a choice prevents generating a default, the usable child printers remain available. Calling the public entry again on the same node would restart dispatch.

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

### Print XML content

Keep `XmlPrintContent` as a handwritten loop. Export `XSubNode` in the [XML definition](Examples.md#xml) and call `WriteXSubNode` once per child.

```cpp
// In vl::glr::xml
void XmlPrintContent(Ptr<XmlElement> element, ParsingWriter& writer)
{
    XmlEscapeVisitor().InspectInto(element.Obj());
    printer::PrinterVisitor visitor;
    for (auto child : element->subNodes)
    {
        visitor.WriteXSubNode(child, writer);
    }
}

void XmlPrintContent(Ptr<XmlElement> element, stream::TextWriter& output)
{
    ParsingWriter writer(output, false);
    XmlPrintContent(element, writer);
}
```

Prepare the whole element once, including the [attributes whose raw spellings are refreshed](Facts.md#xml). Each generated call completes its own tokenization check. The same writer advances across calls without inserting anything between them. Only printed children receive output markers. An empty list emits nothing. The parent, its tags and attributes receive no output ranges.

For `Text("a"), Text("b")` the result on a fresh writer is `ab` with ranges `[0,0]` and `[1,1]`. Printing the enclosing element achieves the same adjacency inside the tags with `{XSubNode:subNodes ; @@!}`.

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

- A grouped node includes its parentheses. Reuse does not open a second range. A replaced node covers its replacement. An array expansion covers its first through last replacement in final output order. Its range includes separators and any [intervening siblings](Algorithm.md#a-list-with-a-distinct-final-item) after a required move.
- Joining [adjacent XML text](Examples.md#adjacent-xml-text) with `@@!` can put markers inside a single lexer token. A piece that emits zero characters has no inclusive range. Consume its markers without assigning a range or notifying the recorder. A [stored spelling](#print-compiler-built-spellings) such as `-7` has one field range covering both characters.
- For escaped tokens both members refer to the complete encoded spelling. With XML field redirection, the opening occurrence belongs to `name` and the closing occurrence to `closingName`. A field without an output occurrence gets no new range. Input token kinds and token indices remain separate from positions.
- The recorder receives nodes only. The writer handles the [token markers](Generation.md#output-and-positions) directly. Each node in the input tree occurs once.

## Errors in printer definitions

A file can parse and still be an invalid printer. Check each rule at the earliest stage that has enough information. Report the original file, span and error name. For conflicts, point to the earlier declaration too. Give a [witness](Diagnostics.md#finding-a-witness) when a particular tree exposes the problem. A malformed declaration needs no witness.

### Check the syntax before erasing hints

Use the grammar itself for restrictions that need no lookup. Report a syntax error at the unexpected token for `printer R;` without `@public`, a fallback without a guard (`printer R {} * {}`), a second fallback, a nested formatter class, `wrap C;` without `class`, or `C.a <- C.b;` without `local`. A condition on a lexical action is not part of the notation. In a pattern, `@@COMMA(flag)` instead matches the context token named `flag` after the insertion.

Walk the annotated `Syntax.txt` tree before rewriting. Mark a hint as having no parser syntax, look through `PreferredArm` and combine the surviving parts of each sequence. A sequence of consecutive hints may disappear inside a larger sequence. Check the enclosing **required position** before collapsing its children. This preserves the location of a disappearing arm.

| Diagnostic | Reject | Example |
| --- | --- | --- |
| `PrinterEmptyAfterErasure` | Erasing hints empties a whole clause, an alternative arm, an optional body (including `+[]` and `-[]`), a loop body, a switch push body or an explicitly supplied switch branch body. | `("x" \| @@!)`, `[@indent]`, `{@@! ; ","}` |
| `PrinterInvalidPreference` | An arm marker has no competing arm or covers the whole choice. A clause marker has no competing clause. A marker on a lone loop body cannot determine a count. | `(@prefer (A \| B))`, `{@prefer A}` |
| `PrinterDuplicatePreference` | Two preferred clauses in a rule or two arm markers in a [connected alternative](#bind-a-preference-to-its-choice), even across parentheses. | `((A \| @prefer B) \| @prefer C)` |
| `PrinterUnbalancedIndent` | A pop has no matching push in the same path, or a push escapes a clause, arm, optional, loop body or separator. | `{@indent_push A:items} @indent_pop` |
| `PrinterIndentConditionMismatch` | The paired conditions differ after resolving the active defaults. Check each possible layout when binding is complete. | `@indent_push(x) A @indent_pop(y)` with distinct flags |

Allow a **whole separator consisting of a sequence of hints**. For `{A:items ; @indent @indent}` the parser sees `{A:items}`. Remove the introducing semicolon too. A separator containing an alternative still needs parser syntax in every arm. Reject `{A:items ; ("," | @@!)}`. An explicitly empty switch branch such as `?(s: ;)` remains legal wherever the original grammar allows it.

Keep erasure distinct from matching the empty string. A surviving `{A:items}` can match zero items and still supplies parser syntax in an arm. When specializing switches, repeat the check before collapsing a retained branch that has lost its last parser symbol but still contains hints. Skip disabled branches. Run [ordinary syntax validation](../../SyntaxValidation.md) on the erased grammar, including after switch specialization. For example, a trailing hint cannot hide `NegativeOptionalEndsAClause` in `A -[B] @indent`. Keep the existing errors for clauses, optionals and loops that can expand to an empty sequence.

### Bind declarations and entries

Collect declarations before checking uses. A parser-only build checks hint erasure and the resulting syntax. It can omit printer binding, layout checks and reverse analysis.

| Diagnostic | Reject |
| --- | --- |
| `PrinterAmbiguousClass` | Any class marked `@ambiguous` in the input AST definitions, including unused groups and classes covered by `format`. See [future versions](README.md#future-versions). |
| `PrinterMissingEntry` | A supplied printer definition has no `@public printer` entry. Tutorial snippets that show only a layout need an entry in the complete file. |
| `PrinterDuplicateDeclaration` | A second formatter class, global block or `discard` declaration. Also reject repeated type names, enum items within one enum, formatter fields, predicates, or the same source rule twice in one list or across declarations. Combine export and layout as `@public printer R { ... }`. |
| `PrinterUnknownRule` | A `printer` name is not a source syntax rule. An AST class name by itself or a generated specialization name does not identify one. |
| `PrinterInvalidEntry` | An exported rule is partial, produces no node or has no usable default specialization. Internal calls can still use partial rules. |
| `PrinterUnreachableTarget` | No entry can reach the named layout or application hook after [mapping source rules](#bind-rules-before-switch-specialization). Check all specializations, enabled replacements and generated child calls before reporting it. |
| `PrinterUnknownMember` | An AST selector names a missing class or field. Resolve inherited fields and use the declared grammar field name for `@escaping`. |
| `PrinterNameConflict` | A use has more than one meaning, a user type redefines `bool` or `string`, or generated C++ declarations would collide or be invalid. For example, a predicate and a boolean field cannot both supply the same guard name. |

Scope keywords by the [definition grammar](#lexer-for-printertxt). `printer wrap { ... }` can name the rule `wrap`, and `(local)` can name a token. A match against several declarations of different roles is an error only if the use cannot distinguish them.

### Check settings and guards

| Diagnostic | Reject |
| --- | --- |
| `PrinterInvalidFieldType` | A formatter field type other than `bool`, `string` or a declared enum. |
| `PrinterInvalidDefault` | A missing enum item, a non-boolean default for `bool`, a non-string for `string` or an invalid escape in a string value. Defaults are literals. |
| `PrinterUnknownName` | An unknown option, internal field, predicate or enum item at its use site. |
| `PrinterReadOnlyField` | An assignment to a public option. Only `internal var` is writable. |
| `PrinterInvalidAssignment` | The source is neither a compatible field nor a literal of the target type. Predicates are tests. They cannot be copied into a field. |
| `PrinterInvalidGuard` | A bare non-boolean test, a comparison other than an enum field with one of its items, or a non-boolean operand of `!`, `&&` or `\|\|`. |
| `PrinterInvalidFlag` | A condition on a syntax hint, `indent` or `desugar` fails to name a boolean field. A `wrap class` test can also name a declared predicate. |
| `PrinterInvalidPredicate` | A predicate has no node at its use site, has no uses from which to infer its parameter, or its uses have no common AST base. |

For example, with `enum Mode { Auto, Inline }` and a field `var Auto : Mode = Inline;`, the assignment `mode = Auto;` to an internal `Mode` field is ambiguous. Report `PrinterNameConflict` and suggest renaming the field. In `mode == Auto` the right side is always an enum item.

Assignments run in order. A guard that sees a value set in the common block is legal even when its result is predictable. An empty matching branch can deliberately stop later branches. A branch can override common settings.

### Check local field redirection

For each source rule, collect all `local C.target <- C.source;` statements together before examining either end. Apply them only to direct uses in that invocation. A helper inlined by the compiler still owns its own captures.

| Diagnostic | Reject |
| --- | --- |
| `PrinterInvalidRedirectScope` | A redirection in the global block, a guarded branch or a fallback. Only a named rule's common block supplies a fixed local mapping. |
| `PrinterInvalidRedirectField` | The two fields cannot belong to the same current node, their token roles are incompatible, they are different enum types, or either is a node or array. |
| `PrinterUnusedRedirect` | The rule never directly uses the target on an applicable class. A child or a reused rule reading the field does not count. A single direct use in one arm is enough. |
| `PrinterDuplicateRedirect` | Two declarations target the same field of the same node, even if the sources agree. |
| `PrinterRedirectChain` | A field is both a source and a target in the same mapping. This includes self-redirection, chains and cycles, independent of declaration order. |

```text
printer R
{
    local N.a <- N.b;
    local N.b <- N.c;
}
```

Report `PrinterRedirectChain` at the second line mentioning `N.b` and point to its first use. To read `c` for both fields, write `local N.a <- N.c;` and `local N.b <- N.c;`. Sharing a source is legal. The [XML example](#redirect-a-field-and-prefer-a-spelling) uses a redirect for `closingName` and `@@!` between children. Both remain local to the selected syntax.

### Check layout and token rules

Check literal spellings against the **target** lexer during generation. This validation covers declarations written by the printer author. The final [tokenization check](#choose-a-discarded-separator) has a different job and never rejects a tree because of field text.

| Diagnostic | Reject |
| --- | --- |
| `PrinterInvalidDiscard` | The explicit `discard` spelling is empty or fails to match exactly one complete discarded token. If no declaration is present and a space is unsuitable, simply disable automatic insertion. |
| `PrinterInvalidWhitespace` | `newline` lacks a line break, `indent` names a non-string field, or a constant line ending or nonempty indentation unit is not entirely discarded whitespace. Check caller-supplied units when used. An empty indentation unit is legal. |
| `PrinterConflictingDirective` | Two `newline` settings, two `indent` settings or duplicate `wrap class` requests for the same class in one block. A nested layout or a selected branch can override its defaults. |
| `PrinterUnknownToken` | A token name in a hint, action or pattern is absent from the target lexer. |
| `PrinterInvalidEmission` | A named output token has no unique fixed nonempty spelling, or a quoted insertion does not lex as one whole nonempty token. Use `@@" "` for variable-width whitespace. |
| `PrinterInvalidPattern` | A context refers to discarded tokens or a quoted word fails to match exactly one visible token. An action without context, such as `@@!;`, cannot select a gap. |
| `PrinterInvalidLocalRule` | A `local` lexical pattern occurs in the global block. There is no producing rule to restrict it to. |
| `PrinterDuplicatePattern` | Two actions in the same block have identical context, side and locality after expanding two-sided actions. The second action can never win. |
| `PrinterInvalidWrap` | The named class has no legal identity grouping in a required position. Report the requesting directive and operand rule. |
| `PrinterInvalidInsertion` | A visible insertion is known to contradict the selected grammar, for example an extra unmatched closing delimiter on the only path. |

Ordered overlaps serve a purpose. Place `"return" @@! ";";` before `"return" @@" ";` to suppress just one case. A shared `local` operator list can mention operators emitted by different rules. No single rule has to emit the whole list. A disabled hint, two `@indent` operations requesting a blank line and an explicit `@@!` next to a separately editable gap all have defined behavior.

### Check expansions, overrides and selection

| Diagnostic | Reject |
| --- | --- |
| `PrinterInvalidDesugar` | The selected field is neither a node nor an array of nodes, or multiple replacement declarations can apply to one concrete owner, including through inheritance. |
| `InvalidDesugarContainer` | An array replacement can reach a scalar parent field or a destination array that cannot hold its elements. Show the [path to the owner](Diagnostics.md#checking-array-replacements). |
| `PrinterInvalidOverride` | A field override cannot identify one repetition, for example a scalar field or a list split between two loops. Delegate the containing node if the decision spans several loops. |
| `PrinterConflictingOverride` | Multiple declarations claim the same node or repetition on the same concrete class. Check derived classes and generated method names too. |
| `PrinterMissingSpelling` | A reachable, uncaptured token such as `NAME` has no fixed spelling and no override supplies it. A conditional literal such as `'printer'` supplies its own spelling. |
| `PrinterNoProgress` | An output loop can repeat without consuming any AST data, or a recursive emission can repeat on the same data without satisfying a grouping request. For example, `{","}` stores no count. |
| `PrinterChoiceRequired` | Distinct output plans remain tied for one reachable tree and context after applying preferences. Show the [competing outputs](Diagnostics.md#what-the-author-sees). |
| `PrinterAnalysisIncomplete` | The generator cannot establish a structural decision it needs, such as the split of correlated lists. Identify the unsupported dependency and the smallest scope that can take a `format` override. |

Check remaining generated children and any exposed default body even when an override owns a decision. C++ checks whether the application implements its abstract methods.

### Distinguish bad definitions from bad input

- **Generation.** A contradiction in the definition fails generation even if the sample tree never exercises it. Report missing decisions only for reachable generated code.
- **Printing.** A valid definition can receive a structurally impossible tree. Report `PrinterNoRepresentation` with the entry and field path, for example a bare `return` where the protected body of `try` requires a block or an enabled nonempty [array expansion at the root](Diagnostics.md#checking-array-replacements). An error in one tree does not invalidate the definition.
- **Tokenization.** If separators cannot preserve the requested token sequence, write the committed plan unchanged. This includes [stored spellings](#print-compiler-built-spellings) and standalone XML text. No syntax retry or spelling diagnostic follows.
- **Caller precondition.** Pass a tree without cycles or shared nodes. Escaping and printing can assume this directly.
