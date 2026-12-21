# CodeLens – C Source File Analyzer

CodeLens v1.0.0 is a menu-driven, modular C11 program for an MCA course project.
It reads a `.c` file and reports physical line categories, comments, includes,
keyword frequencies, and line lengths. The application and tests use only the
C standard library. No database, web framework, or external runtime is needed.

## Problem statement and objectives

Manually counting lines, comments, and language constructs is tedious and prone
to mistakes. CodeLens automates these measurements while demonstrating file
handling, strings, dynamic allocation, structures, lexical states, and sorting.
The objectives are to provide repeatable statistics, explainable algorithms,
safe input handling, and a report suitable for classroom demonstrations.

## Features

- Analyze multiple files in one session; preserve the previous report if an analysis fails.
- Accept relative or absolute paths, spaces, and optional surrounding double quotes.
- Validate `.c` extensions case-insensitively and handle inaccessible or empty files.
- Classify every physical line as code, comment-only, or blank.
- Count `//` and `/*` comment starts outside literals and other comments.
- Recognize all 44 C11 keywords as complete tokens outside comments and literals.
- Show the top five keywords, or every detected keyword, sorted by frequency.
- List include operands, preserving order and duplicates.
- Display percentages, an ASCII chart, character counts, average length, and longest line.
- Export a dated full report to a new `.txt` file without overwriting existing files.
- Dynamically allocate long lines and input paths; no fixed line-length limit.

## System requirements

- Windows with a current MinGW-w64 GCC toolchain (prefer a UCRT-based distribution),
  or Linux with GCC and Make.
- A terminal and sufficient memory for the longest input line and include list.
- C11 library support, including the exclusive `fopen` mode `"wx"`.

GCC must be on PATH. Check with `gcc --version`. The source also targets other
conforming C11 compilers, but the provided build commands use GCC.

## Project structure and architecture

```text
CodeLens/
|-- src/
|   |-- main.c              Menu and dynamic console input
|   |-- analyzer.c          File reading, states, statistics, includes
|   |-- keywords.c          44-keyword lookup and frequency sorting
|   `-- report.c            Console reports, charts, safe text export
|-- include/
|   |-- analyzer.h          Analysis structure and ownership API
|   |-- keywords.h          Keyword table and sorting API
|   `-- report.h            Report and export API
|-- samples/
|   |-- sample.c
|   |-- comments_test.c
|   `-- empty.c
|-- tests/test_analyzer.c   Expected-result regression tests
|-- reports/               Suggested export destination
|-- build/                 Executables and temporary test fixtures
|-- Makefile
|-- build.bat
|-- run.bat
|-- .gitignore
`-- README.md
```

The menu calls `analyze_file`, which builds an `Analysis` structure. The analyzer
uses keyword lookup from `keywords.c`; `report.c` reads the finished structure
without changing it. Reports can therefore be viewed and exported repeatedly.

## Build and run

Open a terminal in the `CodeLens` folder.

Windows Command Prompt:

```bat
build.bat test
run.bat
```

PowerShell:

```powershell
.\build.bat test
.\run.bat
```

`build.bat` builds both the application and test executable. Adding `test` also
runs the tests and propagates a failing exit code. `run.bat` builds automatically
if the application executable is missing, then launches it from the project folder.
Run `build.bat` again after editing sources.

Direct Windows compilation:

```text
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/main.c src/analyzer.c src/keywords.c src/report.c -o build/codelens.exe
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude tests/test_analyzer.c src/analyzer.c src/keywords.c src/report.c -o build/test_analyzer.exe
build\test_analyzer.exe
```

Linux:

```sh
make
make test
make run
```

`make clean` removes the two Linux executables. Paths entered into the program
are relative to its working directory; the Windows scripts use the project root.

## Demonstration

1. Choose `1`, then enter `samples/sample.c`.
2. Choose `2` to view the same report again.
3. Choose `3` to see all detected keywords.
4. Choose `4`, then enter `reports/sample-report.txt`.
5. Choose `1` and enter `samples/comments_test.c`, then try `samples/empty.c`.
6. Choose `5` for project information or `0` to exit.

For a path with spaces, enter it directly or quote it:

```text
"C:\Users\Student\My Projects\example.c"
```

This small example illustrates exact counts independently of platform line endings:

```c
#include <stdio.h>

int main(void) { // greeting
    return 0;
}
```

With one newline after the last brace, it has 5 total lines, 4 code lines,
0 comment-only lines, 1 blank line, 1 single-line comment, 0 block comments,
1 include, and 3 keywords (`int`, `return`, `void`, each once).
The distribution is 80% code, 0% comments, and 20% blank.

The report also prints the actual analysis timestamp, source path, raw byte count,
longest line and its full content, average length, include operands, and chart.
Export includes every detected keyword, even when the screen shows only the top five.
Choose a new export filename each time; existing reports are intentionally protected.

## Measurement rules

- **Physical lines:** each LF ends one line; final content without LF counts as
  another line. An empty file has zero lines. A trailing LF adds no extra empty line.
- **CRLF:** the pair ends one line. Neither byte contributes to its line length.
  A standalone CR is whitespace, not a line separator.
- **Total characters:** raw file bytes, including CR and LF. This is reproducible
  because files are read in binary mode. UTF-8 multibyte characters occupy multiple bytes.
- **Line lengths:** bytes excluding LF and the immediately preceding CR in CRLF.
  Tabs count as one byte. The average uses the sum of these lengths divided by total lines.
- **Longest line:** the earliest line wins ties. Empty files show length and number zero.
- **Code lines:** any non-whitespace content outside comments, including literals,
  braces, or preprocessing directives. Code takes precedence over comments on the same line.
- **Comment-only lines:** comments but no code. An empty physical line inside an
  open block comment is a comment-only line.
- **Blank lines:** only whitespace outside comments, including an empty physical line.
- **Comment occurrences:** opening delimiters, not the number of affected lines.
  Nested comment-like text inside a comment does not start another comment.
- **Includes:** `#` must be the first non-whitespace, non-comment content, followed
  by the complete directive word `include`. Whitespace and comments may separate these.
  Operands are shown as written (`<stdio.h>`, `"local.h"`, or `HEADER`); macros are
  not resolved and duplicates count separately. Missing operands are identified in reports.
- **Keywords:** exact, case-sensitive tokens. Counts include preprocessing code
  outside include operands, even in inactive branches. Ties sort alphabetically
  using `strcmp`. Numeric preprocessing tokens and identifier substrings are excluded.

The invariant `total = code + comment-only + blank` holds for every analyzed file.
Percentages and averages are zero for an empty file.

## Algorithm and module details

1. Validate the extension and open the file in binary mode.
2. Read bytes with `fgetc` into a geometrically growing line buffer. Retain `int`
   for the return value so EOF remains distinguishable from byte values.
3. On each LF, process the physical line; process remaining content at EOF.
4. Walk the line using `NORMAL`, `BLOCK_COMMENT`, `STRING_LITERAL`, and
   `CHARACTER_LITERAL` states. A single-line comment ends the line scan.
   A backslash in a literal skips the following character, including escaped quotes.
5. Keep two temporary views: one with comments replaced by spaces, and one with
   both comments and literals replaced by spaces. Replacement prevents adjacent
   identifiers from being incorrectly joined across a comment.
6. Classify the line using code/comment flags. Extract include operands from the
   first view and complete keyword tokens from the second view.
7. Update totals and copy the longest line when a new maximum is found.
8. Commit the temporary `Analysis` only after the entire read succeeds.
9. Sort keyword indexes using insertion sort. Render the report and distribution bars.

Keyword lookup linearly searches the fixed 44-entry table. Sorting 44 entries costs
at most a small fixed amount. Scanning is linear in input size with this fixed table;
memory is proportional to the longest line plus saved include operands and source path.

`analysis_init` establishes empty ownership. `analysis_free` frees all owned strings,
the include array, and the longest-line buffer, then resets the structure. Callers
must initialize before their first analysis. Every failure path frees temporary
allocations. Report export uses C11 exclusive creation, which also protects an
existing destination that aliases the source file. A failed write can leave a
partial new report; the error message says so.

## Testing

`tests/test_analyzer.c` writes binary fixtures under `build`, compares actual
values against expected values, and returns a nonzero exit status on failure.
It covers ordinary source, empty input, comments-only input, whitespace-only input,
multiline and inline comments, multiple comments, literals and escaped quotes,
false keyword substrings, all 44 keywords, frequency sorting, includes with leading
whitespace, invalid paths, preservation of a previous analysis, 100,000-byte lines,
CRLF and LF, missing final newlines, NUL rejection, and report export/refusal to overwrite.
It also checks report text and empty-report percentages. Test scratch names in
`build` are reserved for the test runner; do not run two instances concurrently.
The runner also launches the real application through standard input/output
redirection to check the menu, multiple analyses, error messages, and exports.
Both executables must be built before running tests, as the supplied scripts do.

See `TESTING.md` for the actual validation results on the development machine.

## C programming concepts demonstrated

Structures aggregate related statistics. Enums express lexical states. Arrays hold
keyword counts and sorted indexes. Pointers support dynamic strings and output
parameters. Functions and headers separate responsibilities. Standard file I/O
reads source and writes reports. `malloc`, `realloc`, and `free` manage ownership.
Linear search and insertion sort provide readable algorithms. Conditional logic,
loops, character classification, and defensive error checks connect these concepts.

## Known limitations

CodeLens is a lexical statistics tool, not a compiler or a syntax validator.
It does not preprocess macros, evaluate `#if`, follow includes, recognize trigraphs
or digraph directive markers, or implement backslash-newline splicing. Consequently,
split tokens/directives and continued `//` comments do not follow compiler semantics.
It does not fully implement the special lexical rules of unusual angle-bracket
header names containing comment-like sequences. It does not decode Unicode
identifiers or universal character names. Input containing NUL bytes is rejected;
UTF-16 is unsupported, and UTF-8 without a BOM is recommended.

Unterminated comments or literals at EOF produce best-effort statistics and a
report note. Invalid literals containing physical newlines are not diagnosed
individually. Files that change while being read are not locked. Very large
files are limited by available memory and the platform's `size_t` counters.
Windows filename encoding follows the C runtime's narrow-character path support.
The report timestamp uses the executing computer's local timezone.

## Future enhancements

Possible extensions include logical-line splicing, function statistics, directory
batch analysis, CSV output, configurable keyword views, and explicit Unicode
handling. Keep those separate from this project's small, explainable core.

## 20 viva questions and answers

1. **What does CodeLens do?** It lexically scans a C file and reports line,
   comment, include, keyword, and length statistics.
2. **Why choose C11?** It provides a defined language target, 44 standard keywords,
   and standard exclusive file creation without external dependencies.
3. **Why use modules?** They separate input, analysis, keyword logic, and output,
   making the program easier to explain, test, and maintain.
4. **What is the `Analysis` structure for?** It stores all statistics and owned
   strings for one successful analysis.
5. **Why use an enum for states?** Named states make lexical transitions clearer
   than unexplained integer values.
6. **How are comments inside strings ignored?** Comment delimiters are recognized
   only in the normal state, outside literals and other comments.
7. **How are escaped quotes handled?** A backslash inside a literal consumes the
   following character without treating it as a closing delimiter.
8. **Why does `integer` not count as `int`?** The scanner reads the complete
   identifier token, then compares its length and content with each keyword.
9. **How are mixed code/comment lines classified?** Code takes precedence, so
   each physical line belongs to exactly one category.
10. **What happens to blank lines inside block comments?** They count as
    comment-only lines because the block-comment state remains active.
11. **Why store `fgetc` in an `int`?** Its result must represent every byte and
    the separate EOF sentinel.
12. **How are long lines supported?** A heap buffer grows geometrically with
    `realloc`; allocation failures are checked.
13. **Why assign `realloc` to a temporary pointer?** Failure returns NULL while
    the original allocation remains valid and must still be freed.
14. **How are memory leaks prevented?** Each result owns its allocations, and
    cleanup releases them on replacement, failure, and exit.
15. **How are keywords sorted?** Insertion sort orders their indexes by descending
    count and alphabetical name for ties; the original keyword table stays unchanged.
16. **How is division by zero avoided?** Percentages and averages check the total
    line count before dividing.
17. **Why open input in binary mode?** It preserves CRLF and LF bytes so total
    character counts remain exact on both Windows and Linux.
18. **How is overwriting prevented?** Exports require `.txt` and use `fopen` with
    `"wx"`, which fails if the destination already exists.
19. **How is correctness tested?** Fixtures have explicit expected statistics;
    assertions compare those values and the runner reports failures with a nonzero exit.
20. **Is this a full static analyzer or compiler?** It is a lightweight lexical
    analyzer. It reports statistics without proving correctness or parsing C semantics.
