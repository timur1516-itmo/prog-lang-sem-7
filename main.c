/* main.c */

#include <string.h>

#include "ast.h"
#include "ring.h"
#include "tokenizer.h"

void ast_print(struct AST ast) { print_ast(stdout, &ast); }

void token_print(struct token token) { printf("%s(%" PRId64 ")", TOKENS_STR[token.type], token.value); }

DECLARE_RING(ast, struct AST)

DEFINE_RING(ast, struct AST)

DEFINE_RING_PRINT(ast, ast_print)

DEFINE_RING(token, struct token)

DEFINE_RING_PRINT(token, token_print)

#define RETURN_ERROR(code, msg) return printf(msg), code

/*
 * Expression   -   Term (("+" | "-") Term)*
 * Term         -   Factor (("*" | "/") Factor)*
 * Factor       -   Number | "(" Expression ")" | "-" Factor
 */
struct AST *parse_expression(struct ring_token **tokens);

struct AST *parse_term(struct ring_token **tokens);

struct AST *parse_factor(struct ring_token **tokens);

struct AST *parse_expression(struct ring_token **tokens) {
    if (*tokens == NULL)
        RETURN_ERROR(NULL, "Parsing error");
    struct AST *left = parse_term(tokens);
    while (*tokens) {
        struct token cur = ring_token_first(*tokens);
        if (cur.type != TOK_PLUS && cur.type != TOK_MINUS) break;
        ring_token_poptop(tokens);
        struct AST *right = parse_term(tokens);

        if (cur.type == TOK_PLUS) {
            left = add(left, right);
        }
        if (cur.type == TOK_MINUS) {
            left = sub(left, right);
        }
    }
    return left;
}

struct AST *parse_term(struct ring_token **tokens) {
    if (*tokens == NULL)
        RETURN_ERROR(NULL, "Parsing error");
    struct AST *left = parse_factor(tokens);
    while (*tokens) {
        struct token cur = ring_token_first(*tokens);
        if (cur.type != TOK_MUL && cur.type != TOK_DIV) break;
        ring_token_poptop(tokens);
        struct AST *right = parse_factor(tokens);

        if (cur.type == TOK_MUL) {
            left = mul(left, right);
        }
        if (cur.type == TOK_DIV) {
            left = divide(left, right);
        }
    }
    return left;
}

struct AST *parse_factor(struct ring_token **tokens) {
    if (*tokens == NULL)
        RETURN_ERROR(NULL, "Parsing error");
    struct token cur = ring_token_first(*tokens);
    if (cur.type == TOK_NEG) {
        ring_token_poptop(tokens);
        return neg(parse_factor(tokens));
    }
    if (cur.type == TOK_OPEN) {
        ring_token_poptop(tokens);
        struct AST *result = parse_expression(tokens);
        if (*tokens == NULL || ring_token_poptop(tokens).type != TOK_CLOSE) {
            RETURN_ERROR(NULL, "Expected )\n");
        }
        return result;
    }
    if (cur.type != TOK_LIT)
        RETURN_ERROR(NULL, "Expected number\n");
    ring_token_poptop(tokens);
    return lit(cur.value);
}

struct AST *build_ast(char *str) {
    struct ring_token *tokens = NULL;
    if ((tokens = tokenize(str)) == NULL)
        RETURN_ERROR(NULL, "Tokenization error.\n");
    ring_token_print(tokens);
    return parse_expression(&tokens);
}

int main() {
    const int MAX_LEN = 1024;
    char str[MAX_LEN];
    if (fgets(str, MAX_LEN, stdin) == NULL)
        RETURN_ERROR(0, "Input is empty.");

    if (str[strlen(str) - 1] == '\n')
        str[strlen(str) - 1] = '\0';

    struct AST *ast = build_ast(str);

    if (ast == NULL)
        printf("AST build error.\n");
    else {
        print_ast(stdout, ast);
        printf("\n\n%s = %" PRId64 "\n", str, calc_ast(ast));
    }
    return 0;
}