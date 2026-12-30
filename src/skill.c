#ifdef __linux__
#include "skill.h"

skill_err_t skill_init(skill_t** skill){
		skill_t* skilltarget = malloc(sizeof(skill_t));
		if (!skilltarget)
				return skill_err_malloc;

		buffer_err_t t = buffer_init(&skilltarget->des, 1024);
		if (t != buffer_succeed)
				goto skill_init_err_obj;
		t = buffer_init(&skilltarget->fullcontent, 1024);
		if (t != buffer_succeed)
				goto skill_init_err_fc;
		t = buffer_init(&skilltarget->name, 1024);
		if (t != buffer_succeed)
				goto skill_init_err_name;
		t = buffer_init(&skilltarget->dirpath,1024);
		if (t != buffer_succeed)
				goto skill_init_err_dirpath;

		*skill = skilltarget;
		return skill_succeed;
skill_init_err_dirpath:
		buffer_free(skilltarget->name);
skill_init_err_name:
		buffer_free(skilltarget->fullcontent);
skill_init_err_fc:
		buffer_free(skilltarget->des);
skill_init_err_obj:
		free(skilltarget);
		return skill_err_malloc;
}
skill_err_t skill_free(skill_t* skill){
		buffer_free(skill->des);
		buffer_free(skill->fullcontent);
		buffer_free(skill->name);
		buffer_free(skill->dirpath);
		free(skill);
		return skill_succeed;
}
skill_err_t skill_list_free(skill_list_n_t* first){
		while (first){
				skill_free(first->d);
				skill_list_n_t* last = first;
				first = first->next;
				free(last);
		}
		return skill_succeed;
}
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
						if (!space){
								free(inbuf);
								fclose(fp);
								return skill_err_null_skill;
						}
						if (*++space == '\0'){
								free(inbuf);
								fclose(fp);
								return skill_err_null_skill;
						}
						space[strcspn(space,"\r\n")] = '\0';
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
skill_err_t skill_analyze_dir(skill_list_n_t* skills,const char* dirpath){
		DIR* dir;
		struct dirent* entry;

		dir = opendir(dirpath);

		if (!dir)
				return skill_err_opendir;

		skill_list_n_t* head = skills;
		skill_list_n_t* end = skills;
		while ((entry = readdir(dir)) != NULL){
				if (!head->d){
						head->next = NULL;
						skill_init(&head->d);
				}
				if (!strcmp(entry->d_name,"..") || !strcmp(entry->d_name,"."))
						continue;
				char filerpath[1024];
				snprintf(filerpath, sizeof(filerpath), "%s/%s/SKILL.md", dirpath, entry->d_name);
				skill_err_t t = skill_analyze_from_file(head->d, filerpath);
				if (t == skill_succeed){
						buffer_err_t e = buffer_init(&head->d->fullcontent, 1024);
						if (e != buffer_succeed)
								return skill_err_malloc;
						buffer_append(head->d->dirpath, filerpath,strlen(filerpath), 1);
						head->next = malloc(sizeof(skill_list_n_t));
						end = head;
						head = head->next;
						head->d = NULL;
						head->next = NULL;
				}
		}
		skill_free(head->d);
		free(head);
		end->next = NULL;
		closedir(dir);
		return skill_succeed;
}
#endif //__linux__
