# C++ Source Parser Performance Tracking

If `Last checked commit` is `NOT RECORDED YET` fill it with the first commit of creating `job.experiment-cpp.prompt.md`, and then delete this line.
`Last checked commit` is the last commit where `## Performance Recording` is updated:
- You are going to check all commits after that one, focusing on `REPO-ROOT/Test/ParserLog/BuiltIn-Cpp/Trace-1*.txt`, any commit having these changes is an interested commit, whose title usually ending with `[parser-log]`.
- What you need to find is the max trace id, it is not necessary to be the trace at the very bottom of the file.
- Eariler commits should appear at the top.
- Update `File Tracking:`.
- Update `Last checked commit` with long commit id.
- Generate `report-cpp.png` for `File Tracking`:
  - It is generally a table extracting the name from `Trace-1[HERE].txt`.
  - The first column is file names, no column header.
  - All other headers are performance tracking, column headers are in `MM/DD` format, if multiple column headers are the same, join them.
  - Each performance column are interested commits ordering by date time.
  - In the performance cell:
    - If the file has not exist at the moment, the background color is gray.
    - If it is the first commit for that file, the background is empty with nothing in it.
    - Compare the number with the previous one, if max trace id decreases/equal/increases, draw a small green up triangle/nothing/red down triangle.
    - If the differences is less than 5%, merge the cell with the previous one, and the next cell will compare with the first cell in current merged cells.
- commit and push.

<!--
Keep this comment.
You are only allowed to update contents below according to the instruction.
The format of file tracking list is:

File Tracking:
- <FILE>
  - <SHORT-COMMIT-ID>: Max Trace ID. Optional reason
  - ...
- ...
-->

## Performance Recording

Last checked commit: NOT RECORDED YET

![](./report-cpp.png)

File Tracking:
- <FILE>
  - <SHORT-COMMIT-ID>: Max Trace ID. Optional reason
