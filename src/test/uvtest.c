#include <stdbool.h>
#include <uv.h>
#include <curl/curl.h>
#include <json-c/json.h>
struct buffer {
	char* data;
	size_t len;
	size_t cap;
};
int append_context(json_object* context, const char* role, const char* prompt) {
	json_object* new_message = json_object_new_object();
	json_object_object_add(new_message, "role", json_object_new_string(role));
	json_object_object_add(new_message, "content", json_object_new_string(prompt));
	if (json_object_array_add(json_object_object_get(context, "messages"), new_message) == 0)return true;
	return false;
}
static size_t callback_print_all(char* contents, size_t size, size_t nmemb, void* userp) {
	fwrite(contents, 1, nmemb, stdout);
	return size * nmemb;
}
struct sse_callback {
	struct buffer* buff;
	struct buffer* old;
	int (*func)(void*,void*);
	void* func_userp;
};
static size_t callback_parse(char* contents, size_t size, size_t nmemb, void* userp) {
	struct sse_callback* sse = userp;
	struct buffer* buf = sse->buff;
	size_t srctotal = size * nmemb;
	char* p_2_n = memchr(contents, '\n', srctotal);
	char* p_2_r = memchr(contents, '\r', srctotal);

	if (p_2_n || p_2_r) {
		
		//find \r and/or \n
		if (p_2_n && p_2_r) {
			if (p_2_n + 1 == p_2_r) {
				// undefined SSE behavior.
				// end-of-line is \n\r
				return -1;
			}
		}
		// end-of-line is \n
		if (!p_2_r)
			p_2_r = p_2_n;

		//cut front copy to last one.
		int front_size = p_2_r - contents + buf->len;
		if (buf->cap == 0)
			buf->cap = 1024;
		size_t newcap = buf->cap;
		if (front_size > buf->cap) {
			while (newcap < front_size)
				newcap *= 2;
			char* p = realloc(buf->data, newcap);
			if (!p)
				return -1;
			buf->data = p;
			buf->cap = newcap;
		}
		//append this turn match and last turn to buf->data
		memcpy(buf->data + buf->len, contents, p_2_r - contents);
		buf->len += p_2_r - contents;
		struct buffer* buf_front = buf;
//		fwrite(buf->data, 1, buf->len, stdout);
//		fputs("\n", stdout);
		if (sse->func(buf_front, sse->func_userp) != 0) {
			return -1;
		}
		
		{
			// swap buf and sse->old
			struct buffer tmp = *buf;
			*buf = *sse->old;
			*sse->old = tmp;
			buf->len = 0;
		}
		return srctotal;
	}
	if (!(p_2_n || p_2_r)) {
		/*  find not \r or \n.
			copy to buffer.*/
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

}
int json_parse_sse(void* s_, void* userp) {
	struct buffer* buf = s_;
	if (memcmp(buf->data, "data:", 5))
		return 1;
	char* json_begin = memchr(buf->data, '{', buf->len);
	if (!json_begin)
		return 1;

	json_object* root = json_tokener_parse(json_begin);
	json_object* choices = json_object_object_get(root, "choices");
	json_object* c0 = choices ? json_object_array_get_idx(choices, 0) : NULL;
	json_object* delta = c0 ? json_object_object_get(c0, "delta") : NULL;
	if (!delta)
		return 1;
	const char* s = NULL;
	json_object* content = json_object_object_get(delta, "content");
	json_object* reasoning = json_object_object_get(delta, "reasoning_content");

	if (content && json_object_get_type(content) == json_type_string)
		s = json_object_get_string(content);
	else if (reasoning && json_object_get_type(reasoning) == json_type_string)
		s = json_object_get_string(reasoning);

	if (s) {
		struct buffer* buf = userp;
		memcpy(buf->data + buf->len, s, strlen(s));
		buf->len += strlen(s);

		fwrite(s, 1, strlen(s), stdout);
	}

	return 0;
}
int main() {
	curl_global_init(CURL_GLOBAL_ALL);
	json_object* root = json_object_new_object();
	json_object_object_add(root, "messages", json_object_new_array());
	json_object_object_add(root, "stream", json_object_new_boolean(true));
	append_context(root, "system", "you are a helpful assistant. you need to answer in any time Chinese, answer on text rather than md");
	append_context(root, "user", "what can you do for me?");

	CURL* curl_ = curl_easy_init();
	struct buffer buf = { 0 };
	buf.data = malloc(4096);
	if (!buf.data)
		return -1;
	buf.len = 0;
	buf.cap = 4096;

	struct buffer old = { 0 };
	old.data = malloc(4096);
	if (!old.data)
		return -1;
	old.len = 0;
	old.cap = 4096;

	struct buffer res = { 0 };
	res.data = malloc(4096);
	if (!res.data)
		return -1;
	res.len = 0;
	res.cap = 4096;

	struct sse_callback* sse = malloc(sizeof(struct sse_callback));
	if (!sse)
		return -1;
	sse->buff = &buf;
	sse->old = &old;
	sse->func = json_parse_sse;
	sse->func_userp = &res;

	curl_easy_setopt(curl_, CURLOPT_URL, "http://127.0.0.1:9931/v1/chat/completions");
	curl_easy_setopt(curl_, CURLOPT_POST, 1L);
	curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, json_object_to_json_string(root));
	curl_easy_setopt(curl_, CURLOPT_POSTFIELDSIZE, strlen(json_object_to_json_string(root)));
	curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, callback_parse);
	curl_easy_setopt(curl_, CURLOPT_WRITEDATA, sse);
	CURLcode res_ = curl_easy_perform(curl_);

	//fwrite(res.data, 1, res.len, stdout);
}