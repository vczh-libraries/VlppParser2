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

# TEST [CONFIRMED]

Run a definition with adjacent escaping and ordinary tokens through the existing definition parser, symbol compiler and both print modes. Require an exact round trip and rejection of misplaced modifiers, non-token uses, generated-name collisions in either order and across inheritance, and independent assignment to the raw name. The declared name must compile.

Exercise a generated non-DOM receiver with an ordinary token and an escaping token. Check field count, both name lookups, assignment and reassignment, untouched defaults and cloning. Check raw assembly and processed compact JSON separately. Use the JSON and XML examples above to check source spelling, ranges, indices, kinds, decoding, edits to empty strings, XML text merging, and printing parsed and constructed values.

Run the ordered Debug x64 suite with rebuilds, inspect the generated changes and compare repeat generation, then type-check the TypeScript fixtures. Package with CodePack and check the four imports in each consumer. Run the prescribed Workflow and GacUI Debug x64 tests, including RPC JSON and XML diagnostic coverage. Require successful summaries without leak reports.

At `e23902cd`, the new `ParserTest_ParserGen` tests built with zero warnings and errors. The first round trip failed at `errors.Count() == 0` during definition parsing. The definition lexer ends at `ATT_SEALED` and the property rule starts with `var`. The current JSON and XML visitors also overwrite their only token values, losing the original spelling.

# PROPOSALS

- No.1 Keep one grammar property and route its token assignment to the raw member

## No.1 Keep one grammar property and route its token assignment to the raw member

Append the lexer token and give escaping declarations a token-only alternative in the definition grammar. Carry the modifier through the definition AST and property symbol. Check generated names against declared properties after base classes and properties have been resolved so declaration order does not affect diagnostics. Use the existing duplicate-property error.

The member name used for assembly also determines the C++ diagnostic name. Generate the additional storage and copy it independently, leaving the declared property as the only entry in semantic metadata and the only field exposed to ordinary visitors and compact JSON. Normalize in the public wrappers by copying raw tokens before decoding. Recover XML text from neighboring source pointers, using the first raw token for identity and the first and last tokens for the range.

### CODE CHANGE
