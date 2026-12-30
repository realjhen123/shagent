#pragma once
#ifdef __linux__
#include "buffer.h"
#include "tool.h"
#include <stdio.h>
#include <dirent.h>

typedef enum skill_err_t{
	skill_succeed,
	skill_err_malloc,
	skill_err_fopen,
	skill_err_opendir,
	skill_err_null_skill
}skill_err_t;

typedef struct skill_t{
	buffer* name;
	buffer* des;
	buffer* fullcontent;
	buffer* dirpath;
}skill_t;

typedef struct skill_list_n_t{
	skill_t* d;
	struct skill_list_n_t* next;
}skill_list_n_t;
skill_err_t skill_init(skill_t** skill);
skill_err_t skill_free(skill_t* skill);
skill_err_t skill_list_free(skill_list_n_t* first);
skill_err_t skill_analyze_from_file(skill_t* skill, const char* filepath);
skill_err_t skill_analyze_dir(skill_list_n_t* skills, const char* dirpath);
#endif //__linux__
