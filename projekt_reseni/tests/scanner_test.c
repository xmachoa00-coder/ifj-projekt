/*
 * Project: IFJ26 compiler
 * File: test_scanner.c
 * Description: scanner tests
 * Authors: Petra Továrková (xtovarp00)
 *
 * AI-assisted (LLM used for test case generation and refactoring).
 */

#include "../src/error.h"
#include "../src/scanner.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

_Noreturn void error_exit(ErrorCode error_code, int line, const char *message)
{
    (void)line;
    (void)message;
    _Exit(20 + error_code);
}

static FILE *make_input(const char *source)
{
    FILE *file = tmpfile();
    assert(file != NULL);
    assert(fwrite(source, 1, strlen(source), file) == strlen(source));
    rewind(file);
    scanner_init(file);
    return file;
}

static Token next_type(TokenType type)
{
    Token token = get_next_token();
    if (token.type != type) {
        fprintf(stderr, "Expected token %d, got %d on line %d\n",
                type, token.type, token.line);
        abort();
    }
    return token;
}

static void expect_value(TokenType type, const char *value)
{
    Token token = next_type(type);
    assert(token.string_value != NULL);
    assert(strcmp(token.string_value, value) == 0);
    token_free(&token);
}

static void expect_end(void)
{
    Token token = next_type(TOKEN_EOF);
    token_free(&token);
}

static void test_keywords_and_identifiers(void)
{
    const char *source =
        "def val var import return if else while do then "
        "Int Double String Unit true false Boolean List for "
        "case class extension match type name_1 _name\n";
    TokenType expected[] = {
        TOKEN_KW_DEF, TOKEN_KW_VAL, TOKEN_KW_VAR, TOKEN_KW_IMPORT,
        TOKEN_KW_RETURN, TOKEN_KW_IF, TOKEN_KW_ELSE, TOKEN_KW_WHILE,
        TOKEN_KW_DO, TOKEN_KW_THEN, TOKEN_KW_INT, TOKEN_KW_DOUBLE,
        TOKEN_KW_STRING, TOKEN_KW_UNIT, TOKEN_KW_TRUE, TOKEN_KW_FALSE,
        TOKEN_KW_BOOLEAN, TOKEN_KW_LIST, TOKEN_KW_FOR, TOKEN_KW_CASE,
        TOKEN_KW_CLASS, TOKEN_KW_EXTENSION, TOKEN_KW_MATCH, TOKEN_KW_TYPE,
        TOKEN_IDENTIFIER, TOKEN_IDENTIFIER, TOKEN_EOL, TOKEN_EOF
    };
    FILE *file = make_input(source);

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        Token token = next_type(expected[i]);
        if (expected[i] == TOKEN_IDENTIFIER) {
            assert(token.string_value != NULL);
        }
        token_free(&token);
    }
    fclose(file);
}

static void test_operators(void)
{
    const char *source = "+ ++ - * / = == => < <= <- > >= ! != && || "
                         "@main . , : ; ( ) [ ]\n";
    TokenType expected[] = {
        TOKEN_PLUS, TOKEN_CONCAT, TOKEN_MINUS, TOKEN_MULTIPLY, TOKEN_DIVIDE,
        TOKEN_ASSIGN, TOKEN_EQ, TOKEN_ARROW, TOKEN_LT, TOKEN_LE, TOKEN_LARROW,
        TOKEN_GT, TOKEN_GE, TOKEN_NOT, TOKEN_NE, TOKEN_AND, TOKEN_OR,
        TOKEN_ATMAIN, TOKEN_DOT, TOKEN_COMMA, TOKEN_COLON, TOKEN_SEMICOLON,
        TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_LBRACKET, TOKEN_RBRACKET,
        TOKEN_EOL, TOKEN_EOF
    };
    FILE *file = make_input(source);

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        Token token = next_type(expected[i]);
        token_free(&token);
    }
    fclose(file);
}

static void test_numbers(void)
{
    FILE *file = make_input("0 1 12_345 12.5 1e3 1.2e-3d 42.0D\n");
    Token token;

    token = next_type(TOKEN_INT_LITERAL);
    assert(token.integer_value == 0);
    token_free(&token);

    token = next_type(TOKEN_INT_LITERAL);
    assert(token.integer_value == 1);
    token_free(&token);

    token = next_type(TOKEN_INT_LITERAL);
    assert(token.integer_value == 12345);
    token_free(&token);

    token = next_type(TOKEN_DOUBLE_LITERAL);
    assert(token.double_value > 12.499999 && token.double_value < 12.500001);
    token_free(&token);

    token = next_type(TOKEN_DOUBLE_LITERAL);
    assert(token.double_value > 999.999 && token.double_value < 1000.001);
    token_free(&token);

    token = next_type(TOKEN_DOUBLE_LITERAL);
    assert(token.double_value > 0.001199 && token.double_value < 0.001201);
    token_free(&token);

    token = next_type(TOKEN_DOUBLE_LITERAL);
    assert(token.double_value > 41.999999 && token.double_value < 42.000001);
    token_free(&token);

    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);
}

static void test_dot_after_integer(void)
{
    FILE *file = make_input("1.toString\n");
    Token token = next_type(TOKEN_INT_LITERAL);
    assert(token.integer_value == 1);
    token_free(&token);
    next_type(TOKEN_DOT);
    expect_value(TOKEN_IDENTIFIER, "toString");
    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);
}

static void test_strings(void)
{
    FILE *file = make_input("\"\" \"hello\" \"a\\nb\\t\\\\\\\"c\" \"\"\"multi\nline\"\"\"\n");
    expect_value(TOKEN_STRING_LITERAL, "");
    expect_value(TOKEN_STRING_LITERAL, "hello");
    expect_value(TOKEN_STRING_LITERAL, "a\nb\t\\\"c");
    expect_value(TOKEN_STRING_LITERAL, "multi\nline");
    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);
}

static void test_comments(void)
{
    FILE *file = make_input("a // line comment\n/* outer /* inner */ end */b\n");
    expect_value(TOKEN_IDENTIFIER, "a");
    next_type(TOKEN_EOL);
    expect_value(TOKEN_IDENTIFIER, "b");
    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);
}

static void test_indentation(void)
{
    FILE *file = make_input("def f() =\n    val x = 1\n    return x\n");
    TokenType expected[] = {
        TOKEN_KW_DEF, TOKEN_IDENTIFIER, TOKEN_LPAREN, TOKEN_RPAREN,
        TOKEN_ASSIGN, TOKEN_EOL, TOKEN_INDENT, TOKEN_KW_VAL,
        TOKEN_IDENTIFIER, TOKEN_ASSIGN, TOKEN_INT_LITERAL, TOKEN_EOL,
        TOKEN_KW_RETURN, TOKEN_IDENTIFIER, TOKEN_EOL, TOKEN_DEDENT,
        TOKEN_EOF
    };

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        Token token = next_type(expected[i]);
        token_free(&token);
    }
    fclose(file);
}

static void test_nested_dedent(void)
{
    FILE *file = make_input("a\n    b\n        c\nx\n");
    TokenType expected[] = {
        TOKEN_IDENTIFIER, TOKEN_EOL,
        TOKEN_INDENT, TOKEN_IDENTIFIER, TOKEN_EOL,
        TOKEN_INDENT, TOKEN_IDENTIFIER, TOKEN_EOL,
        TOKEN_DEDENT, TOKEN_DEDENT, TOKEN_IDENTIFIER, TOKEN_EOL,
        TOKEN_EOF
    };

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        Token token = next_type(expected[i]);
        token_free(&token);
    }
    fclose(file);
}

static void test_newlines_in_parentheses(void)
{
    FILE *file = make_input("f(\n  1,\n  2\n)\nx\n");
    Token token;

    expect_value(TOKEN_IDENTIFIER, "f");
    next_type(TOKEN_LPAREN);

    token = next_type(TOKEN_INT_LITERAL);
    assert(token.nl_before);
    token_free(&token);

    token = next_type(TOKEN_COMMA);
    token_free(&token);

    token = next_type(TOKEN_INT_LITERAL);
    assert(token.nl_before);
    token_free(&token);

    token = next_type(TOKEN_RPAREN);
    assert(token.nl_before);
    token_free(&token);

    next_type(TOKEN_EOL);
    expect_value(TOKEN_IDENTIFIER, "x");
    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);
}

static void test_peek_and_reset(void)
{
    FILE *file = make_input("alpha + beta\n");
    Token token = scanner_peek(0);
    assert(token.type == TOKEN_IDENTIFIER);
    assert(strcmp(token.string_value, "alpha") == 0);

    token = scanner_peek(1);
    assert(token.type == TOKEN_PLUS);

    expect_value(TOKEN_IDENTIFIER, "alpha");
    next_type(TOKEN_PLUS);
    expect_value(TOKEN_IDENTIFIER, "beta");
    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);

    file = make_input("42\n");
    token = next_type(TOKEN_INT_LITERAL);
    assert(token.integer_value == 42);
    token_free(&token);
    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);
}


static void test_eof_without_newline(void)
{
    FILE *file = make_input("value");
    expect_value(TOKEN_IDENTIFIER, "value");
    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);
}

static void test_blank_and_comment_lines(void)
{
    FILE *file = make_input("\n// comment\n\nvalue\n");
    expect_value(TOKEN_IDENTIFIER, "value");
    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);
}

static void test_line_numbers(void)
{
    FILE *file = make_input("first\nsecond\n");
    Token token = next_type(TOKEN_IDENTIFIER);
    assert(token.line == 1);
    token_free(&token);

    token = next_type(TOKEN_EOL);
    assert(token.line == 1);
    token_free(&token);

    token = next_type(TOKEN_IDENTIFIER);
    assert(token.line == 2);
    token_free(&token);

    token = next_type(TOKEN_EOL);
    assert(token.line == 2);
    token_free(&token);

    expect_end();
    fclose(file);
}

static void expect_lex_error(const char *source)
{
    pid_t pid = fork();
    assert(pid >= 0);

    if (pid == 0) {
        FILE *file = tmpfile();
        if (file == NULL) {
            _Exit(2);
        }
        fwrite(source, 1, strlen(source), file);
        rewind(file);
        scanner_init(file);
        while (get_next_token().type != TOKEN_EOF) {
        }
        _Exit(0);
    }

    int status;
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == 20 + ERR_LEXICAL);
}

static void test_underscore_and_multiline_quotes(void)
{
    FILE *file = make_input("_ \"\"\"\"quoted\"\"\"\"\n");
    Token token = next_type(TOKEN_UNDERSCORE);
    token_free(&token);

    expect_value(TOKEN_STRING_LITERAL, "\"quoted\"");
    next_type(TOKEN_EOL);
    expect_end();
    fclose(file);
}

static void test_cleanup_with_peek(void)
{
    FILE *file = make_input("first_id second_id third_id\n");
    Token peeked = scanner_peek(2);
    assert(peeked.type == TOKEN_IDENTIFIER);
    assert(strcmp(peeked.string_value, "third_id") == 0);

    scanner_cleanup();
    fclose(file);
}

static void test_invalid_inputs(void)
{
    expect_lex_error("012\n");
    expect_lex_error("1_\n");
    expect_lex_error("5d\n");
    expect_lex_error("12.5f\n");
    expect_lex_error("9223372036854775808\n");
    expect_lex_error("1e9999\n");
    expect_lex_error("1e+\n");
    expect_lex_error("\"unterminated\n");
    expect_lex_error("\"bad\\qescape\"\n");
    expect_lex_error("\"raw\ttab\"\n");
    expect_lex_error("/* unterminated");
    expect_lex_error("a /* multi\nline */ b\n");
    expect_lex_error("/* multi\nline */ b\n");
    expect_lex_error("&\n");
    expect_lex_error("|\n");
    expect_lex_error("@other\n");
    expect_lex_error("a\n\tb\n");
    expect_lex_error("f(\n\t1)\n");
    expect_lex_error("a\n    b\n  c\n");
}

int main(void)
{
    test_keywords_and_identifiers();
    test_operators();
    test_numbers();
    test_dot_after_integer();
    test_strings();
    test_comments();
    test_indentation();
    test_nested_dedent();
    test_newlines_in_parentheses();
    test_peek_and_reset();
    test_eof_without_newline();
    test_blank_and_comment_lines();
    test_line_numbers();
    test_underscore_and_multiline_quotes();
    test_cleanup_with_peek();
    test_invalid_inputs();

    puts("All scanner tests passed.");
    return 0;
}
