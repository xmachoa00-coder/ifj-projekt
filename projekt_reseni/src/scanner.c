/*
 * Project: IFJ26 compiler
 * File: scanner.c
 * Description: lexical analyzer
 * Authors: Petra Továrková (xtovarp00)
 */

#include "scanner.h"
#include "error.h" // error_exit

#include <ctype.h> // for isalpha, isdigit
#include <errno.h>
#include <stdlib.h> //for malloc, free
#include <string.h> // for strlen, strcpy, strcmp

#define QUEUE_SIZE 8   // size of token queue for scanner_peek
#define MAX_INDENT 256 // maximum depth of indentation blocks
#define PUSHBACK_SIZE                                                          \
  4 // maximum characters that can be returned to the input buffer

/**
 * @brief Dynamic character buffer for building identifiers, numbers, and
 * strings.
 */
typedef struct {
  char *data;
  size_t length;
  size_t capacity;
} Buffer;

/**
 * @brief Mapping between a reserved keyword string and its TokenType.
 */
typedef struct {
  const char *word;
  TokenType type;
} Keyword;

static const Keyword keywords[] = {
    {"def", TOKEN_KW_DEF},         {"val", TOKEN_KW_VAL},
    {"var", TOKEN_KW_VAR},         {"import", TOKEN_KW_IMPORT},
    {"return", TOKEN_KW_RETURN},   {"if", TOKEN_KW_IF},
    {"else", TOKEN_KW_ELSE},       {"while", TOKEN_KW_WHILE},
    {"do", TOKEN_KW_DO},           {"then", TOKEN_KW_THEN},
    {"Int", TOKEN_KW_INT},         {"Double", TOKEN_KW_DOUBLE},
    {"String", TOKEN_KW_STRING},   {"Unit", TOKEN_KW_UNIT},
    {"true", TOKEN_KW_TRUE},       {"false", TOKEN_KW_FALSE},
    {"Boolean", TOKEN_KW_BOOLEAN}, {"List", TOKEN_KW_LIST},
    {"for", TOKEN_KW_FOR},         {"case", TOKEN_KW_CASE},
    {"class", TOKEN_KW_CLASS},     {"extension", TOKEN_KW_EXTENSION},
    {"match", TOKEN_KW_MATCH},     {"type", TOKEN_KW_TYPE},
};

/* scanner state */
static FILE *input;
static bool eof_seen;
static int line;
static int token_line;
static int pushback[PUSHBACK_SIZE];
static int pushback_count;
static bool nl_before_flag; // newline was skipped inside parentheses
static bool at_line_start;  // next char starts a new logical line
static bool last_was_eol;   // last token was EOL/INDENT/DEDENT

static int indent_stack[MAX_INDENT];
static int indent_top;
static int pending_dedents;
static int paren_depth;

static Token queue[QUEUE_SIZE];
static int queue_count;

/**
 * @brief Reads the next character from pushback buffer or input stream.
 */
static int next_char(void) {
  int c;
  if (pushback_count > 0) {
    pushback_count--;
    c = pushback[pushback_count];
  } else if (eof_seen) {
    c = EOF;
  } else {
    c = getc(input);
    if (c == EOF) {
      eof_seen = true;
    }
  }
  if (c == '\n') {
    line++;
  }
  return c;
}

/**
 * @brief Pushes a character back into the input buffer and adjusts line countt.
 */
static void unget_char(int c) {
  if (c == EOF) {
    return;
  }
  if (c == '\n') {
    line--;
  }
  if (pushback_count >= PUSHBACK_SIZE) {
    error_exit(ERR_INTERNAL, line, "pushback overflow");
  }
  pushback[pushback_count] = c;
  pushback_count++;
}

/**
 * @brief Initializes a dynamic character buffer.
 */
static void buffer_init(Buffer *b) {
  b->capacity = 16;
  b->length = 0;
  b->data = malloc(b->capacity);
  if (b->data == NULL) {
    error_exit(ERR_INTERNAL, line, "out of memory");
  }
  b->data[0] = '\0';
}

/**
 * @brief Appends a character to a dynamic buffer, resize it if needed.
 */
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
  b->data[b->length] = c;
  b->length++;
  b->data[b->length] = '\0';
}

/**
 * @brief Releases memory held by a dynamic buffer.
 */
static void buffer_free(Buffer *b) {
  free(b->data);
  b->data = NULL;
  b->length = 0;
  b->capacity = 0;
}

/**
 * @brief Allocates and returns a duplicate of  string.
 */
static char *copy_string(const char *text) {
  size_t length = strlen(text);
  char *copy = malloc(length + 1);
  if (copy == NULL) {
    error_exit(ERR_INTERNAL, line, "out of memory");
  }
  memcpy(copy, text, length + 1);
  return copy;
}

/**
 * @brief Checks if test maches a reserved keyword; otherwise returns
 * TOKEN_IDENTIFIER.
 */
static TokenType lookup_keyword(const char *text) {
  for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++) {
    if (strcmp(text, keywords[i].word) == 0) {
      return keywords[i].type;
    }
  }
  return TOKEN_IDENTIFIER;
}

/**
 * @brief create a token with type and current line number.
 */
static Token make_token(TokenType type) {
  Token token = {0};
  token.type = type;
  token.line = token_line;
  token.nl_before = nl_before_flag;
  nl_before_flag = false;
  last_was_eol =
      (type == TOKEN_EOL || type == TOKEN_INDENT || type == TOKEN_DEDENT);
  return token;
}

/**
 * @brief Skips block comment and reports if it spanned lines.
 */
static bool skip_block_comment(void) {
  int depth = 1;
  bool had_newline = false;
  while (depth > 0) {
    int c = next_char();
    if (c == EOF) {
      error_exit(ERR_LEXICAL, line, "unterminated block comment");
    }
    if (c == '\n') {
      had_newline = true;
    } else if (c == '/') {
      int n = next_char();
      if (n == '*') {
        depth++;
      } else {
        unget_char(n);
      }
    } else if (c == '*') {
      int n = next_char();
      if (n == '/') {
        depth--;
      } else {
        unget_char(n);
      }
    }
  }
  return had_newline;
}

/**
 * @brief Verifies that only whitespace appears after multiline block comment on
 * the closing line.
 */
static void consume_trailing_ws_after_multiline_comment(void) {
  int c = next_char();
  while (c == ' ' || c == '\t' || c == '\r') {
    c = next_char();
  }
  if (c != '\n' && c != EOF) {
    error_exit(ERR_LEXICAL, line,
               "unexpected token after multiline block comment");
  }
  unget_char(c);
}

/**
 * @brief Scans an identifier, keyword or underscore token.
 */
static Token scan_identifier(int c) {
  Buffer buf;
  buffer_init(&buf);
  do {
    buffer_append(&buf, (char)c);
    c = next_char();
  } while (c != EOF && (isalnum((unsigned char)c) || c == '_'));
  unget_char(c);

  if (strcmp(buf.data, "_") == 0) {
    buffer_free(&buf);
    return make_token(TOKEN_UNDERSCORE);
  }

  TokenType type = lookup_keyword(buf.data);
  Token token = make_token(type);
  if (type == TOKEN_IDENTIFIER) {
    token.string_value = copy_string(buf.data);
  }
  buffer_free(&buf);
  return token;
}

/**
 * @brief Reads digits,  '_' is allowed between digits only.
 */
static int read_digits(Buffer *b, int c) {
  for (;;) {
    if (isdigit(c)) {
      buffer_append(b, (char)c);
      c = next_char();
    } else if (c == '_') {
      c = next_char();
      if (!isdigit(c)) {
        error_exit(ERR_LEXICAL, line, "'_' must be followed by a digit");
      }
    } else {
      return c;
    }
  }
}

/**
 * @brief Scans integer or floating-point literal and validates its format and
 * range.
 */
static Token scan_number(int c) {
  Buffer buf;
  buffer_init(&buf);
  bool is_double = false;

  if (c == '0') { /* a non-zero literal must not start with zero */
    int n = next_char();
    if (isdigit(n) || n == '_') {
      error_exit(ERR_LEXICAL, line, "leading zero in number literal");
    }
    unget_char(n);
  }
  c = read_digits(&buf, c);
  if (c == '.') {
    int n = next_char();
    if (isdigit(n)) {
      buffer_append(&buf, '.');
      c = read_digits(&buf, n);
      is_double = true;
    } else {
      unget_char(n);
    }
  }

  if (c == 'e' || c == 'E') { /* exponent part*/
    is_double = true;
    buffer_append(&buf, 'e');
    c = next_char();
    if (c == '+' || c == '-') {
      buffer_append(&buf, (char)c);
      c = next_char();
    }
    if (!isdigit(c)) {
      error_exit(ERR_LEXICAL, line, "exponent needs at least one digit");
    }
    c = read_digits(&buf, c);
  }

  if (is_double && (c == 'd' || c == 'D')) {
    c = next_char();
  }

  if (isalpha((unsigned char)c) || c == '_') {
    error_exit(ERR_LEXICAL, line, "invalid suffix in number literal");
  }
  unget_char(c);

  Token token =
      make_token(is_double ? TOKEN_DOUBLE_LITERAL : TOKEN_INT_LITERAL);
  errno = 0;
  if (is_double) {
    char *end;
    token.double_value = strtod(buf.data, &end);
    if (errno == ERANGE || *end != '\0') {
      error_exit(ERR_LEXICAL, token.line, "double literal out of range");
    }
  } else {
    char *end;
    token.integer_value = strtoll(buf.data, &end, 10);
    if (errno == ERANGE || *end != '\0') {
      error_exit(ERR_LEXICAL, token.line, "integer literal out of range");
    }
  }
  buffer_free(&buf);
  return token;
}

/**
 * @brief Scan a single-line ("...") or raw multi-line ("""...""") string
 * literal.
 */
static Token scan_string(void) {
  Buffer buf;
  buffer_init(&buf);
  int c = next_char();

  if (c == '"') {
    int n = next_char();
    if (n == '"') { /* """ ... """ : everything is taken literally */
      for (;;) {
        c = next_char();
        if (c == EOF) {
          error_exit(ERR_LEXICAL, line, "unterminated multi-line string");
        }
        if ((c < 32 && c != '\n' && c != '\r' && c != '\t') || c > 126) {
          error_exit(ERR_LEXICAL, line,
                     "invalid character in multi-line string");
        }
        if (c == '"') {
          int quotes = 1;
          while (quotes < 3) {
            int q = next_char();
            if (q == '"') {
              quotes++;
            } else {
              unget_char(q);
              break;
            }
          }
          if (quotes == 3) {
            int extra = next_char();
            while (extra == '"') {
              buffer_append(&buf, '"');
              extra = next_char();
            }
            unget_char(extra);
            break;
          }
          for (int i = 0; i < quotes; i++) {
            buffer_append(&buf, '"');
          }
          continue;
        }
        buffer_append(&buf, (char)c);
      }
    } else {
      unget_char(n); /* empty string "" */
    }
  } else {
    unget_char(c);
    for (;;) {
      c = next_char();
      if (c == EOF || c == '\n') {
        error_exit(ERR_LEXICAL, line, "unterminated string literal");
      }
      if (c < 32 || c > 126) {
        error_exit(ERR_LEXICAL, line, "invalid character in string literal");
      }
      if (c == '"') {
        break;
      }
      if (c == '\\') {
        int e = next_char();
        switch (e) {
        case '\\':
          buffer_append(&buf, '\\');
          break;
        case '"':
          buffer_append(&buf, '"');
          break;
        case 'n':
          buffer_append(&buf, '\n');
          break;
        case 'r':
          buffer_append(&buf, '\r');
          break;
        case 't':
          buffer_append(&buf, '\t');
          break;
        default:
          error_exit(ERR_LEXICAL, line, "invalid escape sequence");
        }
      } else {
        buffer_append(&buf, (char)c);
      }
    }
  }

  Token token = make_token(TOKEN_STRING_LITERAL);
  token.string_value = copy_string(buf.data);
  buffer_free(&buf);
  return token;
}

/**
 * @brief Scans single-character or multi-character operators,.. and @main.
 */
static Token scan_operator(int c) {
  TokenType type;
  int n;

  switch (c) {
  case '+':
    n = next_char();
    if (n == '+') {
      type = TOKEN_CONCAT;
    } else {
      unget_char(n);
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
    paren_depth++;
    type = TOKEN_LPAREN;
    break;
  case ')':
    if (paren_depth > 0) {
      paren_depth--;
    }
    type = TOKEN_RPAREN;
    break;
  case '[':
    paren_depth++;
    type = TOKEN_LBRACKET;
    break;
  case ']':
    if (paren_depth > 0) {
      paren_depth--;
    }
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
  case '=':
    n = next_char();
    if (n == '=') {
      type = TOKEN_EQ;
    } else if (n == '>') {
      type = TOKEN_ARROW;
    } else {
      unget_char(n);
      type = TOKEN_ASSIGN;
    }
    break;
  case '<':
    n = next_char();
    if (n == '=') {
      type = TOKEN_LE;
    } else if (n == '-') {
      type = TOKEN_LARROW;
    } else {
      unget_char(n);
      type = TOKEN_LT;
    }
    break;
  case '>':
    n = next_char();
    if (n == '=') {
      type = TOKEN_GE;
    } else {
      unget_char(n);
      type = TOKEN_GT;
    }
    break;
  case '!':
    n = next_char();
    if (n == '=') {
      type = TOKEN_NE;
    } else {
      unget_char(n);
      type = TOKEN_NOT;
    }
    break;
  case '&':
    if (next_char() != '&') {
      error_exit(ERR_LEXICAL, line, "unexpected character '&'");
    }
    type = TOKEN_AND;
    break;
  case '|':
    if (next_char() != '|') {
      error_exit(ERR_LEXICAL, line, "unexpected character '|'");
    }
    type = TOKEN_OR;
    break;
  case '@': {
    const char *rest = "main";
    for (int i = 0; rest[i] != '\0'; i++) {
      if (next_char() != rest[i]) {
        error_exit(ERR_LEXICAL, line, "invalid '@' token");
      }
    }
    n = next_char();
    if (n != EOF && (isalnum((unsigned char)n) || n == '_')) {
      error_exit(ERR_LEXICAL, line, "invalid '@' token");
    }
    unget_char(n);
    type = TOKEN_ATMAIN;
    break;
  }
  default:
    error_exit(ERR_LEXICAL, line, "unexpected character");
  }
  return make_token(type);
}

/**
 * @brief Handles indentation at line start (returns INDENT/DEDENT).
 */
static bool handle_line_start(Token *out) {
  for (;;) { /* one iteration = one physical line */
    int col = 0;
    bool tab = false;
    int c = next_char();

    for (;;) { /* leading spaces and block comments */
      while (c == ' ' || c == '\t' || c == '\r') {
        if (c == ' ') {
          col++;
        } else if (c == '\t') {
          tab = true;
        }
        c = next_char();
      }
      if (c == '/') {
        int n = next_char();
        if (n == '*') {
          if (skip_block_comment()) {
            consume_trailing_ws_after_multiline_comment();
            col = 0;
            tab = false;
          }
          c = next_char();
          continue;
        }
        unget_char(n);
      }
      break;
    }

    if (c == '\n') {
      continue; /* blank line */
    }
    if (c == EOF) {
      at_line_start = false;
      return false;
    }
    if (c == '/') {
      int n = next_char();
      if (n == '/') { /* comment-only line */
        do {
          c = next_char();
        } while (c != '\n' && c != EOF);
        if (c == EOF) {
          at_line_start = false;
          return false;
        }
        continue;
      }
      unget_char(n);
    }

    if (tab) {
      error_exit(ERR_LEXICAL, line, "tab in indentation");
    }
    unget_char(c);
    at_line_start = false;
    token_line = line;

    if (col > indent_stack[indent_top]) {
      if (indent_top + 1 >= MAX_INDENT) {
        error_exit(ERR_INTERNAL, line, "blocks nested too deeply");
      }
      indent_stack[++indent_top] = col;
      *out = make_token(TOKEN_INDENT);
      return true;
    }
    if (col < indent_stack[indent_top]) {
      while (indent_top > 0 && col < indent_stack[indent_top]) {
        indent_top--;
        pending_dedents++;
      }
      if (col != indent_stack[indent_top]) {
        error_exit(ERR_LEXICAL, line, "inconsistent indentation");
      }
      pending_dedents--; /* one DEDENT is returned right now */
      *out = make_token(TOKEN_DEDENT);
      return true;
    }
    return false;
  }
}

/* ---------- main automaton ---------- */

/**
 * @brief Scans and returns the next raw token directly from input without using
 * the queue.
 */
static Token scan_token(void) {
  if (pending_dedents > 0) {
    pending_dedents--;
    token_line = line;
    return make_token(TOKEN_DEDENT);
  }

  for (;;) {
    if (at_line_start && paren_depth == 0) {
      Token t;
      if (handle_line_start(&t)) {
        return t;
      }
    }

    int c = next_char();
    token_line = line;

    if (c == ' ' || c == '\t' || c == '\r') {
      continue;
    }
    if (c == '\n') {
      if (paren_depth > 0) {
        nl_before_flag = true;
        int next_c = next_char();
        while (next_c == ' ' || next_c == '\r') {
          next_c = next_char();
        }
        if (next_c == '\t') {
          error_exit(ERR_LEXICAL, line, "tab in indentation");
        }
        unget_char(next_c);
        continue;
      }
      at_line_start = true;
      if (!last_was_eol) {
        token_line = line - 1;
        return make_token(TOKEN_EOL);
      }
      continue;
    }
    if (c == EOF) { /* missing EOL, then all open DEDENTs, then EOF */
      if (!last_was_eol) {
        return make_token(TOKEN_EOL);
      }
      if (indent_top > 0) {
        indent_top--;
        return make_token(TOKEN_DEDENT);
      }
      return make_token(TOKEN_EOF);
    }

    if (c == '/') {
      int n = next_char();
      if (n == '/') { /* line comment: the newline is left for the EOL logic */
        do {
          c = next_char();
        } while (c != '\n' && c != EOF);
        unget_char(c);
        continue;
      }
      if (n == '*') {
        if (skip_block_comment()) {
          consume_trailing_ws_after_multiline_comment();
          if (paren_depth > 0) {
            nl_before_flag = true;
          } else {
            at_line_start = true;
            if (!last_was_eol) {
              token_line = line;
              return make_token(TOKEN_EOL);
            }
          }
        }
        continue;
      }
      unget_char(n);
      return make_token(TOKEN_DIVIDE);
    }
    if (isalpha((unsigned char)c) || c == '_') {
      return scan_identifier(c);
    }
    if (isdigit(c)) {
      return scan_number(c);
    }
    if (c == '.') {
      return make_token(TOKEN_DOT);
    }
    if (c == '"') {
      return scan_string();
    }
    return scan_operator(c);
  }
}

/**
 * @brief Initializes or resets the scanner state for a new input stream.
 */
void scanner_init(FILE *in) {
  if (in == NULL) {
    error_exit(ERR_INTERNAL, 1, "input stream is NULL");
  }
  for (int i = 0; i < queue_count; i++) {
    token_free(&queue[i]);
  }
  queue_count = 0;

  input = in;
  eof_seen = false;
  line = 1;
  token_line = 1;
  pushback_count = 0;
  indent_stack[0] = 0;
  indent_top = 0;
  pending_dedents = 0;
  paren_depth = 0;
  at_line_start = true;
  nl_before_flag = false;
  last_was_eol = true;
}

/**
 * @brief Looks ahead at next token without removing it from the queue.
 */
Token scanner_peek(int n) {
  if (n < 0 || n >= QUEUE_SIZE) {
    error_exit(ERR_INTERNAL, line, "peek out of range");
  }
  while (queue_count <= n) {
    queue[queue_count] = scan_token();
    queue_count++;
  }
  return queue[n];
}

/**
 * @brief Pops the next token from the queue.
 */
Token get_next_token(void) {
  Token token = scanner_peek(0);
  for (int i = 1; i < queue_count; i++) {
    queue[i - 1] = queue[i];
  }
  queue_count--;
  return token;
}

/**
 * @brief Frees the dynamic string in a token.
 */
void token_free(Token *token) {
  if (token != NULL) {
    free(token->string_value);
    token->string_value = NULL;
  }
}

/**
 * @brief Clears and frees the token queue.
 */
void scanner_cleanup(void) {
  for (int i = 0; i < queue_count; i++) {
    token_free(&queue[i]);
  }
  queue_count = 0;
}
