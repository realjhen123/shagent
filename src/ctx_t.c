#include "ctx_t.h"

ctx_t_err_t ctx_t_init(ctx_t** ctx_r, int tool_num) {
	ctx_t_err_t ret;
	ctx_t* ctx = malloc(sizeof(ctx_t)); 
	if (!ctx)
		CTX_GOTO_ERR(malloc_err, err_clean_ctx);

	ctx->sse = malloc(sizeof(sse_t));
	if (!ctx->sse)
		CTX_GOTO_ERR(malloc_err, err_clean_ctx);

	ctx->root = ctx_init(1, LLM_MODEL);
	if (!ctx->root)
		CTX_GOTO_ERR(ctx_init_err, err_clean_sse);

	ctx->res = malloc(sizeof(llm_response_t));
	if (!ctx->res)
		CTX_GOTO_ERR(malloc_err, err_clean_sse);
	
	ctx->res->toolcall.callid = NULL;
	ctx->res->content = NULL;
	ctx->res->reasoning = NULL;
	ctx->res->toolcall.para= NULL;
	
	ctx->res->toollist = malloc(sizeof(tool_t*) * tool_num);
	if (!ctx->res->toollist)
		CTX_GOTO_ERR(malloc_err, err_clean_res);

	ctx->res->hastoolcall = 0;
	ctx->res->n_toollist = 0;
	ctx->res->done_reasoning = 0;
	
	buffer_err_t e = buffer_init(&ctx->res->content, 4096);
	e |= buffer_init(&ctx->res->reasoning, 4096);
	e |= buffer_init(&ctx->res->toolcall.para, 4096);
	if (e)
		CTX_GOTO_ERR(malloc_err, err_clean_res);
	
	ctx->sse->buf = NULL;
	ctx->sse->buf_free = NULL;
	ctx->sse->func = sse_parse;
	ctx->sse->func_userp = ctx->res;
	ctx->res->max_tool_num = tool_num;
	*ctx_r = ctx;
	return ctx_t_succeed;
err_clean_res:
	free(ctx->res->toollist);
	free(ctx->res->toolcall.para);
	free(ctx->res->reasoning);
	free(ctx->res->content);
	free(ctx->res);
err_clean_sse:
	free(ctx->sse);
err_clean_ctx:
	free(ctx);
	return ret;
}

ctx_t_err_t ctx_t_reg_tool(ctx_t* ctx,tool_t* (*tool_reg_func)()) {
	if (ctx->res->n_toollist >= ctx->res->max_tool_num)
		return ctx_t_tool_max;
	ctx->res->toollist[ctx->res->n_toollist] = tool_reg_func();
	ctx_reg_tool(ctx->root, *ctx->res->toollist[ctx->res->n_toollist]);
	ctx->res->n_toollist++;
	return ctx_t_succeed;
}
ctx_t_err_t ctx_t_reset_before_work(ctx_t* ctx) {
	ctx->res->content->len = 0;
	ctx->res->reasoning->len = 0;
	ctx->res->toolcall.para->len = 0;
	ctx->res->hastoolcall = 0;
	ctx->res->toolcall.id = -1;
	free(ctx->res->toolcall.callid);
	ctx->res->toolcall.callid = NULL;
	return ctx_t_succeed;
}
ctx_t_err_t ctx_t_save_to_file(ctx_t* ctx, const char* filepath) {
	json_object* messages_obj = json_object_object_get(ctx->root, "messages");
	size_t len = json_object_array_length(messages_obj);
	FILE* fp = fopen(filepath, "w");
	for (int i = 0; i < len; i++) {
		json_object* message = json_object_array_get_idx(messages_obj, i);
		const char* s = json_object_to_json_string_ext(message, JSON_C_TO_STRING_PLAIN);
		fprintf(fp, "%s\n", s);
	}
}