#include "skill.h"

int main(){
	skill_list_n_t* list = malloc(sizeof(skill_list_n_t));	
	skill_analyze_dir(list, "/home/jhen/.skills");
	skill_list_n_t* head = list;
	while (head->next != NULL){
					if (head && head->d->name->len > 0){
									fputs(head->d->name->data,stderr);
									fputc('\n',stdout);
									if (head->next)
													head = head->next;
					}else
						break;
	}	
}
