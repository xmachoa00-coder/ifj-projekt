/*
 * Project: IFJ26 compiler
 * File: scanner.c
 * Description: lexical analyzer
 * Authors: Petra Továrková (xtovarp00)
 */

#include "scanner.h"
#include "error.h" // error_exit

#include <stdlib.h> //for malloc, free
#include <string.h> // for strlen, strcpy, strcmp
#include <ctype.h> // for isalpha, isdigit

#define QUEUE_SIZE 8 // size of token queue for scanner_peek

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} Buffer;

typedef struct {
    const char *word;
    TokenType type;    
} Keyword;


typedef enum {
    STATE_START, // new token
    STATE_IDENTIFIER, // middle of identifier
    STATE_NUMBER, // nebo STATE_INT, STATE_DOUBLE
    STATE_STRING,
    STATE_COMMENT,
} State;


static const Keyword keywords[] = {
    {"def", TOKEN_KW_DEF},       
    {"val", TOKEN_KW_VAL},
    {"var", TOKEN_KW_VAR},       
    {"import", TOKEN_KW_IMPORT},
    {"return", TOKEN_KW_RETURN}, 
    {"if", TOKEN_KW_IF},
    {"else", TOKEN_KW_ELSE},     
    {"while", TOKEN_KW_WHILE},
    {"do", TOKEN_KW_DO},         
    {"then", TOKEN_KW_THEN},
    {"Int", TOKEN_KW_INT},       
    {"Double", TOKEN_KW_DOUBLE},
    {"String", TOKEN_KW_STRING}, 
    {"Unit", TOKEN_KW_UNIT},
    {"true", TOKEN_KW_TRUE},     
    {"false", TOKEN_KW_FALSE},
    {"Boolean", TOKEN_KW_BOOLEAN}, 
    {"List", TOKEN_KW_LIST},
    {"for", TOKEN_KW_FOR},
};

/* scanner state */
static FILE *input;
static int line = 1;
static bool nl_before_flag = false;

static Token queue[QUEUE_SIZE];
static int queue_count = 0;

/* returns next character from input or EOF */
static int next_char(void) {
    int c = getc(input);
    if (c == '\n') {
        line++;
    }
    return c;
}

/* return character to input stream */
static void unget_char(int c) {
    if (c == EOF) {
        return;
    }
    if (c == '\n') {
        line--;
    }
    ungetc(c, input);
}


/* initializes dynamic character buffer */
static void buffer_init(Buffer *b) {
    b->capacity = 16;
    b->length = 0;
    b->data = malloc(b->capacity);
    if (b->data == NULL) {
        error_exit(ERR_INTERNAL, line, "out of memory");
    }
    b->data[0] = '\0';
}

/* appends character to dynamic buffer */
static void buffer_append(Buffer *b, char c) {
    if (b->length + 1 >= b->capacity) {
        size_t new_capacity = b->capacity * 2;
        char *tmp = realloc(b->data, new_capacity);
        if (tmp == NULL) {
            free(b->data);
            b->data = NULL;
            error_exit(ERR_INTERNAL, line, "out of memory");
        }
        b->data = tmp;
        b->capacity = new_capacity;
    }
    b->data[b->length++] = c;
    b->data[b->length] = '\0';
}


/* release the buffer */
static void buffer_free(Buffer *b) {
    free(b->data);
    b->data = NULL;
    b->length = 0;
    b->capacity = 0;
}


/*creat copy to the string */
static char *copy_string(const char *text) {
    size_t length = strlen(text);
    char *copy = malloc(length + 1);
    if (copy == NULL) {
        error_exit(ERR_INTERNAL, line, "out of memory");
    }
    memcpy(copy, text, length + 1);
    return copy;
}


/*find out if a string is keyword */
static TokenType lookup_keyword(const char *text) {
    for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++) {
        if (strcmp(text, keywords[i].word) == 0) {
            return keywords[i].type;
        }
    }
    return TOKEN_IDENTIFIER;
}


/*create token with type and line number */
static Token make_token(TokenType type) {
    Token token = {0};
    token.type = type;
    token.line = line;
    token.nl_before = nl_before_flag;
    nl_before_flag = false;
    return token;
}

/* reads one token from input */
static Token scan_token(void) {
    Buffer buffer;
    buffer_init(&buffer);

    // read characters and build token
    while (1) {
        int c = next_char();
        // skip whitespace and remember newlines
        if (isspace(c)) {
            if (c == '\n') {
                nl_before_flag = true;
            }
            continue;
        }

        if (c == EOF) {
            buffer_free(&buffer);
            return make_token(TOKEN_EOF);
        }

        //skip comments
        if (c == '/') {
            int next = next_char();
            if (next == '/') {
                // single-line comment, skip until newline or EOF
                while (c != '\n' && c != EOF) {
                    c = next_char();
                }
                if (c == '\n') {
                    nl_before_flag = true;
                }
                continue;
            } else {
                unget_char(next);
                buffer_free(&buffer);
                return make_token(TOKEN_DIVIDE);
            }
        }

        
        
        /* Identifiers and keywords. */
        if (isalpha((unsigned char)c) || c == '_') {
            buffer_append(&buffer, (char)c);

            while ((c = next_char()) != EOF &&
                (isalnum((unsigned char)c) || c == '_')) {
                buffer_append(&buffer, (char)c);
            }

            unget_char(c);

            TokenType type = lookup_keyword(buffer.data);
            Token token = make_token(type);

            token.string_value = copy_string(buffer.data);
            buffer_free(&buffer);

            return token;
        }

        /* Integer and basic decimal literals. */
        if (isdigit((unsigned char)c)) {
            bool is_double = false;
            buffer_append(&buffer, (char)c);

            while ((c = next_char()) != EOF &&
                isdigit((unsigned char)c)) {
                buffer_append(&buffer, (char)c);
            }

            if (c == '.') {
                is_double = true;
                buffer_append(&buffer, '.');

                c = next_char();

                if (c == EOF || !isdigit((unsigned char)c)) {
                    buffer_free(&buffer);
                    error_exit(ERR_LEX, line, "invalid numeric literal");
                }

                do {
                    buffer_append(&buffer, (char)c);
                    c = next_char();
                } while (c != EOF && isdigit((unsigned char)c));
            }

            unget_char(c);

            Token token = make_token(
                is_double ? TOKEN_DOUBLE_LITERAL : TOKEN_INT_LITERAL
            );

            if (is_double) {
                token.double_value = strtod(buffer.data, NULL);
            } else {
                token.integer_value = strtoll(buffer.data, NULL, 10);
            }

            token.string_value = copy_string(buffer.data);
            buffer_free(&buffer);

            return token;
        }

        /* String literals. */
        if (c == '"') {
            while (1) {
                c = next_char();

                if (c == EOF || c == '\n') {
                    buffer_free(&buffer);
                    error_exit(ERR_LEX, line, "unterminated string literal");
                }

                if (c == '"') {
                    break;
                }

                buffer_append(&buffer, (char)c);
            }

            Token token = make_token(TOKEN_STRING_LITERAL);
            token.string_value = copy_string(buffer.data);

            buffer_free(&buffer);
            return token;
        }

        /* single-character and multi-character operators. */
        TokenType type;
        int next;

        switch (c) {
            case '+':
                next = next_char();
                if (next == '+') {
                    type = TOKEN_CONCAT;
                } else {
                    unget_char(next);
                    type = TOKEN_PLUS;
                }
                break;

            case '-':
                type = TOKEN_MINUS;
                break;

            case '*':
                type = TOKEN_MULTIPLY;
                break;

            case '(':
                type = TOKEN_LPARENTH;
                break;

            case ')':
                type = TOKEN_RPARENTH;
                break;

            case '{':
                type = TOKEN_LBRACE;
                break;

            case '}':
                type = TOKEN_RBRACE;
                break;

            case '[':
                type = TOKEN_LBRACKET;
                break;

            case ']':
                type = TOKEN_RBRACKET;
                break;

            case ',':
                type = TOKEN_COMMA;
                break;

            case ';':
                type = TOKEN_SEMICOLON;
                break;

            case ':':
                type = TOKEN_COLON;
                break;

            case '.':
                type = TOKEN_DOT;
                break;

            case '=':
                next = next_char();
                if (next == '=') {
                    type = TOKEN_EQ;
                } else if (next == '>') {
                    type = TOKEN_ARROW;
                } else {
                    unget_char(next);
                    type = TOKEN_ASSIGN;
                }
                break;

            case '<':
                next = next_char();
                if (next == '=') {
                    type = TOKEN_LE;
                } else if (next == '-') {
                    type = TOKEN_LARROW;
                } else {
                    unget_char(next);
                    type = TOKEN_LT;
                }
                break;

            case '>':
                next = next_char();
                if (next == '=') {
                    type = TOKEN_GE;
                } else {
                    unget_char(next);
                    type = TOKEN_GT;
                }
                break;

            case '!':
                next = next_char();
                if (next == '=') {
                    type = TOKEN_NE;
                } else {
                    unget_char(next);
                    type = TOKEN_NOT;
                }
                break;

            case '&':
                next = next_char();
                if (next == '&') {
                    type = TOKEN_AND;
                } else {
                    unget_char(next);
                    buffer_free(&buffer);
                    error_exit(ERR_LEX, line, "unexpected character '&'");
                }
                break;

            case '|':
                next = next_char();
                if (next == '|') {
                    type = TOKEN_OR;
                } else {
                    unget_char(next);
                    buffer_free(&buffer);
                    error_exit(ERR_LEX, line, "unexpected character '|'");
                }
                break;

            case '@':
                next = next_char();
                if (next == 'm') {
                    int expected[] = {'a', 'i', 'n'};
                    bool matches = true;

                    for (size_t i = 0; i < 3; i++) {
                        if (next_char() != expected[i]) {
                            matches = false;
                            break;
                        }
                    }

                    if (matches) {
                        int after = next_char();

                        if (after != EOF &&
                            (isalnum((unsigned char)after) ||
                            after == '_')) {
                            matches = false;
                        }

                        unget_char(after);
                    }

                    if (matches) {
                        buffer_free(&buffer);
                        return make_token(TOKEN_ATMAIN);
                    }
                }

                buffer_free(&buffer);
                error_exit(ERR_LEX, line, "invalid '@' token");

            default:
                buffer_free(&buffer);
                error_exit(ERR_LEX, line, "unexpected character");
        }

        buffer_free(&buffer);
        return make_token(type);
    }

}

/* Initialize or reset the scanner. */
void scanner_init(FILE *in)
{
input = in;
line = 1;
nl_before_flag = false;

/* Clear the queue before starting a new scan. */
for (int i = 0; i < queue_count; i++) {
    token_free(&queue[i]);
}

queue_count = 0;

}
              


Token scanner_peek(int n) {
    if (n < 0 || n >= QUEUE_SIZE) {
        error_exit(ERR_INTERNAL, line, "peek out of range");
    }
    while (queue_count <= n) {
        queue[queue_count++] = scan_token();
    }
    return queue[n];
}


/* return the next token from the queue */
Token get_next_token(void) {
    Token token = scanner_peek(0);
    for (int i = 1; i < queue_count; i++) {
        queue[i - 1] = queue[i];
    }
    queue_count--;
    return token;
}


void token_free(Token *token) {
    if (token != NULL) {
        free(token->string_value);
        token->string_value = NULL;
    }
}

    