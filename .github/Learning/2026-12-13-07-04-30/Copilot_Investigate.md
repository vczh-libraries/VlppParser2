# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

# Fixing Recognized Unsupported Syntax

The [Vlpp.Windows.i experiment](.github/Jobs/job.experiment-cpp.prompt.md#current-progress-vlppwindowsi) found five independent failures. Keep the original 351,880 lines as the acceptance test. Fix tokenization first because it can hide earlier declaration errors.

All patch paths are relative to `<VlppParser2 repo>/`. Apply the `diff` blocks in order. To check the combined patch without editing the checkout, concatenate their contents with LF line endings and use `git apply --cached --check --unidiff-zero -`. Keep the literal form feeds in the first patch.

## Form Feed as Whitespace

[Tokenizer case 1](doc/cpp/Cases_Tokenizer.md#form-feed-as-whitespace) places U+000C alone between two declarations. The Windows file has eleven such rows, starting at 57769.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -198 +198 @@
-discard SPACE			:/s+
+discard SPACE			:[ /t/r/n]+
```

[VlppRegex](Import/VlppRegex.cpp) expands `/s` to space, tab, CR and LF. It has no `/f` escape. The byte just before `]` in the new `SPACE` rule is **0C**. The lexer discards the entire run as one token. Only the two line breaks advance the row. Keep this change local to the C++ lexer.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/FormFeed.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/FormFeed.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/FormFeed.txt
@@ -0,0 +1,3 @@
+int a;
+
+int b;
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
@@ -344,0 +345,10 @@
+	TEST_CASE(L"Form feed is part of a whitespace run")
+	{
+		WString input = L"int a;\n\f\nint b;\n";
+		List<RegexToken> tokens;
+		cppLexer->Parse(input).ReadToEnd(tokens);
+		TEST_ASSERT(CheckTokens(tokens) == 10);
+		TEST_ASSERT(tokens[4].token == (vint)CppTokens::SPACE && tokens[4].length == 3);
+		TEST_ASSERT(tokens[5].rowStart == 2 && tokens[5].columnStart == 0);
+	});
+
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -468,0 +469,8 @@
+	TEST_DECL_PARSER(L"Decls", L"FormFeed.txt")
+	{
+		auto file = ParseCppFile(parser, lines);
+		TEST_ASSERT(file && file->decls.Count() == 2);
+		TEST_ASSERT(file->decls[1]->codeRange.start.row == 2);
+		AssertSource(lines, file->decls[1], L"int b;");
+	});
+
```

The file test checks that the second declaration starts on physical line 3. In the lexer test use LF explicitly to reproduce the exact bytes in the case document, including the final newline.

## Translation-Phase Line Splicing Requires a Scanner

The two continuations in `HRESULT_FROM_SETUPAPI` start at rows 135464 and 135465. Put the complete conditional on 135464 and leave 135465 and 135466 empty. Row 135467 must keep its original position. The [six tokenizer cases](doc/cpp/Cases_Tokenizer.md#translation-phase-line-splicing-requires-a-scanner) also exercise token boundaries, comments, raw strings, doubled backslashes and trailing spaces.

### Join the physical lines

Call the same preparatory step in the experiment and the new file test. The experiment already reads physical lines with `ReadAllLinesByBom`. Keep the existing token-aware directive handling after the join.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/CppFile.h b/Test/Source/BuiltIn-Cpp/CppFile.h
--- a/Test/Source/BuiltIn-Cpp/CppFile.h
+++ b/Test/Source/BuiltIn-Cpp/CppFile.h
@@ -31,0 +32,60 @@
+	inline vl::WString PreprocessCppFile(Parser& parser, vl::collections::List<vl::WString>& lines)
+	{
+		auto spliceAt = [](const vl::WString& line) -> vl::vint
+		{
+			auto end = line.Length();
+			while (end > 0)
+			{
+				auto c = line[end - 1];
+				if (c != L' ' && c != L'\t' && c != L'\v' && c != L'\f') break;
+				end--;
+			}
+			return end > 0 && line[end - 1] == L'\\' ? end - 1 : -1;
+		};
+
+		// A continuation always needs a following physical row.
+		auto last = lines.Count() - 2;
+		while (last >= 0 && spliceAt(lines[last]) == -1) last--;
+		if (last < 0) return CommentDirectives(parser, lines);
+
+		vl::regex::RegexProc proc;
+		proc.colorizeProc = [](void*, vl::vint, vl::vint, vl::vint) {};
+		auto scanner = parser.Lexer().Colorize(proc);
+		vl::vint first = 0;
+		for (vl::vint row = 0; row <= last + 1; row++)
+		{
+			auto&& line = lines[row];
+			auto cut = row <= last ? spliceAt(line) : -1;
+			if (cut != -1)
+			{
+				scanner.Colorize(line.Buffer(), cut);
+				// Look one character ahead to settle an opener ending just before the slash.
+				auto probe = scanner;
+				probe.Pass(L'\\');
+				auto search = probe.GetInternalState().delimiterSearch;
+				if (!search || search.Value().tokenId != (vl::vint)CppTokens::RAWSTRING)
+				{
+					line = line.Left(cut);
+					continue;
+				}
+				scanner.Colorize(line.Buffer() + cut, line.Length() - cut);
+			}
+			else
+			{
+				scanner.Colorize(line.Buffer(), line.Length());
+			}
+			scanner.Pass(L'\n');
+
+			if (first < row)
+			{
+				lines[first] = vl::stream::GenerateToStream([&](vl::stream::StreamWriter& writer)
+				{
+					for (auto i = first; i <= row; i++) writer.WriteString(lines[i]);
+				});
+				for (auto i = first + 1; i <= row; i++) lines[i] = vl::WString();
+			}
+			first = row + 1;
+		}
+		return CommentDirectives(parser, lines);
+	}
+
diff --git a/Test/UnitTest/Experiment_Cpp/Main.cpp b/Test/UnitTest/Experiment_Cpp/Main.cpp
--- a/Test/UnitTest/Experiment_Cpp/Main.cpp
+++ b/Test/UnitTest/Experiment_Cpp/Main.cpp
@@ -25 +25 @@
-	auto input = cpp_parser::CommentDirectives(parser, lines);
+	auto input = cpp_parser::PreprocessCppFile(parser, lines);
```

A run of **N** continuations ends at the first complete row. Strip only the last backslash and any horizontal whitespace after it from each continued row. Write all **N + 1** pieces once, in order, with no inserted separator. Store the result at `first` and clear the next **N** slots. The first row keeps its number, and later rows keep theirs. Positions inside the join refer to the new first row.

The backward check skips the extra scanner pass when there are no continuations and excludes a last row without a successor. The [incremental lexer](.github/KnowledgeBase/KB_VlppRegex_IncrementalLexing.md) carries state across pieces. Only the copy sees the candidate backslash during the probe. An active `RAWSTRING` delimiter search keeps the backslash and newline as literal content. Otherwise the scanner sees the next piece immediately, so a continued `//` comment covers it. A continued directive becomes one line before `CommentDirectives` looks for a leading hash. Keep macro expansion in MSVC.

### Recognize the spelling left by case 4

Only the second backslash participates in the join. Preserve the remaining `\u0061` spelling as one identifier. The existing ASCII-only rule would reject the result.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Lexer.txt
@@ -197 +197,2 @@
-ID						:[a-zA-Z_][a-zA-Z0-9_]*
+$CPP_UCN4				:/\u[0-9a-fA-F]{4}
+ID						:([a-zA-Z_]|{$CPP_UCN4})([a-zA-Z0-9_]|{$CPP_UCN4})*
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestLexer.cpp
@@ -245,5 +245,14 @@
-				TEST_ASSERT((L'a' <= reading[0] && reading[0] <= L'z') || (L'A' <= reading[0] && reading[0] <= L'Z') || reading[0] == L'_');
-				for (vint i = 1; i < token.length; i++)
-				{
-					TEST_ASSERT((L'0' <= reading[i] && reading[i] <= L'9') || (L'a' <= reading[i] && reading[i] <= L'z') || (L'A' <= reading[i] && reading[i] <= L'Z') || reading[i] == L'_');
-				}
+				for (vint i = 0; i < token.length; i++)
+				{
+					if (reading[i] == L'\\')
+					{
+						TEST_ASSERT(i + 5 < token.length && reading[i + 1] == L'u');
+						for (vint j = 2; j <= 5; j++) TEST_ASSERT(wcschr(L"0123456789ABCDEFabcdef", reading[i + j]));
+						i += 5;
+					}
+					else
+					{
+						auto c = reading[i];
+						TEST_ASSERT((i > 0 && L'0' <= c && c <= L'9') || (L'a' <= c && c <= L'z') || (L'A' <= c && c <= L'Z') || c == L'_');
+					}
+				}
@@ -375,0 +385,2 @@
+		check(CppTokens::ID, L"\\u0061");
+		check(CppTokens::ID, L"prefix\\u0061_2");
```

The fragment matches a literal backslash, a lowercase `u` and four hexadecimal digits at either identifier position. Leave code point validation, normalization and the other [Unicode identifier cases](doc/cpp/Cases_Tokenizer.md#unicode-identifiers-and-universal-character-names) open. A standalone backslash must still produce a lexical error.

### Verify the physical rows and parsed declarations

Keep this input directly under `Input`. The automatic declaration sweep sends unprocessed text to the parser. Read this fixture as a line list so the test follows the experiment path.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/LineSplicing.txt b/Test/Source/BuiltIn-Cpp/Input/LineSplicing.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/LineSplicing.txt
@@ -0,0 +1,17 @@
+int fo\
+o = 1;
+const char* text = "ab\
+cd";
+int first; // the comment continues \
+int stillCommented;
+int second;
+const char* raw = R"(a\
+b)";
+int \\
+u0061 = 0;
+int result = test \
+    ? left \
+    : right;
+#define IGNORED \
+    int alsoHidden;
+int tail;
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -476,0 +477,48 @@
+	TEST_CASE(L"Preprocess continued lines before directives and tokenization")
+	{
+		auto& parser = GetCppParser();
+		List<WString> lines;
+		auto path = FilePath(GetTestParserInputPath(L"BuiltIn-Cpp")) / L"Input" / L"LineSplicing.txt";
+		TEST_ASSERT(File(path).ReadAllLinesByBom(lines));
+		auto count = lines.Count();
+		auto input = PreprocessCppFile(parser, lines);
+		TEST_ASSERT(lines.Count() == count);
+		TEST_ASSERT(lines[0] == L"int foo = 1;");
+		TEST_ASSERT(lines[2] == L"const char* text = \"abcd\";");
+		TEST_ASSERT(lines[4] == L"int first; // the comment continues int stillCommented;");
+		TEST_ASSERT(lines[7] == L"const char* raw = R\"(a\\" && lines[8] == L"b)\";");
+		TEST_ASSERT(lines[9] == L"int \\u0061 = 0;");
+		TEST_ASSERT(lines[11] == L"int result = test     ? left     : right;");
+		TEST_ASSERT(lines[14] == L"//#define IGNORED     int alsoHidden;");
+		for (vint i : { 1, 3, 5, 10, 12, 13, 15 }) TEST_ASSERT(lines[i].Length() == 0);
+
+		auto file = ParseCppFile(parser, input);
+		TEST_ASSERT(file && file->decls.Count() == 8);
+		AssertSource(input, file->decls[3], L"int second;");
+		TEST_ASSERT(file->decls[3]->codeRange.start.row == 6);
+		AssertSource(input, file->decls[4], L"const char* raw = R\"(a\\\r\nb)\";");
+		AssertSource(input, file->decls[5], L"int \\u0061 = 0;");
+		TEST_ASSERT(file->decls[6]->codeRange.start.row == 11 && file->decls[6]->codeRange.end.row == 11);
+		AssertSource(input, file->decls[7], L"int tail;");
+		TEST_ASSERT(file->decls[7]->codeRange.start.row == 16);
+	});
+
+	TEST_CASE(L"Only remove a final backslash with a successor")
+	{
+		auto& parser = GetCppParser();
+		stream::StringReader reader(u8tow(u8"int white\\   \nspace = 0;\n"));
+		List<WString> lines;
+		while (!reader.IsEnd()) lines.Add(reader.ReadLine());
+		auto file = ParseCppFile(parser, PreprocessCppFile(parser, lines));
+		TEST_ASSERT(file && file->decls.Count() == 1);
+		TEST_ASSERT(lines[0] == L"int whitespace = 0;" && lines[1].Length() == 0);
+
+		lines.Clear();
+		for (auto line : { L"a\\\t", L"b\\  ", L"c", L"d\\", L"", L"e\\ x ", L"f\\  " }) lines.Add(line);
+		PreprocessCppFile(parser, lines);
+		TEST_ASSERT(lines.Count() == 7 && lines[0] == L"abc");
+		TEST_ASSERT(lines[1].Length() == 0 && lines[2].Length() == 0);
+		TEST_ASSERT(lines[3] == L"d" && lines[4].Length() == 0);
+		TEST_ASSERT(lines[5] == L"e\\ x " && lines[6] == L"f\\  ");
+	});
+
```

The escaped UTF-8 literal preserves the exact three spaces and LF bytes of case 6 even when an editor trims trailing whitespace. Keep case 5's existing end-of-input behavior. No extra list entry is needed for a missing final newline.

## MSVC Pragmas in Class Heads

The [SDK example](doc/cpp/Cases_MSVC.md#msvc-pragmas-in-class-heads) occurs on lines 51509, 54016 and 54100. Preserve the three warning pragmas around `__declspec(no_init_all)` and the initial alignment specifier.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
@@ -39,2 +39,7 @@
-_ClassHead
-  ::= _ClassDeclPrefix {_AttributeSpecifier:headAttributes | _MSVC_Declspec:headKeywords} as partial ClassDeclaration
+_ClassHeadKeyword
+  ::= !_MSVC_Declspec
+  ::= "__pragma":keyword _ParenthesizedTokens:payload as DeclaratorKeyword
+  ;
+
+_ClassHead
+  ::= _ClassDeclPrefix {_AttributeSpecifier:headAttributes | _ClassHeadKeyword:headKeywords} as partial ClassDeclaration
```

The shared class head covers definitions and forward declarations. Each keyword already has a spelling and a balanced payload in [DeclaratorKeyword](Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt). The new alternative starts with a distinct token and stores both kinds in source order. Keep ordinary declaration and statement pragmas in their existing rules.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcClassHeads.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcClassHeads.txt
--- a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcClassHeads.txt
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcClassHeads.txt
@@ -4,0 +5,5 @@
+typedef struct __declspec(align(16))
+    __pragma(warning(push)) __pragma(warning(disable:4845))
+    __declspec(no_init_all) __pragma(warning(pop))
+    Context { int value; } Context;
+union __pragma(warning(push)) [[nodiscard]] __pragma(warning(pop)) Forward;
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -259 +259 @@
-		TEST_ASSERT(file->decls.Count() == 4);
+		TEST_ASSERT(file->decls.Count() == 6);
@@ -284,0 +285,14 @@
+
+		auto alias = RequireCppNode<CppTypedefDeclaration>(file->decls[4]);
+		auto context = RequireCppNode<CppClassDeclaration>(alias->decl);
+		TEST_ASSERT(context->name.value == L"Context" && context->body->firstVarPart);
+		TEST_ASSERT(context->keywords.Count() == 0 && context->headKeywords.Count() == 5);
+		AssertSource(lines, context->headKeywords[0], L"__declspec(align(16))");
+		AssertSource(lines, context->headKeywords[1], L"__pragma(warning(push))");
+		AssertSource(lines, context->headKeywords[2], L"__pragma(warning(disable:4845))");
+		AssertSource(lines, context->headKeywords[3], L"__declspec(no_init_all)");
+		AssertSource(lines, context->headKeywords[4], L"__pragma(warning(pop))");
+		auto head = RequireCppNode<CppClassDeclaration>(file->decls[5]);
+		TEST_ASSERT(!head->body && head->headKeywords.Count() == 2 && head->headAttributes.Count() == 1);
+		TEST_ASSERT(head->headKeywords[0]->codeRange.end.index < head->headAttributes[0]->codeRange.start.index);
+		TEST_ASSERT(head->headAttributes[0]->codeRange.end.index < head->headKeywords[1]->codeRange.start.index);
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -460,0 +461,10 @@
+	TEST_CASE(L"Keep warning pragmas in the class head")
+	{
+		traceFile(L"HeadSpecifiers", L"typedef struct __declspec(align(16)) __declspec(no_init_all) C {} C;");
+		auto file = traceFile(L"HeadPragmas", L"typedef struct __declspec(align(16)) __pragma(warning(push)) "
+			L"__pragma(warning(disable:4845)) __declspec(no_init_all) __pragma(warning(pop)) C {} C;");
+		TEST_ASSERT(file->decls.Count() == 1);
+		auto alias = RequireCppNode<CppTypedefDeclaration>(file->decls[0]);
+		TEST_ASSERT(RequireCppNode<CppClassDeclaration>(alias->decl)->headKeywords.Count() == 5);
+	});
+
```

Compare both traces with `ClassHeadPlain` and `ClassHeadImport`. Each added group should contribute its own balanced tokens and one head entry without creating a sibling declaration or a second interpretation.

## Unnamed Bit-Fields

Lines 69887 and 69889 contain `int :7;` and `int :16;`. The [C++17 case](doc/cpp/Cases_17.md#unnamed-bit-fields) also requires `unsigned : 0;` and `unsigned : 3;`. Limit the new alternative to member declarations.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/API.txt
@@ -1 +1 @@
-switch allow_GT, allow_global, allow_brace;
+switch allow_GT, allow_global, allow_brace, !allow_unnamed_bitfield;
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationClasses.txt
@@ -13 +13 @@
-  ::= _DeclRejectSemicolon:decls {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Default}
+  ::= _ClassMemberDecl:decls {_ClassMemberDecl:decls} as ClassMemberPart {accessor = Default}
@@ -17,3 +17,3 @@
-  ::= "private"   ":" {_DeclSemicolon} {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Private}
-  ::= "protected" ":" {_DeclSemicolon} {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Protected}
-  ::= "public"    ":" {_DeclSemicolon} {_DeclRejectSemicolon:decls} as ClassMemberPart {accessor = Public}
+  ::= "private"   ":" {_DeclSemicolon} {_ClassMemberDecl:decls} as ClassMemberPart {accessor = Private}
+  ::= "protected" ":" {_DeclSemicolon} {_ClassMemberDecl:decls} as ClassMemberPart {accessor = Protected}
+  ::= "public"    ":" {_DeclSemicolon} {_ClassMemberDecl:decls} as ClassMemberPart {accessor = Public}
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/Declarations.txt
@@ -36 +36,5 @@
-  ::= {_DeclarationAttribute:attributes} !_CompleteDecl
+  ::= {_DeclarationAttribute:attributes} !(!allow_unnamed_bitfield; !_CompleteDecl)
+  ;
+
+@public _ClassMemberDecl
+  ::= {_DeclarationAttribute:attributes} !(allow_unnamed_bitfield; !_CompleteDecl)
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclaratorConfigurations.txt
@@ -43 +43 @@
-  ::= _DeclaratorId:id [_GenericArguments:arguments] {_AttributeSpecifier:nameAttributes} [":" _Expr:bitfield] as partial Declarator
+  ::= _DeclaratorId:id [_GenericArguments:arguments] {_AttributeSpecifier:nameAttributes} [":" _Expr_NoComma:bitfield] as partial Declarator
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationVariable.txt
@@ -51,0 +52,4 @@
+_UnnamedBitField
+  ::= ":" _Expr_NoComma:bitfield as Declarator
+  ;
+
@@ -53,0 +58 @@
+  ::= ?(allow_unnamed_bitfield: _UnnamedBitField:declarator) as DeclaratorVariablePart
@@ -128 +133,5 @@
-  ::= !_DeclaratorVariablePartOptionalInitSecond ["," _MultiVarsDeclVariablePartSecond:nextVarPart]
+  ::= !(!allow_unnamed_bitfield; !_MultiVarsDeclVariablePartSecond_Raw)
+  ;
+
+_MultiVarsDeclVariablePartSecond_Raw
+  ::= !_DeclaratorVariablePartOptionalInitSecond ["," _MultiVarsDeclVariablePartSecond_Raw:nextVarPart]
@@ -166,2 +175,2 @@
-  ::= _DeclaratorRequiredName:declarator [_VarInit:init] ["," _MultiVarsDeclVariablePartSecond:nextVarPart]
-      ";" {_DeclSemicolon} as DeclaratorVariablePart
+  ::= (_DeclaratorRequiredName:declarator [_VarInit:init] | ?(allow_unnamed_bitfield: _UnnamedBitField:declarator))
+      ["," _MultiVarsDeclVariablePartSecond_Raw:nextVarPart] ";" {_DeclSemicolon} as DeclaratorVariablePart
```

[Declarator](Test/Source/BuiltIn-Cpp/Syntax/Ast/Types.txt) already stores the identifier and width separately. A colon with a mandatory width builds the same node with an absent `id`. Keep `_DeclaratorRequiredName` intact. The switch selects the class-only path at generation time. Both the first field and the comma chain inherit that choice. Other callers of `_MultiVarsDeclVariablePartSecond` keep their required names.

Use `_Expr_NoComma` for both widths so `unsigned x : 1, : 2, y : 3;` has one list structure. Parentheses still allow nested comma expressions. Keep initializers on the named path and the terminator on the existing declaration rule.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/BitFields.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/BitFields.txt
new file mode 100644
--- /dev/null
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Members_Decls/BitFields.txt
@@ -0,0 +1,10 @@
+struct Bits
+{
+    unsigned : 0;
+    unsigned : 3;
+    int :7;
+    int :16;
+public:
+    unsigned x : 1, : 2, y : 3;
+    unsigned : 4, z : 5;
+};
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -439,0 +440,34 @@
+	TEST_DECL_PARSER(L"Members_Decls", L"BitFields.txt")
+	{
+		auto file = parser.Parse_File(lines);
+		auto body = RequireCppNode<CppClassDeclaration>(file->decls[0])->body;
+		TEST_ASSERT(body->memberParts.Count() == 2);
+		auto fields = [&](vint section, vint i)
+		{
+			return FirstPart(RequireCppNode<CppVariablesDeclaration>(body->memberParts[section]->decls[i]));
+		};
+		auto check = [&](Ptr<CppDeclaratorVariablePartCommon> part, const wchar_t* width, bool named)
+		{
+			auto decl = RequireCppNode<CppDeclaratorCommon>(part->declarator);
+			TEST_ASSERT((decl->id != nullptr) == named);
+			AssertSource(lines, decl->bitfield, width);
+			return part->nextVarPart;
+		};
+		TEST_ASSERT(body->memberParts[0]->decls.Count() == 4);
+		check(fields(0, 0), L"0", false);
+		check(fields(0, 1), L"3", false);
+		check(fields(0, 2), L"7", false);
+		check(fields(0, 3), L"16", false);
+		TEST_ASSERT(body->memberParts[1]->decls.Count() == 2);
+		auto middle = check(fields(1, 0), L"1", true);
+		auto last = check(RequireCppNode<CppDeclaratorVariablePartCommon>(middle), L"2", false);
+		TEST_ASSERT(!check(RequireCppNode<CppDeclaratorVariablePartCommon>(last), L"3", true));
+		auto tail = check(fields(1, 1), L"4", false);
+		TEST_ASSERT(!check(RequireCppNode<CppDeclaratorVariablePartCommon>(tail), L"5", true));
+
+		for (WString input : { L"int :7;", L"int a, :7;", L"void f() { int :7; }", L"typedef int :7;", L"struct X { int :; };" })
+		{
+			CheckRecognition(parser, false, [&]() { return parser.Parse_File(input); });
+		}
+	});
+
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -485,0 +486,10 @@
+	TEST_CASE(L"Compare bit-field lists inside a class")
+	{
+		traceFile(L"NamedFields", L"struct B { unsigned a : 1, b : 2, c : 3; };");
+		auto file = traceFile(L"PaddingFields", L"struct B { unsigned a : 1, : 2, c : 3; unsigned : 0; };");
+		auto body = RequireCppNode<CppClassDeclaration>(file->decls[0])->body;
+		TEST_ASSERT(body->memberParts[0]->decls.Count() == 2);
+		traceFile(L"PaddingAfterAccess", L"struct B { public: int :7; int value; int :16; };");
+		traceFile(L"MemberColons", L"struct B : Base { B() : value(1) {} int value; };");
+	});
+
```

Check for competing comma-expression paths in the two list traces. The access label, base clause and constructor initializer must retain their original roles. Compare the existing constructor traces as well because the member entry changed.

## MSVC Declaration Specifiers After Typedef

At line 246180, `__declspec(dllimport)` precedes the return type of `PFN_CERT_IS_WEAK_HASH`. Use the [smaller Callback example](doc/cpp/Cases_MSVC.md#msvc-declaration-specifiers-after-typedef) to check the function pointer separately.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
--- a/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
+++ b/Test/Source/BuiltIn-Cpp/Syntax/Syntax/DeclarationOthers.txt
@@ -88,3 +88 @@
-  ::= !_MultiTypedefVarsDeclWithoutKeyword
-  ::= !_ClassDecl
-  ::= !_EnumDecl
+  ::= {_MSVC_Declspec:keywords} (!_MultiTypedefVarsDeclWithoutKeyword | !_ClassDecl | !_EnumDecl)
```

The specifiers after `typedef` attach to the declaration in `TypedefDeclaration.decl`. Specifiers before `typedef` stay on the wrapper. Each alternative reuses one declaration with the inherited `keywords` field. Keep the existing name requirement and let the inner pointer declarator handle `__stdcall`.

```diff
diff --git a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcDeclarations.txt b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcDeclarations.txt
--- a/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcDeclarations.txt
+++ b/Test/Source/BuiltIn-Cpp/Input/Declarations/Decls/MsvcDeclarations.txt
@@ -14,0 +15,4 @@
+
+typedef __declspec(dllimport) BOOL (__stdcall *Callback)(DWORD flags);
+__declspec(dllimport) typedef BOOL (__stdcall *Before)(DWORD flags);
+typedef __declspec(deprecated) __declspec(align(8)) int Aligned;
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestDecls.cpp
@@ -353 +353 @@
-		TEST_ASSERT(file->decls.Count() == 10);
+		TEST_ASSERT(file->decls.Count() == 13);
@@ -373,0 +374,24 @@
+
+		auto after = RequireCppNode<CppTypedefDeclaration>(file->decls[10]);
+		auto vars = RequireCppNode<CppVariablesDeclaration>(after->decl);
+		TEST_ASSERT(after->keywords.Count() == 0 && vars->keywords.Count() == 1);
+		AssertSource(lines, vars->keywords[0], L"__declspec(dllimport)");
+		AssertSource(lines, vars->type, L"BOOL");
+		auto outer = RequireCppNode<CppDeclaratorCommon>(FirstPart(vars)->declarator);
+		auto inner = AssertPrefix(outer->innerDeclarator, { CppAdvancedTypeKinds::Pointer });
+		AssertSource(lines, inner->id, L"Callback");
+		TEST_ASSERT(inner->keywords.Count() == 1);
+		AssertSource(lines, inner->keywords[0], L"__stdcall");
+		auto fn = RequireCppNode<CppDeclaratorFunctionPartCommon>(outer->funcPart);
+		TEST_ASSERT(fn->parameters.Count() == 1);
+		AssertSource(lines, fn->parameters[0], L"DWORD flags");
+
+		auto before = RequireCppNode<CppTypedefDeclaration>(file->decls[11]);
+		TEST_ASSERT(before->keywords.Count() == 1);
+		AssertSource(lines, before->keywords[0], L"__declspec(dllimport)");
+		TEST_ASSERT(RequireCppNode<CppVariablesDeclaration>(before->decl)->keywords.Count() == 0);
+		auto repeated = RequireCppNode<CppTypedefDeclaration>(file->decls[12]);
+		auto aligned = RequireCppNode<CppVariablesDeclaration>(repeated->decl);
+		TEST_ASSERT(aligned->keywords.Count() == 2);
+		AssertSource(lines, aligned->keywords[0]->payload, L"(deprecated)");
+		AssertSource(lines, aligned->keywords[1]->payload, L"(align(8))");
diff --git a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
--- a/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
+++ b/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp
@@ -519,0 +520,10 @@
+	TEST_CASE(L"Compare specifier positions on a callback typedef")
+	{
+		traceFile(L"TypedefBefore", L"__declspec(dllimport) typedef BOOL (__stdcall *Callback)(DWORD flags);");
+		auto file = traceFile(L"TypedefAfter", L"typedef __declspec(dllimport) BOOL (__stdcall *Callback)(DWORD flags);");
+		auto alias = RequireCppNode<CppTypedefDeclaration>(file->decls[0]);
+		auto vars = RequireCppNode<CppVariablesDeclaration>(alias->decl);
+		TEST_ASSERT(alias->keywords.Count() == 0 && vars->keywords.Count() == 1);
+		FirstPart(vars);
+	});
+
```

The two callback traces should have the same pointer and parameter structure. Check that the new repetition does not create an additional path for a plain typedef or treat the calling convention as a declaration prefix.

### Verify the five changes together

1. Follow the [ordered verification projects and rebuilds](Project.md#projects-for-verification). Regenerate with `BuiltInTest_Compiler` and rebuild before running the updated C++ fixtures. Leave generated files to the generator. Finish the [TypeScript checks](Project.md#verifying-generated-dts-files).
2. Compare recognition counts, intermediate trace IDs, replay and JSON round trips for each pair above and the existing controls. Investigate substantial growth even when only one AST survives.
3. Run the [experiment](.github/Jobs/job.experiment-cpp.prompt.md#pick-the-first-file) on the unchanged `Vlpp.Windows.i` in Release x64. Confirm the two splices leave the row count unchanged, all eleven form feeds tokenize, and the parser reaches the end. Preserve the existing progress and one-file limit.
4. After verification, update [SyntaxDesign.md](doc/cpp/SyntaxDesign.md) for line preparation, keyword attachment, the member switch and width parsing. Remove each resolved case and its index entry as directed below. Keep the broader Unicode case accurate, update the comment-splicing note, and retain a valid [MSVC documentation link](doc/cpp/Index.md#cross-version-work).

## Additional Instruction

- Quality of the Syntax: **MUST READ SECTION** `## Quality of Syntax Design` in `job.fix-cpp.prompt.md`.
- During review and execution, although there are multiple work items, but the whole work should be treated as one single task.
- Once a work item is confirmed working, append `[FIXED]` to the recognized unsupported syntax in `job.experiment-cpp.prompt.md`, and if a `doc/cpp/Cases*.md` file is referenced, remove the item from that markdown file.
- If a parsergen crashes is found because of feeding a specific syntax:
  - Make sure the first section in `TODO.md` under its title is `## ParserGen Crashes`.
  - Describe what syntax causes the parsergen crashes, it should be a concrete example.
  - Describe a reason why it crashes in simple words.
  - If such bug prevent you from writing a high performance (highest priority), clear and compact syntax, instead of logging it in `TODO.md`, you should just fix it. `TODO.md` will only log crashes that are not fixed.
- To verify your work, run `job.experiment-cpp.prompt.md` again to see if every recognized unsupported syntax becomes supported.
  - Skip the instruction which want you to remove the `## Current Progress:` section.
  - If supporting a syntax making the performance significantly worse, we should stop fixing that one and append `[PENDING]` after the title in `job.experiment-cpp.prompt.md`.
  - If we recognize new unsupported syntax, don't fix it, just add it in `job.experiment-cpp.prompt.md`.

# UPDATES

# TEST [CONFIRMED]

Use the original 351,880 physical lines of `Vlpp.Windows.i` at <VlppParser2 repo>/.github/Jobs/Experiment/Cpp/Vlpp, SHA-256 `100EAE21EDAD01C202F1E5C985A801D9C9422DE9BA742A4F3D81F233FCFC80C2`. Reproduce the first lexer error in Release x64 and isolate each failure with small inputs. Record existing recognition counts and first-phase trace IDs, replay and JSON for the declaration controls before regeneration. Check all eleven literal U+000C rows and the two continuations at 135464 and 135465. Verify the joined row, cleared slots, original row count and following row. Require the one-file Release x64 experiment to finish on exactly the original bytes.

Use the supplied lexer and file fixtures to check token spans, physical rows, comments, raw strings, directives, doubled backslashes, trailing whitespace and a final backslash without a successor. Check the ASTs for ordered class-head specifiers, named and unnamed widths with a single comma chain, and typedef wrapper, pointer and parameter ownership. Reject missing widths, unnamed ordinary declarations and stray backslashes. Compare the supplied pairs, plain typedefs, class heads and constructors for extra recognition paths, trace ID jumps, replay ambiguity and JSON round trips. Defer a feature if it causes significant performance loss. Run all twelve Debug x64 test projects and generator rebuilds in <VlppParser2 repo>/Project.md order, inspect for leaks and skipped files, then run the TypeScript preparation and package build.

The eleven patch blocks passed the combined cached check. The original Release x64 experiment failed at 57769, column 1. With temporary isolated probes in <VlppParser2 repo>/Test/UnitTest/BuiltInTest_Cpp/TestTraced.cpp, all 1,099 tests passed including the expected rejections. The raw lexer rejected byte 12 at (2,1), the continuation at (1,7) and the remaining backslash of the four-digit escape at (1,5). Independent recognition stopped on the pragma head, the mixed padding list, padding after an access label and the specifier after typedef. Their peak concurrent paths, allocated traces and return stacks were respectively 3/18/19, 27/59/53, 11/21/18 and 1/2/4. The two-specifier head, named list, other member colons, plain callback and prefix callback all completed recognition, replay and JSON round trips. Retain the five successful controls in the final comparison.

# PROPOSALS

- No.1 Prepare physical source lines and specialize the existing declaration rules [CONFIRMED]

## No.1 Prepare physical source lines and specialize the existing declaration rules

Keep the change within BuiltIn-Cpp. The lexer needs a literal form feed and a fixed-width four-hex-digit identifier escape. Deleting a backslash token after lexing would lose token boundaries, so let the file reader join the pieces before commenting directives. Use incremental lexical state to protect raw string bodies and keep the row slots. Leave macro expansion to MSVC.

Use the existing balanced payload and declarator AST. Distinguish class-head keywords from ordinary declaration keywords by their position. Give only class members a switch enabling a required width without a name. Let the shared expression ladder stop at an unparenthesized comma so the list owns each field. Attach repeated specifiers after typedef to its wrapped declaration. Compare recognition and replay with the unmodified controls to catch any extra costs of specializing these paths.

### CODE CHANGE

Apply the eleven supplied diffs in order under <VlppParser2 repo>/Test/Source/BuiltIn-Cpp and <VlppParser2 repo>/Test/UnitTest. Replace the temporary rejection probes with the new positive and negative fixture assertions and paired traces. Keep the plain callback control, check a standalone backslash explicitly and verify the actual full-file row mapping and lexer spans with temporary diagnostics. Regenerate through the compiler project. Update the design guide, case indexes and experiment checklist after verification.

The retained changes match the eleven supplied blocks plus the plain callback trace, checks for a lone backslash, a truncated escape and end of input, and a raw string whose first body character is a backslash. The last case also verifies that a hash stays inside the raw string and that splicing resumes after its closing delimiter. The temporary baseline and full-file diagnostics were removed. The generator updated the C++ lexer and parser tables and parser header. The AST schema and the generic parser runtime stayed unchanged.

### CONFIRMED

#### Recognition and replay

The before and after columns give peak simultaneous paths, allocated traces and allocated return stacks. Surviving counts are distinct trace IDs in the first phase. The final column counts replay ambiguity resolutions. The rejected inputs stopped at different prefixes, so their original allocations cover only those prefixes.

| File trace | Before | After | Surviving before | Surviving after | Resolutions after |
| --- | ---: | ---: | ---: | ---: | ---: |
| ClassHeadPlain | 11/26/15 | 11/27/17 | 14 | 15 | 0 |
| ClassHeadImport | 6/37/23 | 8/40/27 | 22 | 24 | 0 |
| HeadSpecifiers | 19/59/41 | 21/64/49 | 47 | 52 | 0 |
| HeadPragmas | rejected 3/18/19 | 21/113/75 | — | 101 | 0 |
| NamedFields | 37/210/168 | 29/148/129 | 117 | 117 | 0 |
| PaddingFields | rejected 27/59/53 | 29/170/142 | — | 143 | 0 |
| PaddingAfterAccess | rejected 11/21/18 | 22/116/87 | — | 97 | 0 |
| MemberColons | 22/112/83 | 22/114/86 | 87 | 89 | 0 |
| TypedefPlain | 12/72/43 | 12/73/45 | 49 | 50 | 0 |
| TypedefBefore | 11/72/47 | 11/73/48 | 58 | 59 | 0 |
| TypedefAfter | rejected 1/2/4 | 12/81/49 | — | 58 | 0 |
| CtorNamedSemi | 24/91/71 | 24/93/75 | 46 | 48 | 0 |
| CtorUnnamedSemi | 23/97/68 | 23/99/72 | 69 | 71 | 1 |
| CtorNullSemi | 24/167/103 | 24/170/107 | 113 | 117 | 2 |
| CtorTwoSemis | 23/202/150 | 23/205/156 | 149 | 152 | 2 |
| DeductionAndParens | 23/183/128 | 23/187/133 | 134 | 139 | 2 |
| CtorControl | 24/88/70 | 24/90/74 | 44 | 46 | 0 |
| CtorUnnamed | 23/87/67 | 23/89/71 | 39 | 41 | 0 |
| CtorComma | 61/268/197 | 61/269/198 | 211 | 212 | 1 |
| CtorParens | 85/362/314 | 85/363/315 | 228 | 229 | 1 |
| CtorTwo | 24/86/71 | 24/87/72 | 78 | 79 | 0 |

- The plain class keeps its token trace IDs, including the name at 9 and semicolon at 22. In the import case the closing parenthesis stays at 14. The return through `_ClassHeadKeyword` shifts the name from 20 to 22. The two-specifier head and the head with three added pragmas have the same peak and each leaves twelve allocated traces outside the surviving graph. The pragmas start at 19, 34 and 62. Replay creates five keyword nodes with balanced payloads in one class inside one typedef, with no sibling pragma declaration.
- In the named list, the two comma IDs move from 58 and 125 to 55 and 92. The identifiers following them move from 91 and 160 to 60 and 97. The number of discarded traces drops from 93 to 31. In the mixed list the first comma at 55 leads straight to the unnamed colon at 56. The next comma at 81 leads to the final name at 86. Replay builds the three linked parts and a separate zero-width field. Neither list has a comma operator or a resolution instruction. After `public:`, the label colon is 17 and the widths start with colons at 22 and 75. The base and constructor colons remain at 15 and 39 and replay builds one `ClassInheritance` and one `VarStatInitItem`.
- The unnamed constructor retains its two semicolon paths at 72 and 79, and the qualified constructor retains 120 and 127. The constructor controls keep their peaks and resolutions. The extra member branch changes the slot for a following declarator and adds a field assignment for the alternative slot. The old trees are identical after replay.
- The plain and prefix callbacks keep their original token trace IDs through the semicolon at 68. The inner calling convention and pointer are at 19 and 22 in the prefix case and 17 and 20 after `typedef`. The prefix form has 59 surviving traces. The second form has 58 and allocates eight more traces overall. Comparing the three JSON trees after removing just the moved specifier gives exact equality. The tests also check the parameter range, repeated specifiers and the absence of an extra declaration reading.

#### Performance decision

Keep all five fixes. Across the 102 previously accepted recognition measurements, total trace allocations moved from 26,278 to 26,255 and return stacks from 16,760 to 16,988. The largest peak increase is two paths and the largest trace increase is five allocations. The repeated plain pointer and member pointer inputs cost one extra return stack per declaration while keeping the same peak and trace count at 8, 16 and 32 repetitions. The extra paths in the short class-head controls remain bounded. New pragmas add 49 allocations and 49 surviving traces. The named bit-field list removes 62 allocations.

For the 98 baseline first-phase logs, 47 keep exactly the same sequence of IDs and transition kinds. The sum of surviving node counts changes from 8,707 to 8,792. Eleven replay listings change slot or field instructions. All 97 prior JSON trees and all their resolution counts are unchanged. With LF endings, the 184 existing trace files grow from 243.3 MB to 279.4 MB (14.8%). The longer specialized rule names widen the repeated stack and state labels in the formatted logs. For example, `ArgumentLambda` goes from 1,545 to 1,546 allocations while its third-phase text grows from 16.3 MB to 19.8 MB. The performance decision uses recognition counts separately from trace formatting and I/O.

#### Final verification

All twelve Debug x64 projects ran in order. The solution rebuilt after the five generator stages. The first eleven projects passed 1,972 cases and `BuiltInTest_Cpp` passed 1,113, for 3,085 total. No files were skipped and no memory leaks were reported. TypeScript preparation and `npm run build` passed. A separate strict in-memory type check of all 101 C++ trace JSON results, including 63 file roots, passed against the generated schema.

The temporary Release x64 file probe counted 622,638 lexer tokens including discarded tokens, with all eleven form feeds inside `SPACE` and no lexical errors. The reader supplies one final empty slot after the last line ending, so its 351,881 slots represent 351,880 physical lines. The list kept the same length. The exact 368 characters at line 135464 matched the three original pieces minus the two backslashes. Lines 135465 and 135466 were empty, line 135467 was unchanged and the next line marker remained at 135469.

After removing the probe, an incremental Release link reported LNK4209 for two test objects. A clean Release x64 rebuild of the C++ test project and a subsequent solution build each finished with zero warnings and errors. The final Release run passed 1,113 cases, with all 109 measurements, 102 first-phase trace sequences and 101 replay and JSON results matching Debug. All 390 C++ log files were byte-identical across the Release runs.

Both Release x64 experiment runs after the fix returned 0 on the original Windows file. The SHA-256 and line count still match the baseline. Only this file was exercised. The experiment checklist now marks it and the Vlpp group complete, preserves the progress examples and marks all five features fixed. The syntax guide describes the new behavior and the resolved cases have left the gap lists. The remaining Unicode forms are still open. No parser-generator crash or additional unsupported syntax was observed.
