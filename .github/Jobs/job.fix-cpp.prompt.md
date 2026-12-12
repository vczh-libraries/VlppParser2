Unless explicitly requested differently, you are going to delete `TODO_TASK_CPP.md` if it exists, and create a new one.
Read `job.experiment-cpp.prompt.md`'s `## Current Progress:` section, your job is to create `TODO_TASK_CPP.md`, fill a task about how to fix recognized unsupported syntax.
The title should be `# Fixing Recognized Unsupported Syntax`.
Each generated work item for a recognized unsupported syntax should follow:
- Become a `##` title.
- In the content there should be an actual diff about what to fix in `Test/Source/BuiltIn-Cpp/Syntax`.
- Followed by short explanation about why do you think it should work.
- If a `doc/cpp/Cases*.md` file is referenced, make sure the work item fix not only the issue described in `job.experiment-cpp.prompt.md` but also in that `doc/cpp/Cases*.md`.
- The quality standard of the syntax is described below.

After finishing authoring `TODO_TASK_CPP.md`, commit and push.

Copy the following content to the end of the file.
```markdown
## Additional Instruction

- During review and execution, although there are multiple work items, but the whole work should be treated as one single task.
- Once a work item is confirmed working, append `[FIXED]` to the recognized unsupported syntax in `job.experiment-cpp.prompt.md`, and if a `doc/cpp/Cases*.md` file is referenced, remove the item from that markdown file.
- If a parsergen crashes is found because of feeding a specific syntax:
  - Make sure the first section in `TODO.md` under its title is `## ParserGen Crashes`.
  - Describe what syntax causes the parsergen crashes, it should be a concrete example.
  - Describe a reason why it crashes in simple words.
  - If such bug prevent you from writing a high performance (highest priority), clear and compact syntax, instead of logging it in `TODO.md`, you should just fix it. `TODO.md` will only log crashes that are not fixed.
- Quality of the Syntax:
  - A syntax should be high performance, meaning unnecessary ambiguity should be avoided. In the BuiltInTest_Cpp traced tests there are some traces file written after execution, if a trace id significantly changes, it means the performance of the parser is significantly changed.
  - If multiple syntax choices only have very limited performance differences, we are going to choose the compact, simple, clear one.
  - Be awared that this C++ parser is designed to accept C++ source code that already validated by an actual C++ compiler, we only focus on precisely recognizing the structure of valid C++ code. If a syntax accepts limited wrong code but its quality is significantly better than a "correct" one, we should just choose the former one which accepts wrong code.
- To verify your work, run `job.experiment-cpp.prompt.md` again to see if every recognized unsupported syntax becomes supported.
  - Skip the instruction which want you to remove the `## Current Progress:` section.
  - If supporting a syntax making the performance significantly worse, we should stop fixing that one and append `[PENDING]` after the title in `job.experiment-cpp.prompt.md`.
  - If we recognize new unsupported syntax, don't fix it, just add it in `job.experiment-cpp.prompt.md`.
```