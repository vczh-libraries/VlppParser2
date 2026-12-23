# Constraints from the existing printers

These observations describe the current C++ implementations. The [printer declarations](Examples.md) and [generation rules](Generation.md) are proposals.

## Escaped fields

The [generated API](../../../.github/KnowledgeBase/KB_VlppParser2_GeneratedApis.md#raw-and-processed-tokens) for `@escaping var field : token;` exposes two `vl::glr::ParsingToken` members for one grammar field. The assembler fills `fieldRaw`. The handwritten parse wrapper copies it to `field` and decodes the spelling. Before printing, an escape visitor encodes the current processed value into `fieldRaw.value`. The output visitor writes that spelling verbatim.

JSON, XML and Workflow [refresh raw spellings in place](Specification.md#prepare-escaped-fields) on every print. The new spellings remain on the caller's nodes. Workflow's `ParsingWriter` records positions against those same nodes. To preserve the input spellings, print a copy. The generated copy visitor copies both the raw and processed tokens.

In [`<VlppParser2 repo>/Source/AstBase.h`](../../../Source/AstBase.h), the boolean conversion of a token tests the length of its value. An empty decoded JSON string or XML attribute is valid. An edited or programmatically constructed node may have a stale or missing raw token.

### JSON

[`JsonPrint`](../../../Source/Json/GlrJson.cpp) accepts any `JsonNode`. [`JRoot`](../../../Source/Json/Syntax/Syntax.txt) accepts objects and arrays. `JValue` also covers the three scalar classes. `JsonFormatting` in [`GlrJson.h`](../../../Source/Json/GlrJson.h) has four boolean flags and an indentation string initialized to two spaces by the constructor.

With `crlf` and `compact` enabled, the visitors test the immediate items of arrays and the values of object fields. A nonempty child container forces the parent onto multiple lines. The child's own decision is independent. Empty lists stay empty and compact. A space after a comma is emitted only when the next entry stays on the same line.

### XML

[`XmlUnescapeVisitor`](../../../Source/Xml/GlrXml.cpp) recovers a run of text spanning multiple tokens and the intervening whitespace, merges the nodes and decodes entities once. The four [`XText` clauses](../../../Source/Xml/Syntax/Syntax.txt) share one field. A single original token kind cannot describe all possible output text.

`XmlEscapeVisitor` includes the double quotes in each attribute value. `XmlPrintVisitor` writes one space before each attribute and uses the opening name for both tags. `XmlElementWriter` can construct an element without setting `closingName`. Two calls to `Text` can also create adjacent children whose contents are printed without separators. `XmlPrintContent` emits the children alone.

## Workflow

In `<Workflow repo>/Source/Parser/Syntax/Syntax/Expressions.txt`, the production `"(" !_Expression ")"` returns the inner expression. The following four productions all create `BinaryExpression`.

| `op` | Rule | `first` | `second` |
| --- | --- | --- | --- |
| `Index` | `_ExpPrimitive` | `_ExpPrimitive` | `_Expression` |
| `Mul` | `_Exp2` | `_Exp2` | `_Exp1` |
| `Sub` | `_Exp3` | `_Exp3` | `_Exp2` |
| `Assign` | `_Exp11` | `_Exp10` | `_Exp11` |

In `<Workflow repo>/Source/Parser/WfExpression.cpp`, the `TextWriter` overloads of `WfPrint` construct a `ParsingWriter` and delegate. Each `ParsingWriter` overload prepares the strings once, including the `$` prefix on format strings. All recursion goes through `WfPrintInternal`.

`WfPrint` wraps unary expressions and every binary expression except indexing. Constructors put a semicolon after every argument, including the last. A block uses four spaces per level, prints an optional end label followed by `:;` and puts the closing brace on its own line. The virtual expression and statement visitors print their expansions when available.

Several cases distinguish exact legacy output from printing a string that parses back into the same AST.

- **Unary negation is a printer bug.** The unary `Not` case writes `!`. The grammar and `<Workflow repo>/Source/Parser/Syntax/Lexer.txt` spell the operator `not`. The only operator starting with `!` is `!=`. In [`ParserBase::Tokenize`](../../../Source/SyntaxBase.h), an incomplete token triggers `UnrecognizedToken` and is skipped by default. A caller that ignores the error can read `(!a)` back as `a` and silently lose the negation. The [proposed printer](Examples.md#workflow) uses `not` in all styles.
- The range visitor selects both delimiters using `beginBoundary`. The grammar stores `beginBoundary` and `endBoundary` separately. A range parsed from `range [a, b)` prints as `range [a, b]`.
- The state machine visitor writes `switch` and `push_state`. The [statement grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Statements.txt) requires `$switch` and `$push_state`. The [Workflow sample](Workflow.md#statements) keeps the dollar signs.
- The [declaration grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) shares `_FunctionArgument` across functions, constructors, state inputs and states. The handwritten printer writes parameter attributes only for functions.

A comparison against existing output must include these cases. A parse-after-print test alone would miss changes in compatibility or attribute them to the wrong component.

## Workflow expansion fields

The [expression](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast/ExpressionsVirtual.txt) and [statement](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast/StatementsVirtual.txt) definitions store a single replacement. Both `VirtualCfeExpression` and `VirtualCseExpression` declare `expandedExpression : Expression`. `VirtualCseStatement` declares `expandedStatement : Statement`. In `<Workflow repo>/Source/Parser/WfExpression.cpp`, the visitor prints the pointed-to node between the original node's `BeforePrint` and `AfterPrint` calls. A null field continues dispatch to the original derived class.

- In `<Workflow repo>/Source/Analyzer/WfAnalyzer_ContextFreeDesugar.cpp`, a format string such as `$"hi $(name)"` becomes a string literal and an expression joined by `WfBinaryOperator::FlagAnd`. Its [`&` production](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt#L103) requests `_Exp2` for the right operand.
- In `<Workflow repo>/Source/Analyzer/WfAnalyzer_ExpandStatement.cpp`, a coroutine provider receives a block as its expansion. A [function body](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) admits both forms through `_FunctionStat`.

The [declaration classes](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast/DeclsVirtual.txt) instead store `expandedDeclarations : Declaration[]`. The handwritten printer emits the original attributes before dispatch. For a nonempty list it recursively prints each declaration, including its own attributes, with a blank line between entries. An empty list falls through to the original declaration.

Checking the [Workflow AST definitions](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast) for fields capable of holding an `AutoPropertyDeclaration`, `CastResultInterfaceDeclaration` or `StateMachineDeclaration` gives six arrays. Four are named `declarations` on `Module`, `ClassDeclaration`, `NamespaceDeclaration` and `NewInterfaceExpression`. The other two are the expansion fields themselves. The scalar `FunctionExpression.function` and `VariableStatement.variable` fields accept only `FunctionDeclaration` and `VariableDeclaration` respectively. Neither type admits any of the three expandable classes.

An automatic property named `Name` can expand to a declaration named `<prop>Name`. The [source lexer](../../../Test/Source/BuiltIn-Workflow/Syntax/Lexer.txt#L114) cannot read that spelling as a single `NAME`. How Workflow should recognize compiler-generated names is a deferred grammar question. The printer design leaves these names outside the round-trip examples and adds no special handling for them.

## Workflow ambiguity probes

The built-in Workflow parser at `ef3b1dff` accepts both `class C {}` and `class C : {}` with identical declaration fields. The same holds for `new () {}` and `new () : {}`. Both [optional colons](Algorithm.md#the-optional-colon) introduce a repetition that can be empty. Inside a class's `$state_machine`, swapping `$state_input Tick();` and `$state default() {}` also preserves every field. The [declaration grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) stores the two kinds of member in separate arrays.

The expression entry rejects `a in b and c` and `(a in b and c)` as ambiguous. It accepts `(a in b) and c` and `a in (b and c)` with different trees. The type entry behaves similarly for `func () : T*`, `(func () : T)*` and `func () : (T*)`.

Among the 5,865 strings with multiple trees in the [infix experiment](Algorithm.md#checking-infix-expressions), 4,404 raised `UnableToResolveAmbiguityException` and 1,440 reported `UnsupportedAmbiguityType` during assembly. The remaining 21 raised `TraceException` in [`ResolveAmbiguity/BuildExecutionOrder`](../../../Source/TraceManager/TmRa_BuildExecutionOrder.cpp).

| Input to `_Expression` | Internal diagnostic | Count with this diagnostic |
| --- | --- | ---: |
| `a in b * c + d * e` | `Execution range starts past its end.` | 16 |
| `a in (b in c in d) * e` | `Missing ambiguity branches.` | 5 |

These two examples reproduce unexpected parser failures. Their cause is open. The independent derivation count establishes that the inputs are ambiguous.

## Three grammars for dangling else

[IfElseSwitch4](../../../Test/Source/TestCase_IfElse/Input/IfElseSwitch4.txt) contains no braces. Label its three `if` tokens A, B and C from left to right.

```text
if cond then if cond then do; else if cond then do; else do;
```

The [shared baseline](../../../Test/Source/TestCase_IfElse/Output/IfElseSwitch4.json) assigns the first `else` to B and the second to C. Only A has a null `elseBranch`. The [test driver](../../../Test/UnitTest/ParserTest_ParserGen_Generated/TestParser_Generated.cpp) checks this tree with three different grammars.

| Grammar | How the grammar prevents A from taking the last `else` |
| --- | --- |
| [IfElsePriority](../../../Test/Source/IfElsePriority/Syntax/Syntax.txt) | The preferred optional `+[]` at C wins when it can take the suffix. |
| [IfElseSwitch](../../../Test/Source/IfElseSwitch/Syntax/Syntax.txt) | B must be closed before A can take an `else`. B's `ElseBranch` passes `allow_half_if` to C with the switch still off. |
| [IfElseManual](../../../Test/Source/IfElseManual/Syntax/Syntax.txt) | Before C takes the last `else`, B is an `IfWithOpenElse`. Only a `CompleteIf` can precede A's `else`. |

[IfElseSwitch5](../../../Test/Source/TestCase_IfElse/Input/IfElseSwitch5.txt) varies the same input in three ways. Removing the last `else do;` leaves A and C without an `else`. B has an `else` and remains open through C. Appending a third `else do;` matches all three. Putting the unmatched C inside braces lets A take the final `else` and adds a [real block to the AST](../../../Test/Source/TestCase_IfElse/Output/IfElseSwitch5.json).

### How the earlier grammars lost the restriction

The [old switch grammar](https://github.com/vczh-libraries/VlppParser2/blob/8fe81f1dc13d5d0e582af7abe41ada9a2b3de8e5/Test/Source/IfElseSwitch/Syntax/Syntax.txt) called `Stat` for B's else branch. That rule accepts every statement, so it turned `allow_half_if` back on for C. The current grammar reserves `Stat` for the module and block contents. The [old manual grammar](https://github.com/vczh-libraries/VlppParser2/blob/8fe81f1dc13d5d0e582af7abe41ada9a2b3de8e5/Test/Source/IfElseManual/Syntax/Syntax.txt) accepted an unrestricted `Stat` after the `else` of a `CompleteIf`. Both let B finish with an unmatched C even when B had to be closed.

A temporary receiver inspected both switch candidates before the assembler rejected them. Write `I(t,e)` for the two branches of an `if`, `D` for `do;` and `-` for an absent branch. In the [original instructions](https://github.com/vczh-libraries/VlppParser2/blob/8fe81f1dc13d5d0e582af7abe41ada9a2b3de8e5/Test/ParserLog/Generated-IfElseSwitch/Instructions%5BIfElseSwitch4%5D.txt#L27-L113), token 14 is consumed at two different depths. The [current instructions](../../../Test/ParserLog/Generated-IfElseSwitch/Instructions%5BIfElseSwitch4%5D.txt) consume it once.

```text
I(I(D,I(D,D)),-)   first else on B, second on C
I(I(D,I(D,-)),D)   first else on B, second on A
```

Neither grammar declares `IfStat` ambiguous. Both original parsers reported `UnsupportedAmbiguityType` on this input. The separate [IfElseAmbiguity grammar](../../../Test/Source/IfElseAmbiguity/Syntax/Ast.txt) explicitly declares `@ambiguous class IfContent` and tests an [`IfContentToResolve` result](../../../Test/Source/TestCase_IfElseAmbiguity/Output/IfElseAmbiguity1.json).

In the [bounded experiment](Algorithm.md#checking-preferred-optionals), the original switch and manual parsers each matched `IfElsePriority` on 5,668 of 6,439 distinct inputs. The switch parser reported unsupported ambiguity on 771 inputs. The manual parser did so on 770 and raised a `TraceException` on [one input with six conditionals](https://github.com/vczh-libraries/VlppParser2/blob/d4726a11822e23730c543f085bb0be8a774f25ea/.github/TaskLogs/Copilot_Investigate.md#reproduction-before-the-grammar-changes). The three-`if` example above is the shortest failure in this sample.

After the grammar fixes, all three parsers agreed on all 6,439 inputs. A second enumeration allowed empty and multi-statement blocks and counted every statement node, including `do;`, towards a limit of seven. It added 12,354 distinct inputs. On all 18,793 inputs, each parser returned the same tree as a recursive parser that consumes an available `else` before returning to the caller. None reached ambiguity resolution. The fixes remove the ambiguous paths in these test grammars. The trace manager is unchanged.

[Workflow](Workflow.md#statements) requires a block for the true branch.

## InstanceQuery

`<GacUI repo>/Source/Compiler/InstanceQuery/Syntax/Syntax.txt` builds a `PrimaryQuery` through reuse clauses carrying separate enum assignments. `QPrimary` also accepts `"(" !QueryRoot ")"`. The two precedence levels `Query1` and `Query2` both create `SetQuery`. The lexer uses the same asterisk for a wildcard and intersection.

`GuiIqPrintVisitor` in `<GacUI repo>/Source/Compiler/InstanceQuery/GuiInstanceQuery.cpp` wraps every set operation and pads each operator with one space on both sides. It concatenates the two parts of a cascade. This parser disables all five optional AST utilities in `<GacUI repo>/Source/Compiler/InstanceQuery/Syntax/Parser.xml`.

## Positions

[`vl::glr::ParsingWriter`](../../../Source/AstPrint.h) derives from `vl::stream::TextWriter`. Its current constructor takes a writer, an optional node recorder and a code index. Its [implementation](../../../Source/AstPrint.cpp) skips position tracking without a recorder. When a recorder is present, `BeforePrint` and `AfterPrint` bracket each node and report its inclusive output range. `ParsingUpdateLocationRecorder` can write that range to the node. Tokens have a `codeRange` but the existing writer only has node markers.

In `<Workflow repo>/Source/Emitter/WfEmitter_Assembly.cpp`, the emitter calls `WfPrint` with `ParsingWriter(streamWriter, recorderMultiple, index)`. `ParsingOriginalLocationRecorder` reads `node->codeRange` and substitutes the supplied code index. A second recorder stores the generated range. Both maps are keyed by the original node pointers. The emitter can therefore keep two sets of debugger positions while the original nodes retain their input positions.

The [JSON](../../../Source/Json/GlrJson.h) and [XML](../../../Source/Xml/GlrXml.h) headers currently expose only `TextWriter&` for printing. Passing a derived writer through that interface alone provides no node or token markers. The [new overloads](Specification.md#provide-both-public-writer-overloads) and [Workflow adapter](Workflow.md#wfprint-overloads) describe the migration to writer-controlled range updates.
