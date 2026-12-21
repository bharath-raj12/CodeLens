#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "analyzer.h"
#include "report.h"

static int checks = 0, failures = 0;
static const char *fixture = "build/test fixture.c";

#define CHECK(condition) do { \
    ++checks; \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        ++failures; \
    } \
} while (0)

static int write_fixture(const char *content, size_t length)
{
    FILE *file = fopen(fixture, "wb");
    int ok;
    if (!file) return 0;
    ok = fwrite(content, 1, length, file) == length;
    if (fclose(file) != 0) ok = 0;
    return ok;
}

static int load_fixture(Analysis *result, const char *content)
{
    char error[256];
    int ok = write_fixture(content, strlen(content));
    CHECK(ok);
    if (!ok) return 0;
    ok = analyze_file(fixture, result, error, sizeof error);
    CHECK(ok);
    if (!ok) fprintf(stderr, "%s\n", error);
    return ok;
}

static void expect_lines(const Analysis *result, size_t total, size_t code,
                         size_t comments, size_t blank)
{
    CHECK(result->total_lines == total);
    CHECK(result->code_lines == code);
    CHECK(result->comment_lines == comments);
    CHECK(result->blank_lines == blank);
    CHECK(result->total_lines == result->code_lines + result->comment_lines + result->blank_lines);
}

static size_t count(const Analysis *result, const char *keyword)
{
    int index = keyword_index(keyword, strlen(keyword));
    return index >= 0 ? result->keyword_counts[index] : 0;
}

static void test_lines_and_comments(Analysis *result)
{
    if (load_fixture(result, "#include <stdio.h>\n\nint main(void) { // hi\nreturn 0;\n}\n")) {
        expect_lines(result, 5, 4, 0, 1);
        CHECK(result->include_count == 1);
        CHECK(strcmp(result->headers[0], "<stdio.h>") == 0);
        CHECK(result->single_comments == 1);
        CHECK(result->total_keywords == 3);
        CHECK(result->longest_number == 3);
        CHECK(result->longest_length == strlen("int main(void) { // hi"));
    }
    if (load_fixture(result, "")) {
        expect_lines(result, 0, 0, 0, 0);
        CHECK(result->total_characters == 0);
        CHECK(result->total_keywords == 0);
        CHECK(result->longest_number == 0);
        CHECK(result->longest_length == 0);
    }
    if (load_fixture(result, "// int\n/* while\n\nreturn */\n/* a */ /* b */")) {
        expect_lines(result, 5, 0, 5, 0);
        CHECK(result->single_comments == 1);
        CHECK(result->block_comments == 3);
        CHECK(result->total_keywords == 0);
    }
    if (load_fixture(result, "\n \t\n\r\n")) {
        expect_lines(result, 3, 0, 0, 3);
        CHECK(result->total_characters == 6);
        CHECK(result->line_characters == 2);
        CHECK(result->longest_number == 2);
        CHECK(result->longest_length == 2);
    }
    if (load_fixture(result, "int x; /* begin\n\nend */ return; // end\n")) {
        expect_lines(result, 3, 2, 1, 0);
        CHECK(result->block_comments == 1);
        CHECK(result->single_comments == 1);
        CHECK(result->total_keywords == 2);
    }
    if (load_fixture(result, "/* x */int/* y */value; /* z */")) {
        expect_lines(result, 1, 1, 0, 0);
        CHECK(result->block_comments == 3);
        CHECK(count(result, "int") == 1);
    }
    if (load_fixture(result, "// comment without newline")) expect_lines(result, 1, 0, 1, 0);
    if (load_fixture(result, "int x;\r\n\r\n// c\r\n")) {
        expect_lines(result, 3, 1, 1, 1);
        CHECK(result->total_characters == 16);
        CHECK(result->line_characters == 10);
        CHECK(result->longest_length == 6);
        CHECK(strcmp(result->longest_line, "int x;") == 0);
    }
    if (load_fixture(result, "int x;\n\n// c\n")) {
        expect_lines(result, 3, 1, 1, 1);
        CHECK(result->total_characters == 13);
        CHECK(result->line_characters == 10);
    }
    if (load_fixture(result, "int x;")) {
        expect_lines(result, 1, 1, 0, 0);
        CHECK(result->total_characters == 6);
    }
    if (load_fixture(result, "\n")) {
        expect_lines(result, 1, 0, 0, 1);
        CHECK(result->longest_number == 1);
        CHECK(strcmp(result->longest_line, "") == 0);
    }
    if (load_fixture(result, "/* unfinished")) CHECK(result->unterminated_construct);
}

static void test_literals_keywords_and_headers(Analysis *result)
{
    const char *text =
        "const char *s = \"int // /* \\\" return\";\n"
        "char quote = '\\''; char slash = '/';\n"
        "char backslash = '\\\\'; // while\n"
        "int print, integer, _int, int2; /* for */\n";
    if (load_fixture(result, text)) {
        expect_lines(result, 4, 4, 0, 0);
        CHECK(count(result, "const") == 1);
        CHECK(count(result, "char") == 4);
        CHECK(count(result, "int") == 1);
        CHECK(count(result, "return") == 0);
        CHECK(result->total_keywords == 6);
        CHECK(result->single_comments == 1);
        CHECK(result->block_comments == 1);
        CHECK(!result->unterminated_construct);
    }
    if (load_fixture(result,
        "  # include <stdio.h>\n\t#include \"my header.h\"\n"
        "/* prefix */ #include <int.h> // tail\n"
        "// #include <fake.h>\nchar *s = \"#include <fake.h>\";\n"
        "#include_next <other.h>\n#include HEADER\n")) {
        CHECK(result->include_count == 4);
        CHECK(strcmp(result->headers[0], "<stdio.h>") == 0);
        CHECK(strcmp(result->headers[1], "\"my header.h\"") == 0);
        CHECK(strcmp(result->headers[2], "<int.h>") == 0);
        CHECK(strcmp(result->headers[3], "HEADER") == 0);
        CHECK(count(result, "int") == 0);
    }
    if (load_fixture(result, "print integer int2 _int int 1int 0xfor 1e+int; return return")) {
        size_t order[KEYWORD_COUNT];
        CHECK(result->total_keywords == 3);
        keyword_order(result->keyword_counts, order);
        CHECK(strcmp(c_keywords[order[0]], "return") == 0);
        CHECK(strcmp(c_keywords[order[1]], "int") == 0);
    }
    {
        char all[1024] = "";
        size_t i, order[KEYWORD_COUNT];
        for (i = 0; i < KEYWORD_COUNT; ++i) {
            strcat(all, c_keywords[i]);
            strcat(all, " ");
        }
        if (load_fixture(result, all)) {
            CHECK(result->total_keywords == 44);
            for (i = 0; i < KEYWORD_COUNT; ++i) CHECK(result->keyword_counts[i] == 1);
            keyword_order(result->keyword_counts, order);
            for (i = 1; i < KEYWORD_COUNT; ++i)
                CHECK(strcmp(c_keywords[order[i - 1]], c_keywords[order[i]]) < 0);
        }
    }
}

static void test_long_lines_and_errors(Analysis *result)
{
    char error[256];
    const size_t length = 100000;
    char *long_line = malloc(length + 1);
    CHECK(long_line != NULL);
    if (long_line) {
        memset(long_line, 'x', length);
        long_line[length] = '\0';
        if (load_fixture(result, long_line)) {
            expect_lines(result, 1, 1, 0, 0);
            CHECK(result->longest_length == length);
            CHECK(result->total_characters == length);
            CHECK(strcmp(result->longest_line, long_line) == 0);
            CHECK(result->total_keywords == 0);
        }
        free(long_line);
    }
    CHECK(has_extension("PATH WITH SPACE.C", ".c"));
    CHECK(!has_extension("x.c.txt", ".c"));
    CHECK(!has_extension(NULL, ".c"));
    CHECK(!analyze_file("build/nonexistent-directory/missing.c", result, error, sizeof error));
    CHECK(error[0] != '\0');
    CHECK(!analyze_file("not-source.txt", result, error, sizeof error));
    if (load_fixture(result, "int preserved;")) {
        CHECK(!analyze_file("missing.txt", result, NULL, 0));
        CHECK(result->total_keywords == 1);
        CHECK(strcmp(result->longest_line, "int preserved;") == 0);
        CHECK(write_fixture("x\0y", 3));
        CHECK(!analyze_file(fixture, result, error, sizeof error));
        CHECK(strstr(error, "NUL") != NULL);
        CHECK(result->total_keywords == 1);
    }
}

static void test_reports(Analysis *result)
{
    const char *destination = "build/test report.txt";
    char error[256], buffer[8192];
    FILE *file;
    size_t length;
    remove(destination);
    if (!load_fixture(result, "#include <stdio.h>\nint main(void) { return 0; }\n")) return;
    CHECK(!export_report(fixture, result, error, sizeof error));
    CHECK(export_report(destination, result, error, sizeof error));
    CHECK(!export_report(destination, result, error, sizeof error));
    CHECK(!export_report("build/missing-folder/report.txt", result, error, sizeof error));
    file = fopen(destination, "rb");
    CHECK(file != NULL);
    if (file) {
        length = fread(buffer, 1, sizeof buffer - 1, file);
        buffer[length] = '\0';
        CHECK(strstr(buffer, "Source File") != NULL);
        CHECK(strstr(buffer, "Analysis Time") != NULL);
        CHECK(strstr(buffer, "<stdio.h>") != NULL);
        CHECK(strstr(buffer, "ALL DETECTED C11 KEYWORDS") != NULL);
        CHECK(strstr(buffer, "100.00%") != NULL);
        CHECK(strstr(buffer, "int main(void) { return 0; }") != NULL);
        CHECK(!ferror(file));
        CHECK(fclose(file) == 0);
    }
    remove(destination);
    if (load_fixture(result, "")) {
        file = tmpfile();
        CHECK(file != NULL);
        if (file) {
            print_report(file, result, 0);
            rewind(file);
            length = fread(buffer, 1, sizeof buffer - 1, file);
            buffer[length] = '\0';
            CHECK(strstr(buffer, "0.00%") != NULL);
            CHECK(strstr(buffer, "(empty file)") != NULL);
            CHECK(strstr(buffer, "No C11 keywords detected") != NULL);
            CHECK(fclose(file) == 0);
        }
    }
}

static void test_samples(Analysis *result)
{
    char error[256];
    int ok = analyze_file("samples/sample.c", result, error, sizeof error);
    CHECK(ok);
    if (ok) {
        expect_lines(result, 12, 10, 1, 1);
        CHECK(result->total_keywords == 6);
        CHECK(result->single_comments == 1);
        CHECK(result->block_comments == 1);
    }
    ok = analyze_file("samples/comments_test.c", result, error, sizeof error);
    CHECK(ok);
    if (ok) {
        expect_lines(result, 14, 9, 4, 1);
        CHECK(result->total_keywords == 8);
        CHECK(result->single_comments == 1);
        CHECK(result->block_comments == 3);
    }
    ok = analyze_file("samples/empty.c", result, error, sizeof error);
    CHECK(ok);
    if (ok) expect_lines(result, 0, 0, 0, 0);
}

/* Exercise the real menu through redirected standard input and output. */
static void test_menu(void)
{
    FILE *file;
    char output[32768];
    size_t length;
    int status;
    const char *input_path = "build/menu-input.txt";
    const char *output_path = "build/menu-output.txt";
    const char *report_path = "build/menu-report.txt";
    remove(report_path);
    {
        const char *source = "int main(void) { return 0; }\n";
        CHECK(write_fixture(source, strlen(source)));
    }
    file = fopen(input_path, "w");
    CHECK(file != NULL);
    if (!file) return;
    fputs("2\n3\n4\ninvalid\n5\n1\n\"build/test fixture.c\"\n"
          "1\nmissing.txt\n2\n3\n4\nbuild/menu-report.txt\n"
          "4\nbuild/menu-report.txt\n1\nsamples/empty.c\n0\n", file);
    CHECK(fclose(file) == 0);
#ifdef _WIN32
    status = system("build\\codelens.exe < build/menu-input.txt > build/menu-output.txt");
#else
    status = system("./build/codelens < build/menu-input.txt > build/menu-output.txt");
#endif
    CHECK(status == 0);
    file = fopen(output_path, "rb");
    CHECK(file != NULL);
    if (file) {
        length = fread(output, 1, sizeof output - 1, file);
        output[length] = '\0';
        CHECK(strstr(output, "Please analyze a C source file first.") != NULL);
        CHECK(strstr(output, "Please enter one number from 0 to 5.") != NULL);
        CHECK(strstr(output, "An MCA academic project") != NULL);
        CHECK(strstr(output, "Analysis failed:") != NULL);
        CHECK(strstr(output, "Report exported successfully.") != NULL);
        CHECK(strstr(output, "Export failed:") != NULL);
        CHECK(strstr(output, "(empty file)") != NULL);
        CHECK(strstr(output, "Thank you for using CodeLens.") != NULL);
        CHECK(fclose(file) == 0);
    }
    file = fopen(report_path, "rb");
    CHECK(file != NULL);
    if (file) CHECK(fclose(file) == 0);
    remove(input_path);
    remove(output_path);
    remove(report_path);
}

int main(void)
{
    Analysis result;
    analysis_init(&result);
    test_lines_and_comments(&result);
    test_literals_keywords_and_headers(&result);
    test_long_lines_and_errors(&result);
    test_reports(&result);
    test_samples(&result);
    test_menu();
    analysis_free(&result);
    CHECK(result.source_path == NULL);
    analysis_free(&result);
    remove(fixture);
    printf("%d checks, %d failures\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
