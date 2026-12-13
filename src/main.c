#include "config.h"
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <pthread.h>
#include <uv.h>
#include <stdbool.h>
#include <curl/curl.h>
#include <json-c/json.h>

#include "buffer.h"
#include "ctx.h"
#include "net.h"
#include "tool.h"
#include "tool/bash.h"
int main() {
	int ctx_n = 0;
	int iswelcome = 1;
	tool_t* tool_list[1];
	tool_list[bash] = tool_bash_reg();
	json_object* root_ctx = ctx_init(1);
	ctx_reg_tool(root_ctx, *tool_list[bash]);
	ctx_append_messages(root_ctx, "system", "you are a helpful assistant.\
Make at most one tool call per response;\
 if multiple steps are needed, call one tool and wait for its result before proceeding,\
 and never make parallel or batch tool calls.");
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
				llm_response_timings_debug(llm_response->timings);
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
		memset(llm_response->content->data, 0, llm_response->content->cap);
		llm_response->content->len = 0;
		memset(llm_response->reasoning->data, 0, llm_response->reasoning->cap);
		llm_response->reasoning->len = 0;
		memset(llm_response->toolcall.para->data, 0, llm_response->toolcall.para->cap);
		llm_response->toolcall.para->len = 0;
		llm_response->hastoolcall = 0;
		llm_response->toolcall.id = -1;
		free(llm_response->toolcall.callid);
		llm_response->toolcall.callid = NULL;
		chat(root_ctx, sse);
		ctx_n = llm_response->timings.cache_n + llm_response->timings.prompt_n + llm_response->timings.predicted_n;
		llm_response->done_reasoning = 0;
		if (llm_response->hastoolcall == 1) {
			if (1) {
				char* tool_r = tool_list[llm_response->toolcall.id]
					->run(llm_response->toolcall.para);
				if (!tool_r)
					return 0;
				int e = ctx_append_tools_call(root_ctx, llm_response->reasoning->data
					, ctx_make_tools_call(
						llm_response->toolcall.callid,
						tool_list[llm_response->toolcall.id]->name,
						llm_response->toolcall.para->data
					), llm_response->toolcall.callid);

				if (e != 0) {
					fprintf(stdout, "error1:%d", e);
					return 0;
				}
				e = ctx_append_tool_result(root_ctx, llm_response->toolcall.callid, tool_r);
				if (e != 0) {
					fprintf(stdout, "error2:%d", e);
					return 0;
				}
			}
		}
		else {
			ctx_append_messages(root_ctx, "assistant", llm_response->content->data);
		}
		//		fputs(json_object_to_json_string_ext(root_ctx, JSON_C_TO_STRING_COLOR | JSON_C_TO_STRING_PRETTY), stdout);
	} while (true);
	//	fwrite(llm_response->toolcall.para->data, 1, llm_response->toolcall.para->len, stdout);
	return 0;
}