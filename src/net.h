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
	void* func_userp;
}sse_t;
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
}llm_response_t;
size_t callback_sse(char* contents, size_t size, size_t nmemb, void* userp);
int sse_parse(void* c, void* userp);
int chat(json_object* context, sse_t* sse);
void tool_call_print(tool_call_t t);