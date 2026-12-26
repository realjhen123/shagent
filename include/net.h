#pragma once
#include "buffer.h"
#include "tool.h"
#include "ctx.h"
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