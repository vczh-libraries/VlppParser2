# A complete Workflow printer

[Printer.txt](#printertxt) shares 12 lexical rules across all eight public entries. One local rule handles 21 binary operators. The five syntax files contain **74 rules and 218 clauses**. Only **42 clauses** carry inline hints, down from 84 with explicit spacing throughout. The grammar now has six `@@" "` hints, nine `@@!` overrides and two `@prefer` markers. See the [size breakdown](#size).

[Spacing](#spacing) · [Constructor separators](#constructor-separators) · [Types](#types) · [Expressions](#expressions) · [Statements](#statements) · [Declarations](#declarations) · [Module](#module) · [Output examples](#output-examples) · [WfPrint overloads](#wfprint-overloads) · [Standalone declarations](#print-a-standalone-declaration) · [What still needs the application](#what-still-needs-the-application) · [Size](#size)

The sample follows `<Workflow repo>/Source/Parser/Syntax/Parser.xml`. Workflow and VlppParser2 share the same [lexer](../../../Test/Source/BuiltIn-Workflow/Syntax/Lexer.txt), [AST definitions](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast) and [five syntax files](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax). Both use [non-associative membership tests](#expressions) and require a [first item after the colon](#declarations) in base lists and constructor initializers. The [ambiguity probes](Facts.md#workflow-ambiguity-probes) document how earlier versions differed.

This [printer design](Generation.md) adds formatting to the Workflow grammar and [factors the class member list](#printing-declaration-lists) without changing the accepted member sequences. The application implements the single predicate of the [generated printer visitor](Generation.md#the-generated-printer-visitor).

## Printer.txt

`WfPrint` accepts attributes, types, expressions, statements, declarations and modules. Two overload families need a choice of entry. A coroutine provider uses `_CoProvider` when the original node survives and `_Statement` when it [expands to a block](Algorithm.md#selecting-after-desugaring). The [declaration wrapper](#print-a-standalone-declaration) expands the root and selects `_Declaration` or `_StateMachine` for each surviving node.

```text
class WfFormatting
{
    var fullParentheses : bool = true;
    var printExpandedExpression : bool = true;
    var printExpandedStatement : bool = true;
    var printExpandedDeclarations : bool = true;
}

// Request extra parentheses for binary operations except indexing.
predicate NeedParentheses;

// Follow a non-null replacement in the same slot.
desugar VirtualCfeExpression.expandedExpression(printExpandedExpression);
desugar VirtualCseExpression.expandedExpression(printExpandedExpression);
desugar VirtualCseStatement.expandedStatement(printExpandedStatement);

// Splice nonempty expansions into the enclosing declaration list.
desugar VirtualCfeDeclaration.expandedDeclarations(printExpandedDeclarations);
desugar VirtualCseDeclaration.expandedDeclarations(printExpandedDeclarations);

{
    newline "\r\n";
    indent "    ";

    wrap class UnaryExpression(fullParentheses);
    wrap class BinaryExpression(NeedParentheses);
    wrap class SetTestingExpression(fullParentheses);
    wrap class IfExpression(fullParentheses);
    wrap class TypeCastingExpression(fullParentheses);
    wrap class ExpectedTypeCastExpression(fullParentheses);

    "." "observe" @@! "(";
    ("const" | "observe") @@! ("," | "}");
    ("return" | "raise" | COROUTINE_OPERATOR) @@! (";" | ")");

    "," @@" ";
    @@" " ("=" | "|" | ":" | "as" | "on" | "of" | "in" | "is") @@" ";
    @@" " "not" "in";
    ("not" | "reversed" | "using" | "range" | "cast" | "case" | "delete") @@" ";
    ("return" | "raise" | COROUTINE_OPERATOR | "const" | "observe") @@" ";
    ("func" | "new" | "if" | "switch" | "$switch" | "for" | "while" | "catch") @@" " "(";
    "new" "*" @@" " "(";
    "cast" "*" @@" ";
    ("$goto_state" | "$push_state" | "$state_input" | "$state" | "$interface") @@" ";
}

@public printer _Attribute, _Type, _Expression, _Statement, _CoProvider, _Module;
@public printer _Declaration, _StateMachine;

printer _Exp1, _Exp2, _Exp3, _Exp4, _Exp5,
        _Exp6, _Exp7, _Exp8, _Exp9, _Exp11
{
    local @@" " (
        "^" | "*" | "/" | "%" |
        "+" | "-" | "&" | "|" |
        "shl" | "shr" |
        "<" | ">" | "<=" | ">=" | "==" | "!=" |
        "xor" | "and" | "or" | "??" | "="
    ) @@" ";
}
```

`class WfFormatting` declares the shared options. The grammar specifies the blank lines in each declaration list. No `format` overrides are needed. The single top-level block sets up indentation, grouping and lexical formatting for every entry. The two `@public printer` declarations export eight methods. The other `printer` declaration names ten [expression rules](#expressions) and adds no public methods.

The two `@@" "` actions in the `local` rule request a space before and after the matched token independently. Only tokens emitted directly by the current invocation of a listed rule can match. The list omits `_Exp0` for unary operators and membership, `_Exp10` for the conditional expression and `_ExpPrimitive` for indexing. The global rules handle the words `in` and `not in` emitted by `_SetTestingOperator`. The printer never needs to infer an operator from the shape of `BinaryExpression`.

Both the weak cast in `_ExpPrimitive` and the strong cast in `_Exp0` construct a `TypeCastingExpression`. A single `wrap class TypeCastingExpression(fullParentheses);` requests parentheses for both when the flag is on. For `BinaryExpression`, `NeedParentheses` tests `fullParentheses` and excludes `Index`. An operand that already needs parentheses gets just one pair. With `fullParentheses` off, the grammar still requires the inner pair in `a - (b - c)`.

The three expansion options default to following available [Workflow expansions](Facts.md#workflow-expansion-fields). Turn them off to print the original syntax even on an analyzed tree. The two expression classes have separate fields with the same name. Both follow the same flag. The statement flag covers switches, loops and coroutine providers. The declaration flag controls both kinds of list expansion.

The two range delimiters use `beginBoundary` and `endBoundary` independently. This preserves mixed ranges such as `range [a, b)` and corrects the [old range printer](Facts.md#workflow).

### Printing compiler-built trees

Workflow and GacUI can construct an AST directly. A token field then contains the spelling the producer wants to see, even when the Workflow lexer would split it or classify it differently. The [generated printer](Generation.md#printing-a-stored-spelling) writes every captured spelling intact. It needs no declaration or predicate to identify compiler-generated occurrences. The examples use shorthand for the existing nodes.

| Stored field | Output in context | What happens on reparse |
| --- | --- | --- |
| `WfFloatingExpression("2")` in GacUI's `Percentage` assignment | `2 of (::system::Double)` | `2` becomes an integer node. The annotation still supplies `Double`. |
| `WfFloatingExpression("0")` from `CreateDefaultValue` | `0 of (::system::Single)` | The same rule applies to the default value. |
| `WfIntegerExpression("-7")` from RPC `CreateInt` | `return -7;` | The parser builds unary minus over `7`. |
| `WfIntegerExpression("-7")` under an `Int8` annotation | `-7 of (::system::Int8)` | The parser applies the annotation to `7` before negating it. |
| `WfFloatingExpression("-2")` as the element of a membership test | `-2 in xs` | The parser can read the minus as applying to the whole test. |
| A synthetic `NAME` such as `<prop>Name` | `<prop>Name` | The spelling can be useful in a diagnostic even when it cannot be parsed as a name. |

The examples turn optional wrapping off. An integer or floating-point node fits `_ExpPrimitive` directly. A leading minus inside the field stays inside its token range. There is no additional `WfUnaryExpression` to visit or record. For a real unary node the grammar uses `_Exp0`. The operand of `of` and the element of `in` require `_ExpPrimitive`, so those slots group an actual unary node even with `fullParentheses = false`.

These [compiler-built spellings](Facts.md#compiler-generated-spellings) can occur with any `desugar` setting. In `return -7;`, the lexical rule for `return` supplies the space. The lexer reads the integer field as two tokens. The inserted space fixes that gap. [Automatic separation](Generation.md#automatic-separation) keeps the joined spelling intact and may still separate other words elsewhere. The field still covers indices 7–8. No layout rule inserts a space inside the sign and digits. Likewise, the binary operator rules cannot split `<prop>Name`.

Check the output and ranges of the original objects with both writer overloads. For numeric examples, compare the intended binding and value where the text is valid source. An unannotated `2` alone cannot promise a floating-point type. Keep the [ordinary round-trip check](Algorithm.md#what-counts-as-a-solution) for source trees.

Workflow checks a direct negative literal against its expected signed or floating-point type. Both `(-7) of Int8` and `-7 of Int8` evaluate to the same `Int8` value. The difference matters at the lower bound. `(-128) of Int8` succeeds, but `-128 of Int8` parses as `-(128 of Int8)` and `128` is out of range for `Int8`. The [analyzer tests](Facts.md#compiler-generated-spellings) cover the parsed unary expression. A stored `"-128"` alone carries no such grouping information. Printing it preserves the spelling and can yield code that fails analysis.

### RPC wrapper output

The [RPC generators](Facts.md#compiler-generated-statements) now supply ordinary Workflow syntax for both of these cases.

| Input to the printer | What to check |
| --- | --- |
| A local variable named `jsonObject` | Print the declaration and all references as `NAME`. Keep `object` in type positions and preserve JSON keys. |
| An `if` branch, switch case, default or protected `try` body in a `_Block` slot | Print the existing `WfBlockStatement` and record its range. Preserve a direct `else if`. |

Print both wrapper trees before `Rebuild` and after analysis. A bare `return` in a `try` slot requiring a block causes a structural error before tokenization. A wrapper can still contain signed type IDs or synthetic names. Check those fields separately and verify that the [emitter](#wfprint-overloads) retains input positions with both debugger maps.

## Spacing

Read each [lexical rule](Generation.md#lexical-formatting) at the gap marked by `@@`. An explicit hint in the syntax takes precedence. Otherwise try the current rule's settings before inherited defaults. The first match wins. For example, both the local and global rules cover `=` in an assignment, so only one space appears on each side. The global rule also covers `=` in variable declarations and `|` in enum declarations.

With `fullParentheses` off, `a - -b` has two minus tokens. The first comes directly from `_Exp3` and gets a space on each side, even though each operand comes from another rule. The second comes from `_Exp0`. The local rule never follows a child call or a reuse such as `!_Exp2` into another rule. In `a[-b]` the unary minus stays tight. In `a[b - c]` the nested `_Exp3` invocation applies its own rule.

| Output | How the gap is decided |
| --- | --- |
| `f(x, y)`, `if (x)` | The comma rule applies in both argument lists and parameter lists. The keyword `if` requests a space before `(`. A function name leaves that gap empty. |
| `x.observe(a on b)`, `observe (func () : (int))[]` | The leading `.` distinguishes the member form. The first rule stops the later space after `observe`. |
| `return;`, `return (x + y);`, `$switch (continue, return)` | The next token distinguishes a missing operand from a parenthesized one. |
| `x : int`, `@meta:id`, `done:;` | Colons normally have spaces on both sides. The attribute and end label each mark both gaps with `@@!`. |
| `new (Button)()` | The explicit `@@"("` becomes a visible token. The `"new"` rule sees it. Lexical formatting supplies the space before the tokenization check freezes both sides of the inserted parenthesis. |
| `cast (T) (a + b)`, `new (T)()` | The same `)` and `(` meet in both. Only the strong cast requests a space after its type. |
| `(a ? b : c)`, `T?` | Only the conditional expression adds spaces around `?`. |
| `static func`, `else if` | The [lexer check](Generation.md#output-and-positions) separates words that would merge. |

The six explicit spaces cover the constructor separator, the operand of a strong cast, both sides of the conditional `?`, inline parameter attributes and the configuration of an automatic property. The nine `@@!` hints keep punctuation tight in attributes, labels, switch cases and base constructor calls. After lexical formatting, the [tokenization check](Algorithm.md#decide-what-can-change) leaves all of these joins and insertions untouched. The unmarked gap in `else if` remains editable.

## Constructor separators

For `{a; b;}`, the semicolon belongs to **each argument**. The space belongs **between arguments**. The selected arm of [`_ExpPrimitive`](#expressions) is

```syntax
"{" {_CtorFragment:arguments ";" ; @@" "} "}"
```

The quoted `";"` is a Workflow token. The unquoted `;` introduces a [printer-only separator](Generation.md#printer-only-separators). Removing the separator for parsing leaves `{_CtorFragment:arguments ";"}`. The printer runs it zero times for `{}` and `{a;}`, once for `{a; b;}` and twice for `{a; b; c;}`. No global rule after `;` is needed.

The [source clause](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt) factors out the first argument. With `A` standing for one `_CtorFragment:arguments`, put the spelling preference on its second arm as `[A ({A} | @prefer {";" A} ";")]`. To put the space in a separator, the listing below regroups the contents as `A {A} | @prefer {A ";" ; @@" "}`. The first arm still accepts a nonempty sequence without semicolons. Only the second accepts an empty sequence. Both capture the same ordered list. When both arms are safe, `@prefer` selects the terminated spelling. Erasing the marker for parsing preserves both forms.

## Types

[Syntax/Types.txt](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Types.txt) uses the existing type grouping rule twice in the function type. The outer `@@"("` and `@@")"` enclose the function type. The inner pair encloses its result. Both are unconditional. The ordinary `"("` and `")"` around the argument list remain part of the grammar.

```text
@public @parser _Type
    ::= "void" as PredefinedType {name = Void}
    ::= "object" as PredefinedType {name = Object}
    ::= "interface" as PredefinedType {name = Interface}
    ::= "int" as PredefinedType {name = Int}
    ::= "uint" as PredefinedType {name = UInt}
    ::= "float" as PredefinedType {name = Float}
    ::= "double" as PredefinedType {name = Double}
    ::= "string" as PredefinedType {name = String}
    ::= "char" as PredefinedType {name = Char}
    ::= "bool" as PredefinedType {name = Bool}
    ::= NAME:name as ReferenceType
    ::= @@"(" "func" "(" {_Type:arguments ; ","} ")"
        ":" @@"(" _Type:result @@")" @@")" as FunctionType
    ::= "variant" "<" {_Type:arguments ; ","} ">" as VariantType
    ::= _Type:element "*" as RawPointerType
    ::= _Type:element "^" as SharedPointerType
    ::= _Type:element "?" as NullableType
    ::= _Type:element "{" "}" as EnumerableType
    ::= _Type:value "[" [_Type:key] "]" as MapType {writability = Writable}
    ::= "observe" _Type:element "[" "]" as ObservableListType
    ::= "const" _Type:value "[" [_Type:key] "]" as MapType {writability = Readonly}
    ::= _Type:parent "::" NAME:name as ChildType
    ::= "::" NAME:name as TopQualifiedType
    ::= "(" !_Type ")"
    ;
```

## Expressions

[`_Exp0`](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt#L78-L84) builds `SetTestingExpression`. **Both operands use `_ExpPrimitive`**. The shared `_SetTestingOperator` sets `test` for `in` and `not in`. The [operand rules](Algorithm.md#membership-operands-in-workflow) require parentheses for either nesting of `a in b in c`.

`@@"(" _Type:type @@")"` applies to a particular occurrence, so `new (Button)()` and `typeof(int)` can use the same `_Type` rule. The two `@escaping` fields use their prepared token spellings, including the dollar sign on `FORMATSTRING`.

```text
_CtorFragment
    ::= _Expression:key [":" _Expression:value] as ConstructorArgument
    ;

_LetVariable
    ::= NAME:name "=" _Expression:value as LetVariable
    ;

_VirtualExpression
    ::= FORMATSTRING:value as FormatExpression
    ::= "bind" "(" _Expression:expression ")" as BindExpression
    ::= "$coroutine" ["(" NAME:name ")"] @indent _Block:statement as NewCoroutineExpression
    ::= "new" @@"(" _Type:type @@")" "(" "using" _Expression:expression ")"
        as MixinCastExpression
    ::= "$" "." NAME:name as CoOperatorExpression
    ;

_BeginBoundary
    ::= "(" as partial RangeExpression {beginBoundary = Exclusive}
    ::= "[" as partial RangeExpression {beginBoundary = Inclusive}
    ;

_EndBoundary
    ::= ")" as partial RangeExpression {endBoundary = Exclusive}
    ::= "]" as partial RangeExpression {endBoundary = Inclusive}
    ;

_SetTestingOperator
    ::= "in" as partial SetTestingExpression {test = In}
    ::= "not" "in" as partial SetTestingExpression {test = NotIn}
    ;

_ExpPrimitive
    ::= "null" as LiteralExpression {value = Null}
    ::= "true" as LiteralExpression {value = True}
    ::= "false" as LiteralExpression {value = False}
    ::= INTEGER:value as IntegerExpression
    ::= FLOAT:value as FloatingExpression
    ::= STRING:value as StringExpression
    ::= "this" as ThisExpression
    ::= NAME:name as ReferenceExpression
    ::= ORDERED_NAME:name as OrderedNameExpression
    ::= "(" !_Expression ")"
    ::= "[" _Expression:body "]" as OrderedLambdaExpression
    ::= _Function:function as FunctionExpression
    ::= "let" _LetVariable:variables {"," _LetVariable:variables}
        "in" "(" _Expression:expression ")" as LetExpression
    ::= "range" _BeginBoundary _Expression:begin "," _Expression:end _EndBoundary
        as RangeExpression
    ::= "{" (
            _CtorFragment:arguments {_CtorFragment:arguments}
          | @prefer {_CtorFragment:arguments ";" ; @@" "}
        ) "}" as ConstructorExpression
    ::= "new" @@"(" _Type:type @@")" "(" {_Expression:arguments ; ","} ")"
        as NewClassExpression
    ::= "new" @@"(" _Type:type @@")" @indent "{" @indent_push
            {@indent _Declaration:declarations ; @indent}
        @indent_pop @indent "}" as NewInterfaceExpression
    ::= _ExpPrimitive:parent "." "observe" "(" _Expression:expression
            ["on" _Expression:events {"," _Expression:events}]
        ")" as ObserveExpression {observeType = SimpleObserve}
    ::= _ExpPrimitive:parent "." "observe" "as" NAME:name "(" _Expression:expression
            ["on" _Expression:events {"," _Expression:events}]
        ")" as ObserveExpression {observeType = ExtendedObserve}
    ::= _ExpPrimitive:function "(" [_Expression:arguments {"," _Expression:arguments}] ")"
        as CallExpression
    ::= _ExpPrimitive:parent "." NAME:name as MemberExpression
    ::= _ExpPrimitive:parent "::" NAME:name as ChildExpression
    ::= _ExpPrimitive:first "[" _Expression:second "]" as BinaryExpression {op = Index}
    ::= _ExpPrimitive:expression "of" @@"(" _Type:type @@")" as InferExpression
    ::= _ExpPrimitive:expression "is" @@"(" _Type:type @@")"
        as TypeTestingExpression {test = IsType}
    ::= _ExpPrimitive:expression "is" "not" @@"(" _Type:type @@")"
        as TypeTestingExpression {test = IsNotType}
    ::= _ExpPrimitive:expression "is" "null" as TypeTestingExpression {test = IsNull}
    ::= _ExpPrimitive:expression "is" "not" "null" as TypeTestingExpression {test = IsNotNull}
    ::= _ExpPrimitive:expression "as" @@"(" _Type:type @@")"
        as TypeCastingExpression {strategy = Weak}
    ::= _ExpPrimitive:expression "as" "*" as ExpectedTypeCastExpression {strategy = Weak}
    ::= "typeof" "(" _Type:type ")" as TypeOfTypeExpression
    ::= "type" "(" _Expression:expression ")" as TypeOfExpressionExpression
    ::= "attach" "(" _Expression:event "," _Expression:function ")" as AttachEventExpression
    ::= "detach" "(" _Expression:event "," _Expression:handler ")" as DetachEventExpression
    ::= "::" NAME:name as TopQualifiedExpression
    ::= !_VirtualExpression
    ;

_Exp0
    ::= !_ExpPrimitive
    ::= _ExpPrimitive:element _SetTestingOperator _ExpPrimitive:collection
        as SetTestingExpression
    ::= "+" _Exp0:operand as UnaryExpression {op = Positive}
    ::= "-" _Exp0:operand as UnaryExpression {op = Negative}
    ::= "not" _Exp0:operand as UnaryExpression {op = Not}
    ::= "variant" "in" _Exp0:operand as UnaryExpression {op = VariantExtract}
    ::= "cast" @@"(" _Type:type @@")" @@" " _Exp0:expression
        as TypeCastingExpression {strategy = Strong}
    ::= "cast" "*" _Exp0:expression as ExpectedTypeCastExpression {strategy = Strong}
    ;

_Exp1
    ::= !_Exp0
    ::= _Exp1:first "^" _Exp0:second as BinaryExpression {op = Exp}
    ;

_Exp2
    ::= !_Exp1
    ::= _Exp2:first "*" _Exp1:second as BinaryExpression {op = Mul}
    ::= _Exp2:first "/" _Exp1:second as BinaryExpression {op = Div}
    ::= _Exp2:first "%" _Exp1:second as BinaryExpression {op = Mod}
    ;

_Exp3
    ::= !_Exp2
    ::= _Exp3:first "+" _Exp2:second as BinaryExpression {op = Add}
    ::= _Exp3:first "-" _Exp2:second as BinaryExpression {op = Sub}
    ::= _Exp3:first "&" _Exp2:second as BinaryExpression {op = FlagAnd}
    ::= _Exp3:first "|" _Exp2:second as BinaryExpression {op = FlagOr}
    ;

_Exp4
    ::= !_Exp3
    ::= _Exp4:first "shl" _Exp3:second as BinaryExpression {op = Shl}
    ::= _Exp4:first "shr" _Exp3:second as BinaryExpression {op = Shr}
    ;

_Exp5
    ::= !_Exp4
    ::= _Exp5:first "<" _Exp4:second as BinaryExpression {op = LT}
    ::= _Exp5:first ">" _Exp4:second as BinaryExpression {op = GT}
    ::= _Exp5:first "<=" _Exp4:second as BinaryExpression {op = LE}
    ::= _Exp5:first ">=" _Exp4:second as BinaryExpression {op = GE}
    ::= _Exp5:first "==" _Exp4:second as BinaryExpression {op = EQ}
    ::= _Exp5:first "!=" _Exp4:second as BinaryExpression {op = NE}
    ;

_Exp6
    ::= !_Exp5
    ::= _Exp6:first "xor" _Exp5:second as BinaryExpression {op = Xor}
    ;

_Exp7
    ::= !_Exp6
    ::= _Exp7:first "and" _Exp6:second as BinaryExpression {op = And}
    ;

_Exp8
    ::= !_Exp7
    ::= _Exp8:first "or" _Exp7:second as BinaryExpression {op = Or}
    ;

_Exp9
    ::= !_Exp8
    ::= _Exp9:first "??" _Exp8:second as BinaryExpression {op = FailedThen}
    ;

_Exp10
    ::= !_Exp9
    ::= _Exp9:condition @@" " "?" @@" " _Exp10:trueBranch ":" _Exp10:falseBranch
        as IfExpression
    ;

_Exp11
    ::= !_Exp10
    ::= _Exp10:first "=" _Exp11:second as BinaryExpression {op = Assign}
    ;

@public @parser _Expression
    ::= !_Exp11
    ;
```

## Statements

[Syntax/Statements.txt](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Statements.txt) puts the first break inside the loop and the closing break after the pop. `_ElseStat` chooses the layout after `else`. The required `_Block:trueBranch` keeps any nested `if` inside the closing brace. The [preferred optional](Algorithm.md#dangling-else-with-a-preferred-optional) needs no extra grouping here. The lexical rules for `COROUTINE_OPERATOR` and `","` give `$Await;` for zero arguments and `$Await a, b;` for two.

```text
_SwitchCase
    ::= "case" _Expression:expression @@! ":" @indent _Block:statement as SwitchCase
    ;

@public _Block
    ::= "{" @indent_push
            {@indent _Statement:statements}
            [@indent NAME:endLabel @@! ":" @@! ";"]
        @indent_pop @indent "}" as BlockStatement
    ;

_ElseStat
    ::= @indent !_Block
    ::= !_If
    ;

_If
    ::= "if" "("
            ["var" NAME:name ":" _Type:type "="]
            _Expression:expression ")"
        @indent _Block:trueBranch
        +[@indent "else" _ElseStat:falseBranch] as IfStatement
    ;

_ForOperator
    ::= "in" as partial ForEachStatement {direction = Normal}
    ::= "in" "reversed" as partial ForEachStatement {direction = Reversed}
    ;

_VirtualStatement
    ::= "switch" "(" _Expression:expression ")"
        @indent "{" @indent_push
            {@indent _SwitchCase:caseBranches}
            [@indent "default" @@! ":" @indent _Block:defaultBranch]
        @indent_pop @indent "}" as SwitchStatement
    ::= "for" "(" NAME:name _ForOperator _Expression:collection ")"
        @indent _Block:statement as ForEachStatement
    ;

_CoStatement
    ::= "$pause" (";" | @indent _Block:statement) as CoPauseStatement
    ::= ["var" NAME:varName "="] COROUTINE_OPERATOR:opName
        {_Expression:arguments ; ","} ";" as CoOperatorStatement
    ;

@public @parser _CoProvider
    ::= ("$" | COROUTINE_OPERATOR:name) _Block:statement as CoProviderStatement
    ;

_StateSwitchHead
    ::= "$switch" "(" "raise" ")" as StateSwitchStatement {type = Default}
    ::= "$switch" "(" "continue" ")" as StateSwitchStatement {type = Pass}
    ::= "$switch" "(" "continue" "," "return" ")" as StateSwitchStatement {type = PassAndReturn}
    ::= "$switch" "(" ")" as StateSwitchStatement {type = Ignore}
    ::= "$switch" "(" "return" ")" as StateSwitchStatement {type = IgnoreAndReturn}
    ;

_StateSwitchArgument
    ::= NAME:name as StateSwitchArgument
    ;

_StateSwitchCase
    ::= "case" NAME:name "("
            [_StateSwitchArgument:arguments {"," _StateSwitchArgument:arguments}]
        ")" @@! ":" @indent _Block:statement as StateSwitchCase
    ;

_StateStatement
    ::= !_StateSwitchHead
        @indent "{" @indent_push
            {@indent _StateSwitchCase:caseBranches}
        @indent_pop @indent "}"
    ::= "$goto_state" NAME:name "(" {_Expression:arguments ; ","} ")" ";"
        as StateInvokeStatement {type = Goto}
    ::= "$push_state" NAME:name "(" {_Expression:arguments ; ","} ")" ";"
        as StateInvokeStatement {type = Push}
    ;

@public @parser _Statement
    ::= !_Block
    ::= "goto" NAME:label ";" as GotoStatement
    ::= _Variable:variable as VariableStatement
    ::= "break" ";" as BreakStatement
    ::= "continue" ";" as ContinueStatement
    ::= "return" [_Expression:expression] ";" as ReturnStatement
    ::= "delete" _Expression:expression ";" as DeleteStatement
    ::= "raise" [_Expression:expression] ";" as RaiseExceptionStatement
    ::= !_If
    ::= "while" "(" _Expression:condition ")" @indent _Block:statement as WhileStatement
    ::= "try" @indent _Block:protectedStatement
        [@indent "catch" "(" NAME:name ")" @indent _Block:catchStatement]
        [@indent "finally" @indent _Block:finallyStatement] as TryStatement
    ::= _Expression:expression ";" as ExpressionStatement
    ::= !_VirtualStatement
    ::= !_CoStatement
    ::= !_StateStatement
    ;
```

## Declarations

The declaration rules below keep attributes inline on function arguments and on their own lines for declarations, enum items and struct members. The extra level for base constructor calls ends before the constructor body. `_FunctionArgumentList` is included for comparison even though the current grammar spells out the argument list at each call site.

The two arrays in `_StateMachine` preserve order within each kind of entry but lose their relative order. At each iteration, `@prefer` selects the input arm whenever both arms can complete the list. The generated body therefore prints all inputs before the states. The separator adds a break between successive entries, including the transition from the last input to the first state. Each arm starts with its own break. The [pending indentation](Generation.md#layout-in-syntax) applies only to the next token, so the intervening line stays empty. Functions, constructors, state inputs and states all use `_FunctionArgument` to retain parameter attributes.

For `class A`, `interface A` and `interface A*`, the colon in `_ClassBody` requires a first `_Type`. In `class A : B, C {}`, the first capture consumes `B` and the repetition continues at `C` in the same `baseTypes` array. With no bases, all three forms omit the colon.

In [`_Constructor`](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt#L84-L89), both `new ()` and `new* ()` require a first `_BaseConstructorCall` after the colon. For `new () : B(), C() {}`, the initializers print on separate indented lines, starting with `:B()` and `,C()`. With no calls, the printer skips the entire optional including the indentation scope. The [earlier grammar](Algorithm.md#the-optional-colon) illustrates when a printer needs a default for an empty list.

```text
_StateInput
    ::= "$state_input" NAME:name "(" {_FunctionArgument:arguments ; ","} ")" ";" as StateInput
    ;

_StateDecl
    ::= "$state" ("default" | NAME:name) "(" {_FunctionArgument:arguments ; ","} ")"
        @indent _Block:statement as StateDeclaration
    ;

_StateMachine
    ::= "$state_machine"
        @indent "{" @indent_push
            {@prefer @indent _StateInput:inputs | @indent _StateDecl:states ; @indent}
        @indent_pop @indent "}" as StateMachineDeclaration
    ;

_Attribute
    ::= "@" NAME:category @@! ":" @@! NAME:name ["(" _Expression:value ")"] as Attribute
    ;

_Namespace
    ::= "namespace" NAME:name
        @indent "{" @indent_push
            {@indent _Declaration:declarations ; @indent}
        @indent_pop @indent "}" as NamespaceDeclaration
    ;

_FunctionArgument
    ::= {_Attribute:attributes @@" "} NAME:name ":" _Type:type as FunctionArgument
    ;

_FunctionArgumentList
    ::= "(" {_FunctionArgument:arguments ; ","} ")" as partial FunctionDeclaration
    ;

_FunctionStat
    ::= !_Block
    ::= !_CoProvider
    ;

_FunctionBody
    ::= "(" {_FunctionArgument:arguments ; ","} ")"
        ":" @@"(" _Type:returnType @@")"
        (@indent _FunctionStat:statement | ";") as partial FunctionDeclaration
    ;

_FunctionKind
    ::= "static" "func" as partial FunctionDeclaration {functionKind = Static}
    ::= "override" "func" as partial FunctionDeclaration {functionKind = Override}
    ::= "func" as partial FunctionDeclaration {functionKind = Normal}
    ;

@public _Function
    ::= _FunctionKind NAME:name _FunctionBody as FunctionDeclaration {anonymity = Named}
    ::= _FunctionKind _FunctionBody as FunctionDeclaration {anonymity = Anonymous}
    ;

@public _Variable
    ::= "var" NAME:name [":" _Type:type]
        "=" _Expression:expression ";" as VariableDeclaration
    ;

_Event
    ::= "event" NAME:name "(" {_Type:arguments ; ","} ")" ";" as EventDeclaration
    ;

_Property
    ::= "prop" NAME:name ":" _Type:type
        "{" NAME:getter ["," NAME:setter] [":" NAME:valueChangedEvent] "}"
        as PropertyDeclaration
    ;

_StaticInit
    ::= "static" @indent _Block:statement as StaticInitDeclaration
    ;

_BaseConstructorCall
    ::= _Type:type "(" [_Expression:arguments {"," _Expression:arguments}] ")"
        as BaseConstructorCall
    ;

_ConstructorType
    ::= "new" as partial ConstructorDeclaration {constructorType = SharedPtr}
    ::= "new" "*" as partial ConstructorDeclaration {constructorType = RawPtr}
    ;

_Constructor
    ::= _ConstructorType "(" {_FunctionArgument:arguments ; ","} ")"
        [@indent_push
            @indent ":" @@! _BaseConstructorCall:baseConstructorCalls
            {@indent "," @@! _BaseConstructorCall:baseConstructorCalls}
        @indent_pop]
        @indent _Block:statement as ConstructorDeclaration
    ;

_Destructor
    ::= "delete" @indent _Block:statement as DestructorDeclaration
    ;

_ClassBody
    ::= [":" _Type:baseTypes {"," _Type:baseTypes}]
        @indent "{" @indent_push
            [
                @indent _Declaration:declarations
                {@indent @indent _Declaration:declarations}
                [@indent @indent _StateMachine:declarations]
              | @indent _StateMachine:declarations
            ]
        @indent @indent_pop "}" as partial ClassDeclaration
    ;

_Class
    ::= "class" NAME:name _ClassBody as ClassDeclaration {kind = Class, constructorType = Undefined}
    ::= "interface" NAME:name _ClassBody as ClassDeclaration {kind = Interface, constructorType = SharedPtr}
    ::= "interface" NAME:name "*" _ClassBody as ClassDeclaration {kind = Interface, constructorType = RawPtr}
    ;

_EnumItemNumber
    ::= INTEGER:number as partial EnumItem {kind = Constant}
    ;

_EnumItemInt
    ::= NAME:name as EnumItemIntersection
    ;

_EnumItemFlags
    ::= _EnumItemInt:intersections {"|" _EnumItemInt:intersections}
        as partial EnumItem {kind = Intersection}
    ;

_EnumItem
    ::= {_Attribute:attributes @indent} NAME:name "=" _EnumItemNumber "," as EnumItem
    ;

_EnumItemWithFlags
    ::= {_Attribute:attributes @indent} NAME:name "="
        (_EnumItemNumber | _EnumItemFlags) "," as EnumItem
    ;

_Enum
    ::= "enum" NAME:name
        @indent "{" @indent_push
            @indent _EnumItem:items {@indent _EnumItem:items}
        @indent_pop @indent "}" as EnumDeclaration {kind = Normal}
    ::= "flagenum" NAME:name
        @indent "{" @indent_push
            @indent _EnumItemWithFlags:items {@indent _EnumItemWithFlags:items}
        @indent_pop @indent "}" as EnumDeclaration {kind = Flag}
    ;

_StructMember
    ::= {_Attribute:attributes @indent} NAME:name ":" _Type:type ";" as StructMember
    ;

_Struct
    ::= "struct" NAME:name
        @indent "{" @indent_push
            {@indent _StructMember:members}
        @indent_pop @indent "}" as StructDeclaration
    ;

_APConfig
    ::= "{" "}"
            as partial AutoPropertyDeclaration
            {configConst = Writable, configObserve = Observable}
    ::= "{" "const" "}"
            as partial AutoPropertyDeclaration
            {configConst = Readonly, configObserve = Observable}
    ::= "{" "not" "observe" "}"
            as partial AutoPropertyDeclaration
            {configConst = Writable, configObserve = NotObservable}
    ::= "{" "const" "," "not" "observe" "}"
            as partial AutoPropertyDeclaration
            {configConst = Readonly, configObserve = NotObservable}
    ;

_AutoPropertyKind
    ::= "static" "prop" as partial AutoPropertyDeclaration {functionKind = Static}
    ::= "override" "prop" as partial AutoPropertyDeclaration {functionKind = Override}
    ::= "prop" as partial AutoPropertyDeclaration {functionKind = Normal}
    ;

_AutoProperty
    ::= _AutoPropertyKind NAME:name ":" _Type:type
        ["=" _Expression:expression] @@" " _APConfig as AutoPropertyDeclaration
    ;

_CastResultInterface
    ::= "$interface" NAME:name ":" _Type:baseType "<" _Type:elementType ">" ";"
        as CastResultInterfaceDeclaration
    ;

_DeclarationCandidates
    ::= !_Namespace
    ::= !_Variable
    ::= !_Event
    ::= !_Property
    ::= !_StaticInit
    ::= !_Constructor
    ::= !_Destructor
    ::= !_Class
    ::= !_Enum
    ::= !_Struct
    ::= !_CastResultInterface
    ::= !_Function
    ::= !_AutoProperty
    ;

@public @parser _Declaration
    ::= {_Attribute:attributes @indent} !_DeclarationCandidates
    ;
```

## Module

[Syntax/Module.txt](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Module.txt) keeps imports together and leaves one blank line before each declaration. The [module entry](#wfprint-overloads) starts with the caller's base indentation pending for the header. Two consecutive `@indent` hints leave the blank line empty at any base indentation. The last `@indent` terminates the file. EOF discards the pending prefix.

```text
_UsingFragment
    ::= NAME:name as ModuleUsingNameFragment
    ::= "*" as ModuleUsingWildCardFragment
    ;

_UsingItem
    ::= _UsingFragment:fragments {_UsingFragment:fragments} as ModuleUsingItem
    ;

_UsingPath
    ::= "using" _UsingItem:items {"::" _UsingItem:items} ";" as ModuleUsingPath
    ;

_ModuleBody
    ::= NAME:name ";"
        {@indent _UsingPath:paths}
        {@indent @indent _Declaration:declarations}
        @indent as partial Module
    ;

@parser _Module
    ::= "module" _ModuleBody as Module {moduleType = Module}
    ::= "unit" _ModuleBody as Module {moduleType = Unit}
    ;
```

## Output examples

The same `int` prints as a bare parameter type and a parenthesized result type. The callback declaration also wraps the whole function type.

```text
func Increment(x : int) : (int)
{
    return (x + 1);
}

var callback : (func (int) : (int)) = Increment;
```

A class can contain both an ordinary function and a final state machine. Each block ends at its own indentation depth.

```text
class Counter : system::StateMachine
{
    var count : int = 0;

    func CountOne() : (void)
    {
        (count = (count + 1));
    }

    $state_machine
    {
        $state_input Tick();

        $state default()
        {
            $switch (continue)
            {
                case Tick():
                {
                    $push_state Step();
                }
            }
        }

        $state Step()
        {
            CountOne();
        }
    }
}
```

| Tree or spelling | Default output | With `fullParentheses = false` |
| --- | --- | --- |
| `Sub(a, Sub(b, c))` | `(a - (b - c))` | `a - (b - c)` |
| `Index(a, Add(i, j))` | `a[(i + j)]` | `a[i + j]` |
| `Not(a)` | `(not a)` | `not a` |
| `Not(Not(a))` | `(not (not a))` | `not not a` |
| `Not(In(a,b))` | `(not (a in b))` | `not a in b` |
| `NotIn(a,b)` | `(a not in b)` | `a not in b` |
| `And(In(a,b),c)` | `((a in b) and c)` | `a in b and c` |
| `In(a,And(b,c))` | `(a in (b and c))` | `a in (b and c)` |
| `NotIn(x,If(ok,xs,ys))` | `(x not in (ok ? xs : ys))` | `x not in (ok ? xs : ys)` |
| `If(In(x,ys),a,b)` | `((x in ys) ? a : b)` | `x in ys ? a : b` |
| `In(In(a,b),flags)` | `((a in b) in flags)` | `(a in b) in flags` |
| `In(a,Call(f,b))` | `(a in f(b))` | `a in f(b)` |
| `Call(In(a,f),b)` | `(a in f)(b)` | `(a in f)(b)` |
| `a & $"hi $(name)"` with the [expansion](Examples.md#printing-an-expanded-expression) enabled and present | `(a & ("hi " & name))` | `a & ("hi " & name)` |
| Same tree with `printExpandedExpression = false` | `(a & $"hi $(name)")` | `a & $"hi $(name)"` |
| Strong cast of `x` to `int` | `(cast (int) x)` | `cast (int) x` |
| `new Button()` | `new (Button)()` | `new (Button)()` |
| `range [0, 10)` | `range [0, 10)` | `range [0, 10)` |
| `range (0, 10]` | `range (0, 10]` | `range (0, 10]` |

The type parentheses in `cast (int) x` survive a change to `fullParentheses` because the [explicit output tokens](Generation.md#explicit-output-tokens) have no conditions. The outer pair on the cast comes from `wrap class TypeCastingExpression(fullParentheses);`.

For unary `not`, membership and conditional expressions, the default matches [handwritten `WfPrint`](Facts.md#workflow). Each membership test and each conditional supplies its own pair. Without the conditional's pair, `(x not in ok ? xs : ys)` would test membership in `ok` and use the result as the condition. With `fullParentheses` off, the collection still requires a primitive, so `x not in (ok ? xs : ys)` keeps the inner pair. The [same rule](Algorithm.md#membership-operands-in-workflow) protects a nested test or a test used as the receiver of a call. These examples check syntax independently of type checking.

### Printing declaration lists

In a namespace or a `new` interface body, the first declaration follows one break. Each subsequent declaration follows two. The [printer-only separator](Generation.md#printer-only-separators) runs only between items, so an empty body has just the break before its closing brace.

```text
{@indent _Declaration:declarations ; @indent}
```

A [class body](#declarations) also admits one final state machine. A separator inside the ordinary declaration loop cannot reach that suffix. In the grammar, use `A` for an ordinary declaration and `M` for a state machine. The source grammar uses `{A} [M]`. The listing factors it as `[A {A} [M] | M]`. Both accept exactly the same sequences and capture the same array.

| Effective members | Breaks before members | Breaks before `}` |
| --- | --- | --- |
| Empty | None | One |
| `[M]` | One | One |
| `[A,B]` | One, two | One |
| `[A,B,M]` | One, two, two | One |

The final `@indent @indent_pop "}"` requests the break inside the class, then restores the outer depth before the brace consumes the pending indentation.

Suppose a class contains an ordinary declaration `A` and a final state machine `M` whose `expandedDeclarations` holds two ordinary declarations `B` and `C`.

| `printExpandedDeclarations` | Expansion on `M` | Effective list | Ordinary members | Optional suffix |
| --- | --- | --- | --- | --- |
| False | `[B,C]` | `[A,M]` | `A` | `M` |
| True | Empty | `[A,M]` | `A` | `M` |
| True | `[B,C]` | `[A,B,C]` | `A,B,C` | Absent |

The parent [splices before selecting the split](Algorithm.md#splicing-an-array-into-its-parent). In the last row the state machine disappears. The class puts one blank line between `A` and `B` and another between `B` and `C`. The same mechanism works for properties in a module, namespace or `new` interface body.

When the caller supplies one declaration without a parent list, [`WfPrint`](#print-a-standalone-declaration) supplies the spacing between its replacements.

### An implicit constructor after a state machine

In [`VariantMachine`](Facts.md#implicit-constructors), let `A` denote the field `output`, `M` the `$state_machine` and `K` the implicit constructor. The structure checker appends `K` to `[A,M]`. The printer can infer the [only legal placement](Algorithm.md#a-list-with-a-distinct-final-item) of an unexpanded `M` because `_Declaration` and `_StateMachine` accept disjoint classes.

| Stored list | Active replacement for `M` | Printed member order | Reason |
| --- | --- | --- | --- |
| `[A,M,K]` | Disabled or empty | `[A,K,M]` | Reserve `M` for the suffix. The field still precedes the constructor. |
| `[A,M,K]` | `[B,C]` | `[A,B,C,K]` | All four declarations are ordinary members. Keep the expansion at its original index. |
| `[A,M,K,M2]` | Both machines unexpanded | Runtime error | The grammar has only one state machine slot. |

Compare the reparsed list with the printed order. The input list keeps its original order, and the recorder receives the original pointers at their actual output positions. The first member uses a single break, even when the state machine is the only remaining member.

## WfPrint overloads

The [caller inventory](Facts.md#wfprint-callers) separates public calls from the recursion in `<Workflow repo>/Source/Parser/WfExpression.cpp`. GacUI calls only the module overload with a plain writer. Workflow also prints an expression from its C++ backend, and its tests exercise individual statements and declarations. The visitor recurses through generated rule calls. It never needs to re-enter a public `WfPrint` wrapper.

The compatibility target in `<Workflow repo>/Source/Parser/WfExpression.h` has two writer overloads for each of six node types. Here is the module pair inside `vl::workflow`. The [application printer](Generation.md#the-generated-printer-visitor) implements the [predicate below](#what-still-needs-the-application).

```cpp
void WfPrint(Ptr<WfModule> node, const WString& indent, glr::ParsingWriter& writer)
{
    WorkflowEscapeVisitor().InspectInto(node.Obj());
    printer::ApplicationPrinter visitor;
    visitor.Write_Module(node, writer, {}, indent, true);
}

void WfPrint(Ptr<WfModule> node, const WString& indent, stream::TextWriter& output)
{
    glr::ParsingWriter writer(output, false);
    WfPrint(node, indent, writer);
}
```

The `ParsingWriter&` overload replaces the call to `WfPrintInternal` with the generated entry. Pass `indent` as base indentation. Only the module overload sets `indentFirstLine` to `true`. This prefixes `module` or `unit` inside the output plan without adding an initial newline. Other entries can begin inline. The escape visitor overwrites `valueRaw.value` for ordinary and format strings. To keep the input spellings, print the result of `analyzer::CopyModule(node, false)`. Generated child calls stay on the same writer and never repeat the escape pass.

The plain overload preserves input positions. A caller supplying a `ParsingWriter` gets [range updates by default](Specification.md#record-output-positions). In `<Workflow repo>/Source/Emitter/WfEmitter_Assembly.cpp`, keep both debugger maps while preserving the input positions by passing `false` explicitly.

```cpp
glr::ParsingWriter writer(streamWriter, recorderMultiple, index, false);
WfPrint(module, L"", writer);
```

The writer still reports every node occurrence. The [original-location recorder](Facts.md#positions) reads the node's input range and the generated-location recorder receives the output range. Both see the caller's original node pointers and the module's code index.

For `WfPrint(Ptr<WfStatement>, ...)`, pass an unexpanded `WfCoProviderStatement` to `Write_CoProvider`. When `printExpandedStatement` is enabled and `expandedStatement` is populated, pass the **original** node to `Write_Statement` so the generated visitor follows the pointer and records both ranges. Use `Write_Statement` for other statements too.

### Print a standalone declaration

A call to `WfPrint(Ptr<WfDeclaration>, ...)` can produce several declarations. Walk the enabled expansions in order before choosing a [single-node entry](Diagnostics.md#checking-array-replacements). Check both virtual declaration classes first. A state machine derives from `WfVirtualCseDeclaration` and can itself expand.

```cpp
static void PrintPreparedDeclaration(
    Ptr<WfDeclaration> node,
    const WString& indent,
    glr::ParsingWriter& writer,
    printer::ApplicationPrinter& visitor,
    const printer::WfFormatting& formatter)
{
    const collections::List<Ptr<WfDeclaration>>* items = nullptr;
    if (formatter.printExpandedDeclarations)
    {
        if (auto cfe = node.Cast<WfVirtualCfeDeclaration>())
            items = &cfe->expandedDeclarations;
        else if (auto cse = node.Cast<WfVirtualCseDeclaration>())
            items = &cse->expandedDeclarations;
    }

    if (items && items->Count() > 0)
    {
        writer.BeforePrint(node.Obj());
        for (vint i = 0; i < items->Count(); i++)
        {
            if (i > 0)
            {
                writer.WriteLine(L"");
                writer.WriteLine(L"");
                writer.WriteString(indent);
            }
            PrintPreparedDeclaration((*items)[i], indent, writer, visitor, formatter);
        }
        writer.AfterPrint(node.Obj());
    }
    else if (auto machine = node.Cast<WfStateMachineDeclaration>())
    {
        visitor.Write_StateMachine(machine, writer, formatter, indent);
    }
    else
    {
        visitor.Write_Declaration(node, writer, formatter, indent);
    }
}

void WfPrint(Ptr<WfDeclaration> node, const WString& indent, glr::ParsingWriter& writer)
{
    WorkflowEscapeVisitor().InspectInto(node.Obj());
    printer::ApplicationPrinter visitor;
    PrintPreparedDeclaration(node, indent, writer, visitor, {});
}
```

The plain writer overload delegates as in the module example. Escape the entire tree once. Reuse the writer and formatter, leaving `indentFirstLine` false. The helper brackets only the origins it expands, including one-item expansions. Each generated call records its own node and handles any lists inside it. Keep `printExpandedDeclarations` enabled when printing a replacement class so its members can expand too.

For example, let `P` expand to `[A, X]` and `X` to `[B, C]`. With four spaces of base indentation and the letters standing for whole declarations, the result is `A\r\n\r\n    B\r\n\r\n    C`. The range of `P` runs from `A` through `C`. The range of `X` begins at `B` after the indent and ends at `C`. There is no leading indent or trailing newline.

Test disabled and empty expansions with the original declaration. Test a single replacement as well as nested replacements. For a raw `_StateMachine`, reparse the output inside `class C { ... }` because the parser has no standalone state machine entry. Check several ordinary declarations in a module or class body.

## What still needs the application

Derive from `vl::workflow::printer::PrinterVisitor` and implement the single predicate in `vl::workflow::printer`.

```cpp
class ApplicationPrinter : public PrinterVisitor
{
protected:
    bool NeedParentheses(const WfFormatting& formatter, Ptr<WfBinaryExpression> node) override
    {
        return formatter.fullParentheses && node->op != WfBinaryOperator::Index;
    }
};
```

Inside generated rules the visitor handles the five `desugar` declarations, both [base lists](#declarations), the input-first order in a state machine and [spacing in declaration lists](#printing-declaration-lists). Each replacement prints its own attributes. Matching the [legacy behavior](Facts.md#workflow-expansion-fields) of also printing a removed declaration's attributes would require a separate application policy.

Compare with `vl::workflow::WfPrint` in `<Workflow repo>/Source/Parser/WfExpression.cpp`. Expected [corrections](Facts.md#workflow) include `$switch`, `$push_state`, independent range boundaries and preserved parameter attributes. With the original declarations selected, verify that `new (@meta:id x : int)`, `$state_input Tick(@meta:id x : int)` and `$state Active(@meta:id x : int)` all retain the attribute on `x`. These fragments illustrate syntax only.

## Size

Count a clause once if it contains any inline printer hint. The table counts the five syntax listings alone. Each forced pair and each indentation scope contributes two individual hints.

| File | Rules | Clauses | Annotated clauses | Spaces | `@@!` | Forced pairs | `@indent` | Scopes | `@prefer` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Types | 1 | 23 | 1 | 0 | 0 | 2 | 0 | 0 | 0 |
| Expressions | 20 | 91 | 11 | 4 | 0 | 8 | 5 | 1 | 1 |
| Statements | 13 | 37 | 11 | 0 | 5 | 0 | 24 | 3 | 0 |
| Declarations | 35 | 60 | 18 | 2 | 4 | 1 | 39 | 7 | 1 |
| Module | 5 | 7 | 1 | 0 | 0 | 0 | 4 | 0 | 0 |
| **Total** | **74** | **218** | **42** | **6** | **9** | **11** | **72** | **11** | **2** |

The earlier listing used 131 explicit spaces and 240 individual hints. The current listing has six explicit spaces, nine suppressions, 22 forced parentheses, 72 line breaks and 22 pushes and pops. These 131 output hints and two `@prefer` markers give **133 annotations**. Both markers occur in clauses that already have output hints.

`Printer.txt` has **48** lines of code, excluding comments and blank lines. Its global block contains 12 lexical rules including three suppressions. The ten expression rules share a single local lexical rule. Counting the two actions in each two-sided rule separately gives 13 global and two local gap actions.

`Printer.txt` declares five replacement fields, one predicate and no `format` overrides. Its eight entries reach 73 rules and all 99 concrete AST classes. The unused partial rule `_FunctionArgumentList` accounts for the remaining rule. The counts exclude application code.
