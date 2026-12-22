#pragma once

#define prefix_reset "\033[0m"
#define prefix_bright "\033[1m"
#define prefix_faint "\033[2m"
#define prefix_italic "\033[3m"
#define prefix_underline "\033[4m"
#define prefix_un_italic "\033[23m"
#define prefix_un_underline "\033[24m"

enum ui_llm_ctx_t {
	content,
	reasoning,
	toolcall
};
typedef struct ui_ctx_t {
/*
0 = normal
1 = one *
2 = double *
3 = double *, for start bright
4 = three *
5 = forth *
6 = set to 0
*/
	int markdown_bright_tag;
}ui_ctx_t;
int ui_print_token_md(ui_ctx_t* ui, const char* s, enum ui_llm_ctx_t response_t);