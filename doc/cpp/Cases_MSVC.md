# Microsoft C++ Extensions

See [BuiltIn-Cpp Syntax Design](SyntaxDesign.md#file-input-attachments-and-lookup) for the supported attachment rules.

## MSVC Pragmas in Class Heads

The Windows SDK places warning pragmas around `__declspec(no_init_all)` between `struct` and the name. [`_ClassHead`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt) accepts repeated `__declspec` and attribute specifiers there. Parsing stops at the first `__pragma`. Removing the three pragmas leaves both specifiers in a supported position.

```cpp
typedef struct __declspec(align(16))
    __pragma(warning(push)) __pragma(warning(disable:4845))
    __declspec(no_init_all) __pragma(warning(pop))
    Context { int value; } Context;
```

## MSVC Declaration Specifiers After Typedef

[`_TypedefDecl`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt) expects the underlying declaration immediately after `typedef`. A function pointer typedef fails at `__declspec` before the return type. Moving the specifier before `typedef` lets the same declarator parse.

```cpp
typedef __declspec(dllimport) BOOL (__stdcall *Callback)(DWORD flags);
```
