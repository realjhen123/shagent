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
				/*
				char* s = strchr(input_str, ' ');;
				int tag_need_input_fname = 1;
				int hascache = 0;
				if (ctx->name) {
					if (ctx->name->data && str_compare_front(input_str, "/save")) {
						if (fs_is_valid_filename(ctx->name->data)) {
							tag_need_input_fname = 0;
							s = ctx->name->data;
						}
					}
				}
				else {
					buffer_init(&ctx->name, 256);
				}
				fs_mkdir_p(".shagent");
				char fname[256] = { 0 };
				if (s && tag_need_input_fname) {
					if (strlen(s) >= 1)
						++s;
					if (fs_is_valid_filename(s)) {
						ctx->name->len = 0;
						buffer_append(ctx->name, s, strlen(s), 1);
						tag_need_input_fname = 0;
					}
				}
				while (!fs_is_valid_filename(fname) && tag_need_input_fname) {
					fprintf(stdout, "session name:");
					fgets(fname, sizeof(fname), stdin);
					fname[strcspn(fname, "\r\n")] = '\0';
				}
				buffer* buf;
				static const char* sf = ".shagent/";
				static const char* se = ".jsonl";
				buffer_init(&buf, 1024);
				buffer_append(buf, sf, strlen(sf), 0);
				if (tag_need_input_fname) {
					buffer_append(buf, fname, strlen(fname), 0);
					buffer_append(ctx->name, fname, strlen(fname), 1);
				}
				else
					buffer_append(buf, s, strlen(s), 0);
				buffer_append(buf, se, strlen(se), 1);*/
				fs_mkdir_p(".shagent");
				char path[512] = "";
				char* space = strchr(input_str, ' ');
				if (space) {
					++space;
					if (!ctx->name) {
						buffer_err_t t = buffer_init(&ctx->name, 255);
						if (t != buffer_succeed) {
							SHAGENT_ERR("ctx->name", buffer, t);
							return 0;
						}
					}
					ctx->name->len = 0;

					if (strlen(space) >= 255) {
						fputs("Input out of range\n", stdout);
						continue;
					}

					if (!fs_is_valid_filename(space)) {
						fputs("Input Not valid filename\n", stdout);
						continue;
					}
					buffer_append(ctx->name, space, strlen(space), 1);
					strcat(path, ".shagent/");
					strcat(path, space);
					strcat(path, ".jsonl");
				}
				else {
					if (!ctx->name) {
						buffer_err_t t = buffer_init(&ctx->name, 255);
						if (t != buffer_succeed) {
							SHAGENT_ERR("ctx->name", buffer, t);
							return 0;
						}

						fputs("session name:", stdout);
						char ins[255];
						fgets(ins, 255, stdin);
						ins[strcspn(ins, "\r\n")] = '\0';
						if (!fs_is_valid_filename(ins)) {
							fputs("Input Not valid filename\n", stdout);
							continue;
						}

						t = buffer_append(ctx->name, ins, strlen(ins), 1);
						if (t != buffer_succeed) {
							SHAGENT_ERR("ctx->name", buffer, t);
							BUFFER_DEBUG("ctx->name", ctx->name);
							return 0;
						}
					}
					else {
						if (!fs_is_valid_filename(ctx->name->data) || ctx->name->len >= 255) {
							ctx->name->len = 0;
							fputs("session name:", stdout);
							char ins[255];
							fgets(ins, 255, stdin);
							ins[strcspn(ins, "\r\n")] = '\0';
							if (!fs_is_valid_filename(ins)) {
								fputs("Input Not valid filename\n", stdout);
								continue;
							}
							buffer_err_t t = buffer_append(ctx->name, ins, strlen(ins), 1);
							if (t != buffer_succeed) {
								SHAGENT_ERR("ctx->name", buffer, t);
								BUFFER_DEBUG("ctx->name", ctx->name);
								return 0;
							}
						}
					}
					if (ctx->name->len >= 255) {
						fputs("Session Name Too long.", stdout);
						continue;
					}
					strcat(path, ".shagent/");
					strcat(path, ctx->name->data);
					strcat(path, ".jsonl");
				}
				if (str_compare_front(input_str, "/save")) {
					if (ctx_t_save_to_file(ctx, path) == ctx_t_succeed)
						fputs("DONE\n", stdout);
				}
				else if (str_compare_front(input_str, "/load") || str_compare_front(input_str, "/load")) {
					if (ctx_t_analyze_from_file(ctx, path) == ctx_t_succeed)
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