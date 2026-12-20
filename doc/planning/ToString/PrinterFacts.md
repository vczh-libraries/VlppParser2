# JSON and XML printer behavior

## JSON

[`<VlppParser2 repo>/Source/Json/Syntax/Syntax.txt`](../../../Source/Json/Syntax/Syntax.txt) limits `JRoot` to objects and arrays. The `JsonPrint` and `JsonToString` entry points in [`<VlppParser2 repo>/Source/Json/GlrJson.cpp`](../../../Source/Json/GlrJson.cpp) accept any `JsonNode`, including a single string, number or literal.

`JsonParse` replaces the token text of string values and object keys with decoded characters. Printing quotes and escapes both again. For example, `["\u0041",1.00]` prints as `["A",1.00]` with default options. Number tokens retain their spelling.

With `crlf` and `compact` enabled, each nonempty container stays on one line if every immediate item or field value is a scalar or an empty container. A nonempty child forces its parent onto multiple lines even when the child itself fits on one line.

| Input | Containers printed on multiple lines |
| --- | --- |
| `[1,{},[]]` | None |
| `[1,{"x":2}]` | The outer array |
| `{"x":[[1]]}` | The object and the outer array |

Empty containers always print as `[]` or `{}`. With `crlf` alone, every nonempty container expands. `spaceAfterComma` applies only between entries on the same line. `spaceAfterColon` applies in both layouts. [`<VlppParser2 repo>/Source/Json/GlrJson.h`](../../../Source/Json/GlrJson.h) declares the four flags and the indentation string, which defaults to two spaces.

## XML

[`<VlppParser2 repo>/Source/Xml/Syntax/Syntax.txt`](../../../Source/Xml/Syntax/Syntax.txt) maps four different token kinds to `Text.content`. The parse wrappers in [`<VlppParser2 repo>/Source/Xml/GlrXml.cpp`](../../../Source/Xml/GlrXml.cpp) merge adjacent text nodes and recover surrounding whitespace from the input before decoding entities. A single resulting text node can span several tokens. Whitespace alone between tags produces no text node.

`XmlPrint` and `XmlToString` write prologs and children in order without inserting whitespace. Each attribute has one leading space and a double-quoted value. An empty element prints as `<a/>` even for input `<a></a>`. Both tags of a nonempty element use `name`. The programmatic `XmlElementWriter` can build an element without setting `closingName`.

For `<p id='1'>a &amp; <b></b> c</p>`, the full output is `<p id="1">a &amp; <b/> c</p>`. The separate `XmlPrintContent` entry point writes only `a &amp; <b/> c`, retaining the spaces in the text nodes.

## Rule results and visitor coverage

[`<VlppParser2 repo>/Source/ParserGen/CompileSyntax_CalculateTypes.cpp`](../../../Source/ParserGen/CompileSyntax_CalculateTypes.cpp) computes a common AST base class across clauses, including results reached through `!Rule`. Several rules share that base while producing different sets of concrete classes.

| Syntax rule | Common AST class | Possible concrete results |
| --- | --- | --- |
| JSON `JLiteral` | `Node` | `String`, `Number`, `Literal` |
| JSON `JRoot` | `Node` | `Object`, `Array` |
| JSON `JValue` | `Node` | `String`, `Number`, `Literal`, `Object`, `Array` |
| XML `XSubNode` | `Node` | `Text`, `CData`, `Comment`, `Element` |

[`<VlppParser2 repo>/Source/Ast/AstCppGen_Classes.cpp`](../../../Source/Ast/AstCppGen_Classes.cpp) emits an `IVisitor` for each AST class with derived classes, with one `Visit` overload per direct subclass. A deeper hierarchy requires following those subclasses to reach every leaf.

In [`<VlppParser2 repo>/Source/Json/Generated/JsonAst.h`](../../../Source/Json/Generated/JsonAst.h), `JsonNode::IVisitor` covers all five results of `JValue`. In [`<VlppParser2 repo>/Source/Xml/Generated/XmlAst.h`](../../../Source/Xml/Generated/XmlAst.h), `XmlNode::IVisitor` also covers `XmlDocument` and `XmlInstruction` beyond the four results of `XSubNode`. The standalone classes `JsonObjectField` and `XmlAttribute` have no entry in either visitor.
