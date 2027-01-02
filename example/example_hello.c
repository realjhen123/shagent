#include "config.h"
#include "ctx_t.h"

int main(void){
    ctx_t* ctx = NULL;
    ctx_t_err_t t = ctx_t_init(&ctx, 0, 0);
    if (t != ctx_t_succeed){
        SHAGENT_ERR("ctx_t_init",ctx_t,t);
        return 0;
    }
	ctx_t_think_effect(ctx, "off");
    ctx_append_messages(ctx->root, "user", "hello! who are you?");
    chat(ctx->root, ctx->sse);
    fputc('\n', stdout);
    return 0;
}
