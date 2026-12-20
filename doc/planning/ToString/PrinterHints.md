# Printer generation and rendering

This design describes what the compiler supplies for the [JSON and XML programs](Examples.md). The [language and Prelude](MiniHaskell.md) define the functions available to their authors.

## One printer per program

The compiler registers the following built-in class.

```haskell
class Printable 'f 'a where
    print :: 'f -> 'a -> Doc
```

One printer program defines one family of `print` overloads. Check the explicitly declared signatures together. The first argument must be the same formatter struct throughout the program. Its name has no special meaning. An empty `XmlFormatting` works just as well as a struct with options. The second argument selects a concrete AST class after expanding any rule names. The result is always `Doc`.

For each concrete class in the program's AST, require exactly one implementation. A signature with `@generated` asks the compiler to supply the body. A signature without it needs DSL equations. Several equations under the same signature are one implementation. Report missing implementations, duplicate implementations and inconsistent formatter types at generation time.

For an abstract argument such as JSON `Node`, the compiler supplies dispatch through the existing C++ `IVisitor` interfaces. Follow intermediate abstract classes down to the leaves. The call `print f node` works for a variable of type `Node`, including inside a partially applied function such as `Select (print f) xs`. The author does not write an extra `Node` overload. Also check standalone concrete classes such as `ObjectField` and `Attribute`, which have no entry in the node visitor.

## What `@generated` requests

In the AST argument position of an `@generated` declaration, a rule name selects the concrete results of that rule. Collect the types created by its clauses and follow result reuse through `!Rule` until the set stops growing. Count a class only once within a declaration. A reference such as `JValue:value` fills a field and leaves the enclosing result type unchanged.

| Program | Declaration or DSL body | Concrete overloads |
| --- | --- | --- |
| JSON | `@generated` for `JLiteral` | `String`, `Number`, `Literal` |
| JSON | `@generated` for `JField` | `ObjectField` |
| JSON | DSL bodies | `Array`, `Object` |
| XML | `@generated` for `XText`, `XCData`, `XComment` | `Text`, `CData`, `Comment` |
| XML | `@generated` for `XAttribute`, `XInstruction`, `XDocument` | `Attribute`, `Instruction`, `Document` |
| XML | DSL body | `Element` |

Using `JValue` instead of `JLiteral` would also request generated implementations of `Array` and `Object`, colliding with the two DSL bodies. Both rules have the same common return type. See [rule results and visitor coverage](PrinterFacts.md#rule-results-and-visitor-coverage).

### Reversing clauses

Use the grammar, the concrete class and the fields available at print time to choose the output.

- Fixed terminals supply their literal spellings. A captured token supplies its field's spelling. A child reference calls `print` with the same formatter.
- Field assignments constrain the choice of clause. For `Literal`, the three values of `LiteralValue` select `true`, `false` and `null`.
- A repetition over a list visits its members in order and emits a grammar separator only between members. In `XDocument`, the dynamic type of each prolog selects the instruction or comment branch. Then print the root element.
- Distinct clauses can yield the same output. All four `XText` clauses emit the prepared spelling of `content`. They require one implementation of `print` for `Text`.

An `@generated` request must succeed. If the compiler cannot construct an output or several distinct outputs remain possible for the same input, report the rule, class and relevant clauses during generation. The author can clarify the rule or replace the generated request with a DSL body. For example, the XML program writes `Element` by hand to choose `/>` for an empty element and to use the opening name in both tags.

## Escaping and the C++ API

`@escaping token field;` gives the C++ AST a token named `fieldRaw` and a string named `field`. The grammar keeps the original field name. Parsing captures the token in `fieldRaw`. The API's post-parse visitor decodes it into `field`. Before printing, the API's visitor rebuilds the complete source spelling in `fieldRaw` from the current value of `field`.

For example, JSON string values and keys include their quotes in the prepared spelling. XML attribute values include double quotes, and comments and CDATA include their delimiters. The generated printer uses that spelling once. An ordinary JSON number keeps the original token text, including the trailing zeros in `1.00`.

The API maintainer owns those visitors. The generated parser and printer never invoke them implicitly. The wrapper can pass the resulting document to a text writer or collect the same stream into a string. JSON accepts any `Node`, including a scalar. XML exposes both whole-node printing and the separate `PrintContent` function.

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

Either form can take a single optional field name, as in `@@SPACE(spaceAfterColon)` or `@@" "(spaceAfterColon)`. Resolve the name against the formatter shared by the program's `print` overloads. The field must exist and have type `bool`. An omitted condition always emits the text. A false condition omits this hint and leaves lexical separation to the printer.

The hint controls only its own position. For instance, the XML lexer can distinguish the end of a quoted attribute from the following name even when no space separates them. The hint still prints a space there. Container layout that depends on the children belongs in an ordinary function such as `Items`.

## Rendering a document

A `Doc` is a lazy list of output operations. Concatenation preserves the intended boundaries across function calls. The same characters `1.2` can denote a single float or three requested tokens. Flattening the output into a string before checking the boundaries would lose that distinction.

The renderer consumes operations in order. It maintains the active indentation for `Line` and `Indent` and feeds the resulting spellings to the target lexer. A fixed terminal has a known ID. An ordinary captured token carries its ID and spelling. If a programmatically constructed token lacks an ID, use the grammar's terminal where available or identify the token by lexing its spelling.

For a spelling prepared by an API visitor that spans several tokens, lex the complete spelling to recover its constituent tokens, including discarded text. Preserve the original characters. This also covers a merged XML text field such as `a &amp; `. The lexer may group adjacent discarded spaces into one match. The boundaries that must survive are those of the retained tokens.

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

- Choose the fallback separator when the first discarded token has no fixed spelling. One candidate is a single space if it lexes as one complete discarded token. All four built-in lexers accept that spelling. An explicit `@@` hint only describes its own position.
- Specify how to select among several possible insertion points when one match spans many intended tokens. A separator must preserve the intended retained tokens after re-lexing.
- Define the full clause selection rules for more complex grammars, including switches, partial rules and ambiguity nodes. The examples exercise the ordinary cases and the diagnostics above.
