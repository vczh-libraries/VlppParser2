# Microsoft C++ Extensions

The syntax guide describes how the parser handles Microsoft extensions in [class heads and linkage](SyntaxDesign.md#class-heads-and-linkage), [typedef declarations](SyntaxDesign.md#typedef-declarations-and-aliases-reach-the-same-type-shape-differently) and [statements](SyntaxDesign.md#pragmas-within-statements).

## MSVC Declspec After a Leading Const Qualifier

The parser accepts `__declspec(selectany)` before `const` and stops on the same specifier between `const` and the base type.

### Case No.1

```C++
struct Default {};
extern __declspec(selectany) const Default first;
extern const __declspec(selectany) Default second;
```

[`_DeclaratorKeyword`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt) accepts the specifier in the declaration prefix. Once [`_LeadingCVQName`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt) consumes `const`, the named-type path expects another type component. It cannot resume the declaration keywords before `Default`.
