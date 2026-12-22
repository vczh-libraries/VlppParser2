# !!!INVESTIGATE!!!

# PROBLEM DESCRIPTION

Checkout and implement the latest commit which updated `job:experiment-cpp`, and then execute `job:experiment-cpp`.

# TEST [CONFIRMED]

At `3c6adeb1` the Release x64 solution built cleanly. After removing the old inputs, preprocessing produced all 25 individual files but no combined file. The runner and checklist also contained only 25 entries. Of the 25 wrappers, 20 are platform-independent, two are Linux-specific and three are Windows-specific.

Compare a clean run of `<VlppParser2 repo>/.github/Jobs/Experiment/Cpp/Preprocess.ps1` with the seven repositories' release inventories and the requirements in commit `3c6adeb1`. Keep every individual input. The additional `FullOrg.i` must expand the non-Linux wrappers in project order, sorting names case-insensitively within each project and moving all Windows wrappers to the end in the same relative order.

Check the tracked include list and compiler line markers, UTF-8 BOM, ignored outputs, reproducibility from a different directory, and agreement between the job checklist and test runner. Run the Release x64 experiment on each unchecked input and compare its hash before and after parsing. Follow the job's first-failure procedure for any rejected input. Verify the ordered C++ test projects and TypeScript consumers.

# PROPOSALS

- No.1 Preprocess the combined source with all seven include directories [CONFIRMED]

## No.1 Preprocess the combined source with all seven include directories

Use the same release inventory for individual preprocessing and for the tracked `FullOrg.cpp` include list. Collect names in release order, omit Linux names from the combined list only, and place the Windows names last. Run the compiler once more on that source after all seven include directories have been registered. This shares the preprocessor state across wrappers and preserves the original source locations.

### CODE CHANGE

Appended the virtual project to `<VlppParser2 repo>/.github/Jobs/job.experiment-cpp.prompt.md` and its input to `<VlppParser2 repo>/.github/Jobs/Experiment/Cpp/Test.ps1`. The preprocessing script updates `<VlppParser2 repo>/.github/Jobs/Experiment/Cpp/FullOrg/FullOrg.cpp` when the include list changes. It passes that file through the same compiler, staging, UTF-8 validation and publication steps as the individual sources.

### CONFIRMED

Two clean runs from different working directories produced identical SHA-256 hashes for all 26 files. The 25 individual hashes matched the baseline. The second run preserved the tracked source's timestamp. The checklist and runner matched in order, and Git ignored all 26 UTF-8 BOM inputs.

The 23 includes and compiler line markers matched the release inventory in order. Both Linux wrappers retained their individual inputs. The Windows wrappers for Vlpp, VlppOS and GacUI appeared last.

`FullOrg.i` was the only unchecked file. Release x64 `Experiment_Cpp` parsed its 1,357,572 lines in about 6 minutes 26 seconds and returned 0. Its SHA-256 remained `CFB686C7B6DD8B64BA57F63D8118C6FA6868A345149DDB80975A34DB05B224F0`. The job finished with all eight projects and all 26 files checked.

The 12 Release x64 verification projects passed all 3,175 cases in dependency order. The required rebuilds completed with zero warnings and errors. TypeScript preparation and `npm run build` passed. Verification left the generated parser files, test outputs and logs unchanged.
