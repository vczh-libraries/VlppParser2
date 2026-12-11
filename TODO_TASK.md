Follow `job:experiment-cpp` to do the following tasks.

1. Prepare `Preprocess.ps1`, generate all `*.i` file, commit and push.
2. Prepare `Experiment_Cpp`, run it against `Vlpp.i`, there must be unsupported C++ syntax but it doesn't matter, just make sure the project is actually working, commit and push.
  a. The main entry will be `Main.cpp`.
  b. Project configuration could just copy from other `vcxproj` files.
3. Run `job:experiment-cpp`.
