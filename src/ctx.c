#include "ctx.h"
#include "config.h"
json_object* ctx_init(int stream, const char* llm_model) {
	json_object* root_ctx = json_object_new_object();
	if (!root_ctx)
		goto clean_root_ctx;
	int e = 0;
	e |= json_object_object_add(root_ctx, "messages", json_object_new_array());
	e |= json_object_object_add(root_ctx, "tools", json_object_new_array());
	e |= json_object_object_add(root_ctx, "stream", json_object_new_boolean(stream));
	e |= json_object_object_add(root_ctx, "model", json_object_new_string(llm_model));
	if (!e)
		return root_ctx;
clean_root_ctx:
	json_object_put(root_ctx);
	return NULL;
}

int ctx_append_messages(
	json_object* root_ctx,
	const char* role,
	const char* content
) {
	int e = 0;
	json_object* message = json_object_new_object();
	e |= json_object_object_add(message, "role", json_object_new_string(role));
	e |= json_object_object_add(message, "content", json_object_new_string(content));

	if (e) {
		json_object_put(message);
		return 1;
	}
	if (json_object_array_add(json_object_object_get(root_ctx, "messages"), message) == 0)
		return 0;
	else 
		return 1;
}
json_object* ctx_make_tools_call(char* id, char* name, char* arguments) {
	json_object* tool_calls = json_object_new_object();
	json_object_object_add(tool_calls, "id", json_object_new_string(id));
	json_object_object_add(tool_calls, "type", json_object_new_string("function"));
	json_object* func = json_object_new_object();
	json_object_object_add(tool_calls, "function", func);
	json_object_object_add(func, "name", json_object_new_string(name));
	json_object_object_add(func, "arguments", json_object_new_string(arguments));
	return tool_calls;
}
int ctx_append_tools_call(
	json_object* root_ctx,
	const char* reasoning_content,
	json_object* tool_call_para,
	char* tool_call_id
) {
	int e = 0;
	json_object* message = json_object_new_object();
	e |= json_object_object_add(message, "role", json_object_new_string("assistant"));
	e |= json_object_object_add(message, "content", json_object_new_null());
	e |= json_object_object_add(message, "reasoning_content", json_object_new_string(reasoning_content));
	e |= json_object_object_add(message, "tool_calls", json_object_new_array());
	if (e)
		goto clean_ctx_append_tools_call;
	json_object* tool_calls_array = json_object_object_get(message, "tool_calls");
	json_object* new_tool_para = NULL;
	e |= json_object_deep_copy(tool_call_para, &new_tool_para, NULL);
	e |= json_object_array_add(tool_calls_array, new_tool_para);
	
	if (e)
		goto clean_ctx_append_tools_call;
	if (json_object_array_add(json_object_object_get(root_ctx, "messages"), message) == 0)
		return 0;

clean_ctx_append_tools_call:
	json_object_put(message);
	return e;

}

int ctx_append_tool_result(
	json_object* root_ctx,
	char* tool_call_id,
	const char* content
) {
	int e = 0;
	json_object* message = json_object_new_object();
	e |= json_object_object_add(message, "role", json_object_new_string("tool"));
	e |= json_object_object_add(message, "content", json_object_new_string(content));
	e |= json_object_object_add(message, "tool_call_id", json_object_new_string(tool_call_id));
	if (e) {
		json_object_put(message);
		return e;
	}
	if (json_object_array_add(json_object_object_get(root_ctx, "messages"), message) == 0)
		return 0;
	return e;
}

int ctx_reg_tool(json_object* root_ctx, tool_t tool) {
	json_object* tools = json_object_object_get(root_ctx, "tools");
	return json_object_array_add(tools, tool.tool);
}

void tool_call_print(tool_call_t t) {
	fprintf(stdout, "\n\n[tool call]tool id:%d\n", t.id);
	fprintf(stdout, "[tool call]tool call id:%s\n", t.callid);
	fputs("[tool call]para:", stdout);
	fwrite(t.para->data, 1, t.para->len, stdout);
}
void llm_response_usage_debug(llm_response_usage_t t) {
	fprintf(stdout, "\nllm_response_usage\n");
#ifdef defined(LLAMACPP)
	fprintf(stdout, "cache_n:\t\t%d\n", t.cache_n);
	fprintf(stdout, "prompt_n:\t\t%d\n", t.prompt_n);
	fprintf(stdout, "prompt_ms:\t\t%.2f\n", t.prompt_ms);
	fprintf(stdout, "prompt_per_token_ms:\t%.2f\n", t.prompt_per_token_ms);
	fprintf(stdout, "prompt_per_second:\t%.2f\n", t.prompt_per_second);
	fprintf(stdout, "predicted_n:\t\t%d\n", t.predicted_n);
	fprintf(stdout, "predicted_ms:\t\t%.2f\n", t.predicted_ms);
	fprintf(stdout, "predicted_per_token_ms:\t%.2f\n", t.predicted_per_token_ms);
	fprintf(stdout, "predicted_per_second:\t%.2f\n", t.predicted_per_second);
#elif defined(DEEPSEEK)
	fprintf(stdout, "completion_tokens:\t%d\n", t.completion_tokens);
	fprintf(stdout, "prompt_tokens:\t%d\n", t.prompt_tokens);
	fprintf(stdout, "prompt_cache_hit_tokens:\t%d\n", t.prompt_cache_hit_tokens);
	fprintf(stdout, "prompt_cache_miss_tokens:\t%d\n", t.prompt_cache_miss_tokens);
	fprintf(stdout, "total_tokens:\t%d\n", t.total_tokens);
#endif
}
size_t ctx_calc_n(llm_response_usage_t usage) {
	size_t ctx_n =
#ifdef defined(LLAMACPP)
		usage.cache_n + usage.prompt_n + usage.predicted_n;
#elif defined(DEEPSEEK)
		usage.total_tokens;
#else
		0;
#endif
	return ctx_n;
}