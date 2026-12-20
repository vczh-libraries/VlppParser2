# Writing the JSON and XML printers

These are two separate printer programs in the proposed DSL. Each example shows the AST declarations and grammar rules that change, followed by the entire printer a grammar author writes. Keep the other declarations and rules as they are. The [Prelude](MiniHaskell.md#prelude) supplies `Printable`, `Doc` and the shared functions.

## JSON

### AST changes

In [`<VlppParser2 repo>/Source/Json/Syntax/Ast.txt`](../../../Source/Json/Syntax/Ast.txt), mark the two fields that need quoted and escaped spellings.

```text
class String : Node
{
    @escaping token content;
}

class ObjectField
{
    @escaping token name;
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

## XML

### AST changes

In [`<VlppParser2 repo>/Source/Xml/Syntax/Ast.txt`](../../../Source/Xml/Syntax/Ast.txt), mark the fields whose spellings the API prepares before printing.

```text
class Text : Node
{
    @escaping token content;
}

class CData : Node
{
    @escaping token content;
}

class Attribute
{
    var name : token;
    @escaping token value;
}

class Comment : Node
{
    @escaping token content;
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

See [printer generation and rendering](PrinterHints.md) for the generated overloads, escaping visitors and token boundaries.
