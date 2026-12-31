#include "ctx_t.h"
#include "skill.h"

int main() {
		skill_list_n_t* list = malloc(sizeof(skill_list_n_t));
		list->d = NULL;
		list->next = NULL;
		char* home = 
#ifdef __linux__
			getenv("HOME");
#elif defined(_WIN32)
		getenv("USERPROFILE");
#else
		".";
#endif
		char path[256];
		snprintf(path, sizeof(path), "%s/.skills",home);
		skill_analyze_dir(list, path);
		ctx_t* ctx = NULL;
		ctx_t_init(&ctx,0,0);
		ctx->skill = list;
		buffer* systemprompt = NULL;
		buffer_init(&systemprompt,1024);
		ctx_t_systemprompt(ctx,systemprompt);
		BUFFER_DEBUG("systemprompt",systemprompt);
		fputc('\n', stdout);
		buffer_free(systemprompt);
		ctx_t_free(ctx);
}
