# JSON and XML printer behavior

## Escaped fields

The [examples](Examples.md) and [generation rules](PrinterHints.md#printing-escaped-fields) use the following contract, which supersedes the [original sketch](README.md#background).

`@escaping var field : token;` declares one grammar property backed by two C++ members of type `vl::glr::ParsingToken` from [`<VlppParser2 repo>/Source/AstBase.h`](../../../Source/AstBase.h). The original spelling lives in `fieldRaw.value`. Callers read and edit the processed text in `field.value`.

| Stage | `fieldRaw` | `field` |
| --- | --- | --- |
| Generated parser and assembler | Capture the source token, including any quotes or delimiters. | Leave the token for post-processing. |
| Public parse wrapper | Preserve the captured spelling. | Copy the raw token, then replace only `value` with the decoded text. |
| Printing | Leave the original token untouched. | Encode the current value once, even when it is empty. |

The handwritten visitors in `JsonParse`, `XmlParseDocument` and `XmlParseElement` perform the second step. Calling a generated parser directly stops after the first step. The processed token keeps the source range, code index, token index and token kind even when decoding shortens the text.

The grammar still assigns `STRING:field`. The assembler generator in [`<VlppParser2 repo>/Source/Ast/AstCppGen_Assembler.cpp`](../../../Source/Ast/AstCppGen_Assembler.cpp) passes `&Class::fieldRaw` to `AssemblerSetTokenField`. For example, the single ID `JsonFields::String_content` maps to `String::content` in `JsonFieldName` and to `vl::glr::json::JsonString::contentRaw` in `JsonCppFieldName`. The grammar cannot assign `contentRaw` separately. The modifier applies only to token properties. A declared property that collides with the generated name is an error, including through inheritance.

An AST deep copy preserves both tokens. Reflection, traversal and fluent setters expose the processed property. The generated [JSON AST reader and writer](../../../Source/Json/Generated/JsonAst_Json.cpp) and [TypeScript schema](../../../Source/Json/Generated/JsonAst_Json.d.ts) include both names. The compact reader accepts older input with no raw field. Such a node, like one built by a caller, can have a processed value with no original spelling.

## JSON

[`<VlppParser2 repo>/Source/Json/Syntax/Syntax.txt`](../../../Source/Json/Syntax/Syntax.txt) limits `JRoot` to objects and arrays. The `JsonPrint` and `JsonToString` entry points in [`<VlppParser2 repo>/Source/Json/GlrJson.cpp`](../../../Source/Json/GlrJson.cpp) accept any `JsonNode`, including a single string, number or literal.

`JsonParse` removes the quotes and decodes escapes in `JsonString::content` and `JsonObjectField::name`. For example, in `["\u0041",1.00]` the string's `contentRaw.value` is `"\u0041"` and its `content.value` is `A`. The default output is `["A",1.00]`. The ordinary token `JsonNumber::content` retains its spelling.

With `crlf` and `compact` enabled, each nonempty container stays on one line if every immediate item or field value is a scalar or an empty container. A nonempty child forces its parent onto multiple lines even when the child itself fits on one line.

| Input | Containers printed on multiple lines |
| --- | --- |
| `[1,{},[]]` | None |
| `[1,{"x":2}]` | The outer array |
| `{"x":[[1]]}` | The object and the outer array |

Empty containers always print as `[]` or `{}`. With `crlf` alone, every nonempty container expands. `spaceAfterComma` applies only between entries on the same line. `spaceAfterColon` applies in both layouts. [`<VlppParser2 repo>/Source/Json/GlrJson.h`](../../../Source/Json/GlrJson.h) declares the four flags and the indentation string, which defaults to two spaces.

## XML

The wrappers in [`<VlppParser2 repo>/Source/Xml/GlrXml.cpp`](../../../Source/Xml/GlrXml.cpp) strip either kind of quote from `XmlAttribute::value` and decode entities. XML names are ordinary tokens. For `XmlCData::content` and `XmlComment::content`, the visitors strip only the delimiters. The body `&amp;` stays five characters long.

[`<VlppParser2 repo>/Source/Xml/Syntax/Syntax.txt`](../../../Source/Xml/Syntax/Syntax.txt) maps four token kinds to `Text.content`. For each run of consecutive text nodes the visitor uses the first and last `contentRaw.index` to recover the full source text, including whitespace between neighboring tokens. It stores that spelling in the merged `contentRaw.value` and decodes entities once into `content.value`. The node and both tokens keep the range from the first token to the last. Whitespace alone between tags produces no text node.

For example, the run `" A &amp; B "` has processed value `" A & B "`. `XmlGetValue` joins the processed contents of direct text and CDATA children, skipping comments and child elements. See the [example with all four escaped fields](Examples.md#entities-and-literal-bodies).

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

Each generated `Accept` returns `void`. For example, `JsonArray::Accept` in [`<VlppParser2 repo>/Source/Json/Generated/JsonAst.cpp`](../../../Source/Json/Generated/JsonAst.cpp) calls `visitor->Visit(this)`. A visitor returning a value to a DSL caller needs somewhere to store that result across dispatch. The [generated C++ example](PrinterHints.md#generated-c-and-recursion) uses a member for this purpose.

## Visitor ownership

Both generated `IVisitor` interfaces inherit from `vl::reflection::IDescriptable`. Through `vl::reflection::Description` they share the virtual base `vl::reflection::DescriptableObject`. The specialization of `vl::ReferenceCounterOperator` in [`<VlppParser2 repo>/Import/VlppReflection.h`](../../../Import/VlppReflection.h) uses the reference counter stored on that object.

For a heap-allocated `PrintJsonVisitor` already owned by a `vl::Ptr`, constructing `vl::Ptr<PrintJsonVisitor>(this)` inside a visit shares that counter. The same reasoning applies to `PrintXmlVisitor`. A class with only standalone AST cases might implement no such interface. In that situation retain the original owning pointer or provide the same reference-counted base. The default pointer policy in [`<VlppParser2 repo>/Import/Vlpp.h`](../../../Import/Vlpp.h) allocates a separate counter each time it wraps a raw pointer.
