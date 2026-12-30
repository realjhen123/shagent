#pragma once
#include "ctx.h"
#include "net.h"
#include "skill.h"
#include <json-c/json.h>

typedef enum ctx_t_err_t {
	ctx_t_succeed,
	ctx_t_ctx_init_err,
	ctx_t_malloc_err,
	ctx_t_out_of_range,
	ctx_t_fopen_err,
	ctx_t_json_err,
	ctx_t_toolrun_id_out_of_range,
	ctx_t_toolrun_run_func_is_null,
	ctx_t_toolrun_error,
	ctx_t_nullptr
}ctx_t_err_t;
typedef struct llm_model_t {
	const char* name;
	const char* url;
	const char* apikey;
	const char* thinkeffect;
}llm_model_t;
typedef struct ctx_t {
	json_object* root;
	llm_response_t* res;
	sse_t* sse;
	buffer* sessionfile;
	buffer* sessionname;
	buffer** tool_buf;
	skill_list_n_t* skill;
}ctx_t;

ctx_t_err_t ctx_t_init(ctx_t** ctx, int tool_num, int buf_num);
ctx_t_err_t ctx_t_free(ctx_t* ctx);
ctx_t_err_t ctx_t_reg_tool(ctx_t* ctx, tool_t* (*tool_reg_func)());
ctx_t_err_t ctx_t_reset_before_work(ctx_t* ctx);
ctx_t_err_t ctx_t_save_to_file(ctx_t* ctx, const char* filepath);
ctx_t_err_t ctx_t_analyze_from_file(ctx_t* ctx, const char* filepath);
ctx_t_err_t ctx_t_toolrun(ctx_t* ctx);
ctx_t_err_t ctx_t_think_effect(ctx_t* ctx, const char* effect);
ctx_t_err_t ctx_t_systemprompt(ctx_t* ctx, buffer* prompt);
#define CTX_GOTO_ERR(err_t, g_tag) do{ret = ctx_t_##err_t;goto g_tag;}while(0)
