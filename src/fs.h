#pragma once
int fs_is_windows_reserved(const char* name, size_t len);
int fs_is_valid_filename(const char* name);
int fs_mkdir_p(const char* path);