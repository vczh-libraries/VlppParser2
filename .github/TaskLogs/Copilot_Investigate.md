# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

Currently a parser AST allows `@public` to make a type visible for other AST files in the same file group, meanwhile `@ambiguous` is decorating a class. This making `@public @ambiguous` also available to a class.



I would like to add `@sealed`, it could only decorate `@public`, which means that:

- For class the syntax will be [@public [@sealed]] [@ambiguous]
- For others the syntax will be [@public]



Nothing is visible across ast file groups, this will not change in this task.

`@sealed` means that the type cannot be inherited from AST types that defined in other files, it does not limit the usage inside the same file.



Add `AstSymbol::isSealed` default to `false`, since the syntax already limit the usage of `@sealed`, in the code no extra error about the keyword usage needs to report, and we only need to read `isSealed` only when it is a foreign public class, and report an additional error when such foreign public class appears in a class' base class. The validation will happen in `AstClassSymbol::SetBaseClass`, saying `BaseClassIsSealed`. Since the code is so simple you only need to add one test case to [TestError_Ast.cpp](Test/UnitTest/ParserTest_ParserGen/TestError_Ast.cpp) . In this test case, put multiple correct usage with the wrong one at last, verify if the first error is in the last one, proving everything before it is good.



To verify the test, you need to update AST in `Test/Source/BuiltIn-Cpp/Syntax/Ast.*.txt`, figure out if any `@public` class is not used as a base class, and add `@sealed` to them. Run the whole test solution to make sure the work is fine.

# TEST [CONFIRMED]

- In two files of one group, derive locally from both a sealed class and a sealed ambiguous class with a field. Expose one local subclass as public, then derive from it in the second file and use the sealed types as scalar and array fields. Only the last declaration in the second file derives directly from the foreign sealed class. The first diagnostic must be `BaseClassIsSealed` for that file, derived class and named base.
- Check every declared base in the built-in C++ AST files before annotating the public classes that have no declared subclasses. Run the ordered solution tests and verify the generated TypeScript declarations.
- The original definition parser stopped in the new test at its first sealed declaration. The Debug x64 build succeeded, and the test executable reported a parse error before it reached base-class validation.

# PROPOSALS

- No.1 Restrict inheritance at the named base class [CONFIRMED]

## No.1 Restrict inheritance at the named base class

Represent `@sealed` as an optional class token inside the optional `@public` clause. Record it on the class symbol during declaration so forward references see it. Check visibility and sealing on the named base before resolving an ambiguous class to its generated common class. That generated class represents the same declaration for ordinary subclasses and should carry its sealing flag. An explicitly declared subclass has its own flag.

### CODE CHANGE

The definition lexer appends `ATT_SEALED` to preserve the existing token IDs. The class grammar stores the token in `GlrClass::attSealed`, and declaration compilation copies it to `AstSymbol::isSealed`, which defaults to `false`. In `<VlppParser2 repo>/Source/Ast/AstSymbol.cpp`, `AstClassSymbol::SetBaseClass` reports `BaseClassIsSealed` at the named base before linking a foreign subclass. Symbol conversion and the AST printer preserve the modifier.

### CONFIRMED

- The new case's first error identifies `Ast1`, `ForeignExpr`, and `Expr`. Same-file inheritance, inheritance through the public unsealed subclass, and cross-file scalar and array fields all precede that declaration. The generated parser accepts exactly six class modifier combinations and two enum combinations.
- Of 95 declared classes across nine built-in C++ AST files, 18 are public and ten have no declared subclasses. All ten carry the modifier in the source and the rewritten AST. The three generated common classes for sealed ambiguous declarations also carry it.
- All 2,838 Debug x64 tests passed across the 12 verification projects, including 896 built-in C++ tests. The TypeScript package and the regenerated definition-AST declaration both passed type checking. Across 30 JSON snapshots of existing AST definitions, the only change was the new empty attribute on 186 class declarations.
