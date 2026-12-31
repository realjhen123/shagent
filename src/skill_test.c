#include "ctx_t.h"
#include "skill.h"

int main() {
		skill_list_n_t* list = malloc(sizeof(skill_list_n_t));
		list->d = NULL;
		list->next = NULL;
		skill_analyze_dir(list, "/home/jhen/.skills");
		skill_list_n_t* head = list;
		ctx_t* ctx = NULL;
		ctx_t_init(&ctx,0,0);
		ctx->skill = list;
		buffer* systemprompt = NULL;
		buffer_init(&systemprompt,1024);
		ctx_t_systemprompt(ctx,systemprompt);
		fprintf(stderr,"%x",systemprompt);
		BUFFER_DEBUG("systemprompt",systemprompt);
		head = list;
		buffer_free(systemprompt);
		skill_list_free(ctx->skill);
}
