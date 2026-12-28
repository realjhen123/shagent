#include "skill.h"

int main(){
	buffer* buf = NULL;
	buffer_init(&buf, 2048);
	skill_t* skill = malloc(sizeof(skill_t));	
	skill_append_system_prompt(buf, "/home/jhen/.skills", skill);	
	fputs(skill->name->data,stdout);
	buffer_free(skill->name);
	buffer_free(skill->des);
	buffer_free(skill->fullcontent);
	free(skill);
	buffer_free(buf);
}
