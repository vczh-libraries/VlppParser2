# Diagnosing printer choices

Start with a single declaration.

```text
@public printer _Module;
```

Before generating C++, ParserGen should list the decisions that the grammar and the current printer definition leave to the author. Show where each decision belongs, a small AST that needs it, and the effect of choosing each alternative. Run the same check again after the author edits the grammar or supplies a policy. Each resolved choice should disappear from the report.

A real unresolved choice blocks generation of the affected printer. Skip decisions delegated to a [`format` override](Generation.md#custom-printing) within its declared scope. Still check generated child calls and any exposed default implementation. A parser built without a printer needs no printer validation.

The [definition error catalog](Specification.md#errors-in-printer-definitions) covers invalid declarations and syntax annotations. Check them first, including `PrinterAmbiguousClass` for **every** `@ambiguous` class in the input AST definitions, even if no entry reaches it. The choice analysis below runs on the reachable part of a valid definition. An impossible input shape gets a [runtime error branch](#runtime-errors-for-unrepresentable-trees) alongside the successful cases.

## What the author sees

For shorter examples, expose three Workflow rules directly with no preferences, overrides or desugaring. The [full printer](Workflow.md#printertxt) exports these rules too and enables declaration expansion.

```text
@public printer _Declaration, _Expression, _StateMachine;
```

### An optional with no evidence

Both versions of the [base list](Algorithm.md#the-optional-colon) produce **no diagnostic**, for different reasons. In the [earlier grammar](https://github.com/vczh-libraries/VlppParser2/blob/ef3b1dfff727bf0dd1a1fbaa3c84164649c8e4d4/Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt#L96), an empty `baseTypes` list permits either path. Taking the optional writes no additional fields and advances no cursors. The default omits it unless `@prefer` requests its presence.

| Syntax | Empty list | One base |
| --- | --- | --- |
| `[":" {_Type:baseTypes ; ","}]` | `class C {}` | `class C : B {}` |
| `[@prefer ":" {_Type:baseTypes ; ","}]` | `class C : {}` | `class C : B {}` |
| `[":" _Type:baseTypes {"," _Type:baseTypes}]` | `class C {}` | `class C : B {}` |

The [current grammar](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt#L84-L97) uses the third form. A missing first base rules out the colon immediately. A nonempty list rules out skipping in all three rows. The same distinction applies to [constructor initializers](Workflow.md#declarations). The current `_Constructor` rejects `new () : {}` at parse time.

### Two spellings of a list

```text
Syntax/Expressions.txt(53,42) PrinterChoiceRequired
    ({_CtorFragment : arguments} |{";" _CtorFragment : arguments} ";")
                                 ^

Entry      _Expression -> ... -> _ExpPrimitive
Witness    ConstructorExpression with one argument a

    Adjacent arguments    {a}
    Terminated arguments  {a;}

To select the terminated form, mark the second arm in Syntax/Expressions.txt
    ({_CtorFragment : arguments} | @prefer {";" _CtorFragment : arguments} ";")
```

The [source clause](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt#L51-L54) places the first argument before this choice. An empty constructor never reaches it. One argument already proves that the choice matters. Label this an **example**, since a count alone cannot establish that both forms are safe. For two arguments `a` and `-b`, the text `{a -b}` also admits a subtraction. The [terminated form](Workflow.md#constructor-separators) protects the argument boundary.

### Two lists with no relative order

```text
Syntax/Decls.txt(14,32) PrinterChoiceRequired
    { _StateInput : inputs | _StateDecl : states}

Entry      _StateMachine
Condition  inputs.Count() > 0 && states.Count() > 0
Related    Syntax/Decls.txt(14,55) advances states

    $state_machine { $state_input Tick(); $state default() {} }
    $state_machine { $state default() {} $state_input Tick(); }

To print inputs first, mark the input arm in Syntax/Decls.txt
    {@prefer _StateInput:inputs | _StateDecl:states}
```

The [two arrays](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt#L14) preserve order within each kind of member. The printer applies `@prefer` at every iteration, consuming inputs until only states remain. The [Workflow repetition](Workflow.md#declarations) puts an extra `@indent` in its separator to leave a blank line between entries. To recover the original interleaving, record it in the AST.

### A printer directive can create the tie

The [XML grammar](../../../Source/Xml/Syntax/Syntax.txt#L21) records `closingName` only for the long form. In the common block of `printer XElement`, redirecting the direct closing capture removes this evidence. The directive stays in this rule invocation. It cannot be chained or inherited by called rules. Point to the directive as well as to both alternatives.

```text
Syntax.txt(21,46) PrinterChoiceRequired
Entry      XSubNode -> XElement
Condition  Element.subNodes.Count() == 0
Related    Syntax.txt(21,53) opens the long form
Related    Printer.txt  local Element.closingName <- Element.name;

    <p/>
    <p></p>

To select the short form when possible, mark the first arm in Syntax.txt
    (@prefer "/>" | ">" {XSubNode:subNodes ; @@!} "</" NAME:closingName ">")
```

Keeping the redirection and adding the [preference](Examples.md#xml) settles the empty case. An element with children still needs the long form. The rule has only one clause, so a marker immediately after `::=` would have no competing clause to select against.

### Invalid or insufficient markers

Report [a marker with no choice](Specification.md#bind-a-preference-to-its-choice) at its source position. For example, in `(@prefer (A | B))` the marker covers the entire expression and has no competing arm. In `(@prefer (A | B) | C)` the competing arm is `C`.

Check for duplicate arm markers across the entire connected `AlternativeSyntax` tree, including through `PreferredArm`. Point to both markers even when they occur at different depths.

```text
((A | @prefer B) | @prefer C)
      ^^^^^^^      ^^^^^^^
Only one @prefer is allowed across A, B and C.
```

The same error applies to `(@prefer (A | @prefer B) | C)`. Parentheses and the wrapper around the subset leave both markers in the same choice. In `(A | @prefer B) D | @prefer C`, the sequence with `D` separates the choices, so both markers are legal. Reject two marked clauses of one rule independently. These checks need no example AST.

A single marker can still leave a tie. For `(@prefer (A | B) | C)`, if both `A` and `B` survive with distinct output, report `PrinterChoiceRequired` with those two spellings. Suggest narrowing the marker to one arm or factoring the subset into its own rule. If neither can complete safely, `C` remains available.

When `[@prefer (";" | ",")]` has two safe spellings, the marker requests presence. Report the remaining choice at the inner `|`. To request the comma, suggest `[@prefer (";" | @prefer ",")]`. If a marked arm has no safe completion for a particular input, continue with the eligible arms. Report a tie only if distinct alternatives still survive there.

For the [two sequential repetitions sharing one field](Algorithm.md#several-safe-spellings), every split belongs to the same clause. Point to both repetitions and show `(;a)` and `(a;)` for a single item. Suggest storing a split index or supplying an override. There is no alternative arm to mark.

## When to ask for a choice

Fix one public entry, a target AST, the formatting values and the surrounding syntax. Count the **distinct surviving structural plans** for this same input. Separate a choice between outputs from the parser's choice between interpretations of one string. Decide this before automatic separation. A lexer mismatch cannot eliminate an alternative or create a new choice.

Follow the [formatting scope](Generation.md#formatting-scope) when building a witness. Run the common block before testing the guards. Plans from mutually exclusive layout branches cannot tie on one invocation. If the common block sets `multiline = false;`, that invocation cannot reach a `multiline` branch even if the caller was printing multiple lines.

| Generation diagnostic | Evidence required | What can help |
| --- | --- | --- |
| `PrinterChoiceRequired` | Two distinct, equally eligible plans for one reachable input. Show both outputs or the differing observable operations. | A preference, a narrower grammar or a custom printer. |
| `PrinterAnalysisIncomplete` | A particular structural decision that the generator cannot implement with the supported tests. Identify the missing test. | Simplify the affected rule, supply an override or extend the analysis. |

One surviving plan needs no author decision. Merge equivalent operations, including [equivalent captures of XML text](Algorithm.md#accumulate-the-whole-objects-writes). A failed search up to some depth proves neither uniqueness nor impossibility.

For example, a supported single-list split can produce two concrete spellings and a `PrinterChoiceRequired` witness. A decision that depends on an unsupported correlation between lists needs a different explanation.

```text
PrinterAnalysisIncomplete
Site     A repetition consuming two lists in the same object
Reason   Deciding the split requires tracking the relative positions
         of both cursors across the following repetitions.
Remedy   Store the groups as one list or supply a format override.
```

Reserve this diagnostic for a missing **structural decision**. A general proof of GLR unambiguity is outside the [acceptance criteria](README.md#acceptance). Exercise unproved interactions with parser tests. Failure to find a discarded separator simply [leaves the committed text intact](Algorithm.md#commit-text-and-ranges).

### Runtime errors for unrepresentable trees

Report `PrinterNoRepresentation` when no structural plan fits an input tree at the requested entry. Try other legal parent paths and grouping before rejecting the request. Include the entry, path and reason. This happens before the printer commits output operations.

```text
PrinterNoRepresentation
Entry    _Statement
Path     TryStatement.protectedStatement
Target   ReturnStatement
Reason   The try clause requires _Block in this position.
         A return statement alone cannot satisfy _Block.
```

Test this by removing the block around a return in a [generated RPC wrapper](Facts.md#compiler-generated-statements). The [Workflow clause](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Statements.txt) accepts the original block. Inventing one while printing the malformed tree would change the tree. Likewise, the [5,532 losing targets](Algorithm.md#checking-preferred-optionals) cannot recover their requested `else` binding in the preferred-optional example.

Keep this failure distinct from a token's spelling. `WfFloatingExpression("2")` supplies a value for the float capture even though the lexer reads `INTEGER`. The printer emits `2` without a special directive. A missing required child still fails structurally. A [tokenization check](Algorithm.md#automatic-separation) never raises `PrinterNoRepresentation` or reopens a choice.

### Replacement paths and overrides

[`desugar`](Algorithm.md#selecting-after-desugaring) introduces mutually exclusive inputs. Analyze both the original case (disabled, null or empty) and the replacement case (enabled and populated). Keep the requested rule for a pointer and recheck the complete parent sequence for an array. A format string and its expanded expression are never two competing outputs for the same flag and field values. Keep the flag and field presence in a witness when a choice remains within either case.

For example, a coroutine provider expanded to a block fits `_FunctionStat` through `_Block`. If the caller explicitly requests `_CoProvider` for that expanded block, report `PrinterNoRepresentation` at runtime with the replacement chain and failed entry.

For a custom layout, an application can add either of two overrides. `format ClassDeclaration;` delegates the entire class layout. `format NamespaceDeclaration.declarations;` covers only the list and leaves the choices inside individual declarations to their own printers. A [predicate](Generation.md#declared-predicates) supplies a boolean test. It cannot by itself discharge a missing spelling. ParserGen checks the declarations and generated calls. C++ checks that the subclass implements the required abstract members.

### Checking array replacements

Validate `desugar C.items;` with `items : T[]` before looking for ties. The question is where an instance of **`C`** can occur. Inspecting the type of `items` alone misses scalar uses of its owner.

1. Include every concrete subclass of `C`. Index incoming fields by the concrete classes their declared types can hold. Include inherited fields and replacement links. Follow reuse and partial rules back to the actual storage location. They introduce no new parent.
2. Require an array for every possible parent field. A scalar field fails this check even when optional or when the formatting flag defaults to false. Follow pointer `desugar` links with the same incoming destination.
3. For each destination `U[]`, require the replacement type `T` to be assignable to `U`. Check nested replacements against the enclosing array that ultimately receives them. Propagate possible destinations to a fixed point. At print time validate the [effective sequence](Algorithm.md#splicing-an-array-into-its-parent) against all captures of that array.

For example, suppose a grammar adds a scalar field `Header.member : Declaration` alongside the usual declaration lists. The type admits an `AutoPropertyDeclaration`. Report the offending field and the declaration together.

```text
InvalidDesugarContainer
    desugar VirtualCfeDeclaration.expandedDeclarations(printExpandedDeclarations);

Owner      AutoPropertyDeclaration
Use        Header.member : Declaration
Expansion  Declaration[]

Header.member can hold one declaration. An expansion can supply two.
Use an array or narrow the selector or field type to exclude this case.
```

This invalid declaration blocks generation. A single-element test input would hide the error. Conversely, Workflow's `[_StateMachine:declarations]` is legal. The optional appends to [`ClassDeclaration.declarations`](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast/DeclsClass.txt), an array. The surrounding EBNF operator alone cannot determine the storage type. The [Workflow reference check](Facts.md#workflow-expansion-fields) also explains why two scalar declaration fields are harmless.

A public entry has no parent field. Allow generation and check the actual root after following pointer replacements. A disabled or empty array expansion leaves the node available for ordinary printing. An enabled, nonempty expansion needs an array even when it contains just one element. Fail before any output or range marker.

```text
PrinterNoRepresentation
Entry    _Declaration
Path     AutoPropertyDeclaration.expandedDeclarations
Target   AutoPropertyDeclaration
Reason   The entry accepts one node and has no parent array.
         Print the expanded declarations individually.
```

The [`WfPrint` wrapper](Workflow.md#print-a-standalone-declaration) handles this case before calling the generated method. Inside a module or class, the parent splices the items before requesting `_Declaration` for a child.

## Finding a witness

For each source choice, compare the sets of ASTs accepted by its alternatives. A nonempty intersection gives a **candidate** witness. The following checks turn that candidate into a diagnostic.

1. Start at the public entries with their default switch settings. Follow each mapped specialization while keeping original choice and arm locations through rewriting, partial expansion and reuse. Include choices inside a clause, such as skipping an optional, stopping a loop or advancing one of several lists.
2. Match two paths against the **same** AST. Compose all [writes to the current object](Algorithm.md#accumulate-the-whole-objects-writes), including weak assignments and local field redirections. Preserve correlations between fields. Two independent examples that happen to have the same root class prove nothing about the intersection.
3. Complete both paths in the same reachable caller and formatting context. Check their [boundaries](Algorithm.md#checking-a-child-in-context), including visible formatting tokens and applicable priority decisions. A local overlap can disappear in every caller.
4. Apply the [selection order](Algorithm.md#choosing-the-fewest-grouping-pairs) across **all** viable paths. Two paths can both lose to a third. Resolve [`@prefer` and AST-neutral optionals](Algorithm.md#applying-printer-preferences) from outer choices to inner ones, merge equivalent operations and apply the [operand rules](Algorithm.md#grouping-by-operand-rule) where the ladder permits local grouping. Retain a distinction in layout, field origins or range markers even if the two example strings look identical. The [writer](Specification.md#record-output-positions) can report different node occurrences to a recorder even when range updates are disabled.
5. Report the original choice only when two alternatives still survive. Keep searching if this example fails but other inputs in the intersection remain. A concrete example proves existence. Print a general condition only when the analysis establishes it for the stated domain.

For a single list, run two copies of the field-matching automaton on the same ordered sequence of elements. Each copy can traverse its own literal-only steps. Synchronize consumption of an element and require both copies to accept the entire list. Retain the two paths to explain a different split. In [`Split`](Algorithm.md#several-safe-spellings), the empty list has one split. A single item already gives `(;a)` and `(a;)`. For independent lists, check whether exchanging two steps can lead to two complete plans with identical final cursors, as in the state machine.

### Recursive rules

For the structural part of a finite analysis, use a bottom-up tree automaton. Associate each subtree with the set of rules that accept it. When the parent needs more information, include the relevant boundary states in the set. A rule can appear in several sets. Two rules can accept the same subtree only if they occur together in a reachable set.

```text
seed the worklist with leaf and empty-list results
repeat:
    combine compatible child states under each possible parent
    compute the matching arms and close over forwarding rules
    record overlapping arms at their original choices
    retain a smallest example for each result and each overlap
until no state was added and no example improved
propagate reachable entry contexts back through the recorded transitions
```

Keep the transitions even when their resulting set is already known. Otherwise a unique path to a state could hide a second path that needs a decision. Minimize the number of AST occurrences in the complete example, then its token count. Use source order only to display equally small examples.

For a fixed finite set of rules and boundary states, only finitely many sets can arise. This handles recursive shapes without a depth limit. If the summary loses information needed to select a body, refine it or identify the unsupported structural dependency. Never infer that an opaque C++ predicate can be true for a particular witness just because the generator cannot inspect it.

### Check against the dangling else grammars

A standalone model read [IfElseManual](../../../Test/Source/IfElseManual/Syntax/Syntax.txt) and the [specialized IfElseSwitch grammar](../../../Test/Source/IfElseSwitch/Syntax/SyntaxRewritten.txt). It expanded partial rules at their call sites, matched child slots and closed over bare reuse. A block with valid statements has the same rule membership as an empty block in both grammars. Starting with `DoStat` and `BlockStat`, each round combined every known then-branch state with an absent else branch or any known else-branch state.

Write `D` for `do;`, `I(t,e)` for an `if` and `-` for an absent branch. The manual grammar reached these six sets of complete rules. The third round added no state.

| Representative | Rules accepting the statement |
| --- | --- |
| `D` | `Do`, `OtherStat`, `CompleteStat`, `Stat` |
| `{}` | `Block`, `OtherStat`, `CompleteStat`, `Stat` |
| `I(D,-)` | `HalfIf`, `If`, `Stat` |
| `I(D,D)` | `CompleteIf`, `CompleteStat`, `If`, `Stat` |
| `I(D,I(D,-))` | `IfWithOpenElse`, `If`, `Stat` |
| `I(I(D,-),D)` | Empty set |

`CompleteIf` and `IfWithOpenElse` can both have an `IfStat` as their else branch. They never occur in the same set. Conversely, `CompleteIf` and `If` occur together, but no choice here offers those two rules as competing arms. Neither observation requires a preference.

The switch grammar reached five sets of complete rules. It merges the two open cases represented by `I(D,-)` and `I(D,I(D,-))`. No competing arms matched the same input at the same choice in either grammar.

An earlier run at [`06468c20`](https://github.com/vczh-libraries/VlppParser2/blob/06468c2012169ba569e07ae7a2e437b4d175ad97/Test/Source/IfElseSwitch/Syntax/SyntaxRewritten.txt) also tracked matching partial bodies. That gave six sets for each grammar because `IfTail_SWITCH_COMBINED` distinguished `I(D,D)` from `I(D,I(D,D))`. Counting only complete rules gives five sets for the switch grammar both before and after factoring out `ElseBranch`.

As a positive check, the model temporarily placed these arms side by side inside `IfTail` in the manual grammar.

```text
    | HalfIf:thenBranch ";"
    | HalfIf:thenBranch
```

Both matched `I(I(D,-),-)`. The corresponding spellings are `if cond then if cond then do;;` and `if cond then if cond then do;`. The overlap appeared in both `IfTail` and its caller `If`. The author needs one diagnostic at the two arms of `IfTail`. This experiment checked structural overlap only. The [parser comparisons](Facts.md#three-grammars-for-dangling-else) cover the actual grammars.

## Reporting each decision once

Collect independent diagnostics in one pass. Group by original source choice, conflicting arms and the condition that requires a decision. Attach callers and switch values as related locations. Keep separate reports when different contexts require different remedies. If a child decision blocks its callers, report the child and revisit the callers once the author resolves it.

Run the pass after [syntax validation and switch specialization](../../SyntaxValidation.md#pass-order) and before [lowering](../../../Source/ParserGen/CompileSyntax.cpp#L117-L118). Preserve the original file and range of each arm when rewriting. A generated forwarding clause can carry only the [range of the enclosing rule](../../../Source/ParserGen/CompileSyntax_RewriteSyntax_Switch.cpp#L1004-L1032). Point the author to the source grammar and include the specialization only when it explains the conflict.

The current [`ParserError`](../../../Source/ParserGen_Global/ParserSymbol.h#L169-L184) has one location and four string arguments. The [driver](../../../Tools/GlrParserGen/GlrParserGen/Main.cpp#L316-L335) can associate the file index with the path in `Parser.xml`. Keep a primary error and attach structured notes for the competing locations, witness and remedies. Report paths relative to the configuration file.
