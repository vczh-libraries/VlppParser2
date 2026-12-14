# Microsoft C++ Extensions

The Windows [parser experiment](../../.github/Jobs/job.experiment-cpp.prompt.md) feeds MSVC-preprocessed translation units to BuiltIn-Cpp. These examples show which node retains each extension. The syntax tree records the spelling and attachment. It does not apply a calling convention, evaluate a trait or execute a pragma.

| Example | Where to find it |
| --- | --- |
| `__declspec(dllexport) class C {};` and `class __declspec(dllexport) C {};` | [Declaration keywords and class heads](SyntaxDesign.md#class-heads-and-linkage) keep separate lists. Class-head `__pragma` shares the latter list. |
| `extern const __declspec(selectany) int n;` | [Leading qualifiers](SyntaxDesign.md#declaration-keywords-participate-in-the-shared-declarator-grammar) put the specifier under `ConstType`. Moving it before `const` puts it on the declaration. |
| `typedef __declspec(dllimport) int (__stdcall *F)(int);` | [Typedefs](SyntaxDesign.md#typedef-declarations-and-aliases-reach-the-same-type-shape-differently) keep the specifier on the child declaration and `__stdcall` in the nested declarator. |
| `class C abstract {}; int abstract;` | [Contextual identifiers](SyntaxDesign.md#contextual-identifiers) allow a class specifier and an ordinary name. |
| `__unaligned int * __ptr64 p;` | [Type rules](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt) wrap the base. [Pointer rules](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt) retain `Pointer64` or `Pointer32` on the pointer. |
| `void f() { __pragma(warning(push)) return; __pragma(warning(pop)) }` | [Statement pragmas](SyntaxDesign.md#pragmas-within-statements) can prefix a statement, precede its semicolon or trail the last statement in a block. A declaration-level pragma has its own node. |
| `void f() { __try { __leave; } __except(1) {} }` | [Statement rules](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt) retain the filter and handler or a `__finally` arm. |
| `constexpr bool b = __is_convertible_to(int, long);` | [Expression rules](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt) store type operands on `TypeTraitExpr`. `__alignof` and `__uuidof` use `SysFuncExpr` with a type-or-expression operand. |

The [lexer](../../Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt) also recognizes Microsoft integer types and suffixes, `__nullptr` and several extension keywords. A lexer token alone does not imply a statement production. For example, `__asm` is available in balanced token payloads, while a general inline assembly statement remains unsupported.
