# Microsoft C++ Extensions

## Inline MSVC Pragmas

MSVC can leave `__pragma` in preprocessed text, including between declarations or alongside a linkage specification. Its payload can contain nested parentheses. The built-in lexer recognizes the keyword, but the file grammar rejects the invocation.

```cpp
__pragma(pack(push, 8)) extern "C" { int f(); } __pragma(pack(pop))
```

## Unaligned Type Qualifiers

The MSVC `__unaligned` qualifier can precede the type in a reference-to-array parameter. The parser cannot complete this declarator with the qualifier present.

```cpp
template<class T, int N> void inspect(__unaligned T (&items)[N]);
```

## MSVC Declaration Specifiers

MSVC accepts `__declspec(...)` on a declaration and permits consecutive specifiers. The lexer recognizes `__declspec`, but the grammar rejects it before the declared type.

```cpp
__declspec(dllimport) __declspec(noreturn) void fail();
```

## Compiler Intrinsics with Type Operands

MSVC type traits accept type-ids inside parentheses. An invocation can resemble a function call until a pointer or another abstract declarator occurs in an argument.

```cpp
template<class T, class U>
constexpr bool convertible = __is_convertible_to(const volatile T*, const volatile U*);
```

## Abstract Class Heads

MSVC permits `abstract` after a class name and before the base list or body. The built-in grammar recognizes this keyword in a declarator, but the class head cannot consume it in that position.

```cpp
struct Base {};
class Derived abstract : public Base {};
```
