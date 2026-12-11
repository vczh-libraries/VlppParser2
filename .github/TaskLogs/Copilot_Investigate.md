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

## No.1 Preprocess the seven release source sets

Use the Visual Studio developer environment selected by the repository build wrapper. Preprocess every released translation unit with the Windows x64 C++20 compiler settings and suppress compiler line markers so physical lines in the generated files can be cited. Preserve the release sources and publish the generated outputs only after preprocessing succeeds.

### CODE CHANGE

Add the script and its MSBuild preprocessing target under `<VlppParser2 repo>/.github/Jobs/Experiment/Cpp`. Populate the per-repository corpus and the job checklist from the release source inventory.

### CONFIRMED

All 25 release sources have a matching nonempty output and checklist entry. Running the script from the repositories' parent directory and again from the Parser2 test directory produced identical SHA-256 hashes for every file.
