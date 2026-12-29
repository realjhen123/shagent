#include "skill.h"

int main() {
		skill_list_n_t* list = malloc(sizeof(skill_list_n_t));
		list->d = NULL;
		list->next = NULL;
		skill_analyze_dir(list, "/home/jhen/.skills");
		skill_list_n_t* head = list;
		while (head) {
				if (head->d){	
						fputs(head->d->name->data, stderr);
						fputc('\n', stdout);
						head = head->next;
				}
		}
		head = list;
		while (head){
				skill_free(head->d);
				free(head->d);
				head->d = NULL;
				head = head->next;
		}
		free(list);
}
