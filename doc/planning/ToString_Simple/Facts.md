# Constraints from the existing printers

These observations describe the current C++ implementations. The [printer declarations](Examples.md) and [generation rules](Generation.md) are proposals.

## Escaped fields

The [generated API](../../../.github/KnowledgeBase/KB_VlppParser2_GeneratedApis.md#raw-and-processed-tokens) for `@escaping var field : token;` exposes two `vl::glr::ParsingToken` members for one grammar field. The assembler fills `fieldRaw`. The handwritten parse wrapper copies it to `field` and decodes the spelling. The current handwritten printers encode the processed value directly while writing.

In [`<VlppParser2 repo>/Source/AstBase.h`](../../../Source/AstBase.h), the boolean conversion of a token tests the length of its value. An empty decoded JSON string or XML attribute is valid. An edited or programmatically constructed node may have a stale or missing raw token.

### JSON

[`JsonPrint`](../../../Source/Json/GlrJson.cpp) accepts any `JsonNode`. [`JRoot`](../../../Source/Json/Syntax/Syntax.txt) accepts objects and arrays. `JValue` also covers the three scalar classes. `JsonFormatting` in [`GlrJson.h`](../../../Source/Json/GlrJson.h) has four boolean flags and an indentation string initialized to two spaces by the constructor.

With `crlf` and `compact` enabled, the visitors test the immediate items of arrays and the values of object fields. A nonempty child container forces the parent onto multiple lines. The child's own decision is independent. Empty lists stay empty and compact. A space after a comma is emitted only when the next entry stays on the same line.

### XML

[`XmlUnescapeVisitor`](../../../Source/Xml/GlrXml.cpp) recovers a run of text spanning multiple tokens and the intervening whitespace, merges the nodes and decodes entities once. The four [`XText` clauses](../../../Source/Xml/Syntax/Syntax.txt) share one field. A single original token kind cannot describe all possible output text.

`XmlPrintVisitor` writes one space before each attribute, double quotes its value and uses the opening name for both tags. `XmlElementWriter` can construct an element without setting `closingName`. Two calls to `Text` can also create adjacent children whose contents are printed without separators. `XmlPrintContent` emits the children alone.

## Workflow

In `<Workflow repo>/Source/Parser/Syntax/Syntax/Expressions.txt`, the production `"(" !_Expression ")"` returns the inner expression. The following four productions all create `BinaryExpression`.

| `op` | Rule | `first` | `second` |
| --- | --- | --- | --- |
| `Index` | `_ExpPrimitive` | `_ExpPrimitive` | `_Expression` |
| `Mul` | `_Exp2` | `_Exp2` | `_Exp1` |
| `Sub` | `_Exp3` | `_Exp3` | `_Exp2` |
| `Assign` | `_Exp11` | `_Exp10` | `_Exp11` |

In `<Workflow repo>/Source/Parser/WfExpression.cpp`, `WfPrint` wraps unary expressions and every binary expression except indexing. Constructors put a semicolon after every argument, including the last. A block uses four spaces per level, prints an optional end label followed by `:;` and puts the closing brace on its own line. The virtual expression and statement visitors print their expansions when available.

Several cases distinguish exact legacy output from printing a string that parses back into the same AST.

- **Unary negation is a printer bug.** The unary `Not` case writes `!`. The grammar and `<Workflow repo>/Source/Parser/Syntax/Lexer.txt` spell the operator `not`. The only operator starting with `!` is `!=`. In [`ParserBase::Tokenize`](../../../Source/SyntaxBase.h), an incomplete token triggers `UnrecognizedToken` and is skipped by default. A caller that ignores the error can read `(!a)` back as `a` and silently lose the negation. The [proposed printer](Examples.md#workflow) uses `not` in all styles.
- The range visitor selects both delimiters using `beginBoundary`. The grammar stores `beginBoundary` and `endBoundary` separately. A range parsed from `range [a, b)` prints as `range [a, b]`.
- The state machine visitor writes `switch` and `push_state`. The [statement grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Statements.txt) requires `$switch` and `$push_state`. The [Workflow sample](Workflow.md#statements) keeps the dollar signs.
- The [declaration grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) shares `_FunctionArgument` across functions, constructors, state inputs and states. The handwritten printer writes parameter attributes only for functions.

A comparison against existing output must include these cases. A parse-after-print test alone would miss changes in compatibility or attribute them to the wrong component.

## Workflow ambiguity probes

The built-in Workflow parser at `ef3b1dff` accepts both `class C {}` and `class C : {}` with identical declaration fields. The same holds for `new () {}` and `new () : {}`. Both [optional colons](Algorithm.md#the-optional-colon) introduce a repetition that can be empty. Inside a class's `$state_machine`, swapping `$state_input Tick();` and `$state default() {}` also preserves every field. The [declaration grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) stores the two kinds of member in separate arrays.

The expression entry rejects `a in b and c` and `(a in b and c)` as ambiguous. It accepts `(a in b) and c` and `a in (b and c)` with different trees. The type entry behaves similarly for `func () : T*`, `(func () : T)*` and `func () : (T*)`.

Among the 5,865 strings with multiple trees in the [infix experiment](Algorithm.md#checking-infix-expressions), 4,404 raised `UnableToResolveAmbiguityException` and 1,440 reported `UnsupportedAmbiguityType` during assembly. The remaining 21 raised `TraceException` in [`ResolveAmbiguity/BuildExecutionOrder`](../../../Source/TraceManager/TmRa_BuildExecutionOrder.cpp).

| Input to `_Expression` | Internal diagnostic | Count with this diagnostic |
| --- | --- | ---: |
| `a in b * c + d * e` | `Execution range starts past its end.` | 16 |
| `a in (b in c in d) * e` | `Missing ambiguity branches.` | 5 |

These two examples reproduce unexpected parser failures. Their cause is open. The independent derivation count establishes that the inputs are ambiguous.

## Two grammars for dangling else

The following input contains no braces. Name its three `if` occurrences A, B and C in that order.

```text
if cond then if cond then do; else if cond then do; else do;
```

| Grammar | First `else` | Second `else` | Parser result |
| --- | --- | --- | --- |
| [IfElsePriority](../../../Test/Source/IfElsePriority/Syntax/Syntax.txt) with `+[]` | B | C | One tree. A has no `else`. |
| [IfElseSwitch](../../../Test/Source/IfElseSwitch/Syntax/Syntax.txt) without `+[]` | B | C or A | Two candidates reach assembly. `IfStat` does not allow ambiguity. |

The switch grammar turns off `allow_half_if` for the inner `If:thenBranch` when A has an `else`. This forces B to have its own `else`. But B's `Stat:elseBranch` reaches `!(allow_half_if; !If)`, enabling C to omit its own `else`. That leaves the last `else` available to A.

For this input a temporary receiver inspected the two candidates before delegating to [`IfElseSwitchAstInsReceiver::ResolveAmbiguity`](../../../Test/Source/IfElseSwitch/Generated/IfElseSwitch_Assembler.cpp). They have these shapes in the [statement notation](Algorithm.md#dangling-else-with-a-preferred-optional).

```text
I(I(D,I(D,D)),-)   first else on B, second on C
I(I(D,I(D,-)),D)   first else on B, second on A
```

The assembler throws `UnsupportedAmbiguityType` for `ifelseswitch::IfStat`. Only the first shape survives in the priority grammar. Passing literal braces in `if cond then { if cond then do; else { if cond then do; else do; } }` gives that same binding in both grammars and adds two `BlockStat` nodes.

On the [6,439 distinct inputs](Algorithm.md#checking-preferred-optionals) at `8d551c17`, `IfElsePriority` returned one tree for every input. `IfElseSwitch` returned the same tree on 5,668 inputs and reported `UnsupportedAmbiguityType` on 771. The example above is the shortest failing input in this sample. These are test grammars. [Workflow](Workflow.md#statements) requires a block for the true branch.

## InstanceQuery

`<GacUI repo>/Source/Compiler/InstanceQuery/Syntax/Syntax.txt` builds a `PrimaryQuery` through reuse clauses carrying separate enum assignments. `QPrimary` also accepts `"(" !QueryRoot ")"`. The two precedence levels `Query1` and `Query2` both create `SetQuery`. The lexer uses the same asterisk for a wildcard and intersection.

`GuiIqPrintVisitor` in `<GacUI repo>/Source/Compiler/InstanceQuery/GuiInstanceQuery.cpp` wraps every set operation and pads each operator with one space on both sides. It concatenates the two parts of a cascade. This parser disables all five optional AST utilities in `<GacUI repo>/Source/Compiler/InstanceQuery/Syntax/Parser.xml`.

## Positions

[`vl::glr::ParsingWriter`](../../../Source/AstPrint.h) uses paired `BeforePrint` and `AfterPrint` calls. Its [implementation](../../../Source/AstPrint.cpp) tracks the first and last character, including the last character in the range. The existing recorder interface receives AST nodes. A token has its own `codeRange` but does not have a corresponding recorder callback.

In `<Workflow repo>/Source/Emitter/WfEmitter_Assembly.cpp`, the emitter uses `WfPrint` with both an original-location recorder and a generated-location recorder for debugger information. A string assembled separately for each subtree would lose the nested events unless it also preserved and translated their positions.
