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
	ctx_append_messages(root_ctx, "user", "run ls");
	buffer* res = NULL;
	int e = buffer_init(&res, 4096);
	if (e != buffer_succeed) {
		fprintf(stdout, "%d", e);
		return 1;
	}
	sse_t* sse = malloc(sizeof(sse_t));
	if (!sse)
		return 1;
	sse->buf = NULL;
	sse->buf_free = NULL;
	sse->func = sse_parse;
	sse->func_userp = res;
	chat(root_ctx, sse);
//	fwrite(res->data, 1, res->len, stdout);
	return 0;
}