#include "buffer.h"

buffer_err_t buffer_init(buffer** out, size_t buffer_size) {
	buffer* buf = malloc(sizeof(buffer));
	if (!buf)
		return buffer_object_build_malloc_error;

	buf->data = malloc(buffer_size);
	if (!buf->data) {
		free(buf);
		return buffer_data_build_malloc_error;
	}

	buf->len = 0;
	buf->cap = buffer_size;
	*out = buf;
	return buffer_succeed;
}

void buffer_free(buffer* buf) {
	if (!buf) return;
	free(buf->data);
	free(buf);
}
void buffer_free_list(buffer** buf,int num) {
	if (num <= 0)
		return;

	for (int i = 0; i < num; i++) {
		buffer_free(buf[i]);
	}
}
buffer_err_t buffer_append(buffer* buf, const void* data,
	const size_t size, int end_zero) {
	if (!buf)
		return buffer_null_pointer;
	if (!buf || !buf->data)
		return buffer_data_null_pointer;
	
	if (buf->len + size + 1 > buf->cap) {
		size_t newcap = buf->cap != 0 ? buf->cap : 4096;
		while (newcap < size + buf->len + 1)
			newcap *= 2;

		void* p = realloc(buf->data, newcap);
		if (!p)
			return buffer_data_build_malloc_error;
		buf->data = p;
		buf->cap = newcap;
	}

	memcpy(buf->data + buf->len, data, size);
	buf->len += size;
	if (end_zero != 0)
		*(buf->data + buf->len) = '\0';
	return buffer_succeed;
}

void buffer_swap(buffer* buf1, buffer* buf2) {
	buffer tmp = *buf1;
	*buf1 = *buf2;
	*buf2 = tmp;
}

void buffer_debug_print(const char* msg, buffer* p,const char* file, int line) {
	fputs("\n===============", stdout);
	fputs(msg, stdout);
	fputs("===============", stdout);
	fprintf(stdout, "\n%s %d\nBUFFER_DEBUGER_DATA:\n\n", file, line);
	fwrite(p->data, 1, p->len, stdout);
	fprintf(stdout, "\n\nLEN:%zu\tCAP:%zu", p->len, p->cap);
	fputs("\n========END=======", stdout);
}

buffer_err_t buffer_char(buffer* buf, const char* str){
	return buffer_append(buf, str, strlen(str),1);
}
