# AST Definition

An AST definition file declares enums and classes. A declaration is private to its file by default. Use `@public` to make an enum or class visible to other AST files in the same group. A public class can also serve as a base throughout that group.

To restrict direct inheritance to the file that declares a public class, write `@public @sealed`. Other files in the group can still use the class as a field type or an array element. Class modifiers follow the order `[@public [@sealed]] [@ambiguous]`. Enums accept only the optional `@public` modifier.

Single line comments are allowed using **//**.

## Enum

```AST
// Nodes.txt
enum Season
{
    Spring,
    Summer,
    Autumn,
    Winter,
}
```

## Class

```AST
// Nodes.txt
@public @sealed class Base
{
    var name : token;
}

class Derived : Base
{
    var season : Season;
}

// Model.txt (same AST group)
class Model
{
    var root : Base;
    var baseArray : Base[];
}
```

`Derived` can inherit from `Base` because both are declared in `Nodes.txt`. In `Model.txt`, the fields can use `Base` and `Base[]`. Declaring `class Model : Base` there would report `BaseClassIsSealed`.

Here are a list of supported field types:
- **token**: vl::glr::ParsingToken
- **enum type**
- **class type**: vl::Ptr\<ClassType\>
- **array to class type**: vl::collections::List\<vl::Ptr\<ClassType\>\>

To preserve a spelling that needs decoding, put `@escaping` immediately before `var` on a token field.

```AST
class String
{
    @escaping var content : token;
}
```

Assign `STRING:content` in the grammar. The generated parser fills `contentRaw` with the original token and leaves `content` empty. In a handwritten visitor, copy `contentRaw` to `content` and decode only `content.value` so both tokens keep the source position. A declaration of `contentRaw` in this class, a base or a subclass would conflict with the generated member. Syntax rules cannot assign it independently.

Builders, reflection and traversal use `content`. The copy visitor preserves both tokens. The generated AST JSON writer, reader and TypeScript declarations include both `content` and `contentRaw`. An omitted raw field in older JSON stays empty. Use `JsonParse`, `XmlParseDocument` and `XmlParseElement` to obtain decoded values from the built-in parsers.

A **@ambiguous** can be used before a class definition, indicating that any syntax rule of exactly this type is allow to produce results with ambiguity. The type of such rule is rewritten to **ClassTypeToResolve**, with a member **var candidates : ClassType[];** to store all results that could be produced from the same input. A rule of a sub type to an ambiguous type is not automatically allowed to be ambiguous, but you can explicitly specific the type to make such rule use the ambiguous base type.

