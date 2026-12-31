#pragma once

#include <json-c/json.h>
#include "ctx_t.h"
#include "tool.h"

void* tool_skill_exec(void* ctx, void* arg, void* userp) {
	(void)userp;
	json_object* command = json_tokener_parse(((buffer*)arg)->data);
	const char* skill_name = json_object_get_string(json_object_object_get(command, "name"));
	ctx_t* c = ctx;
	skill_list_n_t* head = c->skill;
	skill_list_n_t* target = NULL;
	while (head){
		if (head->d) {
			if (!strcmp(head->d->name->data,skill_name)){
				target = head;
				break;
			}
		}
		head = head->next;
	}
	json_object_put(command);
	if (target){
		return target->d->fullcontent->data;
	}else{
		return "tool not found";
	}
}

tool_t* tool_skill_reg() {
    tool_t* tool = malloc(sizeof(tool_t));
    if (!tool)
        return NULL;
    tool->id = skill;
    tool->name = "skill";
    tool->run = tool_skill_exec;
    tool->tool = json_tokener_parse("{\"type\":\"function\",\
\"function\":{\
\"name\": \"skill\",\
\"description\": \"\
Load the full content of a skill advertised in the system prompt so you can follow its instructions.\n\
Load one skill each function call.\n\
Each skill is listed with <name>, <description> and <location>.\n\
Pass the skill 'name' shown in <name>.\
\",\"parameters\":{\
\"type\":\"object\",\
\"properties\":{\
\"name\":{\"type\":\"string\",\"description\":\"the skill name shown in <name>\"}\
},\
\"required\":[\"name\"]\
}\
}}");
    return tool;
}
