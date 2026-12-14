# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

Checkout and implement the latest commit which updated `job:experiment-cpp`, and then execute `job:experiment-cpp`.

# TEST [CONFIRMED]

At `3c6adeb1` the Release x64 solution built cleanly. After removing the old inputs, preprocessing produced all 25 individual files but no combined file. The runner and checklist also contained only 25 entries. Of the 25 wrappers, 20 are platform-independent, two are Linux-specific and three are Windows-specific.

Compare a clean run of `<VlppParser2 repo>/.github/Jobs/Experiment/Cpp/Preprocess.ps1` with the seven repositories' release inventories and the requirements in commit `3c6adeb1`. Keep every individual input. The additional `FullOrg.i` must expand the non-Linux wrappers in project order, sorting names case-insensitively within each project and moving all Windows wrappers to the end in the same relative order.

Check the tracked include list and compiler line markers, UTF-8 BOM, ignored outputs, reproducibility from a different directory, and agreement between the job checklist and test runner. Run the Release x64 experiment on the original inputs and compare their hashes before and after parsing. Follow the job's first-failure procedure for any rejected input. Verify the ordered C++ test projects and TypeScript consumers.
