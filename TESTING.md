# Windows validation

WinLibs MinGW-w64 GCC 16.2.0 (POSIX, UCRT, x86-64) compiled both executables
with C11, -Wall, -Wextra and -Wpedantic without warnings.

Running ` .\build.bat test ` returned exit code 0 and reported **319 checks, 0 failures**.
The suite covers the scanner, samples, keyword counts, line endings, long lines,
invalid paths, menu interactions, report contents and overwrite protection.

A separate run through ` .\run.bat ` analyzed samples/sample.c and exported
reports/verified-sample.txt. The report showed 12 lines, 10 code lines, six
keyword occurrences, the stdio.h include and the full keyword table.

## Local compiler configuration

WinGet added the compiler bin folder to the Windows user PATH. The GCC 16.2.0
linker split the path to default-manifest.o at a space in the profile name.
A local specs file in the compiler's version directory overrides the endfile
rule to reference the supplied default-manifest.o%s directly instead of wrapping
it in %:if-exists. This affects this compiler installation and may need review
after an upgrade. The project uses ordinary GCC commands.

Linux execution remains unverified. Use `make test` on Linux.
