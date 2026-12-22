# A complete Workflow printer

[Printer.txt](#printertxt) takes 25 nonblank lines. The five syntax files below contain **all 74 rules and 218 clauses** of Workflow. Of those clauses, 84 carry inline hints and 134 need no changes. The [size breakdown](#size) separates the cost of spaces, parentheses, line breaks and indentation.

[Types](#types) · [Expressions](#expressions) · [Statements](#statements) · [Declarations](#declarations) · [Module](#module) · [Output examples](#output-examples) · [What still needs the application](#what-still-needs-the-application) · [Size](#size)

The input is `<Workflow repo>/Source/Parser/Syntax/Parser.xml` at `e973db3cc`. Its [lexer](../../../Test/Source/BuiltIn-Workflow/Syntax/Lexer.txt), [AST definitions](../../../Test/Source/BuiltIn-Workflow/Syntax/Ast) and [five syntax files](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax) match the copies in this repository. Keep the lexer and AST files unchanged. This is a [design example](Generation.md) for ParserGen. The external functions are declared here and their implementations are outside the sample.

## Printer.txt

`WfPrint` accepts six kinds of input for each writer type. These are attributes, types, expressions, statements, declarations and modules. Two additional entries cover the coroutine provider used by a function body and the state machine at the end of a class. The grammar reaches `_CoProvider` through `_FunctionStat` and `_StateMachine` through `_ClassBody`. Both need a direct entry when printing one of those nodes on its own.

```text
@format WfFormatting
{
    var fullParentheses : bool = true;
}

@predicate NeedParentheses;

@custom VirtualCfeExpression, VirtualCseExpression = Expanded;
@custom VirtualCseStatement = ExpandedStatement;
@custom VirtualCfeDeclaration, VirtualCseDeclaration = ExpandedDeclarations;

@custom ConstructorDeclaration = ConstructorLayout;
@custom ClassDeclaration = ClassLayout;

@custom NamespaceDeclaration.declarations, NewInterfaceExpression.declarations = DeclarationList;
@custom Module = ModuleLayout;

@printer _Attribute, _Type, _Expression, _Statement, _CoProvider,
         _Declaration, _StateMachine, _Module
{
    newline "\r\n";
    indent "    ";

    infix BinaryExpression @@" ";
    wrap UnaryExpression if fullParentheses;
    wrap BinaryExpression if NeedParentheses;
    wrap TypeCastingExpression if fullParentheses;
    wrap ExpectedTypeCastExpression if fullParentheses;

    prefer ConstructorExpression ";";
    use RangeExpression.beginBoundary for RangeExpression.endBoundary;
}
```

`NeedParentheses` tests `fullParentheses` and excludes `Index`. The single `infix` directive spaces all 21 ordinary binary operators. Indexing uses brackets and keeps its original spacing. The grammar supplies parentheses required by operand position even with `fullParentheses` off.

The `use` directive deliberately reproduces the [old range printer](Facts.md#workflow). Remove that one line to honor `endBoundary` independently and preserve mixed ranges. The output examples below distinguish these choices.

The listings use `@@" "` where the style needs a space even if the tokens could touch. Adjacent words such as `"static" "func"` and `"var" NAME:name` already need a [lexical separator](Generation.md#output-and-positions). In Workflow the separator is one space.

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
    ::= @@"(" "func" @@" " "(" {_Type:arguments ; "," @@" "} ")"
        @@" " ":" @@" " @@"(" _Type:result @@")" @@")" as FunctionType
    ::= "variant" "<" {_Type:arguments ; "," @@" "} ">" as VariantType
    ::= _Type:element "*" as RawPointerType
    ::= _Type:element "^" as SharedPointerType
    ::= _Type:element "?" as NullableType
    ::= _Type:element "{" "}" as EnumerableType
    ::= _Type:value "[" [_Type:key] "]" as MapType {writability = Writable}
    ::= "observe" @@" " _Type:element "[" "]" as ObservableListType
    ::= "const" @@" " _Type:value "[" [_Type:key] "]" as MapType {writability = Readonly}
    ::= _Type:parent "::" NAME:name as ChildType
    ::= "::" NAME:name as TopQualifiedType
    ::= "(" !_Type ")"
    ;
```

## Expressions

[Syntax/Expressions.txt](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Expressions.txt) keeps the precedence ladder intact. `@@"(" _Type:type @@")"` applies to a particular occurrence, so `new (Button)()` and `typeof(int)` can use the same `_Type` rule. The two `@escaping` fields use their prepared token spellings, including the dollar sign on `FORMATSTRING`.

`prefer ConstructorExpression ";"` selects the branch with a trailing semicolon. The space belongs to the repeated separator, so the last semicolon touches the closing brace.

```text
_CtorFragment
    ::= _Expression:key [@@" " ":" @@" " _Expression:value] as ConstructorArgument
    ;

_LetVariable
    ::= NAME:name @@" " "=" @@" " _Expression:value as LetVariable
    ;

_VirtualExpression
    ::= FORMATSTRING:value as FormatExpression
    ::= "bind" "(" _Expression:expression ")" as BindExpression
    ::= "$coroutine" ["(" NAME:name ")"] @indent _Block:statement as NewCoroutineExpression
    ::= "new" @@" " @@"(" _Type:type @@")" "(" "using" @@" " _Expression:expression ")"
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
    ::= "let" _LetVariable:variables {"," @@" " _LetVariable:variables}
        @@" " "in" @@" " "(" _Expression:expression ")" as LetExpression
    ::= "range" @@" " _BeginBoundary _Expression:begin "," @@" " _Expression:end _EndBoundary
        as RangeExpression
    ::= "{" [
            _CtorFragment:arguments
            ({_CtorFragment:arguments} | {";" @@" " _CtorFragment:arguments} ";")
        ] "}" as ConstructorExpression
    ::= "new" @@" " @@"(" _Type:type @@")" "(" {_Expression:arguments ; "," @@" "} ")"
        as NewClassExpression
    ::= "new" @@" " @@"(" _Type:type @@")" @indent "{" @indent_push
            {@indent _Declaration:declarations}
        @indent_pop @indent "}" as NewInterfaceExpression
    ::= _ExpPrimitive:parent "." "observe" "(" _Expression:expression
            [@@" " "on" @@" " _Expression:events {"," @@" " _Expression:events}]
        ")" as ObserveExpression {observeType = SimpleObserve}
    ::= _ExpPrimitive:parent "." "observe" "as" NAME:name "(" _Expression:expression
            [@@" " "on" @@" " _Expression:events {"," @@" " _Expression:events}]
        ")" as ObserveExpression {observeType = ExtendedObserve}
    ::= _ExpPrimitive:function "(" [_Expression:arguments {"," @@" " _Expression:arguments}] ")"
        as CallExpression
    ::= _ExpPrimitive:parent "." NAME:name as MemberExpression
    ::= _ExpPrimitive:parent "::" NAME:name as ChildExpression
    ::= _ExpPrimitive:first "[" _Expression:second "]" as BinaryExpression {op = Index}
    ::= _ExpPrimitive:element @@" " _SetTestingOperator @@" " _Expression:collection
        as SetTestingExpression
    ::= _ExpPrimitive:expression @@" " "of" @@" " @@"(" _Type:type @@")" as InferExpression
    ::= _ExpPrimitive:expression @@" " "is" @@" " @@"(" _Type:type @@")"
        as TypeTestingExpression {test = IsType}
    ::= _ExpPrimitive:expression @@" " "is" "not" @@" " @@"(" _Type:type @@")"
        as TypeTestingExpression {test = IsNotType}
    ::= _ExpPrimitive:expression @@" " "is" "null" as TypeTestingExpression {test = IsNull}
    ::= _ExpPrimitive:expression @@" " "is" "not" "null" as TypeTestingExpression {test = IsNotNull}
    ::= _ExpPrimitive:expression @@" " "as" @@" " @@"(" _Type:type @@")"
        as TypeCastingExpression {strategy = Weak}
    ::= _ExpPrimitive:expression @@" " "as" @@" " "*" as ExpectedTypeCastExpression {strategy = Weak}
    ::= "typeof" "(" _Type:type ")" as TypeOfTypeExpression
    ::= "type" "(" _Expression:expression ")" as TypeOfExpressionExpression
    ::= "attach" "(" _Expression:event "," @@" " _Expression:function ")" as AttachEventExpression
    ::= "detach" "(" _Expression:event "," @@" " _Expression:handler ")" as DetachEventExpression
    ::= "::" NAME:name as TopQualifiedExpression
    ::= !_VirtualExpression
    ;

_Exp0
    ::= !_ExpPrimitive
    ::= "+" _Exp0:operand as UnaryExpression {op = Positive}
    ::= "-" _Exp0:operand as UnaryExpression {op = Negative}
    ::= "not" @@" " _Exp0:operand as UnaryExpression {op = Not}
    ::= "variant" "in" @@" " _Exp0:operand as UnaryExpression {op = VariantExtract}
    ::= "cast" @@" " @@"(" _Type:type @@")" @@" " _Exp0:expression
        as TypeCastingExpression {strategy = Strong}
    ::= "cast" @@" " "*" @@" " _Exp0:expression as ExpectedTypeCastExpression {strategy = Strong}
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
    ::= _Exp9:condition @@" " "?" @@" " _Exp10:trueBranch @@" " ":" @@" " _Exp10:falseBranch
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

[Syntax/Statements.txt](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Statements.txt) puts the first break inside the loop and the closing break after the pop. `_ElseStat` chooses the layout after `else`. For a coroutine operator, each argument owns its leading space. Zero arguments give `$Await;` and two give `$Await a, b;`.

```text
_SwitchCase
    ::= "case" @@" " _Expression:expression ":" @indent _Block:statement as SwitchCase
    ;

@public _Block
    ::= "{" @indent_push
            {@indent _Statement:statements}
            [@indent NAME:endLabel ":" ";"]
        @indent_pop @indent "}" as BlockStatement
    ;

_ElseStat
    ::= @indent !_Block
    ::= @@" " !_If
    ;

_If
    ::= "if" @@" " "("
            ["var" NAME:name @@" " ":" @@" " _Type:type @@" " "=" @@" "]
            _Expression:expression ")"
        @indent _Block:trueBranch
        +[@indent "else" _ElseStat:falseBranch] as IfStatement
    ;

_ForOperator
    ::= "in" as partial ForEachStatement {direction = Normal}
    ::= "in" "reversed" as partial ForEachStatement {direction = Reversed}
    ;

_VirtualStatement
    ::= "switch" @@" " "(" _Expression:expression ")"
        @indent "{" @indent_push
            {@indent _SwitchCase:caseBranches}
            [@indent "default" ":" @indent _Block:defaultBranch]
        @indent_pop @indent "}" as SwitchStatement
    ::= "for" @@" " "(" NAME:name _ForOperator @@" " _Expression:collection ")"
        @indent _Block:statement as ForEachStatement
    ;

_CoStatement
    ::= "$pause" (";" | @indent _Block:statement) as CoPauseStatement
    ::= ["var" NAME:varName @@" " "=" @@" "] COROUTINE_OPERATOR:opName
        {@@" " _Expression:arguments ; ","} ";" as CoOperatorStatement
    ;

@public @parser _CoProvider
    ::= ("$" | COROUTINE_OPERATOR:name @@" ") _Block:statement as CoProviderStatement
    ;

_StateSwitchHead
    ::= "$switch" @@" " "(" "raise" ")" as StateSwitchStatement {type = Default}
    ::= "$switch" @@" " "(" "continue" ")" as StateSwitchStatement {type = Pass}
    ::= "$switch" @@" " "(" "continue" "," @@" " "return" ")" as StateSwitchStatement {type = PassAndReturn}
    ::= "$switch" @@" " "(" ")" as StateSwitchStatement {type = Ignore}
    ::= "$switch" @@" " "(" "return" ")" as StateSwitchStatement {type = IgnoreAndReturn}
    ;

_StateSwitchArgument
    ::= NAME:name as StateSwitchArgument
    ;

_StateSwitchCase
    ::= "case" NAME:name "("
            [_StateSwitchArgument:arguments {"," @@" " _StateSwitchArgument:arguments}]
        ")" ":" @indent _Block:statement as StateSwitchCase
    ;

_StateStatement
    ::= !_StateSwitchHead
        @indent "{" @indent_push
            {@indent _StateSwitchCase:caseBranches}
        @indent_pop @indent "}"
    ::= "$goto_state" @@" " NAME:name "(" {_Expression:arguments ; "," @@" "} ")" ";"
        as StateInvokeStatement {type = Goto}
    ::= "$push_state" @@" " NAME:name "(" {_Expression:arguments ; "," @@" "} ")" ";"
        as StateInvokeStatement {type = Push}
    ;

@public @parser _Statement
    ::= !_Block
    ::= "goto" NAME:label ";" as GotoStatement
    ::= _Variable:variable as VariableStatement
    ::= "break" ";" as BreakStatement
    ::= "continue" ";" as ContinueStatement
    ::= "return" [@@" " _Expression:expression] ";" as ReturnStatement
    ::= "delete" @@" " _Expression:expression ";" as DeleteStatement
    ::= "raise" [@@" " _Expression:expression] ";" as RaiseExceptionStatement
    ::= !_If
    ::= "while" @@" " "(" _Expression:condition ")" @indent _Block:statement as WhileStatement
    ::= "try" @indent _Block:protectedStatement
        [@indent "catch" @@" " "(" NAME:name ")" @indent _Block:catchStatement]
        [@indent "finally" @indent _Block:finallyStatement] as TryStatement
    ::= _Expression:expression ";" as ExpressionStatement
    ::= !_VirtualStatement
    ::= !_CoStatement
    ::= !_StateStatement
    ;
```

## Declarations

[Syntax/Decls.txt](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Decls.txt) keeps attributes inline on function arguments and on their own lines for declarations, enum items and struct members. The extra level for base constructor calls ends before the constructor body. `_FunctionArgumentList` is included for comparison even though the current grammar spells out the argument list at each call site.

```text
_StateInput
    ::= "$state_input" @@" " NAME:name "(" {_FunctionArgument:arguments ; "," @@" "} ")" ";" as StateInput
    ;

_StateDecl
    ::= "$state" @@" " ("default" | NAME:name) "(" {_FunctionArgument:arguments ; "," @@" "} ")"
        @indent _Block:statement as StateDeclaration
    ;

_StateMachine
    ::= "$state_machine"
        @indent "{" @indent_push
            {@indent _StateInput:inputs | @indent _StateDecl:states}
        @indent_pop @indent "}" as StateMachineDeclaration
    ;

_Attribute
    ::= "@" NAME:category ":" NAME:name ["(" _Expression:value ")"] as Attribute
    ;

_Namespace
    ::= "namespace" NAME:name
        @indent "{" @indent_push
            {@indent _Declaration:declarations}
        @indent_pop @indent "}" as NamespaceDeclaration
    ;

_FunctionArgument
    ::= {_Attribute:attributes @@" "} NAME:name @@" " ":" @@" " _Type:type as FunctionArgument
    ;

_FunctionArgumentList
    ::= "(" {_FunctionArgument:arguments ; "," @@" "} ")" as partial FunctionDeclaration
    ;

_FunctionStat
    ::= !_Block
    ::= !_CoProvider
    ;

_FunctionBody
    ::= "(" {_FunctionArgument:arguments ; "," @@" "} ")"
        @@" " ":" @@" " @@"(" _Type:returnType @@")"
        (@indent _FunctionStat:statement | ";") as partial FunctionDeclaration
    ;

_FunctionKind
    ::= "static" "func" as partial FunctionDeclaration {functionKind = Static}
    ::= "override" "func" as partial FunctionDeclaration {functionKind = Override}
    ::= "func" as partial FunctionDeclaration {functionKind = Normal}
    ;

@public _Function
    ::= _FunctionKind NAME:name _FunctionBody as FunctionDeclaration {anonymity = Named}
    ::= _FunctionKind @@" " _FunctionBody as FunctionDeclaration {anonymity = Anonymous}
    ;

@public _Variable
    ::= "var" NAME:name [@@" " ":" @@" " _Type:type]
        @@" " "=" @@" " _Expression:expression ";" as VariableDeclaration
    ;

_Event
    ::= "event" NAME:name "(" {_Type:arguments ; "," @@" "} ")" ";" as EventDeclaration
    ;

_Property
    ::= "prop" NAME:name @@" " ":" @@" " _Type:type
        "{" NAME:getter ["," @@" " NAME:setter] [@@" " ":" @@" " NAME:valueChangedEvent] "}"
        as PropertyDeclaration
    ;

_StaticInit
    ::= "static" @indent _Block:statement as StaticInitDeclaration
    ;

_BaseConstructorCall
    ::= _Type:type "(" [_Expression:arguments {"," @@" " _Expression:arguments}] ")"
        as BaseConstructorCall
    ;

_ConstructorType
    ::= "new" as partial ConstructorDeclaration {constructorType = SharedPtr}
    ::= "new" "*" as partial ConstructorDeclaration {constructorType = RawPtr}
    ;

_Constructor
    ::= _ConstructorType @@" " "(" {_FunctionArgument:arguments ; "," @@" "} ")"
        [@indent_push @indent ":" {_BaseConstructorCall:baseConstructorCalls ; @indent ","} @indent_pop]
        @indent _Block:statement as ConstructorDeclaration
    ;

_Destructor
    ::= "delete" @indent _Block:statement as DestructorDeclaration
    ;

_ClassBody
    ::= [@@" " ":" @@" " {_Type:baseTypes ; "," @@" "}]
        @indent "{" @indent_push
            {@indent _Declaration:declarations}
            [@indent _StateMachine:declarations]
        @indent_pop @indent "}" as partial ClassDeclaration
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
    ::= _EnumItemInt:intersections {@@" " "|" @@" " _EnumItemInt:intersections}
        as partial EnumItem {kind = Intersection}
    ;

_EnumItem
    ::= {_Attribute:attributes @indent} NAME:name @@" " "=" @@" " _EnumItemNumber "," as EnumItem
    ;

_EnumItemWithFlags
    ::= {_Attribute:attributes @indent} NAME:name @@" " "=" @@" "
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
    ::= {_Attribute:attributes @indent} NAME:name @@" " ":" @@" " _Type:type ";" as StructMember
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
    ::= "{" "const" "," @@" " "not" "observe" "}"
            as partial AutoPropertyDeclaration
            {configConst = Readonly, configObserve = NotObservable}
    ;

_AutoPropertyKind
    ::= "static" "prop" as partial AutoPropertyDeclaration {functionKind = Static}
    ::= "override" "prop" as partial AutoPropertyDeclaration {functionKind = Override}
    ::= "prop" as partial AutoPropertyDeclaration {functionKind = Normal}
    ;

_AutoProperty
    ::= _AutoPropertyKind NAME:name @@" " ":" @@" " _Type:type
        [@@" " "=" @@" " _Expression:expression] @@" " _APConfig as AutoPropertyDeclaration
    ;

_CastResultInterface
    ::= "$interface" @@" " NAME:name @@" " ":" @@" " _Type:baseType "<" _Type:elementType ">" ";"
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

[Syntax/Module.txt](../../../Test/Source/BuiltIn-Workflow/Syntax/Syntax/Module.txt) keeps imports together and leaves one blank line before each declaration. The last `@indent` terminates the file. At depth zero with an empty base indentation, it writes only the line ending.

```text
_UsingFragment
    ::= NAME:name as ModuleUsingNameFragment
    ::= "*" as ModuleUsingWildCardFragment
    ;

_UsingItem
    ::= _UsingFragment:fragments {_UsingFragment:fragments} as ModuleUsingItem
    ;

_UsingPath
    ::= "using" @@" " _UsingItem:items {"::" _UsingItem:items} ";" as ModuleUsingPath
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
| Strong cast of `x` to `int` | `(cast (int) x)` | `cast (int) x` |
| `new Button()` | `new (Button)()` | `new (Button)()` |
| `range [0, 10)` with `use` | `range [0, 10]` | `range [0, 10]` |
| `range [0, 10)` without `use` | `range [0, 10)` | `range [0, 10)` |

The type parentheses in `cast (int) x` survive a change to `fullParentheses` because the [explicit output tokens](Generation.md#explicit-output-tokens) have no conditions. The outer pair on the cast is a `wrap` preference.

Membership is a limit of the precedence example. The right operand of `in` is a [full expression](../../../.github/KnowledgeBase/manual/workflow/lang/expr_precedences.md#1). In `(a in b) and c`, dropping the inner pair could move `and c` into the collection operand. The listing follows the reference printer for standalone `a in b`. A conservative style can add `wrap SetTestingExpression;` to group every membership test, including standalone ones.

## What still needs the application

The following contracts explain the seven `@custom` declarations. A replacement can call generated child printers at the current depth. The marked grammar remains visible even for nodes with custom behavior, so the ordinary layout and the cost of matching `WfPrint` can be compared.

| Name | When the application takes over |
| --- | --- |
| `Expanded` | Print `expandedExpression` under the parent's requested rule when present. Otherwise use the generated spelling of the original expression. |
| `ExpandedStatement` | Print `expandedStatement` when present. Otherwise use the original switch, loop or coroutine provider. |
| `ExpandedDeclarations` | Print a nonempty `expandedDeclarations` list with a blank line between declarations. Otherwise use the original declaration. For an unexpanded state machine, print `inputs` first and `states` second, preserving order within each list and separating entries with a blank line. |
| `ConstructorLayout` | Omit the optional colon when `baseConstructorCalls` is empty. Use the indented leading colon and commas shown in `_Constructor` otherwise. |
| `ClassLayout` | Omit the optional colon when `baseTypes` is empty. Print the members with a blank line between them, including any final state machine. |
| `DeclarationList` | Insert one extra line ending between successive declarations in a namespace or `new` interface body. Each declaration still starts at the depth set by its enclosing rule. |
| `ModuleLayout` | Use the displayed rule for an empty base indentation. For a nonempty base, prefix the header and content lines, leaving blank lines and the end of the file free of trailing spaces. |

Two grammar details account for much of this work.

- Both `_Constructor` and `_ClassBody` have an optional colon followed by a zero-or-more repetition inside the optional. With an empty list the AST cannot distinguish an omitted colon from a bare colon. The [selection rules](Generation.md#choosing-an-output) require that choice to be explicit. The state machine has a different loss of information. Its two arrays cannot reconstruct the source interleaving.
- At positive depth, `@indent @indent` would put spaces on an otherwise empty line. `DeclarationList` inserts the extra line ending before the item's `@indent`. A single `@indent` per statement is sufficient for ordinary blocks.

The reference is `vl::workflow::WfPrint` in `<Workflow repo>/Source/Parser/WfExpression.cpp`. Its constructor and state parameter loops omit parameter attributes. For exact compatibility, `ConstructorLayout` and the state machine branch of `ExpandedDeclarations` follow those loops. The common `_FunctionArgument` rule shows how to retain the attributes instead. The same source spells unary negation as `!` and omits the dollar signs from `$switch` and `$push_state`. This sample keeps all three grammar spellings.

## Size

Count a clause once if it contains any inline printer hint. Count each pair of explicit parentheses as one pair, and each matched push and pop as one scope. The table counts the syntax listings alone.

| File | Rules | Clauses | Annotated clauses | Spaces | Forced pairs | `@indent` | Scopes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Types | 1 | 23 | 4 | 7 | 2 | 0 | 0 |
| Expressions | 20 | 91 | 27 | 48 | 8 | 4 | 1 |
| Statements | 13 | 37 | 24 | 30 | 0 | 24 | 3 |
| Declarations | 35 | 60 | 27 | 45 | 1 | 33 | 7 |
| Module | 5 | 7 | 2 | 1 | 0 | 4 | 0 |
| **Total** | **74** | **218** | **84** | **131** | **11** | **65** | **11** |

The five syntax files contain **240 individual hints**. This counts both halves of each pair. The 131 spaces account for over half of them. From `_Exp1` through `_Exp11`, only the conditional expression in `_Exp10` needs inline hints.

`Printer.txt` declares one predicate and seven custom functions. Its eight entries reach 73 rules and all 99 concrete AST classes. The unused partial rule `_FunctionArgumentList` accounts for the remaining rule. The counts exclude application code.
