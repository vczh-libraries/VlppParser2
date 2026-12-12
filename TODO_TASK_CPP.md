Read `job.experiment-cpp.prompt.md` to understand the context.

Delete `Preprocess.proj` since we no longer need this file.
Make sure `Preprocess.ps1` generated `*.i` files with `# line` information.
Make sure `Preprocess.ps1` is adding include folders correctly. For example, we know `Vlpp` is part of `VlppOS`'s dependency, when preprocessing files in `VlppOS`, we should add `REPO-ROOT/../Vlpp/Release/Release/IncludeOnly` to its include directory, to make sure the generated `*.i` file include sources in `REPO-ROOT/../Vlpp/Source` instead of CodePack-ed files.

For `### Preprocessing Requires a Separate Component`, we should fix it in `Experiment_Cpp`, after a file is `File::ReadAllLines` into a list, find any line that begins with multiple spaces and "#", add "//" at the beginning, at the end `GenerateToStream` to turn the `List<WString>` into a `WString` before parsing.
