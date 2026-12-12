#pragma once
void* tool_bash_exec(void* arg) {
#ifdef DEV_MODE
	buffer* buf = arg;
	char* s = malloc(64);
	s = "here some file";
	return s;
#else
	buffer* buf_ = arg;
	json_object* command = json_tokener_parse(buf_->data);
	char* cmd = json_object_get_string(json_object_object_get(command, "command"));
	if (cmd == NULL) {
		errno = EINVAL;
		return NULL;
	}
	FILE* fp = popen(cmd, "r");
	if (fp == NULL)
		return NULL;
	size_t cap = 4096;
	size_t len = 0;
	char* out = malloc(cap);
	if (out == NULL) {
		pclose(fp);
		return NULL;
	}
	out[0] = '\0';
	char buf[4096];
	while (fgets(buf, sizeof(buf), fp) != NULL) {
		size_t n = strlen(buf);
		if (len + n + 1 > cap) {
			while (len + n + 1 > cap)
				cap *= 2;
			char* tmp = realloc(out, cap);
			if (tmp == NULL) {
				free(out);
				pclose(fp);
				return NULL;
			}
			out = tmp;
		}
		memcpy(out + len, buf, n);
		len += n;
		out[len] = '\0';
	}
	if (ferror(fp)) {
		free(out);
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
	return out;
#endif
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