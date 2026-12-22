# Writing the JSON and XML printers

These are two separate programs in the proposed printer DSL. Both use the existing [escaped token fields](PrinterFacts.md#escaped-fields) and [coroutine-backed lists](LazyListFacts.md). Each AST excerpt is context. A grammar author adds one spacing hint and writes the printer program below it. The [Prelude](MiniHaskell.md#prelude) supplies `Printable`, `Doc` and the shared functions.

## JSON

### AST fields

In [`<VlppParser2 repo>/Source/Json/Syntax/Ast.txt`](../../../Source/Json/Syntax/Ast.txt), string values and object keys have processed tokens. `Number.content` is an ordinary token so that a number such as `1.00` retains its spelling.

```text
class String : Node
{
    @escaping var content : token;
}

class ObjectField
{
    @escaping var name : token;
    var value : Node;
}
```

### Syntax change

In [`<VlppParser2 repo>/Source/Json/Syntax/Syntax.txt`](../../../Source/Json/Syntax/Syntax.txt), add one conditional space. The array and object rules keep their existing repetitions.

```text
JField
    ::= STRING:name ":" @@" "(spaceAfterColon) JValue:value as ObjectField
    ;
```

### Printer program

```haskell
struct JsonFormatting
{
    spaceAfterColon :: bool   = false
    spaceAfterComma :: bool   = false
    crlf            :: bool   = false
    compact         :: bool   = false
    indentation     :: string = "  "
}

@generated print :: JsonFormatting -> JLiteral -> Doc
@generated print :: JsonFormatting -> JField -> Doc

print :: JsonFormatting -> Array -> Doc
print f a => "[" ++ Items f IsSimple a.items ++ "]"

print :: JsonFormatting -> Object -> Doc
print f o => "{" ++ Items f IsSimpleField o.fields ++ "}"

IsSimple :: Node -> bool
IsSimple (Array  { items  = xs }) => IsEmpty xs
IsSimple (Object { fields = xs }) => IsEmpty xs
IsSimple _                        => true

IsSimpleField :: ObjectField -> bool
IsSimpleField field => IsSimple field.value

Space :: bool -> Doc
Space true  => " "
Space false => []

Items :: Printable JsonFormatting 'a =>
    JsonFormatting -> ('a -> bool) -> ['a] -> Doc
Items _ _ [] => []
Items f simple xs
    | not f.crlf || (f.compact && All simple xs)
        => Join ("," ++ Space f.spaceAfterComma) docs
    | otherwise
        => Indent f.indentation (Line ++ Join ("," ++ Line) docs) ++ Line
    where
        docs :: [Doc]
        docs = Select (print f) xs
```

### Output

With the default formatter the result is `{"a":[1,{}],"b":[1,{"x":2}]}`. Enable all four flags and keep the two-space indentation to get the following output with CRLF line endings.

```json
{
  "a": [1, {}],
  "b": [
    1,
    {"x": 2}
  ]
}
```

The empty object in `a` counts as simple. The nonempty object in `b` forces that array onto multiple lines even though the object itself fits on one line. Both closing brackets use the enclosing indentation.

### Editing a decoded value

Pass `{"\u006b":"A\nB","":""}` to `JsonParse`. The first key becomes `k` and the first string contains a newline. The default printer reads the processed tokens each time.

| Operation | Output |
| --- | --- |
| Print the parsed object | `{"k":"A\nB","":""}` |
| Set the first string's `content.value` to empty and print again | `{"k":"","":""}` |

The original `nameRaw.value` remains `"\u006b"` and `contentRaw.value` remains `"A\nB"` through both prints.

## XML

### AST fields

In [`<VlppParser2 repo>/Source/Xml/Syntax/Ast.txt`](../../../Source/Xml/Syntax/Ast.txt), the declarations distinguish attribute values and character data from ordinary name tokens. This is why the element printer can use `Token e.name` for both tags.

```text
class Text : Node
{
    @escaping var content : token;
}

class CData : Node
{
    @escaping var content : token;
}

class Attribute
{
    var name : token;
    @escaping var value : token;
}

class Comment : Node
{
    @escaping var content : token;
}
```

### Syntax change

In [`<VlppParser2 repo>/Source/Xml/Syntax/Syntax.txt`](../../../Source/Xml/Syntax/Syntax.txt), put the leading space on the attribute shared by elements and processing instructions.

```text
XAttribute
    ::= @@" " NAME:name "=" ATTVALUE:value as Attribute
    ;
```

### Printer program

```haskell
struct XmlFormatting {}

@generated print :: XmlFormatting -> XText -> Doc
@generated print :: XmlFormatting -> XCData -> Doc
@generated print :: XmlFormatting -> XComment -> Doc
@generated print :: XmlFormatting -> XAttribute -> Doc
@generated print :: XmlFormatting -> XInstruction -> Doc
@generated print :: XmlFormatting -> XDocument -> Doc

print :: XmlFormatting -> Element -> Doc
print f e =>
    "<" ++ Token e.name ++ SelectMany (print f) e.attributes
    ++ case e.subNodes of
        [] => "/>"
        _  => ">" ++ PrintContent f e ++ "</" ++ Token e.name ++ ">"

PrintContent :: XmlFormatting -> Element -> Doc
PrintContent f e => SelectMany (print f) e.subNodes
```

### Output

For the input `<p id='1'>a &amp; <b></b> c</p>`, printing the element gives

```xml
<p id="1">a &amp; <b/> c</p>
```

Calling `PrintContent` on the same element gives `a &amp; <b/> c`. Renaming that element to `section` changes both tags, even if `closingName` still says `p`.

### Entities and literal bodies

Pass the same input to `XmlParseDocument` or `XmlParseElement`.

```xml
<p a='&amp;'> A &amp; B <b/><![CDATA[&amp;]]><!--&amp;--></p>
```

Both wrappers produce these strings. The outer double quotes make the spaces in the text run visible.

| AST property | `fieldRaw.value` | `field.value` |
| --- | --- | --- |
| `Attribute.value` | `"'&amp;'"` | `"&"` |
| `Text.content` | `" A &amp; B "` | `" A & B "` |
| `CData.content` | `"<![CDATA[&amp;]]>"` | `"&amp;"` |
| `Comment.content` | `"<!--&amp;-->"` | `"&amp;"` |

Printing the element gives

```xml
<p a="&amp;"> A &amp; B <b/><![CDATA[&amp;]]><!--&amp;--></p>
```

`XmlGetValue` returns `" A & B &amp;"` before and after printing and reparsing. It joins the direct text and CDATA children.

The same [encoding rules](PrinterHints.md#printing-escaped-fields) work without a source token. Given an `XmlElementWriter` for an empty element named `p`, calling `writer.Text(L"&")` sets only `content.value` on the new child. The result is `<p>&amp;</p>`.
