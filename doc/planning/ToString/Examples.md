# Writing the JSON and XML printers

Each grammar declares its own `print` visitor. JSON passes its formatting options to the visitor constructor. XML needs no constructor arguments. Both return a `string`. The [Prelude](MiniHaskell.md#prelude) supplies the list and rendering functions.

The AST excerpts show the existing [escaped token fields](PrinterFacts.md#escaped-fields). Each grammar author adds one spacing hint and writes the program below it.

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

@visitor PrintJsonVisitor
print :: JsonFormatting -> @return string

@generated print :: JsonFormatting -> JLiteral -> string
@generated print :: JsonFormatting -> JField -> string

@visit print :: JsonFormatting -> Array -> string
print f a => Render ("[" ++ Items f @visitor IsSimple a.items ++ "]")

@visit print :: JsonFormatting -> Object -> string
print f o => Render ("{" ++ Items f @visitor IsSimpleField o.fields ++ "}")

IsSimple :: Node -> bool
IsSimple (Array  { items  = xs }) => IsEmpty xs
IsSimple (Object { fields = xs }) => IsEmpty xs
IsSimple _                        => true

IsSimpleField :: ObjectField -> bool
IsSimpleField field => IsSimple field.value

Space :: bool -> Doc
Space true  => " "
Space false => []

Items :: JsonFormatting -> PrintJsonVisitor -> ('a -> bool) -> ['a] -> Doc
Items _ _ _ [] => []
Items f visitor simple xs
    | not f.crlf || (f.compact && All simple xs)
        => Join ("," ++ Space f.spaceAfterComma) docs
    | otherwise
        => Indent f.indentation (Line ++ Join ("," ++ Line) docs) ++ Line
    where
        docs :: [Doc]
        docs = Select Fragment (Select visitor xs)
```

`print f` constructs a `PrintJsonVisitor`. Inside a case, `@visitor` passes that very instance to `Items`. The array supplies a list of `Node` and the object supplies a list of `ObjectField`. In both cases `Select visitor xs` calls back into the same visitor for each item. `Fragment` brings each child result into the enclosing layout and `Render` returns the finished string.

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
@visitor PrintXmlVisitor
print :: @return string

@generated print :: XText -> string
@generated print :: XCData -> string
@generated print :: XComment -> string
@generated print :: XAttribute -> string
@generated print :: XInstruction -> string
@generated print :: XDocument -> string

@visit print :: Element -> string
print e => Render (
    "<" ++ Token e.name ++ PrintAll @visitor e.attributes
    ++ case e.subNodes of
        [] => "/>"
        _  => ">" ++ PrintAll @visitor e.subNodes ++ "</" ++ Token e.name ++ ">"
    )

PrintAll :: ('a -> string) -> ['a] -> Doc
PrintAll emit xs => SelectMany Fragment (Select emit xs)

PrintContent :: Element -> string
PrintContent e => Render (PrintAll print e.subNodes)
```

The XML constructor takes no arguments, so `print` already has type `PrintXmlVisitor`. The `Element` case passes its current visitor to `PrintAll` as a callback for attributes and children. The standalone `PrintContent` function starts a fresh visitor with `print`.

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
