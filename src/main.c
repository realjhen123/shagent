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
#include "ctx.h"
#include "net.h"
#include "tool.h"
#include "tool/bash.h"
int main() {
	setlocale(LC_ALL, "");
	int ctx_n = 0;
	int iswelcome = 1;
	tool_t* tool_list[1];
	tool_list[bash] = tool_bash_reg();
	json_object* root_ctx = ctx_init(1,LLM_MODEL);
	ctx_reg_tool(root_ctx, *tool_list[bash]);
	ctx_append_messages(root_ctx, "system", "you are a helpful assistant.");
	sse_t* sse = malloc(sizeof(sse_t));
	if (!sse)
		return 1;
	llm_response_t* llm_response = malloc(sizeof(llm_response_t));
	if (!llm_response)
		return 1;
	llm_response->hastoolcall = 0;
	llm_response->toolcall.callid = NULL;
	llm_response->content = NULL;
	buffer_init(&llm_response->content, 4096);
	llm_response->reasoning = NULL;
	buffer_init(&llm_response->reasoning, 4096);
	llm_response->toolcall.para = NULL;
	buffer_init(&llm_response->toolcall.para, 4096);
	sse->buf = NULL;
	sse->buf_free = NULL;
	sse->func = sse_parse;
	sse->func_userp = llm_response;
	llm_response->toollist = tool_list;
	llm_response->n_toollist = 1;
	llm_response->done_reasoning = 0;
	do {
		char input_str[512];
		if (llm_response->hastoolcall == 0) {
			if (!iswelcome)
				fputc('\n', stdout);
			fflush(stdout);
			fgets(input_str, 256, stdin);
			input_str[strcspn(input_str, "\r\n")] = '\0';
			if (!strcmp(input_str, "/ctx")) {
				fputs(json_object_to_json_string_ext(root_ctx, JSON_C_TO_STRING_COLOR | JSON_C_TO_STRING_PRETTY), stdout);
				fputc('\n', stdout);
				fflush(stdout);
				continue;
			}
			else if (!strcmp(input_str, "/token")) {
				llm_response_usage_debug(llm_response->usage);
				continue;
			}
			else if (!strcmp(input_str, "/exit")) {
				break;
			}
			else if (!strcmp(input_str, "/ctxuse")) {
				fprintf(stdout, "ctx: %d\n", ctx_n);
				continue;
			}
			ctx_append_messages(root_ctx, "user", input_str);
		}
		iswelcome = 0;
		llm_response->content->len = 0;
		llm_response->reasoning->len = 0;
		llm_response->toolcall.para->len = 0;
		llm_response->hastoolcall = 0;
		llm_response->toolcall.id = -1;
		free(llm_response->toolcall.callid);
		llm_response->toolcall.callid = NULL;
		chat(root_ctx, sse);
		ctx_n = ctx_calc_n(llm_response->usage);
		llm_response->done_reasoning = 0;
		if (llm_response->hastoolcall == 1) {
			if (1) {
				char* tool_r = tool_list[llm_response->toolcall.id]
					->run(llm_response->toolcall.para);
				if (!tool_r)
					return 0;
				json_object* tp = ctx_make_tools_call(
					llm_response->toolcall.callid,
					tool_list[llm_response->toolcall.id]->name,
					llm_response->toolcall.para->data
				);
				int e = ctx_append_tools_call(root_ctx, llm_response->reasoning->data
					, tp, llm_response->toolcall.callid);
				json_object_put(tp);

				e = ctx_append_tool_result(root_ctx, llm_response->toolcall.callid, tool_r);
				// for DEV_MODE, every tool will return const char*
#ifndef DEV_MODE
				free(tool_r);
#endif
			}
		}
		else {
			ctx_append_messages(root_ctx, "assistant", llm_response->content->data);
		}
	} while (true);
	return 0;
}