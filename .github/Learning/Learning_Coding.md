# !!!LEARNING!!!

# Orders

- Isolate grammar, generator and replay defects [5]
- Keep prefix selection independent of traversal order [3]
- Keep lexer definitions consistent across all consumers [2]
- Choose replay paths by reachability to the active merge [2]
- Generate `.d.ts` schemas from AST JSON visitor output [2]
- Check AST restrictions on the named declaration [2]
- Host JSON/XML node list serializers in `vl::glr` [1]
- Report lexer errors at the original declaration [1]
- Distinguish standalone rules from disabled switch branches [1]
- Find the shared branch without losing AST instructions [1]
- Keep one grammar field for an escaping token [1]

# Refinements

## Generate `.d.ts` schemas from AST JSON visitor output

When adding JSON output for generated ASTs, generate a matching `.d.ts` file from the same AST symbol metadata. Use string-literal unions for enums, `$ast` discriminants for concrete classes, union types for abstract classes, and shared `_Common` interfaces for abstract ancestors with properties so TypeScript consumers match the printed JSON exactly.

In `<VlppParser2 repo>/Source/Ast/AstCppGen_JsonVisitor.cpp`, emit the processed and raw strings for each `@escaping` field in the writer, reader and TypeScript interface. Read them independently. An omitted raw property keeps its default, and a present one must be a string. Respect groups with JSON generation disabled.

## Host JSON/XML node list serializers in `vl::glr`

Reusable AST node-list serializers belong in Parser2 headers rather than downstream consumers. Keep JSON node list serialization in `vl::glr::json::JsonNodeListSerializer`; for XML, use `vl::glr::xml::XmlElementListSerializer`, serialize lists by wrapping elements under an `<Array>` element and printing that element with `XmlPrint`, and deserialize by parsing a root element with `XmlParseElement` then copying all child elements regardless of the root name or attributes.

## Keep lexer definitions consistent across all consumers

Pass the same ordered opener and ending definitions to the grammar compiler's cached lexer, generated lexer and assembler. A fixed opener does not imply a fixed spelling for the entire token. Keep the ending available for discarded tokens too, and filter by the discard flag. Use a capture such as `(<$0>)` to reproduce the opener's tag. The list anchor `(<$*>)` needs an expansion body.

## Report lexer errors at the original declaration

Preserve the source ranges of both halves of an extended token. Map offsets in an expanded opener back to the original line, pointing at the reference for an error inside an inserted fragment. A replacer offset of `-1` points to the first character after the ending declaration's colon.

## Check AST restrictions on the named declaration

Enforce modifier combinations in the definition grammar. Record class flags during declaration so forward references see them. In `AstClassSymbol::SetBaseClass` in `<VlppParser2 repo>/Source/Ast/AstSymbol.cpp`, check the named base and its defining file before substituting the generated common class. Sealing restricts foreign direct inheritance and leaves local subclasses and foreign field uses available.

Check generated member names against the whole inheritance chain after resolving bases and properties. In `<VlppParser2 repo>/Source/ParserGen/CompileAst.cpp`, `ValidateEscapingFields` accounts for declarations in either order and fields on the generated common type of an ambiguous class.

## Keep prefix selection independent of traversal order

Select a common prefix against the outgoing and inherited start sets together. An inherited candidate may overlap another candidate at a descendant. Each prefix merge must read the original paths. Activate the new shortcuts only after all merges have examined those paths. When tracing the solver, show the remaining set for each outgoing and inherited row after every choice, including empty rows. See `<VlppParser2 repo>/Source/Syntax/SyntaxSymbol_NFACompact_PrefixMergeCrossReference.cpp`.

## Distinguish standalone rules from disabled switch branches

Track incoming references separately from discovered switch combinations. A rule with no callers keeps its name and needs declared defaults during both callee discovery and rewriting. A referenced rule reachable only through disabled branches needs neither a specialization nor a leftover symbol. Compare the rewritten names with the symbol table and retain existing tests that inspect partial output after an expected error.

## Find the shared branch without losing AST instructions

In `<VlppParser2 repo>/Source/TraceManager/TmRa_CheckMergeTraces.cpp`, a candidate starting at instruction zero may follow token steps with no instructions. Walk back only through such steps with one predecessor and one successor. Stop at the first AST instruction, fork or merge. Compare each candidate's own prefix and suffix, using its own instruction count for offsets. Test unequal path lengths with identical endpoints and distinct interiors.

## Choose replay paths by reachability to the active merge

A topological index can rule out reachability but cannot prove it. In `<VlppParser2 repo>/Source/TraceManager/TmRa_BuildExecutionOrder.cpp`, trace predecessors from the target merge to identify its incoming paths. Let the enclosing choice take each bypass exactly once. Keep distinct regions that share a fork and exclude the active region while replaying its prefix. Use the path actually taken to locate range ends. Preserve the range checks and test a shared start with two inner choices and an outer escape.

## Isolate grammar, generator and replay defects

Reduce a failure to the smallest grammar and input that reach the same stage. If a grammar rewrite would remove the failing path, verify the replay repair against the original graph first. Fix a generator defect when a workaround would force slower or less readable grammar. Record unresolved compiler crashes with a concrete trigger and cause under `ParserGen Crashes` in `<VlppParser2 repo>/TODO.md`. Retire the entry after fixing it and keep the regression in the layer that failed.

## Keep one grammar field for an escaping token

Use `AstClassPropSymbol::AssemblerFieldName` in `<VlppParser2 repo>/Source/Ast/AstSymbol.h` for the assembler target and C++ diagnostics. Keep the declared name and field ID in syntax and source diagnostics. Copy both tokens in deep copies. Expose the declared field to fluent builders, reflection and token traversal. Decode in the handwritten wrapper so the generated receiver stays independent of each language.
