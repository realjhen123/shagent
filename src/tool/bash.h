#pragma once
void* tool_bash_exec(void* arg,void* buf) {
#ifndef DEV_MODE
	buffer* buf = arg;
	char* s = "here some file";
	return s;
#else
	json_object* command = json_tokener_parse(((buffer*)arg)->data);
	const char* cmd = json_object_get_string(json_object_object_get(command, "command"));
	FILE* fp = popen(cmd, "r");
	if (fp == NULL)
		return NULL;
	char buf[1024];
	((buffer*)buf)->len = 0;
	while (fgets(buf, sizeof(buf), fp) != NULL) {
		buffer_append((buffer*)buf, buf, strlen(buf), 1);
	}
	if (ferror(fp)) {
		((buffer*)buf)->len = 0;
		pclose(fp);
		return NULL;
	}
	int status = pclose(fp);
	/*
	if (exit_code != NULL) {
		if (status != -1 && WIFEXITED(status))
			*exit_code = WEXITSTATUS(status);
		else
			*exit_code = -1;
	}*/
	return ((buffer*)buf)->data;
#endif
}
// description by deepseek harness
tool_t* tool_bash_reg() {
	tool_t* bash = malloc(sizeof(tool_t));
	if (!bash)
		return NULL;
	bash->id = (enum tool_name_id)bash;
	bash->name = "bash";
	bash->run = tool_bash_exec;
	bash->tool = json_tokener_parse("{\"type\":\"function\",\"function\":{\
\"name\": \"bash\",\
\"description\": \"\
Run commands in a bash shell\\n\
* When invoking this tool, the contents of the command parameter does NOT need to be XML - escaped.\\n\
* Network access depends on the task environment.Prefer configured mirrors / proxies when they are available.\\n\
* State is **NOT** persistent across command calls and discussions with the user.\\n\
* To inspect a particular line range of a file, e.g.lines 10 - 25, try 'sed -n 10,25p /path/to/the/file'.\\n\
* Please avoid commands that may produce a very large amount of output.\\n\
* Please run long lived commands in the background, e.g. 'sleep 10 &' or start a server in the background.\\n\
* Parameter Command **MUST** only has **ONE** json.\n\
Make at most one tool call per response;\
if multiple steps are needed, call one tool and wait for its result before proceeding,\
and never make parallel or batch tool calls.\
The bash tool only receive stdout append 2>&1 on shell anytime\
\",\"parameters\":{\
\"type\":\"object\",\
\"properties\":{\
\"command\":{\"type\":\"string\",\"description\":\"the command that will execute\"}}}\
}}");
	return bash;
}