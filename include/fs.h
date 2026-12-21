#pragma once
#include <stddef.h>
int fs_is_windows_reserved(const char* name, size_t len);
int fs_is_valid_filename(const char* name);
int fs_mkdir_p(const char* path);
int fs_encode_path_to_name(const char* path, char* out, size_t out_size);
int fs_decode_name_to_path(const char* name, char* out, size_t out_size);