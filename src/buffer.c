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
	return buffer_object_build_succeed;
}

void buffer_destroy(buffer* buf) {
	if (!buf) return;
	free(buf->data);
	free(buf);
}

buffer_err_t buffer_append(buffer* buf, void* data,
	size_t size, int end_zero) {
	if (!buf || !buf->data)
		return buffer_null_pointer;
	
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
	return 0;
}

void buffer_swap(buffer* buf1, buffer* buf2) {
	buffer tmp = *buf1;
	*buf1 = *buf2;
	*buf2 = tmp;
}