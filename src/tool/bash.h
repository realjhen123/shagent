void* tool_bash_exec(void* arg) {
	return "ok";
}
struct tool_def* tool_bash_reg() {
	struct tool_def* bash = malloc(sizeof(struct tool_def));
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
struct tool_def* tool_bash;