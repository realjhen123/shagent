#include "ui.h"
#include <stdio.h>
#include <string.h>
int ui_print_token_md(ui_ctx_t* ui, const char* s, enum ui_llm_ctx_t response_t) {
	(void)ui;
	switch (response_t) {
	case content:
		;/*
		size_t s_n = strlen(s);
		for (size_t i = 0; i < s_n; i++) {
			if (s[i] != '*' && (ui->markdown_bright_tag == 1 || ui->markdown_bright_tag == 4)) {
				fputc('*', stdout);
				if (ui->markdown_bright_tag == 1)
					ui->markdown_bright_tag = 0;
			}
			else if (s[i] == '*') {
				++ui->markdown_bright_tag;
			}

			if (ui->markdown_bright_tag == 2) {
				++ui->markdown_bright_tag;
				fputs(prefix_bright, stdout);
				continue;
			}
			else if (ui->markdown_bright_tag == 3) {
				fputc(s[i], stdout);
			}
			else if (ui->markdown_bright_tag == 5) {
				fputs(prefix_reset, stdout);
				++ui->markdown_bright_tag;
			}
			if (ui->markdown_bright_tag == 0) {
				fputs(prefix_reset, stdout);
				fputc(s[i], stdout);
			}
			if (ui->markdown_bright_tag == 6) {
				ui->markdown_bright_tag = 0;
			}
		}*/
		fputs(prefix_reset, stdout);
		fputs(s, stdout);
		break;
	case reasoning:
		fputs(prefix_italic, stdout);
		fputs(prefix_faint, stdout);
		fputs(prefix_un_underline, stdout);
		fputs(s, stdout);
		fflush(stdout);
		break;
	case toolcall:
		fputs(prefix_underline, stdout);
		fputs(prefix_faint, stdout);
		fputs(prefix_italic, stdout);
		fputs(s, stdout);
		fflush(stdout);
		break;
	}
	return 0;
}
