#include "net.h"
#include "config.h"
void tool_call_print(tool_call_t t) {
	fprintf(stdout, "\n\n[tool call]tool id:%d\n", t.id);
	fprintf(stdout, "[tool call]tool call id:%s\n", t.callid);
	fputs("[tool call]para:", stdout);
	fwrite(t.para->data, 1, t.para->len, stdout);
}
void llm_response_timings_debug(llm_response_timings_t t) {
	fprintf(stdout, "\nllm_response_timings\n");
	fprintf(stdout, "cache_n:\t\t%d\n", t.cache_n);
	fprintf(stdout, "prompt_n:\t\t%d\n", t.prompt_n);
	fprintf(stdout, "prompt_ms:\t\t%.2f\n", t.prompt_ms);
	fprintf(stdout, "prompt_per_token_ms:\t%.2f\n", t.prompt_per_token_ms);
	fprintf(stdout, "prompt_per_second:\t%.2f\n", t.prompt_per_second);
	fprintf(stdout, "predicted_n:\t\t%d\n", t.predicted_n);
	fprintf(stdout, "predicted_ms:\t\t%.2f\n", t.predicted_ms);
	fprintf(stdout, "predicted_per_token_ms:\t%.2f\n", t.predicted_per_token_ms);
	fprintf(stdout, "predicted_per_second:\t%.2f\n", t.predicted_per_second);
}
size_t callback_sse(char* contents, size_t size, size_t nmemb, void* userp) {
	const size_t srctotal = size * nmemb;
	sse_t* sse = userp;
	if (!sse)
		return -1;

	if (!sse->buf) {
		sse->buf = malloc(sizeof(buffer));
		if (!sse->buf)
			return -1;
		sse->buf->data = malloc(4096);
		sse->buf->cap = 4096;
		sse->buf->len = 0;
	}

	if (!sse->buf_free) {
		sse->buf_free = malloc(sizeof(buffer));
		if (!sse->buf_free)
			return -1;
		sse->buf_free->data = malloc(4096);
		sse->buf_free->cap = 4096;
		sse->buf_free->len = 0;
	}

	char* p_2_n = memchr(contents, '\n', srctotal);
	char* p_2_r = memchr(contents, '\r', srctotal);

	if (!(p_2_n || p_2_r)) {
		if (buffer_append(sse->buf, contents, srctotal, 1) == buffer_succeed)
			return srctotal;
		else
			return -1;
	}
	if (buffer_append(sse->buf, contents, srctotal, 1) != buffer_succeed)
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
		if (line_len == 0) {
			pos = (size_t)(sep - data) + sep_len;
			continue;
		}
		sse->buf_free->len = 0;
		if (sse->buf_free->data)
			sse->buf_free->data[0] = '\0';
		if (buffer_append(sse->buf_free, data + pos, line_len, 1) != buffer_succeed)
			return -1;
		
		int ex = sse->func(sse->buf_free, sse->func_userp);
		if (ex != sse_parse_continue && ex != sse_parse_succeed) {
			fprintf(stdout, "EC:%d", ex);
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
int sse_parse(void* c, void* userp) {
	buffer* buf = c;
	int ret = 0;
	int isjson = 0;
	llm_response_t* llm_response = userp;
	if (!userp) {
		return sse_llm_response_null_pointer;
	}
	if (buf->len == 0) {
		return sse_data_null;
	}
		
	if (buf->len < 5 || memcmp(buf->data, "data:", 5) != 0) {
		return sse_protocol_error;
	}
	char* json_begin = memchr(buf->data, '{', buf->len);
	if (!json_begin) {
		return sse_parse_continue;
	}
	else
		isjson = 1;
	json_object* root = json_tokener_parse(json_begin);
	if (!root) {
		return sse_parse_json_analyze_root_error;
	}

	json_object* choices = json_object_object_get(root, "choices");
	json_object* c0 = choices ? json_object_array_get_idx(choices, 0) : NULL;
	json_object* finish_reason = c0 ? json_object_object_get(c0, "finish_reason") : NULL;
	json_object* delta = c0 ? json_object_object_get(c0, "delta") : NULL;
	if (!delta) {
		ret = sse_parse_json_analyze_delta_error;
		goto sse_clean;
	}
	if (finish_reason) {
		if (json_object_get_type(finish_reason) == json_type_string) {
			char* f = json_object_get_string(finish_reason);
			if (!strcmp(f, "stop")) {
				json_object* timings = json_object_object_get(root, "timings");
				llm_response_timings_t* t = &llm_response->timings;
				llm_response_timings_analyze(timings, int, "cache_n", t->cache_n, ret, 80, sse_clean);
				llm_response_timings_analyze(timings, int, "prompt_n", t->prompt_n, ret, 81, sse_clean);
				llm_response_timings_analyze(timings, double, "prompt_ms", t->prompt_ms, ret, 82, sse_clean);
				llm_response_timings_analyze(timings, double, "prompt_per_token_ms", t->prompt_per_token_ms, ret, 83, sse_clean);
				llm_response_timings_analyze(timings, double, "prompt_per_second", t->prompt_per_second, ret, 84, sse_clean);
				llm_response_timings_analyze(timings, int, "predicted_n", t->predicted_n, ret, 85, sse_clean);
				llm_response_timings_analyze(timings, double, "predicted_ms", t->predicted_ms, ret, 86, sse_clean);
				llm_response_timings_analyze(timings, double, "predicted_per_token_ms", t->predicted_per_token_ms, ret, 87, sse_clean);
				llm_response_timings_analyze(timings, double, "predicted_per_second", t->predicted_per_second, ret, 88, sse_clean);
			}
		}
	
	}
	char* s = NULL;
	json_object* content = json_object_object_get(delta, "content");
	json_object* reasoning = json_object_object_get(delta, "reasoning_content");
	json_object* tool_calls = json_object_object_get(delta, "tool_calls");
	if (content) {
		if (llm_response->done_reasoning == 0) {
			fputc('\n', stdout);
		}
		fputs("\033[0m", stdout);
		fflush(stdout);
		llm_response->done_reasoning = 1;
		s = json_object_get_string(content);
		if (!s) {
			ret = sse_parse_continue;
			goto sse_clean;
		}
		fprintf(stdout, "%s", s);
		int e = buffer_append(llm_response->content, s, strlen(s), 1);
		if (e != buffer_succeed) {
			ret = 1000 + e;
			goto sse_clean;
		}
	}
	else if (reasoning) {
		fputs("\033[2m\033[3m\033[24m", stdout);
		fflush(stdout);
		llm_response->done_reasoning = 0;
		s = json_object_get_string(reasoning);
		
		if (!s) {
			ret = sse_parse_continue;
			goto sse_clean;
		}
		fprintf(stdout, "%s", s);
		int e = buffer_append(llm_response->reasoning, s, strlen(s), 1);
		if (e != buffer_succeed) {
			ret = 1000 + e;
			goto sse_clean;
		}
	}
	else if (tool_calls) {
		llm_response->hastoolcall = 1;
		
		json_object* tc0 = json_object_array_get_idx(tool_calls, 0);
		json_object* fc = tc0 ? json_object_object_get(tc0, "function") : NULL;
		json_object* tid = tc0 ? json_object_object_get(tc0, "id") : NULL;
		json_object* farg = fc ? json_object_object_get(fc, "arguments") : NULL;
		json_object* fname = fc ? json_object_object_get(fc, "name") : NULL;
		if (json_object_get_type(fname) == json_type_string) {
			const char* name = json_object_get_string(fname);
			if (!name) {
				ret = sse_parse_continue;
				goto sse_clean;
			}
			for (int i = 0; i < llm_response->n_toollist; i++) {
				if (!strcmp(llm_response->toollist[i]->name,name)) {
					llm_response->toolcall.id = i;
					break;
				}
			}
		}
		if (json_object_get_type(tid) == json_type_string) {
			fputc('\n', stdout);
			s = json_object_get_string(tid);
			if (!s) {
				goto sse_clean;
			}
			llm_response->toolcall.callid = malloc(strlen(s) + 1);
			if (!llm_response->toolcall.callid) {
				ret = sse_parse_continue;
				goto sse_clean;
			}
			memcpy(llm_response->toolcall.callid, s, strlen(s));
			llm_response->toolcall.callid[strlen(s)] = '\0';
		}
		if (json_object_get_type(farg) == json_type_string) {
			s = json_object_get_string(farg);
			if (!s) {
				ret = sse_parse_continue;
				goto sse_clean;
			}
			fprintf(stdout, "\033[2m\033[3m\033[4m%s", s);
			int e = buffer_append(llm_response->toolcall.para, s, strlen(s), 1);
			if (e != buffer_succeed) {
				ret = 1000 + e;
				goto sse_clean;
			}
		}
		
	//	tool_call_print(llm_response->toolcall);
	}
sse_clean:
	fflush(stdout);
	json_object_put(root);
	return ret;
}
int chat(json_object* context, sse_t* sse) {
	CURL* curl_ = curl_easy_init();
	curl_easy_setopt(curl_, CURLOPT_URL, OPENAI_API_ROUTE);
	curl_easy_setopt(curl_, CURLOPT_POST, 1L);
	curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, json_object_to_json_string(context));
	curl_easy_setopt(curl_, CURLOPT_POSTFIELDSIZE, strlen(json_object_to_json_string(context)));
	curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, callback_sse);
	curl_easy_setopt(curl_, CURLOPT_WRITEDATA, sse);
	CURLcode res = curl_easy_perform(curl_);
	curl_easy_cleanup(curl_);
	//json_object* receive = json_tokener_parse(buf->data);
	//return json_object_to_json_string_ext(receive, JSON_C_TO_STRING_COLOR | JSON_C_TO_STRING_PRETTY);
	return 0;
}