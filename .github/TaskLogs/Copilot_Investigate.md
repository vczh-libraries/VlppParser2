# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

JsonEscapeVisitor应该inline修改，copy是不对的，JsonUnescapeVisitor也是inline的。这一点你要follow up一下，把三个parser的escape visitor都修了

# UPDATES

## UPDATE

print调用的unescape visitor就应该把所有的raw成员都覆盖了，用户如果想要保留他应该自己复制，不过你看看copy visitor应该是raw和非raw都复制了的对吧

# TEST [CONFIRMED]

Print a tree and inspect the raw values on the same nodes after the call. They must contain complete escaped spellings of the current processed values, including when an edit cleared a string. Preserve the processed values and source positions. Test JSON keys and strings, the four escaped XML fields including content-only output, and ordinary and format strings in Workflow.

Copy the AST explicitly before printing. Verify the copy has both forms of every escaped token and printing one tree leaves the other intact.

Compare the generated files in both repositories with the pre-change snapshots, including ignored artifacts. Keep the current public overloads and one escape pass per call.

Both updated test projects compiled. The pre-change JSON and XML printers failed the new `raw.value == spelling` assertions on an escaped key and a single-quoted attribute. Workflow's previous passing test explicitly checked that printing an edited string restored the original spelling. Its escape visitor saved raw values and wrote them back on destruction.

The generator in `<VlppParser2 repo>/Source/Ast/AstCppGen_CopyVisitor.cpp` emits assignments of both tokens. Verified the generated assignments for two JSON fields, four XML fields and two Workflow fields.
