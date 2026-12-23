# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

说来我突然发现，我们已经支持了 @escaping，但实际上并没有在现有的JsonPrintVisitor里面用上。实际上我们应该做一个JsonEscapeVisitor，就放在JsonUnescapeVisitor的下面，而且要有一个comment group。JsonPrint系列函数先调用JsonUnescapeVisitor处理完一遍AST之后，调用JsonPrintVisitor，这样JsonPrintVisitor就只会直接输出nameRaw，也不需要自己做escaping了。

你把JSON/XML/Workflow parser都按这个做法做一遍。其中Workflow parser在Workflow repo，不用管VlppParser2里面的workflow因为这个是测试语法用的除了parsing以外没有添加任何功能。

# UPDATES

## UPDATE

测试很简单，这么改不应该让单元测试里任何生成的文件产生变化，所以如果你跑一边发现什么都没变，那应该就是对的了

## UPDATE

workflow的这个很有道理，WfPrint调用一下escape visitor就好了，然后你再cpp里面做一遍WfPrintInternal，以后WfPrint就作为API，WfPrintInternal作为内部的递归调用，自然就没有这个问题了。你顺便看看其他地方（比如GacUI）调用WfPrint会不会有递归重复escaping的隐患

## UPDATE

WfPrint和WfPrintInternal要分开group

## UPDATE

我发现WfPrint(...TextWriter)的版本也许不需要internal，你顺便检查一下这个函数会不会被递归调用，我的假设是不会，因为它delegate给了ParsingWriter的版本，在那里面才有递归

# TEST [CONFIRMED]

Run the existing JSON, XML and Workflow tests. Compare unit-test outputs, including ignored artifacts, with the original files. Preserve the printed characters, the original raw token spellings after edits, and the Workflow recorder's node identities. Inspect the visitors to verify where encoding happens.

Before the change, `JsonPrintVisitor` and `XmlPrintVisitor` call the escaping functions directly. Workflow emits the format prefix and escapes both string types during output. All 122 recursive calls in `<Workflow repo>/Source/Parser/WfExpression.cpp` pass a `ParsingWriter&`. The six `TextWriter&` overloads only construct a writer and delegate. Adding traversal to all recursive calls would repeatedly prepare their descendants.

The existing Debug x64 JSON and XML tests passed 146 and 29 cases respectively. The pre-change run preserved all 7,272 files in the ParserGen comparison. The raw spelling assertions in the three parsers guard against leaving the prepared spelling on a caller's edited tree.

# PROPOSALS

- No.1 Prepare full token spellings at the public printing boundary [CONFIRMED]

## No.1 Prepare full token spellings at the public printing boundary

Keep unescaping on the parse path. Prepare every escaped token from the current processed value before output. Preserve original spellings across a public call. JSON and XML can prepare a private tree during the copy pass. Workflow needs the original node addresses for its debugger, so save and restore the raw strings around the print.

### CODE CHANGE

- Put a dedicated escape visitor below each unescape visitor. Include quotes, CDATA and comment delimiters, and the Workflow format prefix in the raw values.
- Make JSON and XML output visitors read the prepared fields. Exercise `XmlPrintContent` on an element built without parsing so it has no original spelling to fall back on.
- In Workflow, place recursion in a separate `WfPrintInternal` group accepting `ParsingWriter&`. Use the six public `WfPrint` overloads for that writer to run the escape visitor. Keep the six `TextWriter&` overloads as adapters. Verify downstream call sites.
- Update the built-in printer documentation and the JSON example in the ToString specification to show the copy visitor preparing the quoted tokens.

### CONFIRMED

The JSON and XML escape visitors prepare private copies, preserving the caller's original tokens. Workflow's assembler records locations against the original nodes in `<Workflow repo>/Source/Emitter/WfEmitter_Assembly.cpp`. The Workflow escape visitor saves each changed spelling and restores it on scope exit. Concurrent access to the same Workflow tree during printing requires synchronization.

Compared `<Workflow repo>/Source/Parser/WfExpression.cpp` with its previous version. The six `TextWriter&` adapters are unchanged. All 122 recursive calls preserve their arguments and call `WfPrintInternal`. The six `ParsingWriter&` entry points each run exactly one escape pass before entering the internal group. The emitter and the unsupported type diagnostic in Workflow call the public API directly. The six calls in GacUI print individual modules, RPC wrappers or metadata. None recursively calls the public printer on the same tree.

- VlppParser2 passed all 3,196 cases across 12 Debug x64 test programs. Rebuilt and reran all 29 XML and 146 JSON cases after adding the `XmlPrintContent` assertion.
- Workflow passed the Debug Win32 and x64 library, metadata, runtime and three C++ suites. The x64 compiler run passed both sets of 875 cases. Both native RPC stdio runs passed with the project's shared-memory skip list. Both repositories passed TypeScript checking.
- Compared SHA-256 hashes of generated files, including ignored outputs. The final sets match all 7,272 original VlppParser2 files and all 7,343 original Workflow files. There were no additions or removals.

The first Workflow comparison found one varying file, `<Workflow repo>/Test/TypeScript/JsonValues32/JsonValue_ListOps_OblistEventException.ts`. Four consecutive runs of the same Win32 `CppTest` executable reproduced both versions of the event trace. Three matched the original and one also recorded the event arguments and result before the exception. Each run passed 252 cases. The exception message, generated source, assembly and parser output stayed the same. No output file was edited to obtain the match.
