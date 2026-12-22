# Printer generation and rendering

This design describes what the compiler supplies for the [JSON and XML programs](Examples.md). The [language and Prelude](MiniHaskell.md) define the functions available to their authors.

## Visitor generation and coverage

The [visitor declaration](MiniHaskell.md#visitor-declarations) supplies everything needed to check a case. For example, the JSON program begins with

```haskell
@visitor PrintJsonVisitor
print :: JsonFormatting -> @return string
```

This declares the type `PrintJsonVisitor` and its constructor `print`. The visitor checker takes the constructor parameters in order, inserts one concrete AST class and appends the declared visit result. The same check works with any number of constructor parameters and any result type. It needs no knowledge of the names `print` or `JsonFormatting`.

| Case declaration | Effect |
| --- | --- |
| `@visit print :: JsonFormatting -> Array -> string` | Use the following DSL equations for `Array`. |
| `@generated print :: JsonFormatting -> JLiteral -> string` | Derive a case for each concrete result of the grammar rule. |
| `@discard print :: JsonFormatting -> Array -> string` | Generate a case whose entire body throws. This would replace the handwritten `Array` case in a visitor that deliberately rejects arrays. |

Require exactly one case per leaf of the parser's AST for each visitor, including standalone classes such as `ObjectField` and `Attribute`. Several equations under one `@visit` signature count as one case. An omitted case is an error. An explicit `@discard` satisfies coverage and throws only when reached. Both `@discard` and `@generated` take no equations.

Reject a mismatched parameter prefix or result, an unknown visitor, a missing or duplicate case, and an abstract class such as `Node` in a leaf declaration. The expression `visitor node` is valid when the variable has static type `Node`. The call selects one visitor instance. Its dispatch reaches the concrete case.

## Generated C++ and recursion

Generate one C++ class named by the identifier after `@visitor`. Its constructor stores the declared arguments. Its dedicated `result` member holds the value produced by a completed visit. The generated class implements the parser's [existing visitor interfaces](PrinterFacts.md#rule-results-and-visitor-coverage). In JSON, `print f` constructs a `vl::Ptr<PrintJsonVisitor>` and `(print f) node` invokes that instance.

For a JSON `Node`, call `node->Accept(this)` and let the concrete class select `Visit`. Forward intermediate abstract branches through their own visitor interfaces until a leaf is reached. For standalone leaves such as `JsonObjectField`, the generated class calls the corresponding case directly. Both paths return the declared result by value.

The following excerpt shows the result handling inside `PrintJsonVisitor`. Here `RenderArray` stands for the compiled body of the `Array` equation, which can visit children through the passed instance.

```cpp
JsonFormatting formatting;
vl::WString result;

explicit PrintJsonVisitor(const JsonFormatting& options)
    : formatting(options)
{
}

vl::WString Apply(vl::glr::json::JsonNode* node)
{
    node->Accept(this);
    return std::move(result);
}

void Visit(vl::glr::json::JsonArray* node) override
{
    auto value = RenderArray(formatting, vl::Ptr<PrintJsonVisitor>(this), node);
    result = std::move(value);
}
```

Evaluate a case into locals and assign `result` only after the expression finishes. For `[1,2]`, the first nested call returns `"1"` to the caller before the second writes `"2"`. The outer call finally stores `"[1,2]"`. No caller keeps a reference into the shared member. A throwing case propagates the exception without reading a previous result.

The expression `@visitor` denotes the current instance. A direct call can use `this`. A helper, partial application or coroutine that outlives the call keeps an owning `vl::Ptr<PrintJsonVisitor>`. See [visitor ownership](PrinterFacts.md#visitor-ownership). The call path in JSON is `Array` → `Items` → `Select visitor xs` → the child's case. Passing the instance through ordinary values handles indirect recursion without analyzing the call graph.

## What `@generated` requests

In the AST argument position of an `@generated` declaration, a rule name selects the concrete results of that rule. Collect the types created by its clauses and follow result reuse through `!Rule` until the set stops growing. Count a class only once within a declaration. A reference such as `JValue:value` fills a field and leaves the enclosing result type unchanged.

Expand the rule into leaf cases before checking coverage. The printer generator supplies a body for each case. In both examples the body builds a document from the clause and renders it to the declared `string` result. Each generated body goes through the same signature check as a handwritten case.

| Program | Declaration | Leaf cases |
| --- | --- | --- |
| JSON | `@generated` for `JLiteral` | `String`, `Number`, `Literal` |
| JSON | `@generated` for `JField` | `ObjectField` |
| JSON | `@visit` | `Array`, `Object` |
| XML | `@generated` for `XText`, `XCData`, `XComment` | `Text`, `CData`, `Comment` |
| XML | `@generated` for `XAttribute`, `XInstruction`, `XDocument` | `Attribute`, `Instruction`, `Document` |
| XML | `@visit` | `Element` |

Using `JValue` instead of `JLiteral` would also request generated implementations of `Array` and `Object`, colliding with the two DSL bodies. Both rules have the same common return type. See [rule results and visitor coverage](PrinterFacts.md#rule-results-and-visitor-coverage).

### Reversing clauses

Use the grammar, the concrete class and the fields available at print time to choose the output.

- Fixed terminals supply their literal spellings. An ordinary captured token supplies its current spelling. For an `@escaping` property, encode its processed value as described below. A child reference visits the child using the current instance, equivalent to `@visitor child`.
- Field assignments constrain the choice of clause. For `Literal`, the three values of `LiteralValue` select `true`, `false` and `null`.
- A repetition over a list visits its members in order and emits a grammar separator only between members. In `XDocument`, the dynamic type of each prolog selects the instruction or comment branch. Then print the root element.
- Distinct clauses can yield the same output. All four `XText` clauses encode `Text.content.value` the same way. They require one implementation of `print` for `Text`.

An `@generated` request must succeed. If the compiler cannot construct an output or several distinct outputs remain possible for the same input, report the rule, class and relevant clauses during generation. The author can clarify the rule or replace the generated request with a DSL body. For example, the XML program writes `Element` by hand to choose `/>` for an empty element and to use the opening name in both tags.

## Printing escaped fields

For `@escaping var field : token;`, the generated printer reads `field.value` and sends its encoded spelling directly to the output document. Printing leaves [both AST tokens](PrinterFacts.md#escaped-fields) unchanged. The printer needs no preparatory walk over the AST.

The modifier identifies fields that need encoding. The grammar's C++ API supplies the encoding for each declaring class and property. For the [two example programs](Examples.md), reuse the behavior of the handwritten printers.

| Property | Complete output spelling |
| --- | --- |
| JSON `String.content`, `ObjectField.name` | Surround the result of `JsonEscapeString` with double quotes. |
| XML `Attribute.value` | Surround the result of `XmlEscapeValue` with double quotes. |
| XML `Text.content` | Use `XmlEscapeValue` without quotes. |
| XML `CData.content`, `Comment.content` | Use `XmlEscapeCData` or `XmlEscapeComment` to restore the delimiters and keep the body literal. |

For example, printing a JSON string edited to the empty value must emit `""`. Testing `ParsingToken::operator bool()` would treat this valid value as missing. Never fall back to `fieldRaw`. It can contain a spelling from before the edit or be absent on a node built by the caller. Likewise, a source token ID alone cannot determine how to encode a field. A merged XML text run can span multiple token kinds.

The public wrapper returns the resulting string or writes it to a text writer. JSON accepts any `Node`, including a scalar. XML exposes both whole-node printing and the separate `PrintContent` function.

An API can normalize an AST before printing. For example, a caller that builds adjacent XML text children and wants their contents joined can combine them in a C++ visitor or its own DSL code. The general printer has no XML-specific rule for adjacent children. See [XML character data](LexerFacts.md#xml-character-data).

## Formatting in syntax rules

Use `@@` for a printer hint. A single `@` followed by a name remains available for grammar keywords. The parser ignores the hint. A generated printer emits its text at that position in the selected clause.

```text
JField
    ::= STRING:name ":" @@" "(spaceAfterColon) JValue:value as ObjectField
    ;

XAttribute
    ::= @@" " NAME:name "=" ATTVALUE:value as Attribute
    ;
```

The JSON rule prints either `"x":1` or `"x": 1`. The XML rule supplies one leading space every time it prints an attribute, including the second attribute in `<a x="1" y="2"/>`.

### Choosing the text

Both forms identify one discarded token in the target grammar's lexer.

| Form | Check at printer generation time | Text to emit |
| --- | --- | --- |
| `@@NAME` | `NAME` is a discarded token with fixed, nonempty literal text. | The token's literal text. |
| `@@"text"` | Lex the decoded string before filtering discarded tokens. Exactly one complete discarded token must span the entire string. | The decoded string itself. |

For `discard SPACE:[ ]`, both `@@SPACE` and `@@" "` emit a single space. For `discard SPACE:/s+`, the named form has no unique spelling. Both `@@" "` and `@@"  "` are valid and preserve the requested number of spaces. An empty string, a retained token, an incomplete token, or multiple tokens fail validation.

### Formatter fields

Either form can take a single optional field name, as in `@@SPACE(spaceAfterColon)` or `@@" "(spaceAfterColon)`. In the JSON visitor the sole constructor argument is a `JsonFormatting` struct. Resolve `spaceAfterColon` against that argument and check that the field has type `bool`. A false condition omits this hint and leaves lexical separation to the printer. An unconditional hint always emits its text and requires no constructor argument, as in XML.

The hint controls only its own position. For instance, the XML lexer can distinguish the end of a quoted attribute from the following name even when no space separates them. The hint still prints a space there. Container layout that depends on the children belongs in an ordinary function such as `Items`.

## Rendering a document

A `Doc` is a list of output operations. `Render` takes one traversal of the [coroutine-backed document](MiniHaskell.md#evaluation-and-coroutines) and returns a complete string. Keep the source AST alive and stable during traversal. Visiting an edited node again reads its current fields.

Document concatenation preserves the intended token boundaries. Ordinary string concatenation loses that information. For example, `Fragment "1.2"` supplies a single BuiltIn-Workflow float. The document `Fragment "1" ++ Fragment "." ++ Fragment "2"` requests three tokens. The renderer must protect both boundaries.

Each child visit has already checked its own boundaries. `Fragment` lexes that finished child string in isolation to recover the intended tokens, including discarded text. Then the parent checks the combined stream. For example, the child string `"1"` can still interact with a following dot and digit. A fixed terminal has a known ID. An ordinary captured token carries its ID and spelling. If a programmatically constructed token lacks an ID, use the grammar's terminal where available or identify the token by lexing its spelling.

`Line` and `Indent` control layout. In a multiline JSON parent, apply the active indentation after each CRLF in a child fragment's discarded whitespace, ahead of the child's own indentation. This preserves the relative indentation of nested arrays and objects. Keep characters inside retained tokens intact. The XML visitor adds no indentation.

For an escaped field, establish token boundaries from the newly encoded spelling. For example, XML text with processed value `"a & "` produces `"a &amp; "`. Lex that complete output and preserve all its characters, including discarded whitespace. The lexer may group adjacent discarded spaces into one match. The boundaries that must survive are those of the retained tokens.

## When the printer can release buffered text

Keep the pending text together with the intended token IDs and boundaries. The lexer determines how much text must stay pending. A token can be accepted now and still grow when more characters arrive.

For example, consider the intended BuiltIn-Workflow tokens `INTEGER("1")`, `DOT(".")`, `INTEGER("2")`, and `SEMICOLON(";")`.

| Pending text | What the lexer knows about the first token |
| --- | --- |
| `1` | More digits can extend the integer. |
| `1.` | A digit could still complete a float. |
| `1.2` | The longest match is already a float. More digits can extend it. |
| `1.2;` | The semicolon closes the float. Its ID and length disagree with the intended integer. |

When a match crosses an intended boundary, insert a separator at a pending boundary and check the affected text again. For example, `1 .2;` preserves the four intended tokens. If separation fails, report the conflict. A discarded separator can itself participate in a longer match.

Release a prefix only when the lexer cannot extend it, its token IDs and extents agree with the intended output, and later separator insertions cannot change that decision. Keep any lookahead beyond the released prefix. At end of output, settle the remaining matches with the lexer's end-of-input rules. See [lexer behavior at print boundaries](LexerFacts.md).

## Decisions still open

- Specify how a conditional `@@` hint identifies its source when several visitor constructor arguments have a field of the same name.
- Investigate avoiding repeated string allocation and lexing in deeply nested printers. Any optimization must preserve the observable string result, indentation and token boundaries of each case.
- Define how a grammar's C++ API binds field encoders to generated `print` implementations. The `@escaping` declaration establishes the two token members and the parser assignment, leaving the encoding algorithm to the API.
- Choose the fallback separator when the first discarded token has no fixed spelling. One candidate is a single space if it lexes as one complete discarded token. All four built-in lexers accept that spelling. An explicit `@@` hint only describes its own position.
- Specify how to select among several possible insertion points when one match spans many intended tokens. A separator must preserve the intended retained tokens after re-lexing.
- Define the full clause selection rules for more complex grammars, including switches, partial rules and ambiguity nodes. The examples exercise the ordinary cases and the diagnostics above.
