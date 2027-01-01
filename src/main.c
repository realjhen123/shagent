#define _GNU_SOURCE
#include "config.h"
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <pthread.h>
#include <uv.h>
#include <stdbool.h>
#include <curl/curl.h>
#include <json-c/json.h>
#include <locale.h>
#include <errno.h>
#ifndef _WIN32
#include <readline/readline.h>
#endif

#include "buffer.h"
#include "fs.h"
#include "ctx.h"
#include "net.h"
#include "tool.h"
#include "tool/bash.h"
#include "tool/skill_tool.h"
#include "ctx_t.h"
int main() {
	if (0){
		// hello message
		ctx_t* t = NULL;
		ctx_t_init(&t, 0, 0);
		ctx_t_think_effect(t, "off");
		ctx_append_messages(t->root, "system", "you are a friendly assistant, you need to say hello in simple and short.");
		chat(t->root, t->sse);
		ctx_t_free(t);
		fputc('\n', stdout);
	}
	setlocale(LC_ALL, "");
#ifdef __linux__
	system("stty iutf8");
#endif
	ctx_t* ctx = NULL;
	ctx_t_err_t ctx_t_err = ctx_t_init(&ctx, 2, 2);
	if (ctx_t_err != ctx_t_succeed) {
		fprintf(stdout, "[ERROR]ctx_t_err_t:%d\n%s %d", ctx_t_err, __FILE__, __LINE__);
		return 0;
	}
	ctx_t_think_effect(ctx, "high");
	ctx_t_reg_tool(ctx, tool_bash_reg);
	ctx_t_reg_tool(ctx, tool_skill_reg);
	buffer_init(&ctx->tool_buf[bash], 4096);
	buffer_init(&ctx->tool_buf[skill],8);
	ctx->skill = malloc(sizeof(skill_list_n_t));
	ctx->skill->d = NULL;
	ctx->skill->next = NULL;
	{
		char* home = 
#ifdef __linux__
			getenv("HOME");
#elif defined(_WIN32)
		getenv("USERPROFILE");
#else
		".";
#endif
		char cwd[256];
#ifdef __linux__
		getcwd(cwd,sizeof(cwd));
#elif defined(_WIN32)
		_getcwd(cwd,sizeof(cwd));
#else
		cwd = ".";
#endif
		char skillpath_home[512], skillpath_local[512];
		snprintf(skillpath_home, sizeof(skillpath_home),"%s/.skills", home);
		snprintf(skillpath_local, sizeof(skillpath_local),"%s/.skills",cwd);
		skill_analyze_dir(ctx->skill, skillpath_home);
		skill_analyze_dir(ctx->skill,skillpath_local);
		buffer* systemprompt = NULL;
		buffer_init(&systemprompt, 1024);
		ctx_t_systemprompt(ctx, systemprompt);
		ctx_append_messages(ctx->root, "system", systemprompt->data);
		buffer_free(systemprompt);
	}
	int ctx_n = 0;
	int iswelcome = 1;
	int hasCommand = 0;
#ifndef _WIN32
		char* input_str = NULL;
#else
		char input_str[512];
#endif
	do {
		if (ctx->res->hastoolcall == 0) {
			if (!iswelcome && !hasCommand)
				fputc('\n', stdout);
			if (ctx->sessionname){
				if (ctx->sessionname->len > 0){
					fputs(ctx->sessionname->data,stdout);
					fputc(' ',stdout);
				}
			}
#ifndef _WIN32
			input_str = readline(">");
#else
			fputc('\n', stdout);
			fflush(stdout);
			fgets(input_str, 256, stdin);
			input_str[strcspn(input_str, "\r\n")] = '\0';
#endif
			if (input_str[0] == '/' || input_str[0] == '!')
				hasCommand = 1;
			else
				hasCommand = 0;
			if (str_compare_front(input_str, "/ctxuse")) {
				fprintf(stdout, "ctx: %d\n", ctx_n);
				continue;
			}
			else if (str_compare_front(input_str,"/ctx")) {
				fputs(json_object_to_json_string_ext(ctx->root, JSON_C_TO_STRING_COLOR | JSON_C_TO_STRING_PRETTY), stdout);
				fputc('\n', stdout);
				fflush(stdout);
				continue;
			}
			else if (str_compare_front(input_str, "/token")) {
				llm_response_usage_debug(ctx->res->usage);
				continue;
			}
			else if (str_compare_front(input_str, "/exit")) {
				break;
			}
			else if (str_compare_front(input_str, "/save") ||
					str_compare_front(input_str, "/analyze") ||
					str_compare_front(input_str, "/load")) {
				int need_input = 0;
				if (!ctx->sessionfile) {
					buffer_err_t t = buffer_init(&ctx->sessionfile, 255);
					if (t != buffer_succeed) {
						SHAGENT_ERR("ctx->sessionfile", buffer, t);
						return 0;
					}

					need_input = 1;
				}
				if (!ctx->sessionname) {
					buffer_err_t t = buffer_init(&ctx->sessionname, 255);
					if (t != buffer_succeed) {
						SHAGENT_ERR("ctx->sessionname", buffer, t);
						return 0;
					}
				}
				else {
					char* space = strchr(input_str, ' ');
					if (space)
						need_input = 1;
				}
				if (need_input) {
					char in_sessionname[256];
					char in_savehome;
					fputs("Session name:", stdout);
					fgets(in_sessionname, sizeof(in_sessionname), stdin);
					fputs("Save home (~ or .):", stdout);
					in_savehome = fgetc(stdin);
					in_sessionname[strcspn(in_sessionname, "\r\n")] = '\0';
					if (in_savehome != '\n') {
						int _r_tmp;
						while ((_r_tmp = getchar()) != '\n' && _r_tmp != EOF);
					}

					if (!fs_is_valid_filename(in_sessionname)) {
						fputs("Input Not valid filename\n", stderr);
						continue;
					}
					if (in_savehome != '~' && in_savehome != '.') {
						fputs("Save home need ~ or .", stderr);
						continue;
					}
					ctx->sessionname->len = 0;
					buffer_append(ctx->sessionname, in_sessionname, strlen(in_sessionname), 1);
					ctx->sessionfile->len = 0;
					const char* home =
#ifdef __linux__
						getenv("HOME");
#elif defined(_WIN32)
					getenv("USERPROFILE");
#else
					".";
#endif
					;
					if (in_savehome == '~')
						buffer_append(ctx->sessionfile, home, strlen(home), 0);
					else
						buffer_append(ctx->sessionfile, ".", strlen("."), 0);
					buffer_append(ctx->sessionfile, "/.shagent/sessions/", strlen("/.shagent/sessions/"), 1);
					fs_mkdir_p(ctx->sessionfile->data);
					buffer_append(ctx->sessionfile, in_sessionname, strlen(in_sessionname), 0);
					buffer_append(ctx->sessionfile, ".jsonl", strlen(".jsonl"), 1);
				}
				if (str_compare_front(input_str, "/save")) {
					ctx_t_err_t s = ctx_t_save_to_file(ctx, ctx->sessionfile->data);
					if (s == ctx_t_succeed)
						fputs("DONE\n", stdout);
					else {
						SHAGENT_ERR(strerror(errno), ctx_t, s);
						fputc('\n', stdout);
					}
				}
				else if (str_compare_front(input_str, "/load") || str_compare_front(input_str, "/load")) {
					if (ctx_t_analyze_from_file(ctx, ctx->sessionfile->data) == ctx_t_succeed)
						fputs("DONE\n", stdout);
					else
						fputs("Session not exist\n", stdout);
				}
				continue;
			}
			else if (str_compare_front(input_str, "/append")) {
				char role[16];
				char content[1024];
				fputs("role:", stdout);
				fgets(role, 16, stdin);
				fputs("content:", stdout);
				fgets(content, 1024, stdin);
				role[strcspn(role, "\r\n")] = '\0';
				content[strcspn(content, "\r\n")] = '\0';
				ctx_append_messages(ctx->root, role, content);
				continue;
			}
			else if (str_compare_front(input_str, "/effect") ||
					str_compare_front(input_str, "/think")) {
				char* space = strchr(input_str, ' ');
				int done = 1;
				if (space) {
					++space;
					if (*space != '\0') {
						if (str_compare_front(space, "off"))
							ctx_t_think_effect(ctx, "off");
						else if (str_compare_front(space, "low"))
							ctx_t_think_effect(ctx, "low");
						else if (str_compare_front(space, "medium"))
							ctx_t_think_effect(ctx, "medium");
						else if (str_compare_front(space, "high"))
							ctx_t_think_effect(ctx, "high");
						else if (str_compare_front(space, "xhigh"))
							ctx_t_think_effect(ctx, "xhigh");
						else done = 0;
					}
				}
				else {
					done = 0;
				}
				if (!done) {
					fputs("/effect <off | low | medium | high | xhigh>\n", stdout);
				}
				else {
					fputs("DONE\n", stdout);
				}
				continue;
			}
			else if (str_compare_front(input_str,"/latest") || str_compare_front(input_str,"/last") || str_compare_front(input_str,"/up")){
				json_object* messages = json_object_object_get(ctx->root, "messages");
				if (json_object_get_type(messages) != json_type_array){
					fputs("messages is not array", stderr);
					continue;
				}
				int len = json_object_array_length(messages);
				json_object* out = json_object_new_array();
				for (int i = len - 1;i >= 0;i--){
					json_object* it = json_object_array_get_idx(messages, i);
					json_object* role_obj = json_object_object_get(it, "role");
					if (json_object_get_type(role_obj) != json_type_string){
						fputs("role is not string", stderr);
						break;
					}

					const char* role = json_object_get_string(role_obj);
					if (str_compare_front(role, "user")){
						json_object* new_obj = NULL;
						json_object_deep_copy(it, &new_obj, NULL);
						json_object_array_add(out, new_obj);
						break;
					}
					else if (str_compare_front(role, "assistant")){
						json_object* content_obj = json_object_object_get(it, "content");
						if (json_object_get_type(content_obj) != json_type_string){
							continue;
						}
						json_object* new_obj = NULL;
						json_object_deep_copy(it, &new_obj, NULL);
						json_object_array_add(out, new_obj);
					}
				}
				int outlen = json_object_array_length(out);
				for (int i = outlen - 1;i >= 0;i--){
					json_object* it = json_object_array_get_idx(out, i);
					fprintf(stdout, " --- [role:%s]\n%s\n",
							json_object_get_string(json_object_object_get(it,"role")),
							json_object_get_string(json_object_object_get(it, "content")));
				}
				json_object_put(out);
				continue;
			}
#ifdef __linux
			else if (str_compare_front(input_str, "/ls")) {
				FILE* fp = popen("if [ ! \"$(pwd)\" = \"$HOME\" ];\
then echo --- on $(pwd);ls $(pwd)/.shagent/sessions;fi;echo --- on $HOME; ls ~/.shagent/sessions;", "r");
				if (!fp) {
					perror("popen");
					return 1;
				}
				char buf[256];
				while (fgets(buf, sizeof(buf), fp) != NULL) {
					fprintf(stdout, "%s", buf);
				}
				int status = pclose(fp);
				if (status == -1) {
					perror("pclose");
					return 1;
				}
				continue;
			}
#endif
			else if (input_str[0] == '!') {
#ifdef __linux__
				FILE* fp = popen(&input_str[1], "r");
				if (!fp) {
					perror("popen");
					return 1;
				}

				char buf[256];
				while (fgets(buf, sizeof(buf), fp) != NULL) {
					fprintf(stdout,"%s", buf);
				}

				int status = pclose(fp);
				if (status == -1) {
					perror("pclose");
					return 1;
				}
#else
				fputs("feature ! only support linux", stdout);
#endif
				continue;
			}
			else if (input_str[0] == '/') {
				fputs("No-op\n", stdout);
				continue;
			}
			ctx_append_messages(ctx->root, "user", input_str);
		}
		iswelcome = 0;
		ctx_t_err = ctx_t_reset_before_work(ctx);
		if (ctx_t_err != ctx_t_succeed) {
			fprintf(stdout, "[ERROR]ctx_t_err_t:%d\n%s %d", ctx_t_err, __FILE__, __LINE__);
			return 0;
		}
		chat(ctx->root, ctx->sse);
		size_t ctx_ntmp = ctx_calc_n(ctx->res->usage);
		if (ctx_ntmp != 0) ctx_n = ctx_ntmp;
		ctx->res->done_reasoning = 0;
		if (ctx->res->hastoolcall == 1) {
			ctx_t_toolrun(ctx);
		}
		else {
			if (ctx_append_messages(ctx->root, "assistant", ctx->res->content->data) != 0) {
				fputs("\n\nctx_append_messages ERROR\n", stdout);
				return 0;
			}
		}
//#define AUTO_COMPRESS
#ifdef AUTO_COMPRESS
#define AUTO_COMPRESS_P 0.8
#define CTX_MAX 260000
//#define CTX_MAX 4096
		if (ctx_n >= (int)(CTX_MAX * AUTO_COMPRESS_P)){
			int hastoolcall_tag = ctx->res->hastoolcall;
			json_object* messages = json_object_object_get(ctx->root, "messages");
			json_object* new_messages = json_object_new_array();
			json_object* systemprompt = NULL;
			if (json_object_get_type(messages) == json_type_array){
				int len = json_object_array_length(messages);
				int addnext = 0;
				int forsize = 0;
				if (len <= 10)forsize = 0;
				else forsize = len - 10;
				for (int i = forsize;i <= len - 1;i++){
					json_object* it = json_object_array_get_idx(messages, i);
					json_object* new_message =NULL;
					if (addnext)
						continue;
					const char* role = json_object_get_string(json_object_object_get(it, "role"));
					
					if (!strcmp(role, "assistant")){
						json_object* content_obj = json_object_object_get(it, "content");
						if (json_object_get_type(content_obj) == json_type_null){
							json_object* toolcall_obj = json_object_object_get(it, "tool_calls");
							const char* name = json_object_get_string(json_object_object_get(json_object_object_get(json_object_array_get_idx(toolcall_obj, 0), "function"), "name"));
							if (!strcmp(name, "skill")){
								addnext = 1;
								continue;
							}
						}
					}
					json_object_deep_copy(it, &new_message, NULL);
					json_object_array_add(new_messages, new_message);
				}
				addnext = 0;
				for (int i = 0;i <= len - 1;i++){
					json_object* it = json_object_array_get_idx(messages, i);
					json_object* new_message =NULL;
					const char* role = json_object_get_string(json_object_object_get(it, "role"));

					if (addnext){
						json_object_deep_copy(it, &new_message, NULL);
						json_object_array_insert_idx(new_messages, 1, new_message);
						addnext = 0;
						continue;
					}
					if (!strcmp(role, "assistant")){
						json_object* content_obj = json_object_object_get(it, "content");
						if (json_object_get_type(content_obj) == json_type_string){
							json_object_deep_copy(it, &new_message, NULL);
						}
						else {
							json_object* toolcall_obj = json_object_object_get(it, "tool_calls");
							const char* name = json_object_get_string(json_object_object_get(json_object_object_get(json_object_array_get_idx(toolcall_obj, 0), "function"), "name"));
							if (!strcmp(name, "skill")){
								json_object_deep_copy(it, &new_message, NULL);
								json_object_array_insert_idx(new_messages, 0, new_message);
								addnext = 1;
							}
						}
					}else if (!strcmp(role, "system")){
						json_object_deep_copy(it, &systemprompt, NULL);
					}
				}
			}
			{
				ctx_t_reset_before_work(ctx);
				ctx_append_messages(ctx->root, "system", "\
						Compress the conversation into a concise context summary.\n\
						\n\
						Preserve:\n\
						- User requirements and preferences\n\
						- Important decisions and conclusions\n\
						- Current task and progress\n\
						- Technical details, variable names and code constraints\n\
						- Unresolved issues and next steps\n\
						\n\
						Do not repeat system instructions.\n\
						Do not invent information.\n\
						Output only the compressed context.\n\
						");
				chat(ctx->root, ctx->sse);
				char* _content = strdup(ctx->res->content->data);
				buffer* buf_ = NULL;
				buffer_init(&buf_, 1024);
				buffer_char(buf_, "\
						[COMPRESSED HISTORY — BACKGROUND ONLY]\n\
						\n\
						The block below summarizes earlier, compacted turns. It is not a new user request and does not override later messages. The messages after it are the most recent original messages. If the summary conflicts with a recent message, follow the recent message; the latest user instruction wins. Do not guess dropped details; use preserved identifiers/conclusions or re-fetch via tools.\n\
						\n\
						--- BEGIN COMPRESSED SUMMARY ---\n");
				buffer_append(buf_, ctx->res->content->data, ctx->res->content->len, 1);
				buffer_char(buf_, "--- END COMPRESSED SUMMARY ---\nContinue from the most recent original messages below.");
				json_object* new_com = json_object_new_object();
				json_object_object_add(new_com, "role", json_object_new_string("system"));
				json_object_object_add(new_com, "content", json_object_new_string(buf_->data));
				json_object_array_insert_idx(new_messages, 0, new_com);
				buffer_free(buf_);
				free(_content);
			}
			json_object_array_insert_idx(new_messages, 0, systemprompt);
			json_object_object_add(ctx->root, "messages", new_messages);
			ctx->res->hastoolcall = hastoolcall_tag;
		}
#endif
#ifndef _WIN32
		free(input_str);
		input_str = NULL;
#endif 
	} while (true);
#ifndef _WIN32
	free(input_str);
#endif 
	ctx_t_free(ctx);
	return 0;
}
