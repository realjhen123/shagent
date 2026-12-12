#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <pthread.h>
#include <uv.h>
#include <stdbool.h>
#include <curl/curl.h>
#include <json-c/json.h>

#define LLM_RES_CONTENTS 1
#define LLM_RES_REASONING_CONTENTS 0
#define LLM_RES_TOOL_CALLS 2
struct buffer {
	char* data;
	size_t len;
	size_t cap;
};
enum tool_name_id {
	bash
};
struct tool_def {
	json_object* tool;
	enum tool_name_id id;
	char* name;
	void* (*run)(void*);
};
struct tool_call {
	json_object* tools_call_para;
	char* tool_call_id;
	char* tool_result;
};
struct contents_reasoning {
	struct buffer* contents;
	struct buffer* reasoning_contents;
	struct buffer* tools_receive_buf;
	struct tool_call* exec_tool;
	int flag_1; // for time print enter when reasoning ending
	int llm_res_type;
};

#define TOOL_BASH 1
struct buffer* buffer_init(size_t size) {
	struct buffer* buffer = malloc(sizeof(struct buffer));
	if (!buffer)
		return NULL;
	buffer->data = malloc(size);
	if (!buffer->data)
		goto clear_buffer_init;

	buffer->cap = size;
	buffer->len = 0;
	return buffer;
clear_buffer_init:
	free(buffer);
	return NULL;
}
int buffer_append(struct buffer* buf, void* data, size_t size) {
	if (!buf->data)
		return -1;
	//alloc new memory
	if (buf->len + size + 1 > buf->cap) {
		size_t newcap = buf->cap != 0 ? buf->cap : 4096;
		while (newcap < size + buf->len + 1)
			newcap *= 2;

		void* p = realloc(buf->data, newcap);
		if (!p)
			return -1;
		buf->data = p;
		buf->cap = newcap;
	}

	//append
	memcpy(buf->data + buf->len, data, size);
	buf->len += size;
	*(buf->data + buf->len) = '\0';
	return 0;
}
int buffer_swap(struct buffer* buf1, struct buffer* buf2) {
	struct buffer tmp = *buf1;
	*buf1 = *buf2;
	*buf2 = tmp;
	return 0;
}
struct sse_arg {
	struct buffer* buf;
	struct buffer* buf_free;
	int (*func)(void*,void*);
	void* func_userp;
};
struct sse_arg* sse_init() {
	struct sse_arg* sse = malloc(sizeof(struct sse_arg));
	if (!sse)
		return NULL;
	sse->buf = NULL;
	sse->buf_free = NULL;
	return sse;
}
static size_t callback_print(void* contents, size_t size, size_t nmemb, void* userp) {
	fwrite(contents, size, nmemb, stdout);
	fflush(stdout);
	return size * nmemb;
}
static size_t callback_save(void* contents, size_t size, size_t nmemb, void* userp) {
	struct buffer* buf = userp;
	size_t srctotal = size * nmemb;
	size_t need = buf->len + srctotal + 1;
	if (need > buf->cap) {
		size_t newcap = buf->cap ? buf->cap : 4096;
		while (newcap < need)
			newcap *= 2;
		char* p = realloc(buf->data, newcap);
		if (!p)
			return 0;
		buf->data = p;
		buf->cap = newcap;
	}
	memcpy(buf->data + buf->len, contents, srctotal);
	buf->len += srctotal;
	buf->data[buf->len] = '\0';
	return srctotal;
}
static size_t callback_sse(char* contents, size_t size, size_t nmemb, void* userp) {
	const size_t srctotal = size * nmemb;
	struct sse_arg* sse = userp;
	if (!sse)
		return -1;

	if (!sse->buf) {
		sse->buf = malloc(sizeof(struct buffer));
		if (!sse->buf)
			return -1;
		sse->buf->data = malloc(4096);
		sse->buf->cap = 4096;
		sse->buf->len = 0;
	}

	if (!sse->buf_free) {
		sse->buf_free = malloc(sizeof(struct buffer));
		if (!sse->buf_free)
			return -1;
		sse->buf_free->data = malloc(4096);
		sse->buf_free->cap = 4096;
		sse->buf_free->len = 0;
	}

	char* p_2_n = memchr(contents, '\n', srctotal);
	char* p_2_r = memchr(contents, '\r', srctotal);

	if (!(p_2_n || p_2_r)) {
		if (buffer_append(sse->buf, contents, srctotal) == 0)
			return srctotal;
		else
			return -1;
	}
	if (buffer_append(sse->buf, contents, srctotal) != 0)
		return -1;

	char* data = sse->buf->data;
	size_t len = sse->buf->len;
	size_t pos = 0;

	while (pos < len) {
		char* p_n = memchr(data + pos, '\n', len - pos);
		char* p_r = memchr(data + pos, '\r', len - pos);

		char* sep = NULL;
		size_t sep_len = 1;

		if (p_n && p_r) {
			if (p_r < p_n) {
				sep = p_r;
				if (p_n == p_r + 1)
					sep_len = 2;
			}
			else {
				sep = p_n;
			}
		}
		else if (p_n) {
			sep = p_n;
		}
		else if (p_r) {
			sep = p_r;
		}

		if (!sep)
			break;
		if (sep == data + len - 1 && *sep == '\r')
			break;

		size_t line_len = (size_t)(sep - (data + pos));

		sse->buf_free->len = 0;
		if (sse->buf_free->data)
			sse->buf_free->data[0] = '\0';
		if (buffer_append(sse->buf_free, data + pos, line_len) != 0)
			return -1;

		int ex = sse->func(sse->buf_free, sse->func_userp);
		if (ex != 0) {
			fprintf(stdout,"EC:%d",ex);
			return -1;
		}
		pos = (size_t)(sep - data) + sep_len;
	}

	if (pos > 0) {
		memmove(data, data + pos, len - pos);
		sse->buf->len = len - pos;
		data[len - pos] = '\0';
	}

	return srctotal;
}
int append_context_messages(json_object* context, const char* role, const char* prompt, int content_type) {
	json_object* new_message = json_object_new_object();
	json_object_object_add(new_message, "role", json_object_new_string(role));
	json_object_object_add(new_message, content_type == LLM_RES_CONTENTS ? "content" : "reasoning_content", json_object_new_string(prompt));
	if (json_object_array_add(json_object_object_get(context, "messages"), new_message) == 0)return true;
	return false;
}
int append_context_with_tool_call(json_object* context,
	const char* prompt,struct tool_call tool) {
	json_object* new_message = json_object_new_object();
	json_object_object_add(new_message, "role", json_object_new_string("assistant"));
	json_object_object_add(new_message, "reasoning_content", json_object_new_string(prompt));
	json_object_object_add(new_message, "content", json_object_new_null());
	json_object_object_add(new_message, "tool_calls", json_object_new_object());
	json_object_array_add(new_message, tool.tools_call_para);
	json_object* new_message_tool = json_object_new_object();
	json_object_object_add(new_message_tool, "role", json_object_new_string("tool"));
	json_object_object_add(new_message_tool, "tool_call_id", json_object_new_string(tool.tool_call_id));
	json_object_object_add(new_message_tool, "content", json_object_new_string(tool.tool_result));
	if ((json_object_array_add(json_object_object_get(context, "messages"), new_message) == 0) && 
		(json_object_array_add(json_object_object_get(context, "messages"), new_message_tool) == 0))return true;
	return false;
}

#include "tool/bash.h"

int json_parse_sse(void* s_, void* userp) {
	struct buffer* buf = s_;
	struct contents_reasoning* cr = userp;
	if (buf->len == 0)
		return 0;
	if (buf->len < 5 || memcmp(buf->data, "data:", 5) != 0)
		return 0;
	char* json_begin = memchr(buf->data, '{', buf->len);
	if (!json_begin)
		return 0;
	json_object* root = json_tokener_parse(json_begin);
	if (!root)
		return 0;
	json_object* choices = json_object_object_get(root, "choices");
	json_object* c0 = choices ? json_object_array_get_idx(choices, 0) : NULL;
	json_object* delta = c0 ? json_object_object_get(c0, "delta") : NULL;
	if (!delta)
		return 3;
	const char* s = NULL;
	json_object* content = json_object_object_get(delta, "content");
	json_object* reasoning = json_object_object_get(delta, "reasoning_content");
	json_object* tool_calls = json_object_object_get(delta, "tool_calls");
	
	int flag_content;
	json_object* op; 
	if (content) {
		flag_content = LLM_RES_CONTENTS;
		op = content;
	}
	else if (reasoning) {
		flag_content = LLM_RES_REASONING_CONTENTS;
		op = reasoning;
	}
	else if (tool_calls) {
		flag_content = LLM_RES_TOOL_CALLS;
		op = tool_calls;
	}
	else
		flag_content = -1;
	cr->llm_res_type = flag_content;
	/*
	if (content && json_object_get_type(content) == json_type_string)
		s = json_object_get_string(content);
	else if (reasoning && json_object_get_type(reasoning) == json_type_string)
		s = json_object_get_string(reasoning);
	*/
	if (flag_content == LLM_RES_CONTENTS || flag_content == LLM_RES_REASONING_CONTENTS) {
		if (json_object_get_type(op) == json_type_string) {
			s = json_object_get_string(op);
		}
	}
	else if (flag_content == LLM_RES_TOOL_CALLS && s) {
		json_object* tools = json_object_array_get_idx(op, 0);
		json_object* id = tools ? json_object_object_get(tools, "id") : NULL;
		json_object* function = tools ? json_object_object_get(tools, "function") : NULL;
		json_object* func_name = function ? json_object_object_get(function, "name") : NULL;
		json_object* func_arg = function ? json_object_object_get(function, "arguments") : NULL;
		json_object* stop = choices ? json_object_object_get(choices, "finish_reason") : NULL;

		
		if (json_object_get_type(stop) == json_type_string) {
			char* stop_str = json_object_get_string(stop);
			if (!strcmp(stop_str, "stop")) {
				if (json_object_get_type(func_name) == json_type_string) {
					char* func_name_str = json_object_get_string(func_name);
					if (func_name_str == "bash") {
						struct tool_call* bash_tc = malloc(sizeof(struct tool_call));
						bash_tc->tool_result = tool_bash->run((void*)func_arg);
						json_object_deep_copy(func_arg, &bash_tc->tools_call_para, NULL);
						cr->exec_tool = bash_tc;
					}
				}
			}
			else {
				char* str = json_object_get_string(func_arg);
				buffer_append(cr->tools_receive_buf, str, strlen(str));
			}
		}
	}

	if (s) {
		
		if (flag_content == LLM_RES_REASONING_CONTENTS) {
			cr->flag_1 = 0;
			fputs("\033[2m\033[3m", stdout);
			if (cr && cr->reasoning_contents)
				buffer_append(cr->reasoning_contents, s, strlen(s));
			else 
				return -1;
		}
		else {
			if (cr->flag_1 == 0) {
				fputc('\n', stdout);
				cr->flag_1 = 1;
			}
			if (cr && cr->contents)
				buffer_append(cr->contents, s, strlen(s));
			else return -1;
			fputs("\033[0m", stdout);
		}
		fwrite(s, 1, strlen(s), stdout);
		fflush(stdout);
	}
	json_object_put(root);
	return 0;
}
bool chat(json_object* context, struct sse_arg* sse) {
	CURL* curl_ = curl_easy_init();
	curl_easy_setopt(curl_, CURLOPT_URL, "http://127.0.0.1:9931/v1/chat/completions");
	curl_easy_setopt(curl_, CURLOPT_POST, 1L);
	curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, json_object_to_json_string(context));
	curl_easy_setopt(curl_, CURLOPT_POSTFIELDSIZE, strlen(json_object_to_json_string(context)));
	curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, callback_sse);
	curl_easy_setopt(curl_, CURLOPT_WRITEDATA, sse);
	CURLcode res = curl_easy_perform(curl_);

	//json_object* receive = json_tokener_parse(buf->data);
	//return json_object_to_json_string_ext(receive, JSON_C_TO_STRING_COLOR | JSON_C_TO_STRING_PRETTY);
	return true;
}


int main() {
	tool_bash = tool_bash_reg();
	curl_global_init(CURL_GLOBAL_ALL);
	//debug
	{
		json_object* r = json_object_new_object();
		json_object_object_add(r, "tools", json_object_new_array());
		json_object* t = json_object_object_get(r, "tools");
		json_object_array_add(t, tool_bash->tool);
		json_object_object_add(r, "messages", json_object_new_array());
		json_object_object_add(r, "stream", json_object_new_boolean(true));
		append_context_messages(r, "system", "you are a helpful assistant", LLM_RES_CONTENTS);
		append_context_messages(r, "user", "call bash tool with ls", LLM_RES_CONTENTS);
		CURL* curl_ = curl_easy_init();
		curl_easy_setopt(curl_, CURLOPT_URL, "http://127.0.0.1:9931/v1/chat/completions");
		curl_easy_setopt(curl_, CURLOPT_POST, 1L);
		curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, json_object_to_json_string(r));
		curl_easy_setopt(curl_, CURLOPT_POSTFIELDSIZE, strlen(json_object_to_json_string(r)));
		curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, callback_print);
		CURLcode res = curl_easy_perform(curl_);
		return 0;
	}
	//end debug
	json_object* root = json_object_new_object();
	json_object_object_add(root, "tools", json_object_new_array());
	json_object* t = json_object_object_get(root, "tools");
	json_object_array_add(t, tool_bash->tool);
	json_object_object_add(root, "messages", json_object_new_array());
	json_object_object_add(root, "stream", json_object_new_boolean(true));
	append_context_messages(root,"system", "you are a helpful assistant", LLM_RES_CONTENTS);
	bool need_continue = false;
	do {
		if (!need_continue) {
			char in[512] = { 0 };
			fputc('\n', stdout);
			fgets(in, 512, stdin);
			in[strcspn(in, "\r\n")] = '\0';
			if (!strcmp(in, "/ctx")) {
				fputs(json_object_to_json_string_ext(root, JSON_C_TO_STRING_COLOR | JSON_C_TO_STRING_PRETTY), stdout);
				fputc('\n', stdout);
				fflush(stdout);
				continue;
			}
			else if (!strcmp(in, "/exit")) {
				break;
			}

			append_context_messages(root, "user", in, LLM_RES_CONTENTS);
		}/*
		struct sse_arg* sse = malloc(sizeof(struct sse_arg));
		if (!sse)
			return -1;
		struct buffer* buf = malloc(sizeof(struct buffer));
		if (!buf)
			return -1;
		buf->data = malloc(4096);
		if (!buf->data)
			return -1;
		buf->len = 0;
		buf->cap = 4096;*/
		struct sse_arg* sse = sse_init();
		struct contents_reasoning* cr = malloc(sizeof(struct contents_reasoning));
		if (!cr)
			break;
		cr->contents = buffer_init(4096);
		cr->reasoning_contents = buffer_init(4096);
		cr->tools_receive_buf = buffer_init(4096);
		cr->flag_1 = 0;
		sse->buf = NULL;
		sse->buf_free = NULL;
		sse->func = json_parse_sse;
		sse->func_userp = cr;
		chat(root, sse);
		if (cr->llm_res_type == LLM_RES_CONTENTS) {
			append_context_messages(root, "assistant", cr->contents->data, LLM_RES_CONTENTS);
			need_continue = false;
		}
		else if (cr->llm_res_type == LLM_RES_TOOL_CALLS) {
			append_context_with_tool_call(root, cr->reasoning_contents->data, *cr->exec_tool);
			need_continue = true;
		}
		free(sse);
	} while (true);
		//	fwrite(rs,1,strlen(rs),stdout);
	json_object_put(root);
	fputs("\033[0m", stdout);
	/*
	CURL* curl_ = curl_easy_init();
	json_object* root = json_object_new_object();

	json_object* messages = json_object_new_array();
	json_object_object_add(root, "messages",messages);

	json_object* system_message = json_object_new_object();
	json_object_object_add(system_message, "role", json_object_new_string("system"));
	json_object_object_add(system_message, "content", json_object_new_string("You are a helpful assistant."));
	json_object_array_add(messages, system_message);

	json_object* user_message = json_object_new_object();
	json_object_object_add(user_message, "role", json_object_new_string("user"));
	json_object_object_add(user_message, "content", json_object_new_string("Hello!Who are you?"));
	json_object_array_add(messages, user_message);

	json_object_object_add(root, "stream", json_object_new_boolean(false));

	puts(json_object_to_json_string_ext(root, JSON_C_TO_STRING_PRETTY));

	struct buffer buf = {0};
	buf.data = malloc(4096);
	if (!buf.data)
		return -1;
	buf.len = 0;
	buf.cap = 4096;
	curl_easy_setopt(curl_,CURLOPT_URL,"http://127.0.0.1:9931/v1/chat/completions");
	curl_easy_setopt(curl_, CURLOPT_POST, 1L);
	curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, json_object_to_json_string(root));
	curl_easy_setopt(curl_, CURLOPT_POSTFIELDSIZE, strlen(json_object_to_json_string(root)));
	curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, save_callback);
	curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &buf);
	CURLcode res = curl_easy_perform(curl_);
	if (buf.data)fwrite(buf.data, 1, buf.len, stdout);
	json_object_put(root);*/
}
