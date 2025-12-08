// test_char.c
#include <lex_parser.h>
#include <utest/acutest.h>

cbool check_char(const char *str, int expect, int *output) {
    log_set_level(&__default_logger_root, 0);
    core_pos_t pos = core_pos_init();
    core_mem_probe_stream_t mem_stream;
    core_probe_stream_t *stream =
        core_mem_probe_stream_init(&mem_stream, str, smcc_strlen(str), false);
    *output = lex_parse_char(stream, &pos);
    return *output == expect;
}

#define CHECK_CHAR_VALID(str, expect)                                          \
    do {                                                                       \
        int _output;                                                           \
        cbool ret = check_char(str, expect, &_output);                         \
        TEST_CHECK(ret == true);                                               \
    } while (0)

#define CHECK_CHAR_INVALID(str)                                                \
    do {                                                                       \
        int _output;                                                           \
        check_char(str, core_stream_eof, &_output);                            \
        TEST_CHECK(_output == core_stream_eof);                                \
    } while (0)

void test_simple_char(void) {
    TEST_CASE("simple chars");
    CHECK_CHAR_VALID("'a'", 'a');
    CHECK_CHAR_VALID("'Z'", 'Z');
    CHECK_CHAR_VALID("'0'", '0');
    CHECK_CHAR_VALID("' '", ' ');
}

void test_escape_char(void) {
    TEST_CASE("escape chars");
    CHECK_CHAR_VALID("'\\n'", '\n');
    CHECK_CHAR_VALID("'\\t'", '\t');
    CHECK_CHAR_VALID("'\\r'", '\r');
    CHECK_CHAR_VALID("'\\\\'", '\\');
    CHECK_CHAR_VALID("'\\''", '\'');
    CHECK_CHAR_VALID("'\\\"'", '\"');
}

void test_invalid_char(void) {
    TEST_CASE("invalid chars");
    CHECK_CHAR_INVALID("'");
    CHECK_CHAR_INVALID("''");
    CHECK_CHAR_INVALID("'ab'");
    CHECK_CHAR_INVALID("'\\'");
}

TEST_LIST = {
    {"test_simple_char", test_simple_char},
    {"test_escape_char", test_escape_char},
    {"test_invalid_char", test_invalid_char},
    {NULL, NULL},
};
