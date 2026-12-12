#pragma once
#include <json-c/json.h>
#include "tool.h"
json_object* ctx_init(int stream);
int ctx_append_messages(
	json_object* root_ctx,
	const char* role,
	const char* content);
int ctx_append_tools_call(
	json_object* root_ctx,
	const char* reasoning_content,
	json_object* tool_call_para,
	char* tool_call_id
);
int ctx_append_tool_result(
	json_object* root_ctx,
	char* tool_call_id,
	const char* content
);
int ctx_reg_tool(json_object* root_ctx, tool_t tool);
json_object* ctx_make_tools_call(char* id, char* name, char* arguments);