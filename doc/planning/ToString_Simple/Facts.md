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

The [builder](../../../Source/Xml/GlrXml.cpp#L509) appends a child even for `Text(L"")`. The [printer](../../../Source/Xml/GlrXml.cpp#L182) tests the child count, so that element prints as `<p></p>`. On input the [lexer](../../../Source/Xml/Syntax/Lexer.txt) discards whitespace. The [decoder](../../../Source/Xml/GlrXml.cpp#L49) recovers surrounding whitespace only when a run has at least one `XText` token. Both `<p></p>` and `<p> </p>` therefore return an empty child list. In `<p> a </p>` the spaces survive.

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

At Workflow `c2f4e179b` the handwritten visits for `WfSetTestingExpression` and `WfIfExpression` write their children directly with no enclosing pair. With the planned operand rules, dropping the parentheses in `x in (ok ? xs : ys)` would change the tree. The [Workflow sample](Workflow.md#output-examples) assumes the fixed grouping policy in `<Workflow repo>/TODO_TASK3.md` for its default output.

Several cases distinguish exact legacy output from printing a string that parses back into the same AST.

- **Unary negation is a printer bug.** The unary `Not` case writes `!`. The grammar and `<Workflow repo>/Source/Parser/Syntax/Lexer.txt` spell the operator `not`. The only operator starting with `!` is `!=`. In [`ParserBase::Tokenize`](../../../Source/SyntaxBase.h), an incomplete token triggers `UnrecognizedToken` and is skipped by default. A caller that ignores the error can read `(!a)` back as `a` and silently lose the negation. The [proposed printer](Examples.md#workflow) uses `not` in all styles.
- The range visitor selects both delimiters using `beginBoundary`. The grammar stores `beginBoundary` and `endBoundary` separately. A range parsed from `range [a, b)` prints as `range [a, b]`.
- The state machine visitor writes `switch` and `push_state`. The [statement grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Statements.txt) requires `$switch` and `$push_state`. The [Workflow sample](Workflow.md#statements) keeps the dollar signs.
- The [declaration grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) shares `_FunctionArgument` across functions, constructors, state inputs and states. The handwritten printer writes parameter attributes only for functions. The constructor loop in `<Workflow repo>/Source/Cpp/WfCpp_WriteReflection.cpp` looks up each argument by name and can emit `ATTRIBUTE_PARAMETER` for its resolved attributes.

A comparison against existing output must include these cases. A parse-after-print test alone would miss changes in compatibility or attribute them to the wrong component.

## Workflow expansion fields

The [expression](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast/ExpressionsVirtual.txt) and [statement](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast/StatementsVirtual.txt) definitions store a single replacement. Both `VirtualCfeExpression` and `VirtualCseExpression` declare `expandedExpression : Expression`. `VirtualCseStatement` declares `expandedStatement : Statement`. In `<Workflow repo>/Source/Parser/WfExpression.cpp`, the visitor prints the pointed-to node between the original node's `BeforePrint` and `AfterPrint` calls. A null field continues dispatch to the original derived class.

- In `<Workflow repo>/Source/Analyzer/WfAnalyzer_ContextFreeDesugar.cpp`, a format string such as `$"hi $(name)"` becomes a string literal and an expression joined by `WfBinaryOperator::FlagAnd`. Its [`&` production](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt#L103) requests `_Exp2` for the right operand.
- In `<Workflow repo>/Source/Analyzer/WfAnalyzer_ExpandStatement.cpp`, a coroutine provider receives a block as its expansion. A [function body](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) admits both forms through `_FunctionStat`.

The [declaration classes](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast/DeclsVirtual.txt) instead store `expandedDeclarations : Declaration[]`. The handwritten printer emits the original attributes before dispatch. For a nonempty list it recursively prints each declaration, including its own attributes, with a blank line between entries. An empty list falls through to the original declaration.

Checking the [Workflow AST definitions](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast) for fields capable of holding an `AutoPropertyDeclaration`, `CastResultInterfaceDeclaration` or `StateMachineDeclaration` gives six arrays. Four are named `declarations` on `Module`, `ClassDeclaration`, `NamespaceDeclaration` and `NewInterfaceExpression`. The other two are the expansion fields themselves. The scalar `FunctionExpression.function` and `VariableStatement.variable` fields accept only `FunctionDeclaration` and `VariableDeclaration` respectively. Neither type admits any of the three expandable classes.

### Implicit constructors

`<Workflow repo>/Source/Analyzer/WfAnalyzer_ValidateStructure_Declaration.cpp` (lines 440–472) appends a default constructor to a class that has none. In `<Workflow repo>/Test/Resources/Codegen/VariantStateMachine.txt`, `VariantMachine` ends with a `$state_machine` and has no explicit constructor. The new constructor follows that node in memory. The [class grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt#L95) admits a raw state machine only at the end. Its [ordinary declaration alternatives](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt#L171) exclude state machines.

### Compiler-generated spellings

The [Workflow lexer](../../../Test/Source/BuiltIn-Workflow/Syntax/Lexer.txt#L114) requires an identifier for `NAME` and digits on both sides of the decimal point for `FLOAT`. The following trees reach code that prints Workflow.

| Producer | Stored spelling | What the source lexer reads |
| --- | --- | --- |
| `<Workflow repo>/Source/Analyzer/WfAnalyzer_ExpandBindExpression.cpp` | A default `WfFloatingExpression` with `value.value == L"0"` for `float` or `double` | One `INTEGER` |
| `CreateInt` in `<Workflow repo>/Source/Analyzer/Rpc/WfAnalyzer_RpcAstHelpers.cpp` | A `WfIntegerExpression` holding `-7` | Two tokens, `SUB` and `INTEGER` |
| An expanded Workflow property | `<prop>Name` in a name field | Four tokens, `LT KEYWORD_PROP GT NAME` |
| `<Workflow repo>/Source/Analyzer/Rpc/WfAnalyzer_GenerateRpc_JsonSerialization.cpp` | A variable and references named `object` | One [`TYPE_OBJECT`](../../../Test/Source/BuiltIn-Workflow/Syntax/Lexer.txt#L32) where the grammar requires `NAME` |
| `Workflow_ParseTextValue` in `<GacUI repo>/Source/Compiler/WorkflowCodegen/GuiInstanceLoader_WorkflowParser.cpp` | Resource text copied directly into an integer or floating-point node | A sign would be a separate token. A digit sequence without a decimal point would be `INTEGER` even in a floating-point node. |

GacUI constructs numeric nodes directly from resource values. Disabling all five `desugar` links leaves those spellings unchanged. The [printer policy](Generation.md#printing-a-stored-spelling) keeps the text and reports positions on the original objects.

For example, `<GacUI repo>/Test/Resources/App/FullControlTest/EasyLayoutTabPage.xml` (line 18) supplies `Percentage="2"`. The output in `<GacUI repo>/Test/GacUISrc/Generated_FullControlTest/Resource_x64/FullControlTest.InstanceClass.UI.txt` (line 24732) contains `2 of (::system::Double)`. The type annotation survives but reparsing the digit produces an integer expression. The floating-point branch of `Workflow_ParseTextValue` copies the digit into a floating-point expression. The x86 and x64 generated `FullControlTest.cpp` files call `SetPercentage(static_cast<double>(2))`. In `<Workflow repo>/Source/Analyzer/WfAnalyzer_ValidateSemantic_Expression.cpp` the `WfInferExpression` visitor passes the expected type to its child. The integer visitor can deserialize `2` as `Double`. The type and value survive in this example.

The C++ backend has its own spelling rules. In `<Workflow repo>/Source/Cpp/WfCpp_Expression.cpp`, the floating visitor appends `f` when the resolved type is `Single`. For a stored `2` this would give `2f` instead of a valid C++ floating literal such as `2.0f`. Printing Workflow source cannot fix that independent backend issue.

RPC `CreateInt` stores the sign directly for negative type IDs. See `rpcwrapper_IsInterfaceTypeId` in `<Workflow repo>/Test/Generated/RpcMetadata64/Wrapper_Collection_Default.txt`. A parser builds unary negation for the same characters. The analyzer's [expected-type issue](Workflow.md#printing-compiler-built-trees) concerns that parsed expression.

### Compiler-generated statements

`GenerateIsInterfaceTypeIdHelper` in `<Workflow repo>/Source/Analyzer/Rpc/WfAnalyzer_GenerateRpc.cpp` builds an `if` whose `trueBranch` is a `WfReturnStatement`. The `case` and `default` bodies also hold returns directly. The [source grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Statements.txt#L5) requires a `_Block` in all three slots. Adding braces would create a `WfBlockStatement` on reparse.

In the same file, `CreateTry(BuildDispatchChain(...), ...)` passes a switch directly as the protected statement. The [`try` production](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Statements.txt#L74) also requires a `_Block` there.

`GenerateRpcCppOutput` in `<GacUI repo>/Source/Compiler/GuiCppGen.cpp` calls `PrintRpcModules` on both the regular and JSON wrappers. It stores the printed text in `workflowCode`, then passes the original module objects to `AddModule` and calls `Rebuild`. These inputs reach the public `TextWriter` overload before analysis.

At Workflow `f790fc551`, each of `<Workflow repo>/Test/Generated/RpcMetadata32/` and `<Workflow repo>/Test/Generated/RpcMetadata64/` contains 130 JSON wrapper files with `var object =` and 130 regular wrappers with `return -100;`. The [keyword collision](Workflow.md#remaining-rpc-producer-fixes) requires a rename. Keep the signed token in the second case. The text `-100` alone cannot distinguish it from a unary expression.

## Workflow ambiguity probes

The built-in Workflow parser at `ef3b1dff` accepts both `class C {}` and `class C : {}` with identical declaration fields. The same holds for `new () {}` and `new () : {}`. Both [optional colons](Algorithm.md#the-optional-colon) introduce a repetition that can be empty. Inside a class's `$state_machine`, swapping `$state_input Tick();` and `$state default() {}` also preserves every field. The [declaration grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) stores the two kinds of member in separate arrays.

These expression probes use the [original membership clause](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt#L63) at `ef3b1dff`. The expression entry rejects `a in b and c` and `(a in b and c)` as ambiguous. It accepts `(a in b) and c` and `a in (b and c)` with different trees. The type entry behaves similarly for `func () : T*`, `(func () : T)*` and `func () : (T*)`.

The [infix experiment](Algorithm.md#checking-infix-expressions) enumerated all derivable strings for three bounded sets of trees. An independent enumeration classified the original grammar's 35,344 distinct strings by their complete `_Expression` trees. The C++ parser returned the expected node kinds, operators, child order and names on all 29,479 strings with one tree. Of the 5,865 strings with multiple trees, 4,404 raised `UnableToResolveAmbiguityException` and 1,440 reported `UnsupportedAmbiguityType` during assembly. The remaining 21 raised `TraceException` in [`ResolveAmbiguity/BuildExecutionOrder`](../../../Source/TraceManager/TmRa_BuildExecutionOrder.cpp).

| Input to `_Expression` | Internal diagnostic | Count with this diagnostic |
| --- | --- | ---: |
| `a in b * c + d * e` | `Execution range starts past its end.` | 16 |
| `a in (b in c in d) * e` | `Missing ambiguity branches.` | 5 |

The independent derivation count establishes the ambiguity. An internal exception alone would not establish it. Keep the built-in grammar for reproducing these failures in `<VlppParser2 repo>/TODO_TASK.md`. The [proposed Workflow grammar](Workflow.md#expressions) gives the first example a single infix tree and rejects the bare chain inside the second. Changing Workflow leaves the underlying parser issue open.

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

In the same file, `ExecuteQueryVisitor` executes `parent` and passes its entire result list to `child`. Both `/A(/B/C)` and `/A/B/C` apply `A`, `B` and `C` in that order. The former groups the last two steps. The latter groups the first two through left recursion in `Query0`. The printer emits `/A/B/C` for both. In `/A(/B + /C)` the grouping controls the input to both branches of the union.

## Positions

[`vl::glr::ParsingWriter`](../../../Source/AstPrint.h) derives from `vl::stream::TextWriter`. Its current constructor takes a writer, an optional node recorder and a code index. Its [implementation](../../../Source/AstPrint.cpp) skips position tracking without a recorder. When a recorder is present, `BeforePrint` and `AfterPrint` bracket each node and report its inclusive output range. `ParsingUpdateLocationRecorder` can write that range to the node. Tokens have a `codeRange` but the existing writer only has node markers.

In `<Workflow repo>/Source/Emitter/WfEmitter_Assembly.cpp`, the emitter calls `WfPrint` with `ParsingWriter(streamWriter, recorderMultiple, index)`. `ParsingOriginalLocationRecorder` reads `node->codeRange` and substitutes the supplied code index. A second recorder stores the generated range. Both maps are keyed by the original node pointers. The emitter can therefore keep two sets of debugger positions while the original nodes retain their input positions.

The [JSON](../../../Source/Json/GlrJson.h) and [XML](../../../Source/Xml/GlrXml.h) headers currently expose only `TextWriter&` for printing. Passing a derived writer through that interface alone provides no node or token markers. The [new overloads](Specification.md#provide-both-public-writer-overloads) and [Workflow adapter](Workflow.md#wfprint-overloads) describe the migration to writer-controlled range updates.

### Crossing ranges in ambiguity candidates

The [actual AST](../../../Test/Source/GenericAmbiguity/Output/Ambiguity_CallWithComparison.json#L4) for `Func(a < b, c > (d))` contains one `ExprToResolve` with two `CallExpr` candidates. Both candidates cover the entire call. Their descendants have different boundaries, counted here from zero with inclusive ends.

| Candidate | Descendant | Text | Range |
| --- | --- | --- | --- |
| One argument, a call on a generic | `GenericExpr` | `a < b, c >` | `[5,14]` |
| Two arguments, both comparisons | `BinaryExpr(GT)` | `c > (d)` | `[12,18]` |

Writing this text once opens the generic, opens the comparison, closes the generic and finally closes the comparison. With a recorder, [`ParsingWriter::AfterPrint`](../../../Source/AstPrint.cpp#L154) requires the last opened node to close first. Closing the generic fails that check. Each `ParsingTextRange` can store its result independently.

## Workflow AST construction inventory

The [RPC producer fixes](Workflow.md#remaining-rpc-producer-fixes) cover statement shapes and a keyword collision. The [stored spellings](#compiler-generated-spellings) above also exercise the printer. These tables record scan coverage. The [state machine example](Workflow.md#an-implicit-constructor-after-a-state-machine) exercises automatic list placement.

<details>
<summary>Indirect construction and input-dependent checks</summary>

| Scope | Paths to exercise |
| --- | --- |
| `<Workflow repo>/Source/Analyzer/` | `WfAnalyzer_ExpandBindExpression.cpp` at 54–222 copies trees and flattens virtual declaration lists. `WfAnalyzer_TypeInfo.cpp` at 78–327 and 404–409 turns reflected names and types into ASTs. Check each qualified name component. `WfAnalyzer_BuildScope.cpp` at 919 and `WfAnalyzer_ValidateSemantic_Declaration.cpp` at 291, `WfAnalyzer_ValidateSemantic_Expression.cpp` at 449, 1067, 1619 and `WfAnalyzer_ValidateSemantic_Statement.cpp` at 341, 716 also request symbol types. |
| `<Workflow repo>/Source/Analyzer/Rpc/` | `WfAnalyzer_ValidateRPC.cpp` at 326–341, 1050–1116, 1226–1589, 1705–1778 and 2271 builds or copies metadata. Check reflected enum members, interface constructors and property accessors. `WfAnalyzer_GenerateRpc.cpp` at 1305–1308 derives an identifier from the assembly name. `WfAnalyzer_GenerateRpc_JsonDts.cpp` at 399 and 427 uses type trees for TypeScript. |
| `<GacUI repo>/Source/Compiler/` | `GuiInstanceLocalizedStrings.cpp` at 609 and 616 allocates `TChild` and `TTopQualified` in `GenerateFullNameAst` for types and expressions. `GuiCppGen.cpp` at 166–175 and 201–237 requests and prints the two wrappers before rebuilding. `GuiInstanceLoader_PredefinedTypeResolvers.cpp` at 229–267 and 360 assembles metadata and copies modules. |
| `<GacUI repo>/Source/Compiler/WorkflowCodegen/` | `GuiInstanceLoader_WorkflowCodegen.cpp` parses and splices members at 507–512 and 562–577, then appends the constructor and destructor at 832 and 1077. Exercise the [distinct suffix](Algorithm.md#a-list-with-a-distinct-final-item) if the supplied members end in a state machine. `GuiInstanceLoader_WorkflowGenerateBindings.cpp` appends statements at 161, 182 and 211. `GuiInstanceLoader_WorkflowCollectReferences.cpp` at 194 calls the value helper for enums and structs. |
| `<GacUI repo>/Source/Compiler/` | Check resource-provided names for keyword collisions in `GuiInstanceLoader_PredefinedInstanceBinders.cpp` at 110–111, `GuiInstanceLoader_PredefinedInstanceDeserializers.cpp` at 496–509 and 565, `WorkflowCodegen/GuiInstanceLoader_WorkflowCodegen.cpp` at 125 and `WorkflowCodegen/GuiInstanceLoader_WorkflowModule.cpp` at 45–70. Check signed view sizes in `InstanceLoaders/GuiInstanceLoader_Compositions.cpp` at 588–595. |
| `<Workflow repo>/Test/UnitTest/CompilerTest_LoadAndCompile/` | Exercise copy and generator calls in `TestAnalyzer.cpp` at 70, 97–106 and 220, `TestAppCompile.cpp` at 33–34, `TestRpcCompile.cpp` at 156–179 and 345–396, and `TestSamples.cpp` at 38–107. |

</details>

<details>
<summary>Direct Workflow AST allocations by file and source line</summary>

This inventory covers Workflow at `f790fc551` and GacUI at `4c2bed8a3`. It counts each handwritten `new Wf…` expression for a class in the Workflow AST definitions once, including macro bodies. Production code contains 1,326 sites in 35 files. Tests add 12 sites. Counts exclude generated parser code, imported and release copies, comments, and calls to helpers. The two generic allocations in `GenerateFullNameAst` appear in the indirect construction table. A construction site alone establishes no grammar violation.

**Workflow production** under `<Workflow repo>/Source/Analyzer/` (629 sites)

| File | Construction | Count | Source lines |
| --- | --- | ---: | --- |
| `Rpc/WfAnalyzer_GenerateRpc.cpp` | GenerateModuleRpc, dispatch, factories, cached properties and type IDs | 24 | 708, 737, 770, 796, 809, 819, 840, 846, 865, 876, 1186, 1192, 1207, 1263, 1282, 1288, 1327, 1462, 1561, 1627, 1682, 1708, 1714, 1770 |
| `Rpc/WfAnalyzer_GenerateRpc_JsonSerialization.cpp` | GenerateModuleRpcJson, serialization, dispatch and factories | 13 | 356, 363, 371, 750, 763, 869, 885, 1058, 1100, 1119, 1132, 1142, 1416 |
| `Rpc/WfAnalyzer_RpcAstHelpers.cpp` | RPC type, expression, statement and declaration helpers | 46 | 46, 65, 71, 94, 100, 111, 118, 125, 163, 208, 215, 223, 231, 240, 247, 254, 261, 268, 283, 293, 301, 310, 328, 337, 346, 354, 362, 379, 386, 393, 400, 407, 414, 421, 430, 442, 451, 466, 476, 484, 520, 528, 539, 546, 555, 563 |
| `Rpc/WfAnalyzer_RpcAstHelpers.h` | Variadic CreateCall | 1 | 88 |
| `Rpc/WfAnalyzer_ValidateRPC.cpp` | RPC attributes, enums, structs, interfaces, namespaces and metadata | 16 | 328, 1074, 1231, 1261, 1275, 1286, 1300, 1312, 1320, 1330, 1377, 1447, 1483, 1492, 1577, 1747 |
| `WfAnalyzer_BuildScope.cpp` | Function and catch symbol types | 4 | 101, 427, 430, 434 |
| `WfAnalyzer_CompleteScope.cpp` | Event function types | 2 | 70, 72 |
| `WfAnalyzer_ContextFreeDesugar.cpp` | Format strings, auto properties and cast result interfaces | 38 | 140, 212, 223, 286, 293, 300, 310, 313, 316, 324, 333, 340, 346, 353, 358, 361, 364, 374, 377, 381, 386, 389, 392, 401, 411, 419, 464, 472, 479, 485, 488, 491, 496, 503, 510, 516, 519, 522 |
| `WfAnalyzer_ExpandBindExpression.cpp` | Default values, caches, subscription callbacks and generated methods | 91 | 637, 689, 694, 716, 736, 748, 751, 756, 765, 772, 774, 786, 792, 798, 801, 816, 819, 846, 849, 863, 872, 904, 918, 934, 938, 941, 946, 951, 965, 969, 972, 977, 981, 986, 989, 994, 1010, 1015, 1020, 1031, 1040, 1043, 1046, 1052, 1055, 1058, 1063, 1116, 1119, 1125, 1128, 1142, 1151, 1154, 1157, 1161, 1169, 1174, 1177, 1182, 1185, 1191, 1194, 1208, 1217, 1220, 1223, 1229, 1232, 1235, 1240, 1254, 1259, 1268, 1273, 1279, 1282, 1288, 1291, 1309, 1358, 1364, 1367, 1371, 1376, 1380, 1391, 1401, 1407, 1453, 1456 |
| `WfAnalyzer_ExpandMixinCastExpression.cpp` | Mixin conversion and forwarding methods | 17 | 21, 26, 33, 36, 58, 68, 74, 77, 80, 91, 95, 100, 103, 112, 119, 126, 132 |
| `WfAnalyzer_ExpandNewCoroutineExpression.cpp` | Coroutine lowering, state transitions, exceptions and operators | 121 | 15, 18, 536, 539, 544, 551, 554, 706, 709, 713, 828, 831, 836, 869, 1073, 1076, 1079, 1083, 1095, 1098, 1101, 1106, 1114, 1117, 1122, 1130, 1133, 1136, 1141, 1157, 1158, 1171, 1174, 1177, 1180, 1185, 1190, 1228, 1239, 1259, 1262, 1279, 1293, 1304, 1342, 1356, 1368, 1373, 1383, 1395, 1403, 1413, 1421, 1433, 1440, 1446, 1452, 1460, 1462, 1465, 1469, 1477, 1480, 1483, 1500, 1501, 1508, 1510, 1513, 1518, 1530, 1532, 1533, 1536, 1539, 1543, 1552, 1555, 1559, 1563, 1622, 1625, 1628, 1637, 1640, 1643, 1646, 1652, 1662, 1675, 1680, 1685, 1688, 1691, 1695, 1700, 1708, 1713, 1716, 1720, 1736, 1738, 1743, 1772, 1775, 1778, 1781, 1789, 1809, 1812, 1815, 1818, 1822, 1828, 1831, 1834, 1837, 1861, 1865, 1868, 1872 |
| `WfAnalyzer_ExpandStateMachine.cpp` | State dispatch, storage, inputs and coroutine construction | 131 | 19, 22, 56, 59, 63, 68, 87, 90, 95, 104, 106, 109, 113, 118, 122, 125, 128, 130, 133, 149, 152, 156, 160, 183, 186, 194, 203, 217, 247, 251, 254, 258, 263, 273, 276, 279, 284, 289, 298, 301, 305, 308, 312, 317, 345, 350, 373, 378, 393, 400, 409, 413, 415, 416, 419, 423, 431, 432, 435, 438, 443, 449, 450, 453, 456, 460, 466, 467, 470, 473, 480, 481, 484, 487, 492, 499, 500, 503, 506, 511, 517, 518, 521, 524, 532, 540, 546, 554, 559, 561, 563, 570, 573, 577, 581, 588, 591, 595, 596, 599, 604, 609, 612, 616, 622, 625, 629, 636, 639, 642, 650, 653, 657, 664, 667, 672, 678, 681, 687, 690, 694, 699, 702, 706, 710, 716, 726, 729, 733, 736, 741 |
| `WfAnalyzer_ExpandStatement.cpp` | Switch, foreach, continue and coroutine provider lowering | 105 | 19, 25, 30, 40, 45, 48, 55, 82, 85, 88, 91, 96, 101, 136, 138, 152, 161, 167, 170, 178, 184, 190, 193, 201, 206, 209, 213, 218, 220, 223, 226, 234, 251, 255, 263, 267, 274, 279, 282, 286, 289, 293, 298, 300, 303, 307, 313, 317, 320, 324, 330, 339, 346, 375, 378, 381, 385, 407, 411, 425, 429, 438, 441, 444, 448, 456, 459, 462, 472, 474, 477, 485, 487, 490, 494, 501, 504, 508, 511, 518, 530, 533, 538, 542, 546, 550, 561, 592, 599, 601, 607, 613, 616, 621, 626, 630, 636, 644, 650, 655, 662, 666, 671, 674, 678 |
| `WfAnalyzer_TypeInfo.cpp` | Reflected names, expressions, type conversion and lookup | 17 | 112, 118, 141, 147, 166, 180, 197, 209, 229, 241, 254, 267, 280, 295, 309, 404, 407 |
| `WfAnalyzer_ValidateSemantic_Expression.cpp` | Expected cast expansion | 1 | 47 |
| `WfAnalyzer_ValidateStructure_Declaration.cpp` | Implicit class constructor and body | 2 | 464, 469 |

**GacUI production** under `<GacUI repo>/Source/Compiler/` (697 sites)

| File | Construction | Count | Source lines |
| --- | --- | ---: | --- |
| `GuiInstanceAnimation.cpp` | Animation member enumeration, struct initialization and Compile | 146 | 261, 323, 331, 349, 351, 392, 402, 404, 407, 416, 428, 440, 454, 457, 466, 469, 525, 532, 538, 544, 553, 556, 559, 563, 569, 574, 577, 582, 585, 590, 595, 599, 603, 607, 614, 617, 620, 624, 629, 632, 637, 641, 644, 649, 652, 657, 664, 667, 670, 674, 679, 691, 698, 704, 710, 716, 725, 743, 746, 751, 754, 757, 760, 764, 769, 777, 780, 785, 788, 791, 795, 805, 820, 824, 832, 837, 850, 857, 860, 864, 869, 881, 888, 897, 900, 903, 906, 909, 912, 915, 922, 934, 941, 947, 956, 960, 963, 966, 969, 972, 978, 981, 986, 990, 994, 999, 1003, 1010, 1013, 1017, 1020, 1024, 1029, 1036, 1039, 1042, 1047, 1053, 1057, 1059, 1065, 1072, 1076, 1079, 1084, 1087, 1092, 1097, 1100, 1104, 1111, 1114, 1119, 1132, 1137, 1145, 1157, 1160, 1163, 1168, 1176, 1179, 1183, 1186, 1190, 1195 |
| `GuiInstanceLoader.cpp` | CreateRootInstance, CreateInstance, AssignParameters and GetParameter | 26 | 520, 553, 580, 583, 588, 595, 610, 613, 617, 621, 629, 632, 636, 640, 649, 652, 657, 660, 664, 669, 679, 682, 686, 691, 717, 720 |
| `GuiInstanceLoader_PredefinedInstanceBinders.cpp` | GenerateInstallStatement implementations | 9 | 110, 184, 188, 279, 283, 288, 305, 309, 329 |
| `GuiInstanceLoader_PredefinedInstanceDeserializers.cpp` | Template, binding and row deserializers | 53 | 139, 144, 149, 209, 223, 226, 231, 235, 244, 248, 251, 258, 266, 269, 275, 294, 304, 322, 508, 511, 521, 529, 538, 544, 552, 556, 559, 564, 568, 575, 581, 584, 590, 594, 597, 603, 613, 618, 626, 637, 714, 717, 724, 730, 734, 766, 772, 775, 778, 789, 793, 796, 804 |
| `GuiInstanceLoader_PredefinedTypeResolvers.cpp` | Workflow_GenerateRpcMetadata | 1 | 246 |
| `GuiInstanceLocalizedStrings.cpp` | Text generation, locale lookup, installation and injection | 103 | 406, 416, 432, 436, 439, 443, 447, 453, 456, 461, 465, 475, 478, 481, 486, 490, 500, 503, 508, 512, 521, 534, 547, 552, 555, 572, 579, 587, 590, 627, 629, 648, 653, 659, 665, 668, 677, 686, 689, 693, 696, 700, 707, 710, 714, 718, 725, 822, 827, 832, 838, 841, 844, 850, 854, 856, 859, 863, 867, 870, 877, 880, 883, 886, 889, 892, 897, 908, 910, 913, 920, 926, 932, 942, 947, 950, 956, 962, 966, 968, 971, 975, 979, 982, 989, 993, 996, 999, 1004, 1012, 1015, 1018, 1022, 1027, 1056, 1075, 1078, 1081, 1086, 1088, 1107, 1303, 1318 |
| `InstanceLoaders/GuiInstanceLoader_Compositions.cpp` | Composition creation, parameter assignments, table sites and view sizes | 55 | 70, 74, 77, 82, 135, 149, 152, 156, 164, 167, 171, 179, 182, 186, 195, 199, 202, 206, 214, 217, 221, 230, 294, 308, 311, 315, 318, 321, 326, 334, 337, 341, 344, 349, 357, 360, 364, 367, 372, 426, 490, 493, 497, 501, 506, 511, 516, 521, 573, 594, 596, 621, 623, 626, 630 |
| `InstanceLoaders/GuiInstanceLoader_Document.cpp` | Document creation and property assignments | 16 | 80, 84, 87, 92, 102, 116, 128, 131, 135, 139, 143, 213, 221, 224, 228, 232 |
| `InstanceLoaders/GuiInstanceLoader_EasyLayout.cpp` | Layout properties and initialization | 12 | 52, 55, 57, 63, 66, 82, 88, 95, 106, 108, 111, 113 |
| `InstanceLoaders/GuiInstanceLoader_List.cpp` | List styles, creation and property assignments | 35 | 15, 19, 22, 26, 31, 176, 183, 186, 190, 194, 198, 202, 329, 339, 350, 358, 362, 365, 370, 379, 386, 389, 393, 397, 401, 408, 411, 415, 420, 424, 429, 436, 439, 443, 446 |
| `InstanceLoaders/GuiInstanceLoader_Plugin.cpp` | Plugin creation, assignments and tracker initialization | 25 | 109, 123, 126, 130, 138, 141, 145, 153, 156, 160, 168, 171, 175, 179, 188, 232, 236, 239, 242, 247, 263, 266, 270, 273, 277 |
| `InstanceLoaders/GuiInstanceLoader_TemplateControl.h` | Theme names, root instances and template controls | 7 | 54, 89, 99, 103, 113, 116, 121 |
| `InstanceLoaders/GuiInstanceLoader_Templates.cpp` | Template instance creation | 8 | 80, 86, 89, 94, 173, 177, 180, 185 |
| `InstanceLoaders/GuiInstanceLoader_Toolstrip.cpp` | Control insertion, callbacks and parameter reads | 11 | 13, 27, 30, 34, 38, 47, 123, 231, 234, 238, 258 |
| `WorkflowCodegen/GuiInstanceLoader_WorkflowCodegen.cpp` | ProcessEvent and Workflow_GenerateInstanceClass | 77 | 128, 135, 143, 146, 149, 434, 441, 468, 471, 486, 491, 494, 518, 520, 523, 584, 586, 591, 610, 632, 673, 682, 685, 690, 694, 741, 748, 756, 765, 768, 771, 783, 793, 800, 803, 806, 811, 841, 845, 848, 852, 855, 859, 863, 869, 872, 875, 879, 884, 888, 894, 895, 898, 901, 905, 911, 912, 919, 921, 923, 942, 947, 956, 959, 962, 974, 975, 990, 995, 1004, 1007, 1010, 1023, 1026, 1059, 1068, 1072 |
| `WorkflowCodegen/GuiInstanceLoader_WorkflowGenerateCreating.cpp` | Arguments, property sets and constructor visits | 19 | 99, 124, 127, 132, 383, 386, 389, 394, 411, 414, 417, 421, 426, 448, 451, 454, 457, 461, 466 |
| `WorkflowCodegen/GuiInstanceLoader_WorkflowInstallBindings.cpp` | URI properties, bindings, event handlers and evaluation | 69 | 23, 26, 30, 33, 36, 39, 69, 81, 87, 96, 134, 136, 140, 145, 150, 155, 158, 161, 165, 169, 180, 183, 188, 192, 197, 200, 203, 208, 212, 215, 219, 222, 226, 229, 234, 239, 242, 245, 249, 253, 258, 261, 265, 268, 272, 307, 309, 312, 316, 319, 323, 327, 332, 335, 339, 353, 394, 400, 410, 438, 443, 446, 449, 453, 458, 461, 465, 468, 472 |
| `WorkflowCodegen/GuiInstanceLoader_WorkflowModule.cpp` | Modules, using paths, classes, constructor classes and pointer variables | 15 | 18, 28, 45, 51, 56, 61, 68, 100, 120, 136, 140, 142, 155, 171, 176 |
| `WorkflowCodegen/GuiInstanceLoader_WorkflowParser.cpp` | Workflow_ParseTextValue | 10 | 93, 101, 108, 111, 129, 132, 143, 148, 161, 175 |

**Workflow tests** under `<Workflow repo>/Test/UnitTest/CompilerTest_LoadAndCompile/` (3 sites)

| File | Construction | Count | Source lines |
| --- | --- | ---: | --- |
| `TestRpcCompile.cpp` | RPC modules for logging and linking | 3 | 194, 218, 237 |

**GacUI tests** under `<GacUI repo>/Test/GacUISrc/UnitTest/` (9 sites)

| File | Construction | Count | Source lines |
| --- | --- | ---: | --- |
| `TestControls_EasyLayout.cpp` | Initial payload module, Insert function and arguments | 5 | 44, 47, 54, 59, 63 |
| `TestResource.cpp` | Loader output and test markers | 4 | 130, 132, 195, 237 |

The `TestResource.cpp` marker at line 237 deliberately leaves an expression statement incomplete to test list preservation. Keep it as a test fixture. If the printer receives it, expect a [runtime error](Diagnostics.md#runtime-errors-for-unrepresentable-trees).

</details>
