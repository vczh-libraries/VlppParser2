# AST Definition

An AST definition file declares enums and classes. Prefix a type declaration with `@public` to make it visible to other AST files in the same group.

Single line comments are allowed using **//**.

## Enum

```AST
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
@public @sealed class Base
{
    var name : token;
}

class Derived : Base
{
    var season : Season;
    var baseArray : Base[];
}
```

AST classes use single inheritance. A public class can add `@sealed` immediately after `@public` and before an optional `@ambiguous`. Only classes in the same file can name it as a base, as `Derived` does above. Other files in the group can use it as a field type or an array element type.

Here are a list of supported field types:
- **token**: vl::glr::ParsingToken
- **enum type**
- **class type**: vl::Ptr\<ClassType\>
- **array to class type**: vl::collections::List\<vl::Ptr\<ClassType\>\>

A **@ambiguous** can be used before a class definition, indicating that any syntax rule of exactly this type is allow to produce results with ambiguity. The type of such rule is rewritten to **ClassTypeToResolve**, with a member **var candidates : ClassType[];** to store all results that could be produced from the same input. A rule of a sub type to an ambiguous type is not automatically allowed to be ambiguous, but you can explicitly specific the type to make such rule use the ambiguous base type.

