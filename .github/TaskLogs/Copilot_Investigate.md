# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

- Escaping is currently implemented in a way where we don't know if a token in the AST has been escaped or not. I am proposing a change to address this.
- Support `@escaping var field : token;`.
  - It generates two `vl::glr::ParsingToken` fields in C++ AST classes, `fieldRaw` and `field`. Keeping `field` as a token preserves existing uses of `field.value` and `field.codeRange`.
  - Implement the mapping in the AST builder. For an `@escaping` declaration, `field` in the parser metadata means `fieldRaw` in C++. Every generated parser writes the original token to `fieldRaw` and leaves `field` for post-processing.
- Currently the XML and JSON parsers have manually written visitors to unescape values after parsing.
  - Keep these visitors manually maintained. Copy the position information from `fieldRaw` to `field` and put the unescaped text in `field.value`. Leave `fieldRaw` unchanged.
  - Add `@escaping` to the relevant JSON and XML fields and keep their printers working with `field` so that we won't introduce any breaking change.
  - I decided to exclude callers that use the generated JSON and XML `Parser` classes directly instead of the public parsing wrappers when considering breaking changes.
- The goal is to let users access the processed value through `field` without having to handle escaping when parsing or printing.
- After verifying `VlppParser2`, release it to `Workflow` and `GacUI`, run the unit tests there and make sure everything works. Only Debug|x64 is needed.

## DETAILS

### AST definition and assembly

- Place the optional `@escaping` modifier immediately before `var` in a token declaration, as in `@escaping var field : token;`. Keep ordinary `var field : token;` declarations unchanged. Append the new lexer token after `@sealed` to preserve existing token IDs. Carry the modifier from `GlrClassProp` to `AstClassPropSymbol` and back through the definition printers. Reject a declared property that collides with the generated name, including through inheritance.
- Keep one property and one field ID. A syntax rule still assigns `STRING:field`. The generated assembler builds the AST from these IDs. In `<VlppParser2 repo>/Source/Ast/AstCppGen_Assembler.cpp`, pass `&Class::fieldRaw` to `AssemblerSetTokenField` so the existing assignment checks and token capture apply to the raw member.
- For example, `JsonFields::String_content` still names `String::content` in `JsonFieldName`. Its setter and `JsonCppFieldName` refer to `vl::glr::json::JsonString::contentRaw`. There is no second parser field ID for `contentRaw`.
- Copy both tokens when cloning an AST. For caller compatibility, keep reflection, traversal, fluent setters and the compact AST JSON reader, writer and TypeScript schema working with the processed `field`. A node built from a value or read from compact AST JSON has no original spelling to put in `fieldRaw`.

### JSON and XML

| Mark with `@escaping` | Processing in the handwritten visitor |
| --- | --- |
| `JsonString::content`, `JsonObjectField::name` | Remove the quotes and decode JSON escapes. Leave `JsonNumber::content` as an ordinary token. |
| `XmlAttribute::value` | Remove either kind of quote and decode entities. Leave XML names as ordinary tokens. |
| `XmlText::content` | Reconstruct each consecutive text run before decoding entities. |
| `XmlCData::content`, `XmlComment::content` | Strip the delimiters and preserve literal entity text. |

The public wrappers are `JsonParse`, `XmlParseDocument` and `XmlParseElement`. Copy `fieldRaw` to `field` and replace only `field.value` with the decoded text. Preserve the source range even when decoding shortens the value or produces an empty string. Printers escape the current `field.value` exactly once, including after edits. An empty value must never cause a fallback to the raw spelling.

In `<VlppParser2 repo>/Source/Xml/GlrXml.cpp`, use the original `contentRaw.index` values to locate the first and last tokens of a text run. Keep the existing whitespace recovery from the input between neighboring tokens. Store the full source spelling in the merged node's `contentRaw.value` and preserve the existing first-to-last token range on the node and both tokens.

## VERIFICATION

1. In `ParserTest_ParserGen`, round-trip `@escaping var field : token;` and `var other : token;` in the same class through `TypeSymbolToAst` and `TypeAstToCode`. Check that the printer preserves `@escaping` before `var` only on `field`. Test invalid modifier placement, use on a non-token field and a `fieldRaw` collision in both declaration orders. Verify that a grammar can assign `field` and cannot independently assign `fieldRaw`.
2. Exercise the generated assembler outside JSON and XML. Check the single field ID, both name lookups, the exact raw token and the untouched processed token. Verify reassignment fails and an ordinary token still populates its declared member. Check both tokens survive a deep copy.
3. Parse `{"\u006b":"A\nB","":""}` with `JsonParse`. Check the quoted raw name and value, decoded key `k` and an actual newline between `A` and `B`. Compare the start and end positions, code index, token index and kind of each pair, including the empty strings. Expect `JsonToString` to emit `{"k":"A\nB","":""}`. Edit the first value to empty and expect `{"k":"","":""}` with the original raw token intact. Retain the embedded NUL and control-character tests.
4. Use both XML wrappers on `<p a='&amp;'> A &amp; B <b/><![CDATA[&amp;]]><!--&amp;--></p>`. Check the quoted attribute spelling and decoded `&`. The text before `<b/>` has raw value `" A &amp; B "` and processed value `" A & B "`. CDATA and comment bodies both keep literal `&amp;`. Check raw delimiters and positions. Expect `XmlGetValue` to return `" A & B &amp;"` before and after printing and reparsing. Also print nodes built without parsing.
5. The `TestParser.cpp` cases in `BuiltInTest_Json` and `BuiltInTest_Xml` currently call the generated parsers directly. Check raw assembly separately and use the public wrappers for processed AST JSON round trips. Assert known values before comparing serialized output so two empty values cannot pass unnoticed.
6. Run the ordered Debug|x64 projects and rebuilds in `<VlppParser2 repo>/Project.md`, then `<VlppParser2 repo>/Test/TypeScript/prepare.ps1` and `npm run build` in `<VlppParser2 repo>/Test/TypeScript`. Inspect generated files and logs, then repeat generation to check stability.
7. Regenerate the VlppParser2 release with CodePack and copy the runtime and compiler file pairs into `<Workflow repo>/Import` and `<GacUI repo>/Import`. Run the Debug|x64 unit tests in `<Workflow repo>/Project.md` and `<GacUI repo>/Project.md` against those imports. Check Workflow RPC JSON serialization and GacUI XML resource diagnostics for unchanged values and source positions.

## REVIEW COMMENTS

# UPDATES

## UPDATE

one thing forgot to mention, @escaping in Workflow parser in VlppParser2 and Worjflow, InstanceQuery parser in GacUI are also needed, and the generated to json serializer and deserializer (if already have) need to add both fields

# TEST [CONFIRMED]

Run a definition with adjacent escaping and ordinary tokens through the existing definition parser, symbol compiler and both print modes. Require an exact round trip and rejection of misplaced modifiers, non-token uses, generated-name collisions in either order and across inheritance, and independent assignment to the raw name. The declared name must compile.

Exercise a generated non-DOM receiver with an ordinary token and an escaping token. Check field count, both name lookups, assignment and reassignment, untouched defaults and cloning. Check raw assembly and processed compact JSON separately. Use the JSON and XML examples above to check source spelling, ranges, indices, kinds, decoding, edits to empty strings, XML text merging, and printing parsed and constructed values.

Run the ordered Debug x64 suite with rebuilds, inspect the generated changes and compare repeat generation, then type-check the TypeScript fixtures. Package with CodePack and check the four imports in each consumer. Run the prescribed Workflow and GacUI Debug x64 tests, including RPC JSON and XML diagnostic coverage. Require successful summaries without leak reports.

Require both token strings in generated AST JSON and the matching TypeScript declarations. Check distinct values, an absent raw key in older input and rejection of a non-string raw key. Check ordinary and format strings in both Workflow grammars, including raw spelling, processed value and source location. Test nested GacUI instance queries and all three name fields through the registered parser and printer.

At `e23902cd`, the new `ParserTest_ParserGen` tests built with zero warnings and errors. The first round trip failed at `errors.Count() == 0` during definition parsing. The definition lexer ends at `ATT_SEALED` and the property rule starts with `var`. The current JSON and XML visitors also overwrite their only token values, losing the original spelling.

# PROPOSALS

- No.1 Keep one grammar property and route its token assignment to the raw member [CONFIRMED]

## No.1 Keep one grammar property and route its token assignment to the raw member [CONFIRMED]

Append the lexer token and give escaping declarations a token-only alternative in the definition grammar. Carry the modifier through the definition AST and property symbol. Check generated names against declared properties after base classes and properties have been resolved so declaration order does not affect diagnostics. Use the existing duplicate-property error.

The member name used for assembly also determines the C++ diagnostic name. Generate the additional storage and copy it independently, leaving the declared property as the only entry in semantic metadata and the only field exposed to ordinary traversal visitors. The update above supersedes the original compact JSON requirement. Expose both names in AST JSON and TypeScript. Normalize in the public wrappers by copying raw tokens before decoding. Recover XML text from neighboring source pointers, using the first raw token for identity and the first and last tokens for the range.

### CODE CHANGE

Update the manual AST and lexer factories, type syntax, semantic compilation, definition printers and the class, assembler and copy emitters. Regenerate in bootstrap order. Use a small token pair in the grammar-defined Calculator test to exercise the generated receiver. Mark the two JSON and four XML properties, update the handwritten visitors and test the separate direct-parser and wrapper contracts. Update the grammar and code-generation references, then package and verify downstream.

The initial positive syntax test called `TestRewrite`, which requires a switch rewrite. A successful switch-free grammar returns no rewritten file in `<VlppParser2 repo>/Source/ParserGen/CompileSyntax.cpp`. Check compilation diagnostics and the exact field count directly, keeping the negative assignment test separate.

The Calculator compiler compares the manual and grammar-generated outputs byte for byte. Add the same `ValuePair` to the manual AST factory, preserving all existing expression behavior and the comparison itself.

In the file-based round trips, check a known JSON type tag and XML attribute and text before serializing. Include a double-quoted empty XML attribute to check the retained range when decoding removes all characters.

Generate the raw field alongside its declared field in each existing AST JSON writer, reader and TypeScript declaration. Keep the existing default for a missing token. Exercise both forms in the Calculator receiver and round-trip the built-in grammars.

Mark the string and format expression values in both Workflow grammars. Copy the raw token before decoding in the Workflow visitor and process the mirrored test grammar with the same escape rules. Regenerate the downstream parsers using the updated generator and carry the Workflow release into GacUI. InstanceQuery accepts plain identifiers for attribute, type and reference names. Preserve these spellings and positions by copying the three raw tokens in the registered parser, recursing through cascade and set queries. Leave its disabled JSON utilities disabled.

The first build of the extended Workflow mirror test found an unterminated `TEST_CASE` invocation. Close the macro before declaring the shared output helper and rebuild.

A comparison of all tracked Workflow outputs found eight string expressions without `valueRaw` in `Output[Runtime_Attributes].json`. The TypeScript preparation script reads this historical output, although Workflow removed the matching index and inputs in `58f9f8995`. Run `BuiltInTest_Workflow` against the two samples and their index from the parent commit in an isolated temporary solution. Copy just the regenerated output and verify the regular suite with the current index. Keep the check on every tracked JSON fixture.

Use the Debug x64 generator built against the refreshed package for the two downstream parser configurations. Run it twice with isolated solution settings and compare every generated file. Refresh the packaged compiler pair in each repository with CodePack, following the existing parser dependency updates. Verify the imported pairs by hash. In GacUI extend the local test filter for the run so it includes both query and resource tests, then restore its original bytes.

### CONFIRMED

The definition parser failed the new round trip at the original revision. With the token-only alternative the tests now cover both print paths, rejection of misplaced modifiers and non-token fields, collision checks including inheritance, and assignment through exactly one grammar field. The generated Calculator receiver stores the original token, rejects a repeated assignment and leaves the ordinary token untouched. A clone keeps both values. Compact AST JSON restores two distinct strings, accepts an absent raw key and rejects a numeric raw value.

The JSON and XML wrappers preserve token identity and source locations while decoding. Tests cover empty edits, both attribute delimiters, whitespace around merged text, literal CDATA and comments, embedded NUL and control characters, and printing newly constructed nodes. Independent comparisons matched 112 JSON inputs with 2,242 keys and 1,299 strings and 14 XML documents with 1,257 attributes and 465 text, comment and CDATA nodes.

All 12 VlppParser2 Debug x64 projects passed 3,187 cases. A repeated ordered run produced identical hashes for 6,266 tracked generated files, outputs and logs. After refreshing the historical fixture, the TypeScript build passed before and after the repeat. Across 859 Workflow outputs, 593 ordinary and 291 format strings decoded from the retained spelling to the recorded value. Both downstream parser configurations regenerated identically across all 27 files. All four GLR release files matched the imports in each consumer, and all six Workflow release files matched the GacUI imports.

Workflow passed 21 library cases, two metadata cases, 875 compiler cases in each target pass, 286 runtime cases and 252 cases in each of the three C++ suites. The RPC standard I/O driver and TypeScript build passed with the three prescribed shared-memory cases excluded from standard I/O. All 130 RPC value fixtures and 129 of 130 request fixtures matched the earlier hashes. In `ListOps_OblistEventException` the event can be delivered before the throwing handler. Removing only that exchange in memory and renumbering later requests matched the earlier request hash. The exception remained `0,0,1`. No RPC implementation or expectation changed.

The 574 changed Workflow diagnostic files keep their previous processed values and locations. All 4,974 nonempty raw spellings have the same range as their processed tokens and decode to their values. The remaining 5,912 raw entries have the default empty spelling and unset range, as on string nodes synthesized by the analyzer.

GacUI passed 2,035 cases in 100 files with no skips. Both the low-level query receiver and the registered parser were tested, including all three names, cascade and set nodes, a wildcard and an edited reference. All 23 fresh XML diagnostic outputs matched their baselines and the original test filter was restored byte for byte. The file-dialog navigation test changed seven artifacts due to timing and allocation order. All six rendered trees, resolved element descriptions and images matched, so those incidental changes were discarded.

The final Debug x64 builds and test logs showed no errors or leak reports. Repeating CodePack reproduced all 12 checked release files. The only whitespace warnings are nine renumbered `BEGIN` lines in three generated parser automaton logs, which retain the generator's existing trailing space.
