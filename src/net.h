#pragma once
#include "buffer.h"
#include "tool.h"
#include <curl/curl.h>
#include <json-c/json.h>
//buf & buf_free will malloc on callback_sse
//buf & buf_free is NULL on calling
//func & func_userp is not NULL on calling
typedef struct sse_t {
	//buf and buf_free for double buf on callback_sse
	//do not change it directly
	buffer* buf;
	//buf and buf_free for double buf on callback_sse
	//do not change it directly
	buffer* buf_free;
	//calling on callback_sse
	//exec:
	//int ex = func(buf_free, func_userp);
	int (*func)(void*, void*);
	//llm_response_t*
	void* func_userp;
}sse_t;
typedef struct llm_response_timings_t {
	int cache_n;
	int prompt_n;
	double prompt_ms;
	double prompt_per_token_ms;
	double prompt_per_second;
	int predicted_n;
	double predicted_ms;
	double predicted_per_token_ms;
	double predicted_per_second;
}llm_response_timings_t;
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
#define llm_response_timings_analyze(obj, value_type, key, ret, ret_e, ret_v, r_label) do{	\
json_object* timings_obj = json_object_object_get((obj), key);	\
if (json_object_get_type(timings_obj) != json_type_##value_type){	\
	(ret_e) = (ret_v);	goto r_label;}	\
ret = json_object_get_##value_type(timings_obj);	\
}while(0)
void llm_response_timings_debug(llm_response_timings_t t);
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
	int hastoolcall;
	llm_response_timings_t timings;
}llm_response_t;
size_t callback_sse(char* contents, size_t size, size_t nmemb, void* userp);
typedef enum sse_parse_err_t {
	sse_parse_succeed,
	sse_parse_continue,
	sse_llm_response_null_pointer,
	sse_data_null,
	sse_protocol_error,
	sse_parse_json_analyze_root_error,
	sse_parse_json_analyze_delta_error
}sse_parse_err_t;
int sse_parse(void* c, void* userp);
int chat(json_object* context, sse_t* sse);
void tool_call_print(tool_call_t t);