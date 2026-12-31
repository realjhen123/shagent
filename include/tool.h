#pragma once
#include "buffer.h"
#include <json-c/json.h>
typedef enum tool_name_id {
	bash,
	skill
}tool_name_id;

typedef struct tool_t {
	json_object* tool;
	tool_name_id id;
	char* name;
	//ctx, arg, userp
	void* (*run)(void*, void*, void*);
}tool_t;

typedef struct tool_call_t {
	tool_name_id id;
	char* callid;
	buffer* para;
}tool_call_t;

#define str_compare_front(str1, str2) (!strncmp((str1),(str2),strlen(str2)))
