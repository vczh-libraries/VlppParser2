# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

Checkout and implement the latest commit which updated `job:experiment-cpp`, and then execute `job:experiment-cpp`.

# TEST [CONFIRMED]

At `3c6adeb1` the Release x64 solution built cleanly. After removing the old inputs, preprocessing produced all 25 individual files but no combined file. The runner and checklist also contained only 25 entries. Of the 25 wrappers, 20 are platform-independent, two are Linux-specific and three are Windows-specific.

Compare a clean run of `<VlppParser2 repo>/.github/Jobs/Experiment/Cpp/Preprocess.ps1` with the seven repositories' release inventories and the requirements in commit `3c6adeb1`. Keep every individual input. The additional `FullOrg.i` must expand the non-Linux wrappers in project order, sorting names case-insensitively within each project and moving all Windows wrappers to the end in the same relative order.

Check the tracked include list and compiler line markers, UTF-8 BOM, ignored outputs, reproducibility from a different directory, and agreement between the job checklist and test runner. Run the Release x64 experiment on the original inputs and compare their hashes before and after parsing. Follow the job's first-failure procedure for any rejected input. Verify the ordered C++ test projects and TypeScript consumers.

# PROPOSALS

- No.1 Preprocess the combined source with all seven include directories

## No.1 Preprocess the combined source with all seven include directories

Use the same release inventory for individual preprocessing and for the tracked `FullOrg.cpp` include list. Collect names in release order, omit Linux names from the combined list only, and place the Windows names last. Run the compiler once more on that source after all seven include directories have been registered. This shares the preprocessor state across wrappers and preserves the original source locations.

### CODE CHANGE

Append the virtual project to `<VlppParser2 repo>/.github/Jobs/job.experiment-cpp.prompt.md` and its input to `<VlppParser2 repo>/.github/Jobs/Experiment/Cpp/Test.ps1`. Update the preprocessing script in the same directory to maintain `FullOrg/FullOrg.cpp` and pass it through the existing staging, UTF-8 validation and publication steps.
