# Microsoft C++ Extensions

## MSVC Class-Head Declaration Specifiers

A declaration prefix accepts `__declspec`, but the class head has a distinct position between the class key and the name. The first failure occurs immediately after `class`.

```cpp
extern "C++" class __declspec(dllimport) _Lockit {};
```

## MSVC Pragmas Within Statements

A warning pragma can occur before a call or between the call and the terminating semicolon. The declaration-level pragma rule cannot consume these positions.

```cpp
void f() { __pragma(warning(push)) _ReadWriteBarrier() __pragma(warning(pop)); }
```
