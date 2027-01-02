#include "ctx_t.h"

ctx_t_err_t ctx_t_init(ctx_t** ctx_r, int tool_num, int buf_num) {
	ctx_t_err_t ret;
	ctx_t* ctx = malloc(sizeof(ctx_t));
	if (!ctx)
		CTX_GOTO_ERR(malloc_err, err_clean_ctx);
	ctx->sessionfile = NULL;
	ctx->sessionname = NULL;
	ctx->skill = NULL;

	if (buf_num <= 0)
		ctx->tool_buf = NULL;
	ctx->tool_buf = malloc(sizeof(buffer*) * buf_num);
	if (!ctx->tool_buf)
		CTX_GOTO_ERR(malloc_err, err_clean_ctx);

	ctx->sse = malloc(sizeof(sse_t));
	if (!ctx->sse)
		CTX_GOTO_ERR(malloc_err, err_clean_tool_buf);

	ctx->root = ctx_init(1, LLM_MODEL);
	if (!ctx->root)
		CTX_GOTO_ERR(ctx_init_err, err_clean_sse);

	ctx->res = malloc(sizeof(llm_response_t));
	if (!ctx->res)
		CTX_GOTO_ERR(malloc_err, err_clean_sse);

	ctx->res->toolcall.callid = NULL;
	ctx->res->content = NULL;
	ctx->res->reasoning = NULL;
	ctx->res->toolcall.para = NULL;

	ctx->res->ui_ctx = malloc(sizeof(ui_ctx_t));
	if (!ctx->res->ui_ctx)
		CTX_GOTO_ERR(malloc_err, err_clean_ui_ctx);
	ctx->res->ui_ctx->markdown_bright_tag = 0;

	if (tool_num > 0) {
		ctx->res->toollist = malloc(sizeof(tool_t*) * tool_num);
		if (!ctx->res->toollist)
			CTX_GOTO_ERR(malloc_err, err_clean_res);
	}
	else {
		ctx->res->toollist = NULL;
	}
	ctx->res->hastoolcall = 0;
	ctx->res->n_toollist = 0;
	ctx->res->done_reasoning = 1;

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
	buffer_free(ctx->res->toolcall.para);
	buffer_free(ctx->res->reasoning);
	buffer_free(ctx->res->content);
	free(ctx->res);
err_clean_ui_ctx:
	free(ctx->res->ui_ctx);
err_clean_sse:
	free(ctx->sse);
	json_object_put(ctx->root);
err_clean_tool_buf:
	buffer_free_list(ctx->tool_buf, buf_num);
err_clean_ctx:
	free(ctx);
	return ret;
}
ctx_t_err_t ctx_t_free(ctx_t* ctx) {
	buffer_free_list(ctx->tool_buf, ctx->res->max_tool_num);
	for (size_t i = 0; i < ctx->res->max_tool_num; i++)
		free(ctx->res->toollist[i]);
	free(ctx->res->toollist);
	buffer_free(ctx->sse->buf);
	buffer_free(ctx->sse->buf_free);
	buffer_free(ctx->sessionfile);
	buffer_free(ctx->sessionname);
	free(ctx->tool_buf);
	buffer_free(ctx->res->toolcall.para);
	buffer_free(ctx->res->reasoning);
	buffer_free(ctx->res->content);
	skill_list_free(ctx->skill);
	free(ctx->res->toolcall.callid);
	free(ctx->res->ui_ctx);
	free(ctx->res);
	free(ctx->sse);
	json_object_put(ctx->root);
	free(ctx);
	return ctx_t_succeed;
}
ctx_t_err_t ctx_t_reg_tool(ctx_t* ctx,tool_t* (*tool_reg_func)()) {
	if (ctx->res->n_toollist >= ctx->res->max_tool_num)
		return ctx_t_out_of_range;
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
	for (size_t i=0;i<ctx->res->max_tool_num;i++){
		if (ctx->tool_buf[i]){
			ctx->tool_buf[i]->len = 0;
		}
	}
	ctx->res->toolcall.callid = NULL;
	return ctx_t_succeed;
}
ctx_t_err_t ctx_t_save_to_file(ctx_t* ctx, const char* filepath) {
	json_object* messages_obj = json_object_object_get(ctx->root, "messages");
	size_t len = json_object_array_length(messages_obj);
	FILE* fp = fopen(filepath, "w");
	if (!fp)
		return ctx_t_fopen_err;
	for (size_t i = 0; i < len; i++) {
		json_object* message = json_object_array_get_idx(messages_obj, i);
		const char* s = json_object_to_json_string_ext(message, JSON_C_TO_STRING_PLAIN);
		fprintf(fp, "%s\n", s);
	}
	fclose(fp);
	return ctx_t_succeed;
}
//only replace ctx->root
ctx_t_err_t ctx_t_analyze_from_file(ctx_t* ctx, const char* filepath) {
	FILE* fp = fopen(filepath, "r");
	if (!fp)
		return ctx_t_fopen_err;

	buffer* data = NULL;
	buffer_err_t buf_er = buffer_init(&data, 4096);
	if (buf_er != buffer_succeed)
		return ctx_t_malloc_err;
	char b[4096];
	json_object_object_add(ctx->root, "messages", json_object_new_array());
	json_object* messages = json_object_object_get(ctx->root, "messages");
	while (fgets(b, 4096, fp)) {
		size_t n = strlen(b);
		if (n == 1) {
			if (b[0] == '\n'){
				continue;
			}
		}
		if (b[n - 1] == '\n') {
			buffer_append(data, b, n - 1, 1);
			json_object* j = json_tokener_parse(data->data);
			json_object_array_add(messages, j);
			data->len = 0;
		}
		else {
			buffer_append(data, b, n, 0);
		}
	}
	fclose(fp);
	buffer_free(data);
	return ctx_t_succeed;
}
ctx_t_err_t ctx_t_toolrun(ctx_t* ctx) {
	if (ctx->res->toolcall.id > ctx->res->max_tool_num)
		return ctx_t_toolrun_id_out_of_range;

	char* tool_r = ctx->res->toollist[ctx->res->toolcall.id]
		->run(ctx, ctx->res->toolcall.para, ctx->tool_buf[ctx->res->toolcall.id]);

	if (!tool_r)
		return ctx_t_toolrun_run_func_is_null;

	json_object* tp = ctx_make_tools_call(
			ctx->res->toolcall.callid,
			ctx->res->toollist[ctx->res->toolcall.id]->name,
			ctx->res->toolcall.para->data
			);

	int e = ctx_append_tools_call(ctx->root, ctx->res->reasoning->data
			, tp);
	json_object_put(tp);

	e = ctx_append_tool_result(ctx->root, ctx->res->toolcall.callid, tool_r);
	if (e != 0)
		return ctx_t_toolrun_error;

	return ctx_t_succeed;
}
ctx_t_err_t ctx_t_think_effect(ctx_t* ctx,const char* effect) {
	if (json_object_object_add(ctx->root, "reasoning_effort", json_object_new_string(effect)) == 0)
		return ctx_t_succeed;

	return ctx_t_json_err;
}
ctx_t_err_t ctx_t_systemprompt(ctx_t* ctx, buffer* prompt){
	ctx_t_err_t ret = ctx_t_succeed;
	if (!prompt){
		ret = ctx_t_nullptr;
		goto err_cleanup;
	}
	buffer_char(prompt, "You are shagent, a helpful assistant.\n\
for any tool call, **MUST** make sure only one json on parameter.\n");
#ifdef __linux__
	buffer_char(prompt, "<skills>\n");
	skill_list_n_t* skill_head = ctx->skill;
	while (skill_head){
		if (skill_head->d){
			buffer_char(prompt, "<skill>");
			buffer_char(prompt,"\n\t<name>");
			buffer_char(prompt, skill_head->d->name->data);
			buffer_char(prompt,"</name>\n");
			buffer_char(prompt,"\t<description>");
			buffer_char(prompt, skill_head->d->des->data);
			buffer_char(prompt,"</description>\n");
			buffer_char(prompt,"\t<location>");
			buffer_char(prompt, skill_head->d->dirpath->data);
			buffer_char(prompt,"</location>\n");
			buffer_char(prompt, "</skill>\n");
		}
		skill_head = skill_head->next;
	}
	buffer_char(prompt, "</skills>");
#endif // __linux__
	return ret;
err_cleanup:
	free(prompt);
	prompt = NULL;
	return ret;
}
