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
	tool_t *tool_list[1];
	tool_list[bash] = tool_bash_reg();
	json_object* root_ctx = ctx_init(1);
	ctx_reg_tool(root_ctx, *tool_list[bash]);
	ctx_append_messages(root_ctx, "system", "you are a helpful assistant.answer in Chinese");
	ctx_append_messages(root_ctx, "user", "hello");
	sse_t* sse = malloc(sizeof(sse_t));
	if (!sse)
		return 1;
	llm_response_t *llm_response = malloc(sizeof(llm_response_t));
	if (!llm_response)
		return 1;
	llm_response->hastoolcall = 1;
	llm_response->content = NULL;
	buffer_init(&llm_response->content, 4096);
	llm_response->reasoning = NULL;
	buffer_init(&llm_response->reasoning, 4096);
	llm_response->toolcall.para = NULL;
	buffer_init(&llm_response->toolcall.para, 4096);
	llm_response->toollist = tool_list;
	llm_response->n_toollist = 1;
	sse->buf = NULL;
	sse->buf_free = NULL;
	sse->func = sse_parse;
	sse->func_userp = llm_response;
	chat(root_ctx, sse);
//	fwrite(llm_response->toolcall.para->data, 1, llm_response->toolcall.para->len, stdout);
	return 0;
}