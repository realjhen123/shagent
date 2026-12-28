#ifdef __linux__
#include "skill.h"

skill_err_t skill_analyze_from_file(skill_t* skill, const char* filepath){
	FILE* fp = fopen(filepath, "r");
	if (!fp)
		return skill_err_fopen;
	
	int endofhead = -1;
	char* inbuf = NULL;
	size_t cap = 0;
	ssize_t len;
	while ((len = getline(&inbuf, &cap, fp)) != -1){
		if (endofhead != 1 && str_compare_front(inbuf, "---")){
			++endofhead;
		}
		else if (!endofhead && 
			(str_compare_front(inbuf,"name:") || str_compare_front(inbuf, "description:"))){
			char* space = strchr(inbuf, ' ');
			if (!space)
				return skill_err_null_skill;

			if (*++space == '\0')
				return skill_err_null_skill;
			if (skill && str_compare_front(inbuf, "name:"))
				buffer_append(skill->name, space, strlen(space), 1);
			else if (skill && str_compare_front(inbuf, "description:"))
				buffer_append(skill->des, space, strlen(space), 1);
		}else{
			buffer_append(skill->fullcontent, inbuf, strlen(inbuf), 1);	
		}
	}
	free(inbuf);
	fclose(fp);
	return skill_succeed;
	
}
skill_err_t skill_append_system_prompt(buffer* prompt, const char* dirpath, skill_t* skill){
	DIR* dir;
	struct dirent* entry;
	
	dir = opendir(dirpath);

	if (!dir)
			return skill_err_opendir;
	buffer_init(&skill->des, 1024);
	buffer_init(&skill->fullcontent, 1024);
	buffer_init(&skill->name, 1024);

	while ((entry = readdir(dir)) != NULL){
		char filerpath[1024];
		snprintf(filerpath, sizeof(filerpath), "%s/%s/SKILL.md", dirpath, entry->d_name);
		fputs(filerpath,stderr);
		fputc('\n',stderr);
		skill_err_t t = skill_analyze_from_file(skill, filerpath);
	}

	free(dir);
}
#endif //__linux__
