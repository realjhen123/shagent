#pragma once
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>
typedef struct {
	char* data;
	size_t len;
	size_t cap;
}buffer;

typedef enum buffer_err_t {
	buffer_object_build_succeed,
	buffer_object_build_malloc_error,
	buffer_data_build_malloc_error,
	buffer_null_pointer,
}buffer_err_t;

buffer_err_t buffer_init(buffer** buf, size_t buffer_size);
void buffer_destroy(buffer* buf);
buffer_err_t buffer_append(buffer* buf, void* data,
	size_t size, int end_zero);
void buffer_swap(buffer* buf1, buffer* buf2);