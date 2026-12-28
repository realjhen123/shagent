#pragma once
#ifdef __linux__
#include "buffer.h"
#include "tool.h"
#include <stdio.h>
#include <dirent.h>

typedef enum skill_err_t{
	skill_succeed,
	skill_err_fopen,
	skill_err_opendir,
	skill_err_null_skill
}skill_err_t;

typedef struct skill_t{
	buffer* name;
	buffer* des;
	buffer* fullcontent;
}skill_t;

skill_err_t skill_analyze_from_file(skill_t* skill, const char* filepath);
skill_err_t skill_append_system_prompt(buffer* prompt, const char* dirpath, skill_t* skill);
#endif //__linux__
