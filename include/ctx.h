#pragma once
#include <json-c/json.h>
#include "tool.h"
#include "config.h"
#include "ui.h"
json_object* ctx_init(int stream, const char* llm_model);
int ctx_append_messages(
	json_object* root_ctx,
	const char* role,
	const char* content);
int ctx_append_tools_call(
	json_object* root_ctx,
	const char* reasoning_content,
	json_object* tool_call_para
);
int ctx_append_tool_result(
	json_object* root_ctx,
	char* tool_call_id,
	const char* content
);
int ctx_reg_tool(json_object* root_ctx, tool_t tool);
json_object* ctx_make_tools_call(char* id, char* name, char* arguments);
typedef struct llm_response_usage_t {
#ifdef LLAMACPP
	int cache_n;
	int prompt_n;
	double prompt_ms;
	double prompt_per_token_ms;
	double prompt_per_second;
	int predicted_n;
	double predicted_ms;
	double predicted_per_token_ms;
	double predicted_per_second;
#elif defined(DEEPSEEK)
	int completion_tokens;
	int prompt_tokens;
	int prompt_cache_hit_tokens;
	int prompt_cache_miss_tokens;
	int total_tokens;
#endif
}llm_response_usage_t;
/*
* @brief analyze value from object
*
* @param[in] obj timings object
* @param[in] value_type json_object_get_##value_type, e.g.int double
* @param[in] key need to find
* @param[in] ret i.e. the value need to get
* @param[in] ret_e if failed set this to ret_v
* @param[in] ret_v the value that will may set to ret_e
* @param[in] r_label if failed, after ret_e, goto r_label
*/
#define llm_response_usage_analyze(obj, value_type, key, ret, ret_e, ret_v, r_label) do{	\
json_object* timings_obj = json_object_object_get((obj), key);	\
if (json_object_get_type(timings_obj) != json_type_##value_type){	\
	(ret_e) = (ret_v);	goto r_label;}	\
ret = json_object_get_##value_type(timings_obj);	\
}while(0)
void llm_response_usage_debug(llm_response_usage_t t);
typedef struct llm_response_t {
	// normal content
	buffer* content;
	buffer* reasoning;
	//finish reasoning
	int done_reasoning;
	// tool call
	tool_call_t toolcall;
	tool_t** toollist;
	size_t n_toollist;
	size_t max_tool_num;
	int hastoolcall;
	llm_response_usage_t usage;
	size_t ctx_n;
	ui_ctx_t* ui_ctx;
}llm_response_t;
size_t ctx_calc_n(llm_response_usage_t usage);