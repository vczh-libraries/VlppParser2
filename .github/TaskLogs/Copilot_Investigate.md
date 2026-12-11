# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

Follow `job:experiment-cpp` to do the following tasks.

1. Prepare `Preprocess.ps1`, generate all `*.i` file, commit and push.
2. Prepare `Experiment_Cpp`, run it against `Vlpp.i`, there must be unsupported C++ syntax but it doesn't matter, just make sure the project is actually working, commit and push.
  a. The main entry will be `Main.cpp`.
  b. Project configuration could just copy from other `vcxproj` files.
3. Run `job:experiment-cpp`.

# TEST [CONFIRMED]

The seven release IncludeOnly directories contain 25 translation units. The preprocessing script, output files, and experiment project are absent from the initial checkout. Compare the generated file names with every release input and repeat generation from a different working directory to check reproducibility. Build the experiment in the solution, check a valid translation unit and an invalid one, and run the Release x64 executable on the complete Vlpp.i. Record each distinct blocker against original line numbers and verify that the reduced file parses before restoring the original.

# PROPOSALS

- No.1 Preprocess the seven release source sets [CONFIRMED]
- No.2 Run the generated file parser on one input [CONFIRMED]

## No.1 Preprocess the seven release source sets

Use the Visual Studio developer environment selected by the repository build wrapper. Preprocess every released translation unit with the Windows x64 C++20 compiler settings and suppress compiler line markers so physical lines in the generated files can be cited. Preserve the release sources and publish the generated outputs only after preprocessing succeeds.

### CODE CHANGE

Add the script and its MSBuild preprocessing target under `<VlppParser2 repo>/.github/Jobs/Experiment/Cpp`. Populate the per-repository corpus and the job checklist from the release source inventory.

### CONFIRMED

All 25 release sources have a matching nonempty output and checklist entry. Running the script from the repositories' parent directory and again from the Parser2 test directory produced identical SHA-256 hashes for every file.

## No.2 Run the generated file parser on one input

Use the same shared generated sources, parser runtime and reflection configuration as the built-in C++ tests. Pass the complete input to the generated file rule. Since the lexer scans the entire input before grammar recognition, keep the earliest diagnostic by source position. Treat incomplete input as an end-of-file diagnostic.

### CODE CHANGE

Add `<VlppParser2 repo>/Test/UnitTest/Experiment_Cpp/Main.cpp` and register the console project in the existing solution. Read the path from the command line, print a single diagnostic on failure, and return success only for a complete file accepted by the parser.

### CONFIRMED

The Release x64 solution built with zero warnings and errors. The runner accepted a complete namespace and function. For two errors in one input it reported only the earlier syntax error at line 2, column 5, even though the lexer encountered a later invalid character first. A separate lexical error reported line 2, column 1. Empty and unfinished inputs both returned one end-of-file diagnostic. The original Vlpp.i returned exit code 1 at the `#` of `#pragma once` on line 29, column 1.
