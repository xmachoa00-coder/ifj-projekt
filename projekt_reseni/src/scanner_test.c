#include "scanner.h"
#include <stdio.h>

int main(void)
{
    scanner_init(stdin);

    while (1) {
        Token token = get_next_token();

        printf("type=%d, line=%d", token.type, token.line);

        if (token.string_value != NULL) {
            printf(", value=\"%s\"", token.string_value);
        }

        printf("\n");

        int is_eof = (token.type == TOKEN_EOF);
        token_free(&token);

        if (is_eof) {
            break;
        }
    }

    return 0;
}