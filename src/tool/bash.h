#pragma once
void* tool_bash_exec(void* arg) {
	buffer* buf = arg;
	fwrite(buf->data, 1, buf->len, stdout);
	char* s = malloc(64);
	s = "abc";
	return s;
}
tool_t* tool_bash_reg() {
	tool_t* bash = malloc(sizeof(tool_t));
	if (!bash)
		return NULL;
	bash->id = (enum tool_name_id)bash;
	bash->name = "bash";
	bash->run = tool_bash_exec;
	bash->tool = json_tokener_parse("{\"type\":\"function\",\"function\":{\
\"name\": \"bash\",\
\"description\": \"bash tool for running bash command\",\
\"parameters\":{\
\"type\":\"object\",\
\"properties\":{\
\"command\":{\"type\":\"string\",\"description\":\"the command that will execute\"}}}\
}}");
	return bash;
}