# BuiltIn-Cpp Syntax Design

This document is the maintenance guide for the C++ grammar in [`Test/Source/BuiltIn-Cpp`](../../Test/Source/BuiltIn-Cpp). It explains the syntax that is implemented now, how the syntax files cooperate, and which rules are cross-file contracts. Proposed additions and coverage gaps belong in the case documents, not in this description of the current grammar.

Read [C++ Syntax Implementation Philosophy](Philosophy.md) before changing this grammar. BuiltIn-Cpp is a code-indexing test parser and a design specimen: it intentionally preserves interpretations that require lookup, accepts bounded compiler-invalid syntax when that keeps the grammar orthogonal, and avoids symbol resolution. Its current standard-coverage gaps are indexed separately in [C++ Parsing Documentation](Index.md).

## Source layout and composition

The parser input has three layers:

- [`Syntax/Lexer.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt) defines the regular-expression lexer used by the test project.
- [`Syntax/Ast`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast) defines the typed AST, including ambiguity-enabled common bases. Public classes without declared subclasses, such as `BlockStat` and `Declarator`, use `@public @sealed`. Other AST files in the group can refer to them in fields.
- [`Syntax/Syntax`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax) defines grammar rules that assemble those AST types.

[`GenerateCpp.cpp`](../../Test/UnitTest/BuiltInTest_Compiler/GenerateCpp.cpp) lists the AST and syntax files supplied to the parser compiler. Generated files under [`Generated`](../../Test/Source/BuiltIn-Cpp/Generated) are outputs, not the source of the design.

Each syntax file is a box of related definitions. A rule without `@public` is private to that file. A rule marked `@public` may be referenced by rules in another syntax file. This is enforced by the parser compiler, not merely a naming convention.

| Annotation | Contract |
| --- | --- |
| `@public` | Exposes a grammar rule to other syntax files. It is the rule-file API boundary. |
| `@parser` | Generates a C++ parser entry method for the rule. It does not make the rule callable from another syntax file. |
| `@public @parser` | Provides both contracts. `_Type`, `_Expr`, `_TypeOrExpr` and `_DeclNeedSemicolon` use this combination. |

`_Stat` and `_File` demonstrate the distinction: both are `@parser` entry rules, but neither is a cross-file public rule. Conversely, most `@public` rules exist only to compose the grammar and do not generate C++ entry methods.

All rule symbols are registered before rule bodies are resolved. Therefore the file list is not a topological dependency order: public rules may form deliberate cycles across files. Keep a helper private unless another responsibility box genuinely needs it. Once a rule is public, treat its accepted category and AST result as a maintenance contract.

For the grammar notation itself, including reuse clauses, partial rules, preference operators, and switches, see the [syntax definition reference](../../.github/KnowledgeBase/manual/vlppparser2/syntax.md).

## Governing design principles

[C++ Syntax Implementation Philosophy](Philosophy.md) is the authority for design choices. Its order is significant: accepting compatible history is the baseline; orthogonality may override it; bounded incorrect syntax may be accepted to preserve orthogonality; and avoiding unnecessary ambiguity has the highest priority. The sections below describe how the current grammar realizes that hierarchy.

### Preserve compatible history, but prefer the newer standard

The grammar does not select one input language version. Compatible spellings from different editions share the same rules: for example, `register` remains a declarator keyword and dynamic exception specifications remain accepted beside `noexcept`.

Historical compatibility stops when it would add an avoidable competing interpretation to ordinary modern code. The current grammar therefore gives `auto` its dedicated `QualifiedNameKinds::Auto` form and does not admit it through `_NameIdentifier`. Before C++11 it was a storage-class specifier. The grammar omits that use in favor of the placeholder in `auto value = 1;`.

### Preserve orthogonality

Every C++ syntactic category should have one canonical implementation. If every place needs a type, all such places should eventually reach `_Type`, `_TypeBeforeDeclarator`, or another explicitly documented type view. Do not copy the productions for a type into template arguments, casts, parameters, base classes, and declarations independently.

The same rule applies to names, expressions, declarators, initializers, statements, and declarations. Extend the rule that owns a concept, then let every consumer receive the extension through its existing dependency.

Some contexts intentionally exclude part of a category. That does not violate orthogonality when the restricted rule is a configured view of the same implementation:

- `_Expr` and `_Expr_NoComma` share one precedence ladder; the latter excludes only the comma operator so a surrounding comma can remain a list delimiter.
- `_TypeOrExpr_NoComma_NoGT` shares the ordinary type-or-expression rules but disables the unparenthesized `>` operator while parsing a template argument.
- Declarator configurations share the same components while requiring, permitting, or forbidding a name.
- `_VarCtorInit` is the parenthesized/braced subset of `_VarInit` for contexts where `=` initialization is not allowed.
- `_DeclNeedSemicolon`, `_DeclRejectSemicolon` and `_ClassMemberDecl` select the termination policy and whether a width can stand in place of a member name.

A restricted view should express one contextual switch. If it begins accumulating an independent copy of the underlying grammar, the design has stopped being orthogonal.

### Prefer bounded over-acceptance to duplicated grammar

BuiltIn-Cpp parses input that has already been accepted by a compiler. It may therefore accept a small, deliberate superset of standard syntax when doing so produces a much more orthogonal grammar.

This is a design tool, not permission to make every rule broad. Practical over-acceptance is appropriate only when all of the following hold:

- The extra spellings form a small and explainable set.
- No valid spelling loses a candidate or receives a different useful interpretation.
- Tokens and source ranges remain available, so downstream tooling can inspect the spelling without requiring the parser to enforce strict compiler validity.
- The broader rule removes substantial duplication or keeps one syntactic category behind one public API.
- The choice is documented beside the affected coverage and does not conceal a genuinely missing standard construct.

Examples include accepting split operator spellings such as `a > > b` through the same shift rule, admitting declarator keywords in some compiler-invalid orders through the shared declarator combinators, and using one untyped function-shaped declarator for constructors and deduction-guide-shaped declarations. By contrast, an over-broad rule that turns a valid construct into the wrong AST or creates uncontrolled ambiguity is not practical.

### Avoid unnecessary ambiguity

Prefer one shape when spelling, delimiters, precedence or associativity settle the choice. Preserve the alternatives when deciding requires semantic facts the syntax does not collect. A shared rule sometimes also accepts a candidate that a [syntax-only pass](Cases_Improvement.md) could eliminate, as in `A X();`.

The dedicated `auto` form is the current historical-compatibility example. The preferred optional `else` and the longest `operator new[]`/`operator delete[]` forms are current token-only priority examples. Limited over-acceptance must not reintroduce alternatives in these cases merely because an older edition or an invalid spelling could be represented.

### Factor shared syntax before interpretations diverge

An identifier chain has the same token structure before lookup tells whether it names a type, value, namespace, or template. [`QualifiedName`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt) therefore derives from `TypeOrExpr`. [`QualifiedName.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt) builds that shared node once instead of manufacturing duplicate type and expression trees.

Create distinct AST nodes where syntax actually diverges, not merely where semantics might later assign different meanings. This keeps ambiguity local and avoids a Cartesian product of equivalent candidates.

### Preserve semantic ambiguity

The AST roots `TypeOrExprOrOthers`, `Declaration`, `TypeOrExpr`, and `Statement` are marked `@ambiguous` in [`Ast/Ast.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Ast.txt). Six more classes capture choices inside declarators, initializers and template argument lists. The [ambiguity catalog](Ambiguity.md) pairs each wrapper with a reproducer and explains which choices remain implicit in one tree.

The grammar should use token-only facts, precedence, and required punctuation. It should not guess whether a name denotes a type or template. For example, `A<B>C;` can remain both a declaration and an expression statement. BuiltIn-Cpp keeps those candidates unresolved; a separate consumer may inspect them if it already owns semantic information, but symbol resolution is not part of this grammar.

An ambiguity is constructible only when the alternatives have a suitable ambiguity-enabled common AST base and compatible assembly shapes. When adding a competing alternative, design its AST relationship at the same time as its syntax.

### Compose AST fragments instead of duplicating objects

Partial rules such as `_DeclaratorAKFirst` and `_ClassDeclPrefix` describe fragments of a larger object. Reuse clauses such as `!_BExpr1` pass an existing object through a wrapper level. These mechanisms keep one AST object aligned with one syntactic construct while allowing its syntax to be distributed across focused helpers.

Use an ordinary clause when a genuinely new node begins. Use a partial rule when several token forms fill fields of an object owned by the caller. Use a reuse clause when a routing or precedence rule should return the child object unchanged.

### Let outer contexts own delimiters

Comma-free expressions allow list rules to own commas. Declaration cores that need a semicolon use `_DeclNeedSemicolon` and leave the terminator to the caller. Complete declarations selected by `_DeclRejectSemicolon` or `_ClassMemberDecl` consume their own semicolon or body. First and subsequent declarators have separate wrappers because `VariablesDeclaration` stores the shared base type once, while comma tails contribute only additional declarator parts.

Delimiter ownership prevents a reusable rule from consuming punctuation that its caller needs for structure.

### Use priority only for syntax-only choices

The preferred optional form `+["else" _Stat:falseStat]` associates an `else` with the nearest eligible `if`. Similar preference in operator names chooses `operator new[]` over the shorter prefix when the brackets are present.

Priority is appropriate when the token sequence itself decides the preferred structure. It must not be used to select a type, template, declaration, or expression interpretation that depends on lookup.

## Context specialization

[`API.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt) declares five switches. `allow_GT` controls both relational `>` and right shift. Consecutive closing angles can end two lists in `A<B<T>>`. Parentheses restore the shift in `X<(n >> 1)>`.

- `_Expr_Raw` and `_Expr_NoComma_Raw` expose the shared expression implementation without assigning `allow_GT`; they inherit the caller's switch value.
- `_Expr`, `_Expr_NoComma`, and `_TypeOrExpr` invoke their raw rules with `allow_GT` enabled.
- `_TypeOrExpr_NoComma_NoGT` invokes the same implementation with `allow_GT` disabled.
- [`Generic.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt) uses the no-comma/no-`>` view for parameter defaults and template arguments, allowing the next `>` token to close the template list. Parameter declarations otherwise reuse the ordinary type and declarator rules.

`allow_global` controls the initial `::` of `_QualifiedName_Raw`. Ordinary names enter through `_QualifiedTypeName` with this switch enabled. Class-key names use `_ElaboratedClassName` in both `_Type` and `_QualifiedName`. Only `_AdvancedTypeMember` passes in the current declarator setting. The relative first component and later `::` steps remain available in both variants. In `T C< ::U>::*`, the first component `C` is relative and the argument `::U` starts a new name.

`allow_brace` keeps a leading braced list out of a simple requirement so the compound requirement owns its braces. Ordinary expression entries restore braces. Constraints start from primary expressions and cannot consume a bare function body. Switch rewriting specializes rules before automaton construction.

`allow_unnamed_bitfield` defaults to off. `_ClassMemberDecl` enables it for `_CompleteDecl` both before and after an access label. `_DeclRejectSemicolon` turns it off for file, namespace and linkage declarations and for a declaration wrapped by a template. The [variable rules](#declarationvariabletxt) carry the selected value through the member's entire comma list.

`allow_ctor_template_id` defaults to off so `Box<int> (item);` at file scope declares a typed object. `_ClassMemberDecl` enables [historical constructor template-ids](#untyped-function-shaped-declarators) in default and labeled sections. A member template carries this setting through `_DeclRejectSemicolon`. Inside a method, `_DeclNeedSemicolon` reaches `_UntypedFuncForwardDeclVariablePart`, which explicitly turns the switch off. This leaves `f<int>();` as a call.

### Comparison and shift tokens

`LE` and `GE` match adjacent `<=` and `>=`. Longest match still gives `COMPARE` for `<=>`. In `f<C<T, U>> = f<T>` the final two angles and the assignment are three tokens. With no space, `>>=` becomes `GT GE`. In `value<C<int>>>=0`, two closing angles remain before the comparison. The binary ladder, fold operators and operator names share these spellings.

| Operation | Tokens |
| --- | --- |
| Left and right shift | `LT LT`, `GT GT` |
| Shift assignment | `LT LE`, `GT GE` |
| Non-strict comparison | `LE`, `GE` |

`allow_GT` guards relational `>` and right shift. Real comparison tokens remain available in a template argument such as `Flag<N >= 0>`. Separated angles in `a > > b` still form a shift.

## File input, attachments and lookup

On Windows, [`Preprocess.ps1`](../../.github/Jobs/Experiment/Cpp/Preprocess.ps1) loads the Visual Studio environment and runs MSVC with `/P` to retain line markers. It adds each repository's `Release/IncludeOnly` directory in dependency order. For example, when preprocessing VlppOS, the first `Vlpp.h` comes from `<Vlpp repo>/Release/IncludeOnly` and includes headers under `<Vlpp repo>/Source`. The preprocessor handles includes, macros and conditionals. The script validates the staged `.i` bytes as UTF-8 and writes the inputs with a UTF-8 BOM for `ReadAllLinesByBom`. After the individual inputs, the script preprocesses [FullOrg.cpp](../../.github/Jobs/Experiment/Cpp/FullOrg/FullOrg.cpp) as one translation unit across all seven repositories. This combined input omits Linux-specific units and puts Windows-specific units last.

The [experiment driver](../../Test/UnitTest/Experiment_Cpp) checks whether the file parses. Its success says nothing about which candidate a C++ compiler would select.

[`CppFile.h`](../../Test/Source/BuiltIn-Cpp/CppFile.h) provides the file entry for the experiment and the fixture runner. The experiment passes the physical rows from `ReadAllLinesByBom` to `PreprocessCppFile` before parsing. Outside a raw string, a final backslash with a following row joins the two pieces without a separator. The join removes only the last backslash and any following spaces, tabs, vertical tabs or form feeds. A run occupies its first row and leaves the other slots empty. Source positions inside the run refer to the joined text. Later rows keep their physical numbers.

A backward search skips the incremental scan when no row can continue. Otherwise the scanner carries lexer state across the pieces. A copy consumes the candidate backslash to settle a raw string opener at the boundary. An active `RAWSTRING` delimiter search preserves the backslash and newline. Other continuations can join tokens or extend a `//` comment. After joining, `CommentDirectives` comments out an actual hash token after optional leading spaces or tabs. A hash inside a comment or raw string stays in place.

The C++ lexer includes U+000C in `SPACE`. Only the line breaks in the whitespace run advance the row. An `ID` may contain a literal `\u` followed by four hexadecimal digits at the start or within the name. The lexer preserves this spelling. [Other Unicode forms](Cases_Tokenizer.md#unicode-identifiers-and-universal-character-names) remain open.

`ParseCppFile` rejects lexical errors before constructing an empty `CppFile` for zero tokens. The generated `_File` rule needs at least one token. It can start with a declaration or a nonempty run of separators, so a file containing only separators has an empty `decls` list.

### Declaration separators

A declaration list discards bare semicolons and standalone markers such as `[[indexer::marker]];`. In [Declarations.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt), `_DeclSemicolon` takes zero or more attribute specifiers followed by one required semicolon. Each iteration consumes input. Replay discards both the unassigned specifiers and the returned `BalancedToken`.

A leading run can appear at file scope, inside the opening brace of a class, namespace or linkage block, or just after an access label. A run by itself creates no default member section. An explicit access label still creates its section, even when empty. After a declaration, the run belongs to that declaration's range. Declarations requiring a terminator consume a literal `;` first. This keeps the attribute in `int n [[a]];` on the declarator. A body or pragma can take a run immediately. A template or unbraced linkage delegates the entire run to its child.

In `int n; [[a]] int m;` the separator path fails at the second `int`, and `[[a]]` belongs to `m`. [DeclarationOthers.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt) shares the partial `_AttributeSpecifierBody` between two entry rules. Keeping `_DeclarationAttribute` distinct from `_AttributeSpecifier` prevents the generator from merging their prefixes across adjacent list loops. Otherwise the constructor and object paths for the first member after `public:` can stay separate until the entire section closes.

Blocks use `_DeclNeedSemicolon` and statement rules. In `{ int n;;; }` the first semicolon terminates the declaration statement and the other two produce `EmptyStat` nodes. An attributed empty statement such as `[[fallthrough]];` also survives.

### Attribute attachment

Leading attributes attach to a complete declaration or to an `AttributedStat` that wraps a complete statement. A decorated declaration statement therefore has one owner for its leading attributes even when its child is ambiguous. Class, enum and namespace heads, bases, enumerators, aliases, parameters, types, pointers, names, arrays and function suffixes retain their own attachments. The declaration list and each specifier's items preserve source order. Standalone attributes followed by `;` survive only in statement position. Alignment uses the same attachment points and keeps its type-or-expression operand and optional pack marker.

Attributes, `__declspec` and all supported forms of `__pragma` share balanced token trees. Each group records its opening and closing token and ordered children. Leaf rules cover each retained token kind except paired delimiters. Keep them synchronized with the lexer. Use a node's source range to recover whitespace and comments. The lexer also accepts digit separators between digit groups in integer and floating literals, including exponents.

### Contextual identifiers

The lexer retains `DECL_FINAL`, `DECL_ABSTRACT` and `OVERRIDE`. The partial `_NameToken` expands their alternatives alongside `ID` when building an identifier. A normal name such as `ns::final` keeps its spelling and `NameKinds::Normal`. A function or class specifier still occupies its own field. Token-valued fields such as labels use the same alternatives inline. The words `module`, `import`, `pre` and `post` remain ordinary identifiers.

### Class heads and linkage

Definitions and forward declarations share the partial `_ClassHead` in [DeclarationClasses.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt). The class key starts a new attachment position. In `__declspec(dllexport) class C`, the specifier belongs to `Declaration.keywords`. In `class __declspec(dllexport) C`, it belongs to `ClassDeclaration.headKeywords`. `_ClassHeadKeyword` accepts both `__declspec` and `__pragma` here. Each produces one `DeclaratorKeyword` with a balanced payload. Warning pragmas surrounding `__declspec(no_init_all)` stay in `headKeywords` in source order. Intervening `_AttributeSpecifier` entries go to `headAttributes`. To recover their interleaving, merge `headKeywords` and `headAttributes` by source range.

A named class head uses `QualifiedName`. The last component owns its template arguments and `parent` leads to its qualifiers. An anonymous definition leaves the name empty. Only a definition can carry `abstract` or `final` before its body or base list. After an elaborated class type, `_VariableAfterClass` restricts only a bare specifier in the first declarator. Thus `struct S final {};` defines a class, `struct S final = {};` declares a variable, and `struct final {};` names the class itself.

A base uses a qualified name or `decltype`. Access and `virtual` can occur in either order. Without an explicit access keyword the accessor remains `Default`. Attributes, the virtual token and the pack expansion belong to the base entry.

`_ExternDeclRejectSemicolon` owns the linkage string in both forms of [ExternDeclaration](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt). `ExternDeclaration.language` keeps the quoted spelling, and `openBrace` distinguishes a block from an unbraced declaration even when the block has one child. In `extern "C++" [[nodiscard]] int f();`, `_DeclRejectSemicolon` parses the complete child, including its attribute and terminator. The wrapper consumes no further semicolon. In `extern "C" ;` the separator stands in for the child and the list stays empty. A braced linkage accepts separators both inside the opening brace and after the closing brace. Plain `extern int value;` keeps its declaration keyword and `extern template` uses the explicit instantiation rule.

### Pragmas within statements

A nonempty sequence of attributes and `__pragma` groups builds one [`AttributedStat`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt). Its `stat` child includes the entire controlled statement, so `if (ok) __pragma(warning(push)) f(1); else g();` keeps the call in the true branch. Merge the `attributes` and `pragmas` lists by source range to recover their relative order. Each `StatementPragma.payload` holds the balanced parentheses.

`_ExprStat` attaches pragmas immediately before the semicolon to `ExprStat.trailingPragmas` or `DeclStat.trailingPragmas`. When both readings survive, each candidate owns its trailing pragmas and terminator. The shared prefix wraps the `StatementToResolve` once. A declaration-level `__pragma` remains a separate `PragmaDeclaration`.

A sequence immediately before the closing brace belongs to `BlockStat.trailingPragmas`. No empty statement is synthesized. The distinct `_BlockTailPragma` and `_MSVC_StatementPragma` entries keep prefix merging inside the statement. Sharing that first rule can delay the choice between a declaration and a call until the entire block ends.

### Lookup-dependent choices

Bare names enter a type-or-expression union once through the expression ladder. Explicit types and decorated names still enter through the type path. In `template<class T, A<T> U>`, the second slot contains one `VariablesDeclaration`. Its type is `A<T>` and the declarator holds `U` or a pack such as `... Us`. Lookup decides whether `A` is a concept. In an unnamed default such as `A<T> = 0`, the variable part has only a `VarValueInit`. Its operand accepts a type, an expression or a shared name, with any ambiguity confined to that operand. A bare `A<T>` returns its qualified name directly. A plain `class T` stays an ordinary type parameter. The template owns its header and a concept definition is its child. A function's trailing constraint belongs to its suffix. `RequiresExpr.open` distinguishes an absent parameter list from `()`. Simple, type, compound and nested requirements keep separate nodes.

Fold operands remain in source order. The absent operand indicates the unary direction. Allocation records placement arguments separately from the optional type opener and initializer. An unparenthesized allocation permits pointers and array bounds, so `new T && (p)` retains its logical operator. A parenthesized type uses the full type grammar. Member initializers keep their complete name and trailing expansion. If template and relational interpretations disagree on argument count, `VarParanthesisInitToResolve` holds complete lists.

[`_GenericArguments`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt) can assign the same comma to different templates. In `return A<B<C, D<E>>;`, the qualified-name reading of `A` has two possible argument lists over exactly `<B<C, D<E>>`.

- `A<(B < C), D<E>>` gives `A` two arguments. The first is a comparison.
- `A<B<C, (D < E)>>` gives `A` one argument. The comparison is the second argument of `B`.

[`QualifiedName.arguments`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt) and [`Declarator.arguments`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt) both use `GenericArguments`. A `GenericArgumentsCommon` holds one list. When the boundaries differ, `GenericArgumentsToResolve.candidates` holds both complete lists until [name lookup](Cases_Improvement.md#lookup-dependent-ambiguities-that-must-remain) can choose between them. When only the meaning of one argument differs, as in `f<T[N]>`, the list stays concrete and `TypeOrExprToResolve` occupies that slot.

At namespace scope, `A<B<C, D<E>>> x;` declares `x`. Inside a block, `StatementToResolve` keeps the declaration alongside several expression statements. In one of them the last `>` compares `A<B<C, D<E>>` with `x`. The choice of argument lists belongs to the left operand and leaves the declaration intact.

A local `A<B<C<T>, U>> h;` admits a declaration and several expression readings. The statement owns that choice. A comparison reading can put the comma between `(A < B) < C<T>` and `U >> h`. The declaration keeps one argument of `A` and two of `B`. See [nested ambiguities](../AmbiguityAndAstExecution.md#nested-ambiguities) for the distinct paths to each merge.

### Braced initializers

`_BracedInitList` owns the braces and permits one trailing comma only after a nonempty list. `_BExpr` and `_BExpr_NoComma` share `_AssignmentExpr`. Keeping the `allow_brace` check at the full expression entry avoids specializing the recursive assignment ladder. A bare list enters at assignment precedence. A typed construction such as `Point{1, 2,}` enters at postfix precedence, and a C-style cast still accepts `(T){}`. A list cannot serve as the right operand in `U >> {}`.

`VarBraceInit.braces` and `CallExpr.braces` hold the same list representation. In `{A<B<X, Y>>::value}` both the single qualified value and the partition at the comma can survive. `BraceExprToResolve` keeps complete alternative lists. The dot in a designated item selects its name before parsing the value. The assignment token distinguishes `.x = {1}` from `.x{1}`. Nested lists recurse through the same rule. Ordinary calls use `_Expr_Argument` and keep their arguments directly.

### Structured bindings and loop headers

`_BindingHead` owns the type, optional reference token and nonempty identifier list. File, block and selection declarations require an initializer and share declaration keywords, including `static` and `thread_local`. A range header takes the head alone. Its colon and collection belong to `ForStatIterateCondition`.

The two header entry rules start at `for` to keep the range parameter separate during prefix merging. `_ForInit` returns a declaration or expression. For `T* p = first`, `ForStatLoopCondition.varsDecl` contains both the declaration and assignment to a product. A reference has a bitwise AND reading and a template-id can give two comparisons. The semicolons, condition, increment and body occur once. The initializer is null in `for (;;)`.

### Function and lambda suffixes

`_FunctionTail` starts with a trailing return or a requires-clause. It keeps the deferred type and constraint separate from subsequent `override`, `final`, pure, deleted and defaulted specifiers. The `FunctionKeyword.keyword` token records `default`, `delete` or `0` for the corresponding equals form. Recover the equals sign from the source range. Both lambda header forms accept `static` and `consteval`. A lone `requires` after a lambda template list can attach to either header in the grammar. See [lambda constraints](Ambiguity.md#typeorexpr).

## Declarators: the central orthogonal subsystem

### Why base types and declarators are separate

[`Types.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt) owns fundamental types, qualified names used as types, and `const`/`volatile` around the base type. It deliberately does not enumerate pointer, reference, array, function, member-pointer, or nested combinations.

Those combinations belong to declarators. Conceptually:

```text
complete type-id = type-before-declarator + abstract declarator
declaration      = declaration keywords + type-before-declarator + named declarator + initializer/body
```

`_TypeBeforeDeclarator` is the union of two base rules. When a declarator follows, `_Type`, conversion targets, typed declarations and parameters pair each rule directly with its first declarator.

| Last component of the base | Examples | First declarator |
| --- | --- | --- |
| `_TypeBeforeDeclarator_EndingWithQName` | `T`, `const T`, `typename T::U`, `T<X>`, `decltype(x)` | Disable `allow_global`. A relative `C::` can still follow. |
| `_TypeBeforeDeclarator_Else` | `int`, `const int`, `auto`, `decltype(auto)`, `T const` | Enable `allow_global`. Either `C::` or `::C::` can follow. |

Leading cv-qualifiers preserve the ending. A trailing cv-qualifier or attribute selects the second row. In `T const`, the first rule can stop at `T` and the second can consume both tokens. They never accept the same complete span.

An earlier prefix component, parentheses around a nested declarator or a comma before another declarator restores global qualification. A comma before a new parameter starts a fresh base/declarator pair. Untyped function declarations also allow an initial global qualifier.

That organization follows the orthogonality of the C++ grammar: a decl-specifier sequence establishes the base, while a declarator describes how a name or abstract type is modified. The same declarator machinery must serve both type-ids and declarations.

Consider:

```C++
int *items[4];
int (*items)[4];
int (*factory(double))[4];
```

All three begin with the same base type. Their meanings differ only through the declarator's prefix operators, parenthesized nesting, function parameters, and array suffixes. Encoding the complete spellings as separate type productions would make those dimensions impossible to maintain independently.

### Declarator regions

[`DeclaratorComponents.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt) defines the atoms. [`DeclaratorConfigurations.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt) assembles them under different name policies.

A declarator has three structural regions:

1. **Before the inner declarator** lie pointer and reference operators, CV and unaligned qualifiers, member-pointer qualifiers, declaration keywords and calling-convention extensions.
2. **The inner declarator**: a name, operator name, pack marker, bit-field width, template arguments on the name, or a parenthesized nested declarator.
3. **After the inner declarator**: a function part or one or more array parts.

Parenthesized nesting changes which suffix binds to which prefix. The `innerDeclarator` field preserves that structure instead of flattening all modifiers into one list.

The `AK` partial rules are deliberately categorized:

- `_DeclaratorAKFirst` admits the components accepted by the current grammar at the start of a prefix sequence.
- `_DeclaratorAKFollow` admits subsequent components, including CV qualifiers.
- `_DeclaratorAKCV` supplies the CV-only boundary used before a nested declarator.
- `_DeclaratorAKMember` supplies the qualified-name-and-`::` fragment of a member pointer; a separate `*` component completes the pointer.
- `_DeclaratorAKCtorDtor` is a separate contract for the qualified prefix of an untyped function-shaped declarator, even though its current spelling matches the member-qualification category.

`_DeclaratorAKCtorDtor` explicitly enables global qualification before reusing `_DeclaratorAKMember`. Other prefixes inherit their caller's `allow_global` setting.

### Worked declarator examples

The declaration owns the base type; the declarator owns the binding around a name or an anonymous type-id. In the AST, one `Declarator` nesting level contains:

- `advancedTypes` for prefix components such as `*`, `&`, CV qualifiers, and member qualification;
- optional `id` or `innerDeclarator` for the core (abstract configurations may have neither);
- `funcPart` or `arrayParts` for suffixes;
- initialization outside the declarator, in `DeclaratorVariablePart`.

The binding effect of parentheses is preserved by `innerDeclarator`, although the delimiter tokens themselves are not stored as fields. That structural distinction separates an array of pointers from a pointer to an array.

| Source | Base owned by the outer declaration | Declarator shape | Resulting structure |
| --- | --- | --- | --- |
| `int value;` | `int` | name `value` | object of type `int` |
| `int * const pointer = nullptr;` | `int` | prefix `* const`, name `pointer` | const pointer to `int` |
| `int *items[4];` | `int` | prefix `*`, name `items`, suffix `[4]` | array of four pointers to `int` |
| `int (*items)[4];` | `int` | nested `(*items)`, outer suffix `[4]` | pointer to an array of four `int` values |
| `int (*callback)(double);` | `int` | nested `(*callback)`, outer function suffix | pointer to a function returning `int` |
| `int (*callbacks[8])(double);` | `int` | nested `(*callbacks[8])`, outer function suffix | array of eight pointers to functions returning `int` |
| `int Widget::*member;` | `int` | member qualification `Widget::`, `*`, name | pointer to an `int` member of `Widget` |
| `int (Widget::*method)(double) const;` | `int` | nested member pointer, outer function suffix | pointer to a const member function returning `int` |

#### Named object and pointer qualifiers

```C++
int value;
const int* pointerToConst;
int* const constPointer = nullptr;
```

All three declarations use the shared typed-variable machinery in `DeclarationVariable.txt` with one `_TypeBeforeDeclarator` and one `_DeclaratorRequiredName`. File/class declarations reach it through `_MultiVarsOrFuncDecl`, declaration statements through `_MultiVarsOrFuncForwardDecl`, and loop/selection contexts may call `_MultiVarsDecl` directly.

- `value` needs only `_DeclaratorName`.
- `pointerToConst` stores `const int` in the base type and `*` in the declarator.
- `constPointer` stores `int` in the base type and the ordered `* const` components in `advancedTypes`.

This separation matters: base-type CV and pointer CV must not be normalized into the same field. Adding a new pointer-like modifier belongs in the declarator components and automatically reaches declarations and abstract type-ids.

#### Array of pointers versus pointer to array

```C++
int *arrayOfPointers[4];
int (*pointerToArray)[4];
```

For `arrayOfPointers`, `_DeclaratorBeforeInner` consumes `*`, `_DeclaratorName` consumes the name, and `_DeclaratorAfterInner` consumes `[4]` through `_DeclaratorArrayPart`. The array suffix binds to the name at that level, with the pointer applying to each element type.

For `pointerToArray`, `_DeclaratorInnerRequiredName` first creates a parenthesized `innerDeclarator` for `*pointerToArray`. The outer declarator then receives `[4]`. Keeping the nesting produces the opposite binding without inventing a separate “pointer-to-array type” production.

Any change to the shared `_DeclaratorArrayPart` must be tested in both shapes. Adding an array feature only to a variable-declaration consumer would fail to reach the parenthesized type-id and function-return forms.

#### Functions, function pointers, and arrays of function pointers

```C++
int function(double argument);
int (*callback)(double);
int (*callbacks[8])(double);
auto makeCallback() -> int (*)(double);
```

`_DeclaratorFunctionPart` is the one function-suffix implementation in all four declarations. Its parameters reuse `_FunctionParameter`; its trailing return type reuses `_Type`.

- `function` has a name followed directly by the function part.
- `callback` puts `*callback` in `innerDeclarator`, then attaches the function part outside the parentheses.
- `callbacks` puts the array suffix inside that nested pointer declarator before attaching the outer function part.
- `makeCallback` uses an ordinary required-name declarator for the function and an abstract declarator inside the deferred `_Type` for `int (*)(double)`.

The fourth case is an important orthogonality check: a complex abstract type appears inside a complex named declaration, but both use the same declarator component rules.

#### Abstract declarators in type-ids

```C++
using Pointer = int*;
using PointerToArray = int (*)[4];
using Callback = int (*)(double);

sizeof(int[4]);
static_cast<int*>(value);
```

`_UsingTypeDecl` and named casts reach the public `_Type` rule. Parenthesized `sizeof` uses `_TypeOrExpr`, which shares the same abstract declarators. `_Type` parses `_TypeBeforeDeclarator` and `_DeclaratorWithoutName`, so the same prefix, nesting, array, and function components are available with no identifier.

The anonymous equivalents line up with named declarations:

| Named declaration | Abstract type-id | Shared components |
| --- | --- | --- |
| `int *pointer` | `int*` | pointer prefix |
| `int array[4]` | `int[4]` | array suffix |
| `int (*pointer)[4]` | `int(*)[4]` | nested pointer plus outer array |
| `int (*callback)(double)` | `int(*)(double)` | nested pointer plus outer function part |

If a feature works only in the named or only in the abstract column, it was probably added to a consumer instead of the owning declarator component/configuration.

#### One base type with multiple declarators

```C++
int *left, right[4], (*callback)(double);
```

`VariablesDeclaration.type` stores `int` once. The no-semicolon variable core uses `_MultiVarsDeclVariablePartFirst` for `*left`. Complete file and class declarations use `_MultiVarsOrTypedFuncDeclVariablePart` for that first item. Both routes use `_MultiVarsDeclVariablePartSecond_Raw` for `right[4]` and the recursive `(*callback)(double)` tail. The no-semicolon route enters through `_MultiVarsDeclVariablePartSecond`, which requires names. Each `DeclaratorVariablePart` has an independent declarator and initializer, so `*` from the first item cannot leak into later items.

This is why first and subsequent variable-part rules exist even though they share declarator machinery. A new modifier must work after a comma as well as on the first declarator; copying the whole declaration rule for later items would destroy that invariant.

#### Parameters reuse optional-name declarators

```C++
void visit(
    int,
    const char* name,
    double values[3],
    int (*callback)(double)
);
```

Every item is parsed by `_FunctionParameter`:

- `int` uses the type-only alternative.
- `const char* name` attaches an optional-name pointer declarator.
- `double values[3]` attaches an optional-name array declarator.
- `int (*callback)(double)` attaches an optional-name nested function-pointer declarator.

C++ later adjusts array and function parameters to pointer types, but the current syntax AST preserves the written array or function shape. BuiltIn-Cpp does not perform that semantic adjustment and does not duplicate parameter-only array or function syntax.

`_CatchParameter` permits an optional name without an initializer. `_ForEachParameter` takes a name or binding list and leaves `:` to the statement rule. A declaration in `_ExprOrVarCondition` requires an initializer.

#### Declarator structure can intentionally remain ambiguous

```C++
S function(int(a));
S object((int(a)));
S dependent(auto()->C);
```

The first spelling has the classic function-declaration preference. The extra parentheses in the second force an object initializer. The third remains unresolved because establishing whether `C` is a type suitable for the trailing return requires lookup.

The current parser builds candidates through the same type, expression, parameter, and declarator rules rather than special `S`/`int` productions. It preserves the declarator binding structure and leaves lookup-dependent cases unresolved. Syntax-only preference gaps are recorded in [De-ambiguation Improvements](Cases_Improvement.md); they are not implemented by this grammar today.

#### Typedef declarations and aliases reach the same type shape differently

```C++
typedef int (*CallbackA)(double);
using CallbackB = int (*)(double);
```

The `typedef` form uses `_MultiTypedefVarsDeclWithoutKeyword`. Its shared base is `int` and `(*CallbackA)(double)` is a required-name declarator. The alias form uses `_UsingTypeDecl`. Its right side is one `_Type` containing the nameless `(*)(double)` declarator. Both paths share declarator components, so function-pointer support is implemented once.

In [DeclarationOthers.txt](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt), `__declspec` before `typedef` belongs to the wrapper's `keywords`. `_TypedefCompatibleDecl` attaches each specifier immediately after `typedef` to the `keywords` of the variable, class or enum declaration in `TypedefDeclaration.decl`. In `typedef __declspec(dllimport) BOOL (__stdcall *Callback)(DWORD flags);`, the pointer declarator keeps `__stdcall` and the outer function part keeps `DWORD flags`.

#### Untyped function-shaped declarators

```C++
struct Widget
{
    Widget(int value);
    ~Widget();
    operator bool() const;
};

template<typename T>
struct Box
{
    Box(T value);
    Box<T>(const Box<T>&);
    Box<T>(Box<T>&&) = delete;
};

Box(int) -> Box<int>;
```

These declarations have no `_TypeBeforeDeclarator`. `_DeclaratorUntypedFuncWithoutKeyword` expands `_DeclaratorUntypedFuncId` as a partial `Declarator` between the optional qualified prefix and the name attributes. `_DeclaratorFunctionPart` owns the parameters and suffixes such as `= delete`.

- The private `_CtorIdentifier` builds `id` from `_NameToken` for constructors and deduction guides. Expanding the token alternatives here keeps the shared type and expression paths together at the first identifier.
- With `allow_ctor_template_id` enabled, only this ordinary-name branch can also fill `Declarator.arguments` from `_GenericArguments`. In the C++17 copy constructor above, the first `<T>` belongs to the declarator and the second belongs to the parameter type. The indexer retains this spelling after its removal in C++20 ([CWG 2237](https://cplusplus.github.io/CWG/issues/2237.html)). Lookup determines whether the name matches the enclosing class.
- `_DtorIdentifier` and `_OperatorTypeIdentifier` fill only `id`. In `operator Box<int>() const`, `_TypeWithoutFuncVar` keeps `<int>` on the conversion target.

The ordinary-name branch intentionally accepts a little more than strict C++ would permit in every scope. That bounded over-acceptance keeps one untyped function-shaped declarator path. The syntax AST leaves the ordinary-name form unclassified, and compiler-invalid uses are outside the indexer's responsibility.

[`_UntypedFuncDeclVariablePart`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt) accepts a body for a constructor, destructor or conversion function. A forward declaration requires a semicolon instead. Both paths consume any following [separators](#declaration-separators). The body in `VarStatInit.stat` ends at `}`.

In `Owner(T) {};;` and the in-class `Box<T>(T) {};`, the constructor and the typed object with a parenthesized name cover the same source range. A single `DeclarationToResolve` holds both candidates. Consecutive choices stay independent inside one `ClassMemberPart`. A consumer can still consider class template argument deduction for `Box (object){};` when it has lookup information.

#### Typed function bodies

In `void f() {};;`, both readings share the type and occupy one member slot. The brace initializer requires the first semicolon and consumes the rest as separators. The function body consumes both as separators. The two candidates of [`DeclaratorVariablePartToResolve`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/DeclsFuncVar.txt) span `f() {};;`. Their `VarBraceInit` and `VarStatInit.stat` ranges each cover only `{}`. Without a semicolon the initializer path cannot finish. A body containing `return;` also leaves only the function reading.

#### Member pointers combine qualification, pointer, and nesting

```C++
int Widget::*member;
int (Widget::*method)(double) const;
```

In the current grammar, `_DeclaratorAKMember` contributes the `Widget::` qualification and a following pointer component contributes `*`. The data-member declaration can use those components directly. The member-function pointer puts `Widget::*method` in `innerDeclarator` and attaches `_DeclaratorFunctionPart` outside it, where `const` is a function qualifier.

The same `Member(Widget)` component appears alone before `f` in `T Widget::f() {}`. The parser records these components in order and leaves classification to later processing. Both `innerDeclarator` and `funcPart` can be populated, as in `T (::Widget::*)() const`.

As a complete type-id, `::a::b::c::*` fails because no split can start a second global name. In `::a::b::c*`, the full name supplies the base. In `::a(::b::c::*)`, the parentheses restore global qualification for the nested declarator. The parameter alternative still works in `::a(::b::c*)` and `::a(int ::b::c::*)`, where the enclosed tokens form a complete parameter.

#### Choosing a declarator configuration

| Context | Public entry | Name policy and restriction |
| --- | --- | --- |
| Complete type-id such as `int(*)[4]` | `_Type` → `_DeclaratorWithoutName` | no name; full suffix support |
| Conversion type in `operator int*()` | `_TypeWithoutFuncVar` → `_DeclaratorWithoutNameAndFuncVar` | no name; restricted direct suffixes |
| Variable or field `int *value` | `_DeclaratorRequiredName` | name required |
| Function parameter `int *value` or `int*` | `_DeclaratorOptionalName` | name optional |
| Catch parameter `const Error& error` | `_CatchParameter` → `_DeclaratorOptionalName` | name optional; no initializer |
| Range-for declaration `auto& item` | `_ForEachParameter` → required-name path | name required; `:` owned by statement |
| Constructor, destructor, conversion, or guide | `_DeclaratorUntypedFuncWithoutKeyword` | no base type; function part required |

Both `_DeclaratorOptionalName` and `_DeclaratorWithoutName` share the optional suffix after a leading component or an inner declarator. A suffix can also stand alone. In `void(int(...))`, the parameter's `(...)` can be a function suffix or a nested declarator containing an ellipsis. The [ambiguity boundary](../AmbiguityAndAstExecution.md#establishing-begin-and-end-boundaries) keeps both alternatives on the parameter declarator.

When a new C++ feature changes declarators, test every applicable row. If two rows need different acceptance, introduce one clearly named configuration switch at that dimension while keeping the component grammar shared.

#### Declaration keywords participate in the shared declarator grammar

```C++
template<typename T>
struct Owner
{
    friend int;
    friend typename T::Nested;
    friend typename T::template Rebind<int>;
    friend class Helper;
    friend class ::N::Type;

    friend int compare(const Owner&, const Owner&);
    template<typename U>
    friend void visit(U&& value);
};
```

`friend int;` and `friend int compare(...);` share a prefix. When the type is followed by a semicolon, [`_FriendTypeDecl`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt) produces a [`FriendTypeDeclaration`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Decls.txt) and the enclosing declaration consumes the semicolon. A following function declarator uses the ordinary `VariablesDeclaration` path. Its `keywords` keep `friend` in source order, including alongside `extern`. A template header wraps the function declaration as usual.

The field `FriendTypeDeclaration.type` has type `TypeOrExpr`. [`_QualifiedName`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt) supplies ordinary and elaborated names. [`_PrimitiveType`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt) supplies a `PrimitiveType` for a built-in type or a `QualifiedName` after `typename`. In the dependent example, `Rebind` owns the `template` token and the argument list containing `int`. The two rules start with distinct tokens, so a named type has only one route through the friend type rule.

`_DeclarationKeywordWithoutFriend` accepts plain `extern` and `_MSVC_Declspec`. `_DeclarationKeyword` adds `friend`. `_DeclaratorKeyword` combines those declaration-wide words with storage, function, and calling-convention words. Declaration routers use the narrower views where class/enum forwarding or friend declarations need different routing, while typed variable/function paths use `_DeclaratorKeyword` before the base type.

The position of `__declspec` determines which node owns it. In both declarations below, the variable part owns `value`.

```C++
extern __declspec(selectany) const Default value;
extern const __declspec(selectany) Default value;
```

In the first declaration, `VariablesDeclaration.keywords` contains `extern` and `__declspec(selectany)` in source order. The `ConstType` wraps the name `Default` directly. In the second, only `extern` belongs to the declaration. The `ConstType` wraps a [`DeclaratorType`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt) whose `keywords` holds the specifier, whose `type` is `Default` and whose `declarator` is null.

After a leading `const`, `volatile` or `__unaligned`, [`Types.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt) accepts one or more consecutive `_MSVC_Declspec` specifiers in a single ordered list. Each keeps its balanced payload. Without a specifier the qualifier wraps its operand directly. To preserve the [base type boundary](#why-base-types-and-declarators-are-separate), `_DeclspecQName` takes a name-ending operand and `_DeclspecElse` takes `_ShortTypeElse`. A trailing qualifier in `const __declspec(selectany) Default volatile` therefore wraps the entire qualified base.

The declarator prefix also admits `_DeclaratorKeyword`, so the current grammar accepts keyword orders such as `int static *method();` and records keywords at the syntactic level where they occur. It does not normalize one strict standard decl-specifier sequence. This is the implemented bounded over-acceptance: the same declarator combinators handle every position, while compiler-invalid arrangements are left for the compiler that validates input before the indexer sees it.

### Declarator configurations

| Public rule | Context contract |
| --- | --- |
| `_DeclaratorWithoutNameAndFuncVar` | Restricted abstract declarator used by conversion-function types; it excludes a direct outer function/array suffix. |
| `_DeclaratorWithoutName` | Full abstract declarator for a type-id. |
| `_DeclaratorOptionalName` | Declarator for parameters and similar contexts where the name may be absent. |
| `_DeclaratorRequiredName` | Declarator for variables, named bit-fields and other contexts that require a name. |
| `_InnerDeclaratorInnerRequiredName` | Required-name form behind an inner CV boundary; also supports later comma-separated declarators. |
| `_DeclaratorUntypedFuncWithoutKeyword` | Function-shaped declarator with no base type; its name may be ordinary, a destructor, or a conversion-function identifier. |

Do not merge these rules merely because they share most productions. Required, optional, and absent names are independent context options, and the restricted conversion type has a different suffix contract.

### Reuse from declarations

[`DeclarationVariable.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt) adds initialization and declaration context around declarators:

- Function parameters use an optional name and permit a default `=` initializer.
- Catch parameters use an optional name but not a general initializer.
- The `if`, `while` and `switch` condition rule accepts an initialized named declarator or structured binding alongside expressions. A classic `for` still uses only `_Expr` for its middle clause.
- Range-for parameters take a named declarator or binding head and leave the `:` delimiter to the statement rule.
- Ordinary variable declarations require a name and support all initializer forms.
- In a class member list, `_UnnamedBitField` builds a `Declarator` with a required `bitfield` and an absent `id`. Only the named path has an optional initializer. Both forms use `_Expr_NoComma` for the width. In `unsigned x : 1, : 2, y : 3;` each comma begins the next part, while parentheses still allow a comma expression inside a width.
- Constructors, destructors, conversion functions, and deduction-guide-like ordinary names use the untyped-function configuration.
- A comma tail reuses the shared base type but parses another declarator, as in `int *pointer, value;`.

When a declarator feature changes, first identify which structural region owns it. Then expose it through every configuration in which the standard permits it. Do not patch each declaration form independently.

## Responsibility boxes and public rules

The following catalog is the cross-file API of the current syntax. Private helpers are implementation details of their file and may be refactored without changing another box.

### `API.txt`

[`API.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt) owns canonical entry views, ambiguity unions, switch assignment, and the file parser root.

| Public rule | Responsibility |
| --- | --- |
| `_Type` | Complete type-id: a base type plus an optional full abstract declarator and allowed leading declarator keywords. Also a generated parser entry. |
| `_Expr_NoComma` | Canonical expression with `allow_GT` enabled and the comma operator excluded. |
| `_Expr` | Canonical full expression with `allow_GT` enabled. Also a generated parser entry. |
| `_Expr_Argument` | Comma-free expression with an optional pack-expansion ellipsis. |
| `_TypeOrExpr_NoComma_Raw` | Ambiguity union of a comma-free expression and a type that inherits the caller's switch values. |
| `_TypeOrExpr_Raw` | Ambiguity union of a full expression and a type that inherits the caller's switch values. |
| `_TypeOrExpr_NoComma_NoGT` | Template-list view of the comma-free type-or-expression union with `>` disabled. |
| `_TypeOrExpr` | Canonical ambiguity union of a full expression and a type. Also a generated parser entry. |

The private `_File` entry accepts a nonempty sequence of [declarations and separators](#declaration-separators). Only declarations enter `File.decls`.

### `QualifiedName.txt`

[`QualifiedName.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt) owns identifier forms and recursive qualified-name assembly.

`_ClassKey` records `Class`, `Struct` or `Union` on the first identifier. The enclosing name starts at `Context` for `class N::Type` and at `Root` for `class ::N::Type`. In both cases `N` carries the class key and `Type` is a `Member` whose `parent` is `N`. A rooted first component can own template arguments even without a following member. In `template<class T, class ::Box<int>>`, the first parameter declares a type and the second is an unnamed parameter of type `class ::Box<int>`.

| Public rule | Responsibility |
| --- | --- |
| `_NameToken` | Inline token alternatives for `ID`, `DECL_FINAL`, `DECL_ABSTRACT` and `OVERRIDE`. |
| `_NameIdentifier` | Ordinary identifier with `NameKinds::Normal`. |
| `_ElaboratedClassName` | Relative or globally qualified class-key name with optional template arguments and member components. |
| `_OtherElaboratedClassName` | The same forms except bare `class T`, which belongs to the type-parameter rule. |
| `_DtorIdentifier` | Destructor identifier beginning with `~`. |
| `_OperatorName` | Operator spelling after the caller consumes `operator`, including `<=>`, `co_await`, allocation, deallocation and literal operators. |
| `_AccessName` | Member-access target, including a terminal conversion or destructor name. |
| `_BareTemplateArgument` | Dependent template name without an applied argument list, restricted to template arguments. |
| `_TypeConstraint` | Optionally qualified constraint ending in an ordinary name with optional arguments. |
| `_OperatorTypeIdentifier` | Conversion-function identifier of the form `operator type`. |
| `_PlaceholderType` | `auto` or `decltype(auto)`. The latter has an `Auto` operand. In `decltype(auto(1))` the operand is a call expression. |
| `_QualifiedName_Raw` | Recursive chain of names, template arguments and a possible initial `decltype(expr)`. Only the root clause tests `allow_global`. |
| `_QualifiedTypeName` | Ordinary entry to the recursive chain with global qualification enabled. |
| `_QualifiedName` | Accepts a type-capable chain or elaborated class name. The former can end with a destructor or conversion-function ID in expressions and using-declarations. |
| `_QualifiedNameAfterTypename` | Dependent qualified name after `typename`, requiring at least one qualification step. |

### `Expressions.txt`

[`Expressions.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Expressions.txt) owns primary/postfix/prefix expressions and the complete precedence ladder.

| Public rule | Responsibility |
| --- | --- |
| `_PrimitiveExpr` | Literals, folds, named casts, system queries, requirements and lambdas. |
| `_BracedInitList` | Positional or designated elements, optional trailing comma and both braces. |
| `_BExpr_NoComma` | Braced list or assignment expression, including conditional, throw and yield expressions. An ungrouped comma ends the operand. |
| `_BExpr` | Adds the comma operator to the shared assignment ladder and gates a leading braced list with `allow_brace`. |
| `_ConstraintExpr` | Primary expressions joined by conjunction and disjunction. Parentheses reopen ordinary expressions. |
| `_Expr_NoComma_Raw` | Comma-free expression endpoint that inherits the caller's switch values. |
| `_Expr_Raw` | Full-expression endpoint that inherits the caller's switch values. |

### Literal suffixes

`_StringLiteralFragment` stores the complete spelling of each `STRING` or `RAWSTRING` token with kind `String`. When literals are adjacent, `_PrimitiveExpr` collects the fragments in source order in one `StringLiteral` node. Each fragment, including a raw literal, has its own optional suffix identifier. Numeric and character literals carry the same field. The lexer still absorbs built-in suffixes such as the one in `42ULL`. A separate name after a literal is accepted even across whitespace. Unsuffixed tokens need no extra object. Literal operator names continue through `_OperatorName`.

### Parenthesized operands of sizeof

A complete `sizeof(T)` uses one `_TypeOrExpr` operand. A name needs no lookup during parsing. Distinct call and abstract function-type readings of `int()` can remain inside the operand. In `int(a)` the call reading keeps the argument `a` and lookup can later decide whether the name denotes a type.

The top-level postfix operand excludes a lone group. Each postfix operation accepts a parenthesized left operand, so `sizeof (p)[i]`, `sizeof (x).member` and `sizeof (fn)(x)` keep the entire operation inside `sizeof`. Ordinary prefix and constraint entries accept the group itself. The optional pack token is shared by both forms.

### Allocation and deletion

`_NewType` combines the base with an optional `_NewDeclarator`. `NewExpr.type` is a list field populated with one type. A `DeclaratorArrayPart` with no `argument` preserves the empty brackets of `new int[]{1, 2}`. A parenthesized type uses `_Type` and sets `typeOpen`. Placement arguments and `init` stay separate, even in [competing readings of `new (T)(x)`](Ambiguity.md#typeorexpr).

`_DeletePrefix` records global or contextual scope. Both `_DeleteExpr` clauses build `DeleteExpr` without assigning `array`. Consumers need the original tokens to distinguish `delete p` from `delete[] p`.

### Operator precedence

Each precedence level reuses the tighter level and uses direct left recursion for its left-associative operators. Add an operator at the level matching its binding and associativity instead of creating a special consumer rule.

#### Coroutines

The [lexer](../../Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt) reserves `co_await`, `co_yield` and `co_return`. [`_WordToken`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt) accepts them in balanced payloads. Keeping them out of [`_NameToken`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/QualifiedName.txt) gives `co_yield *item;` one reading, a yield of a dereference.

`co_await` takes a required `_PrefixUnaryExpr` operand, including casts and postfix calls. In `co_await task.ready() + 1`, the call belongs to the await and the addition surrounds it. In `co_await (T)(a)`, only `(T)(a)` has call and cast candidates. The [`PrefixUnaryExpr`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Expressions.txt) and the [`OperatorIdentifier`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/QualifiedName.txt) for `operator co_await` both record `Operators::CoAwait`.

`_AssignmentExpr` builds `YieldExpr` with a required `_BExpr_NoComma` argument. It inherits `allow_GT` and accepts a braced list through the same rule. In `co_yield x = y, z` the yield owns the assignment and the surrounding expression owns the comma. In `co_yield Pair<T, U>(*x, *y)`, the comma can separate template arguments or join `co_yield Pair < T` and `U > (*x, *y)`. A `TypeOrExprToResolve` spans both complete readings. With `{*x, *y}` in place of the parentheses, only the template construction survives because a bare list cannot follow the comparison operator.

### `Types.txt`

[`Types.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Types.txt) owns base-type spelling and the boundary before declarators.

| Public rule | Responsibility |
| --- | --- |
| `_PrimitiveType` | Fundamental type spellings and `typename`-forced qualified types. |
| `_CallConstructibleType` | Types needing a separate parenthesized construction rule. Ordinary names already use postfix calls. |
| `_BaseExceptSharedName` | Forced and decorated bases for the type arm of the shared union. |
| `_TypeBeforeDeclarator_EndingWithQName` | Base ending in a name, including leading cv-qualifiers. |
| `_NonClassKeyDeclarationBase` | Name-ending base with a separate route for a leading `class`, `struct` or `union` key. |
| `_TypeBeforeDeclarator_Else` | Built-ins, placeholders including constrained placeholders, and bases ending in a qualifier or attribute. |
| `_TypeBeforeDeclarator` | Union of both endings, also used for braced construction. |
| `_TypeWithoutFuncVar` | Restricted type used in conversion-function identifiers, with no direct outer function/array suffix. |

### `Statements.txt`

[`Statements.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Statements.txt) owns statement composition and declaration/expression ambiguity in statement positions.

| Public rule | Responsibility |
| --- | --- |
| `_BlockStat` | Compound statement; exported for lambdas, function bodies, constructors, and other declaration files. |

The private `_Stat` rule is a generated parser entry. Statement internals remain private because other files need blocks, not arbitrary fragments of the statement router.

`_ExprStat` consumes the semicolon after a [yield or await expression](#coroutines). In `_OtherStats`, `co_return` owns its semicolon and takes the same optional full `_Expr` as `return`. The [`CoReturnStat`](../../Test/Source/BuiltIn-Cpp/Syntax/Ast/Statements.txt) node keeps `expr` null for `co_return;`, a `BraceExpr` for `co_return {a, b};` and a comma expression for `co_return a, b;`.

### `Generic.txt`

[`Generic.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Generic.txt) owns template delimiters and their type-or-expression contents.

| Public rule | Responsibility |
| --- | --- |
| `_GenericHeader` | Template parameters and an optional requires-clause. A [shared parameter](Ambiguity.md#template-parameters-and-arguments) can denote a constrained type or a constant. |
| `_GenericArguments` | Template argument list with type-or-expression arguments and pack expansions. [Lookup-dependent choices](#lookup-dependent-choices) can affect an individual argument or the whole list. |

Both depend on the no-comma/no-`>` view instead of copying expression or type syntax.

### `DeclaratorComponents.txt`

[`DeclaratorComponents.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorComponents.txt) owns declarator atoms and suffix objects.

| Public rule | Responsibility |
| --- | --- |
| `_MSVC_Declspec` | A `__declspec` keyword and its balanced payload in declaration and declarator prefixes, in class heads, after `typedef` or [after a leading type qualifier](#declaration-keywords-participate-in-the-shared-declarator-grammar). |
| `_DeclarationKeywordWithoutFriend` | Plain `extern` or `_MSVC_Declspec`. |
| `_DeclarationKeyword` | Adds `friend` to the declaration-keyword subset. |
| `_DeclaratorKeyword` | Storage, function, calling-convention, and extension keywords accepted around a declarator. |
| `_DeclaratorAKFirst` | Partial `Declarator` fragment accepted by the current grammar as the first prefix component. |
| `_DeclaratorAKFollow` | Partial fragment for subsequent prefix components, including CV. |
| `_DeclaratorAKCV` | CV-only fragment for an inner declarator boundary. |
| `_DeclaratorAKMember` | Member-qualification fragment ending in `::`; a separate `*` component completes a member pointer. |
| `_NewPointer` | Allocation pointer with optional member qualification, attributes and trailing qualifiers. |
| `_DeclaratorAKCtorDtor` | Qualified prefix contract for function-shaped declarators with no base type. |
| `_DeclaratorFunctionPart` | Parameters, keywords, attributes, optional trailing return and constraint with their suffix keywords. |
| `_DeclaratorFunctionPartOptionalParameters` | Lambda-oriented function suffix that may omit the explicit parameter list. |
| `_DeclaratorArrayPart` | One array suffix. |
| `_DeclaratorId` | Ordinary or operator-function declarator name. |
| `_DeclaratorUntypedFuncId` | Partial `Declarator` that fills `id` and, for an ordinary name in a class member, optional template `arguments`. |

### `DeclaratorConfigurations.txt`

[`DeclaratorConfigurations.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt) owns recursive assembly and context policies.

| Public rule | Responsibility |
| --- | --- |
| `_InnerDeclaratorInnerRequiredName` | Required-name declarator behind the nested inner boundary. |
| `_DeclaratorWithoutNameAndFuncVar` | Restricted nameless declarator for conversion types. |
| `_DeclaratorWithoutName` | Full abstract declarator. |
| `_DeclaratorOptionalName` | Full declarator with an optional name. |
| `_DeclaratorRequiredName` | Full declarator with a required name. |
| `_DeclaratorAfterClass` | First named declarator after a class key, except a bare class specifier. |
| `_BareClassSpecifier` | Undecorated `final` or `abstract` in the corresponding variable route. |
| `_FunctionDeclarator` | A typed definition requires a function suffix on the name or in a parenthesized inner declarator. This excludes a second reading of `Owner(T) {}` as a typed object with a body. |
| `_NewDeclarator` | Pointer and array components of an unparenthesized allocated type. |
| `_DeclaratorUntypedFuncWithoutKeyword` | Function-shaped declarator with no base type, using an ordinary, destructor, or conversion-function identifier. |

### `DeclarationVariable.txt`

[`DeclarationVariable.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt) combines types, declarators, initializers, bodies, and context-specific declaration policies.

| Public rule | Responsibility |
| --- | --- |
| `_VarCtorInit` | Parenthesized or braced initializer. |
| `_VarInit` | Any supported `=`, parenthesized, or braced initializer. |
| `_FunctionParameter` | Type-only or typed parameter with optional name and default. |
| `_CatchParameter` | Catch declaration with optional name. |
| `_ExprOrVarCondition` | Ambiguity-preserving expression or initialized declaration condition. |
| `_ForEachParameter` | Named declaration or structured binding without an initializer. |
| `_MultiTypedefVarsDeclWithoutKeyword` | Typedef-compatible declarator chain without the leading `typedef`. |
| `_MultiVarsDeclVariablePartSecond` | Required-name entry to the recursive tail after a shared base type or a class or enum definition. Complete declarations enter the raw rule directly to retain the member switch. |
| `_MultiVarsDecl` | Optionally keyword-prefixed variable declaration core that leaves its semicolon to the caller. |
| `_MultiVarsOrFuncForwardDecl` | Variable/function declaration core that still needs the caller's semicolon. |
| `_MultiVarsOrFuncDecl` | Complete variable or function declaration including its terminator or body and trailing separators. |

The words “forward” and “complete” mainly describe termination ownership here; they are not a complete semantic classification of C++ declarations.

### `DeclarationClasses.txt`

[`DeclarationClasses.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt) owns class-family declarations and recursively routes member declarations.

| Public rule | Responsibility |
| --- | --- |
| `_ClassDecl` | Class/struct/union definition, bases, access sections, body, and optional following declarators. |
| `_ClassForwardDecl` | Class/struct/union declaration without a body. |

### `DeclarationOthers.txt`

[`DeclarationOthers.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt) owns declaration families that do not belong to the class or variable boxes.

| Public rule | Responsibility |
| --- | --- |
| `_StaticAssertDecl` | `static_assert` declaration without its outer semicolon. |
| `_TypedefDecl` | `typedef` around a compatible variable, class, or enum declaration. |
| `_ExternDeclRejectSemicolon` | Linkage block with an optional language or a language string followed by one complete declaration or a separator run. |
| `_NsDecl` | Unnamed, ordinary or nested namespace definition. Leading `inline` belongs to the declaration and each named component has its own `inlineKeyword`. |
| `_UsingNsDecl` | Using-directive. |
| `_UsingValueDecl` | Ordered targets, each with its own optional `typename` and expansion marker. |
| `_ConceptDecl` | A concept name and its constraint under a template declaration. |
| `_ParenthesizedTokens` | Balanced payload shared by pragmas, attributes and declaration specifiers. |
| `_AttributeSpecifier` | One bracketed specifier with optional using namespace or one alignment specifier. |
| `_DeclarationAttribute` | The same specifier at the start of a complete declaration, with a separate [entry for prefix merging](#declaration-separators). |
| `_UsingTypeDecl` | Type-alias declaration. |
| `_FriendTypeDecl` | [Friend type declaration](#declaration-keywords-participate-in-the-shared-declarator-grammar) with a qualified name, built-in type or dependent `typename` form. |
| `_EnumDecl` | Scoped/unscoped enum definition and optional following declarators. |
| `_EnumForwardDecl` | Opaque scoped/unscoped enum declaration. |

### `Declarations.txt`

[`Declarations.txt`](../../Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt) is the declaration router and owns semicolon policy.

| Public rule | Responsibility |
| --- | --- |
| `_DeclNeedSemicolon` | Generated parser entry for a declaration core. The caller consumes the semicolon. |
| `_DeclSemicolon` | One discarded semicolon with optional preceding attribute specifiers. |
| `_DeclRejectSemicolon` | Complete file, namespace, linkage or template child declaration with its attributes and terminator or body. Explicit instantiations reuse the shared declaration core. A specialization retains its empty template header. |
| `_ClassMemberDecl` | Complete declaration in a default or labeled class section. Enables historical constructor template-ids. Allows unnamed bit-fields in the first and subsequent declarator positions. |

These rules depend back on class, enum, namespace, and variable rules, while the bodies route back through `_ClassMemberDecl` or `_DeclRejectSemicolon`. This cycle is intentional and is exactly why the narrow public API boundaries matter.

## Dependency topology

The files separate responsibilities, not graph layers. The major supported cycles are:

- qualified names → types → declarators → qualified names;
- expressions → types/declarators/generics/statements → expressions;
- declarator components → declarator configurations → variable declarations → function parameters → declarator components;
- declaration routers → class/namespace declarations → declaration routers.

Do not break these cycles by cloning rules into “lower” files. The parser compiler resolves public forward references after registering all symbols. Break a cycle only when the concepts themselves have become unnecessarily coupled, not merely because the file graph is cyclic.

## Maintenance workflow

When adding or correcting syntax:

1. Identify the syntactic dimension that changes: token formation, name, expression, base type, declarator component, initializer, statement, or declaration routing.
2. Modify the one rule box that owns that dimension.
3. Route every consumer through the same canonical public rule. Add a restricted view only when a context excludes a precise option.
4. Keep new helpers private. Mark the narrowest stable rule `@public` only when another file must call it.
5. Check whether competing alternatives share an `@ambiguous` AST base and can build a local ambiguity node without symbol lookup.
6. Check delimiter ownership, precedence, associativity, declarator name policy, and semicolon ownership.
7. Cover the feature in every structurally distinct context it affects, especially type-id versus declaration, first versus later declarators, ordinary versus nested declarators, and template contexts with `>` disabled.
8. Update this guide only when the grammar's semantic contract or maintenance invariant changes; mechanical rewrites should not create documentation churn.

Use [Tokenizer and Preprocessor Gaps](Cases_Tokenizer.md) when the issue occurs before phase-7 parsing, the versioned case files for missing standard syntax, and [De-ambiguation Improvements](Cases_Improvement.md) for syntax-only postpasses and deliberately preserved ambiguity.
