#include "fs.h"

#include <string.h>
#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>


#ifdef _WIN32
#define IS_WIN 1
#include <direct.h>
#define make_dir(p) _mkdir(p)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define make_dir(p) mkdir((p), 0755)
#define IS_WIN 0
#endif

int fs_is_windows_reserved(const char* name, size_t len) {
	size_t base = 0;
	while (base < len && name[base] != '.') base++;

	static const char* reserved[] = {
		"CON","PRN","AUX","NUL",
		"COM1","COM2","COM3","COM4","COM5","COM6","COM7","COM8","COM9",
		"LPT1","LPT2","LPT3","LPT4","LPT5","LPT6","LPT7","LPT8","LPT9",
		NULL
	};
	for (int i = 0; reserved[i]; i++) {
		size_t rlen = strlen(reserved[i]);
		if (base != rlen) continue;
		int eq = 1;
		for (size_t j = 0; j < base; j++) {
			if (tolower((unsigned char)name[j]) !=
				tolower((unsigned char)reserved[i][j])) {
				eq = 0; break;
			}
		}
		if (eq) return 1;
	}
	return 0;
}

int fs_is_valid_filename(const char* name) {
	if (!name) return 0;
	size_t len = strlen(name);
	if (len == 0 || len > FILENAME_MAX) return 0;

	if (len == 1 && name[0] == '.') return 0;
	if (len == 2 && name[0] == '.' && name[1] == '.') return 0;

	if (IS_WIN) {
		if (is_windows_reserved(name, len)) return 0;
		char last = name[len - 1];
		if (last == ' ' || last == '.') return 0;
	}

	for (size_t i = 0; i < len; i++) {
		unsigned char c = (unsigned char)name[i];

		if (c < 0x20 || c == 0x7F)return 0;
		if (c == '/' || c == '\\')return 0;
		if (c == '<' || c == '>' || c == ':' ||
			c == '"' || c == '|' || c == '?' || c == '*')
			return 0;
	}

	return 1;
}
int fs_mkdir_p(const char* path) {
	if (!path || path[0] == '\0') return 0;

	size_t len = strlen(path);
	char buf[4096];
	if (len >= sizeof(buf)) return 0;
	memcpy(buf, path, len + 1);

	while (len > 1 && (buf[len - 1] == '/' || buf[len - 1] == '\\'))
		buf[--len] = '\0';

	size_t start = 0;
#ifdef _WIN32
	if (len >= 2 && buf[1] == ':') start = 2;
#endif
	while (start < len && (buf[start] == '/' || buf[start] == '\\'))
		start++;

	if (start >= len) return 1;

	for (size_t i = start; i < len; i++) {
		if (buf[i] != '/' && buf[i] != '\\') continue;

		if (i > start && (buf[i - 1] == '/' || buf[i - 1] == '\\'))
			continue;

		char saved = buf[i];
		buf[i] = '\0';

		int rc = make_dir(buf);
		int e = errno;

		buf[i] = saved;

		if (rc != 0 && e != EEXIST) return 0;
	}

	if (make_dir(buf) != 0 && errno != EEXIST)
		return 0;

	return 1;
}

int fs_encode_path_to_name(const char* path, char* out, size_t out_size) {
	if (!path || !out || out_size == 0) return 0;
	size_t j = 0;
	for (size_t i = 0; path[i]; i++) {
		if (path[i] == '/' || path[i] == '\\') {
			if (j + 2 >= out_size) return 0;
			out[j++] = '-';
			out[j++] = '-';
		}
		else {
			if (j + 1 >= out_size) return 0;
			out[j++] = path[i];
		}
	}
	out[j] = '\0';
	return 1;
}


int fs_decode_name_to_path(const char* name, char* out, size_t out_size) {
	if (!name || !out || out_size == 0) return 0;
	size_t j = 0, i = 0;
	while (name[i]) {
		if (name[i] == '-' && name[i + 1] == '-') {
			if (j + 1 >= out_size) return 0;
			out[j++] = '/';
			i += 2;
		}
		else {
			if (j + 1 >= out_size) return 0;
			out[j++] = name[i++];
		}
	}
	out[j] = '\0';
	return 1;
}
//need free
char* fs_dir(void) {
#ifdef _WIN32
	return _getcwd(NULL, 0);
#else
	return getcwd(NULL, 0);
#endif
}
const char* fs_input(const char* prompt_dir, const char* prompt_file) {
	char* h =
#ifdef _WIN32
	getenv("USERPROFILE");
#else
	getenv("HOME");
#endif
	if (!h)
		return NULL;


}
