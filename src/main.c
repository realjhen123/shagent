#define _GNU_SOURCE
#include "config.h"
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <pthread.h>
#include <uv.h>
#include <stdbool.h>
#include <curl/curl.h>
#include <json-c/json.h>
#include <locale.h>
#include <errno.h>

#include "buffer.h"
#include "fs.h"
#include "ctx.h"
#include "net.h"
#include "tool.h"
#include "tool/bash.h"
#include "ctx_t.h"
int main() {
	if (0){
		// hello message
		ctx_t* t = NULL;
		ctx_t_init(&t, 0, 0);
		ctx_t_think_effect(t, "off");
		ctx_append_messages(t->root, "system", "you are a friendly assistant, you need to say hello in simple and short.");
		chat(t->root, t->sse);
		ctx_t_free(t);
		fputc('\n', stdout);
	}
	setlocale(LC_ALL, "");
#ifdef __linux__
	system("stty iutf8");
#endif
	ctx_t* ctx = NULL;
	ctx_t_err_t ctx_t_err = ctx_t_init(&ctx, 1, 1);
	if (ctx_t_err != ctx_t_succeed) {
		fprintf(stdout, "[ERROR]ctx_t_err_t:%d\n%s %d", ctx_t_err, __FILE__, __LINE__);
		return 0;
	}
	ctx_t_think_effect(ctx, "high");
	ctx_t_reg_tool(ctx, tool_bash_reg);
	buffer_init(&ctx->tool_buf[bash], 4096);
	int ctx_n = 0;
	int iswelcome = 1;
	int hasCommand = 0;
	do {
		char input_str[512];
		if (ctx->res->hastoolcall == 0) {
			if (!iswelcome && !hasCommand)
				fputc('\n', stdout);
			fputc('>', stdout);
			fflush(stdout);
			
			fgets(input_str, 256, stdin);
			input_str[strcspn(input_str, "\r\n")] = '\0';
			if (input_str[0] == '/' || input_str[0] == '!')
				hasCommand = 1;
			else
				hasCommand = 0;
			if (str_compare_front(input_str, "/ctxuse")) {
				fprintf(stdout, "ctx: %d\n", ctx_n);
				continue;
			}
			else if (str_compare_front(input_str,"/ctx")) {
				fputs(json_object_to_json_string_ext(ctx->root, JSON_C_TO_STRING_COLOR | JSON_C_TO_STRING_PRETTY), stdout);
				fputc('\n', stdout);
				fflush(stdout);
				continue;
			}
			else if (str_compare_front(input_str, "/token")) {
				llm_response_usage_debug(ctx->res->usage);
				continue;
			}
			else if (str_compare_front(input_str, "/exit")) {
				break;
			}
			else if (str_compare_front(input_str, "/save") ||
				str_compare_front(input_str, "/analyze") ||
				str_compare_front(input_str, "/load")) {
				int need_input = 0;
				if (!ctx->sessionfile) {
					buffer_err_t t = buffer_init(&ctx->sessionfile, 255);
					if (t != buffer_succeed) {
						SHAGENT_ERR("ctx->sessionfile", buffer, t);
						return 0;
					}

					need_input = 1;
				}
				if (!ctx->sessionname) {
					buffer_err_t t = buffer_init(&ctx->sessionname, 255);
					if (t != buffer_succeed) {
						SHAGENT_ERR("ctx->sessionname", buffer, t);
						return 0;
					}
				}
				else {
					char* space = strchr(input_str, ' ');
					if (space)
						need_input = 1;
				}
				if (need_input) {
					char in_sessionname[256];
					char in_savehome;
					fputs("Session name:", stdout);
					fgets(in_sessionname, sizeof(in_sessionname), stdin);
					fputs("Save home (~ or .):", stdout);
					in_savehome = fgetc(stdin);
					in_sessionname[strcspn(in_sessionname, "\r\n")] = '\0';
					{
						int _r_tmp;
						while ((_r_tmp = getchar()) != '\n' && _r_tmp != EOF);
					}

					if (!fs_is_valid_filename(in_sessionname)) {
						fputs("Input Not valid filename\n", stderr);
						continue;
					}
					if (in_savehome != '~' && in_savehome != '.') {
						fputs("Save home need ~ or .", stderr);
						continue;
					}
					ctx->sessionname->len = 0;
					buffer_append(ctx->sessionname, in_sessionname, strlen(in_sessionname), 1);
					ctx->sessionfile->len = 0;
					buffer_append(ctx->sessionfile, &in_savehome, 1, 0);
					buffer_append(ctx->sessionfile, "/.shagent/sessions/", strlen("/.shagent/sessions/"), 0);
					fs_mkdir_p(ctx->sessionfile->data);
					buffer_append(ctx->sessionfile, in_sessionname, strlen(in_sessionname), 0);
					buffer_append(ctx->sessionfile, ".jsonl", strlen(".jsonl"), 1);
				}
				/*
				char sessionname[256];
				char savehome;
				char* space = strchr(input_str, ' ');
				if (!ctx->sessionfile && space) {
					buffer_err_t t = buffer_init(&ctx->sessionfile, 255);
					if (t != buffer_succeed) {
						SHAGENT_ERR("ctx->sessionfile", buffer, t);
						return 0;
					}

					if (space) {
						++space;
						if (*space == '\0') {
							fputs("Input End of space\n", stderr);
							continue;
						}
						char* secondspace = strchr(space, ' ');
						if (!secondspace) {
							fputs("/save or /load <session name> <savehome: ~ | .>", stderr);
							continue;
						}
						++secondspace;
						if (*secondspace == '\0') {
							fputs("Input End of space\n", stderr);
							continue;
						}
						if (*secondspace != '~' && *secondspace != '.') {
							fputs("/save or /load <session name> <savehome: ~ | .>", stderr);
							continue;
						}
						savehome = *secondspace;
						if (strlen(space) >= 255) {
							fputs("Input out of range\n", stderr);
							continue;
						}
						if (!fs_is_valid_filename(space)) {
							fputs("Input Not valid filename\n", stderr);
							continue;
						}

						memcpy(sessionname, space, strlen(space));
					}
					else {
						if (ctx->sessionfile->len != 0) {
							if (ctx->sessionfile->len >= 512) {
								fputs("Session Name Too long.\n", stderr);
								continue;
							}
							if (!fs_is_valid_filename(ctx->sessionfile->data)) {
								fputs("Input Not valid filename\n", stderr);
								continue;
							}
						}
						else {
							fputs("Session name:", stdout);
							fgets(sessionname, 255, stdin);
							sessionname[strcspn(sessionname, "\r\n")] = '\0';
							if (!fs_is_valid_filename(sessionname)) {
								fputs("Input Not valid filename\n", stderr);
								continue;
							}
							fputs("Save home (~ or .):", stdout);
							savehome = fgetc(stdin);
							if (savehome != '~' && savehome != '.') {
								fputs("/save or /load <session name> <savehome: ~ | .>", stderr);
								continue;
							}
						}
					}

					ctx->sessionfile->len = 0;
					buffer_append(ctx->sessionfile, &savehome, 1, 0);
					buffer_append(ctx->sessionfile, "/.shagent/", strlen("/.shagent/"), 0);
					fs_mkdir_p(ctx->sessionfile->data);
					buffer_append(ctx->sessionfile, sessionname, strlen(sessionname), 0);
					buffer_append(ctx->sessionfile, ".jsonl", strlen(".jsonl"), 0);
				}
				/*
				if (space) {
					++space;
					if (*space == '\0') {
						fputs("Input End of space\n", stderr);
						continue;
					}
					if (strlen(space) >= 255) {
						fputs("Input out of range\n", stderr);
						continue;
					}
					if (!fs_is_valid_filename(space)) {
						fputs("Input Not valid filename\n", stderr);
						continue;
					}

					ctx->sessionfile->len = 0;
					buffer_append(ctx->sessionfile, ".shagent/",strlen(".shagent/"), 0);
					buffer_append(ctx->sessionfile, space, strlen(space), 0);
					buffer_append(ctx->sessionfile, ".jsonl", strlen(".jsonl"), 1);
				}
				else {
					if (ctx->sessionfile->len != 0) {
						if (ctx->sessionfile->len >= 255) {
							fputs("Session Name Too long.\n", stderr);
							continue;
						}
						if (!fs_is_valid_filename(ctx->sessionfile->data)) {
							fputs("Input Not valid filename\n", stderr);
							continue;
						}
					}
					fputs("Session name:", stdout);
					char ins[255];
					fgets(ins, 255, stdin);
					ins[strcspn(ins, "\r\n")] = '\0';
					if (!fs_is_valid_filename(ins)) {
						fputs("Input Not valid filename\n", stderr);
						continue;
					}
					fputs("Session dir (~ or .):", stdout);
					char u = fgetc(stdin);
					const char* home = NULL;
					if (u == '~') {
						home =
#ifdef __linux
							getenv("HOME");
#elif defined(_WIN32)
							getenv("USERPROFILE");
#else
							".";
#endif
					}
					else if (u == '.') {
						home = ".";
					}
					buffer_err_t t = buffer_append(ctx->sessionfile, ins, strlen(ins), 1);
					ctx->sessionfile->len = 0;
					buffer_append(ctx->sessionfile, ".shagent/", strlen(".shagent/"), 0);
					buffer_append(ctx->sessionfile, ins, strlen(ins), 0);
					buffer_append(ctx->sessionfile, ".jsonl", strlen(".jsonl"), 1);
					if (t != buffer_succeed) {
						SHAGENT_ERR("ctx->sessionfile", buffer, t);
						BUFFER_DEBUG("ctx->sessionfile", ctx->sessionfile);
						return 0;
					}
					
				}*/
				if (str_compare_front(input_str, "/save")) {
					auto s = ctx_t_save_to_file(ctx, ctx->sessionfile->data);
					if (s == ctx_t_succeed)
						fputs("DONE\n", stdout);
					else {
						SHAGENT_ERR(strerror(errno), ctx_t, s);
						fputc('\n', stdout);
					}
				}
				else if (str_compare_front(input_str, "/load") || str_compare_front(input_str, "/load")) {
					if (ctx_t_analyze_from_file(ctx, ctx->sessionfile->data) == ctx_t_succeed)
						fputs("DONE\n", stdout);
					else
						fputs("Session not exist\n", stdout);
				}
				continue;
			}
			else if (str_compare_front(input_str, "/append")) {
				char role[16];
				char content[1024];
				fputs("role:", stdout);
				fgets(role, 16, stdin);
				fputs("content:", stdout);
				fgets(content, 1024, stdin);
				role[strcspn(role, "\r\n")] = '\0';
				content[strcspn(content, "\r\n")] = '\0';
				ctx_append_messages(ctx->root, role, content);
				continue;
			}
			else if (str_compare_front(input_str, "/effect") ||
				str_compare_front(input_str, "/think")) {
				char* space = strchr(input_str, ' ');
				int done = 1;
				if (space) {
					++space;
					if (*space != '\0') {
						if (str_compare_front(space, "off"))
							ctx_t_think_effect(ctx, "off");
						else if (str_compare_front(space, "low"))
							ctx_t_think_effect(ctx, "low");
						else if (str_compare_front(space, "medium"))
							ctx_t_think_effect(ctx, "medium");
						else if (str_compare_front(space, "high"))
							ctx_t_think_effect(ctx, "high");
						else if (str_compare_front(space, "xhigh"))
							ctx_t_think_effect(ctx, "xhigh");
						else done = 0;
					}
				}
				else {
					done = 0;
				}
				if (!done) {
					fputs("/effect <off | low | medium | high | xhigh>\n", stdout);
				}
				else {
					fputs("DONE\n", stdout);
				}
			}
#ifdef __linux
			else if (str_compare_front(input_str, "/ls")) {
				FILE* fp = popen("ls .shagent", "r");
				if (!fp) {
					perror("popen");
					return 1;
				}
				char buf[256];
				while (fgets(buf, sizeof(buf), fp) != NULL) {
					fprintf(stdout, "%s", buf);
				}
				int status = pclose(fp);
				if (status == -1) {
					perror("pclose");
					return 1;
				}
				continue;
			}
#endif
			else if (input_str[0] == '!') {
#ifdef __linux__
				FILE* fp = popen(&input_str[1], "r");
				if (!fp) {
					perror("popen");
					return 1;
				}

				char buf[256];
				while (fgets(buf, sizeof(buf), fp) != NULL) {
					fprintf(stdout,"%s", buf);
				}

				int status = pclose(fp);
				if (status == -1) {
					perror("pclose");
					return 1;
				}
#else
				fputs("feature ! only support linux", stdout);
#endif
				continue;
			}
			else if (input_str[0] == '/') {
				fputs("No-op\n", stdout);
				continue;
			}
			ctx_append_messages(ctx->root, "user", input_str);
		}
		iswelcome = 0;
		ctx_t_err = ctx_t_reset_before_work(ctx);
		if (ctx_t_err != ctx_t_succeed) {
			fprintf(stdout, "[ERROR]ctx_t_err_t:%d\n%s %d", ctx_t_err, __FILE__, __LINE__);
			return 0;
		}
		chat(ctx->root, ctx->sse);
		ctx_n = ctx_calc_n(ctx->res->usage);
		ctx->res->done_reasoning = 0;
		if (ctx->res->hastoolcall == 1) {
			ctx_t_toolrun(ctx);
		}
		else {
			if (ctx_append_messages(ctx->root, "assistant", ctx->res->content->data) != 0) {
				fputs("\n\nctx_append_messages ERROR\n", stdout);
				return 0;
			}
		}
	} while (true);
	return 0;
}
