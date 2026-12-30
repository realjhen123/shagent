#pragma once
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>
typedef struct {
	char* data;
	//used size;
	size_t len;
	//full size
	size_t cap;
}buffer;

typedef enum buffer_err_t {
	buffer_succeed,
	buffer_object_build_malloc_error,
	buffer_data_build_malloc_error,
	buffer_null_pointer,
	buffer_data_null_pointer,
}buffer_err_t;

buffer_err_t buffer_init(buffer** buf, size_t buffer_size);
void buffer_free(buffer* buf);
void buffer_free_list(buffer** buf, int num);
buffer_err_t buffer_append(buffer* buf, const void* data,
	const size_t size, int end_zero);
buffer_err_t buffer_char(buffer* buf, const char* str);
void buffer_swap(buffer* buf1, buffer* buf2);
#define BUFFER_DEBUG(msg,p) buffer_debug_print(msg,p,__FILE__,__LINE__)
void buffer_debug_print(const char* msg, buffer* p, const char* file, int line);

#define SHAGENT_ERR(msg, type, err) do{fprintf(stderr, "\n\n[ERROR]\nmsg:%s\n" #type "_err_t" "\t%d\n%s:%d", (msg), (err), __FILE__, __LINE__);}while(0)
