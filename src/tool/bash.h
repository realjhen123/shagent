#pragma once

#ifdef __linux__

#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <poll.h>
#include <time.h>
#include <sys/wait.h>

static long long now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

int run_cmd_to_buffer(const char* cmd, int timeout_ms, buffer* buf,
	int* timed_out)
{
	int pfd[2];
	if (pipe2(pfd, O_CLOEXEC) == -1)
		return -1;

	long long deadline = now_ms() + (timeout_ms > 0 ? timeout_ms : 0);

	pid_t pid = fork();
	if (pid < 0) {
		close(pfd[0]);
		close(pfd[1]);
		return -1;
	}

	if (pid == 0) {
		setpgid(0, 0);

		int dn = open("/dev/null", O_RDONLY);
		if (dn >= 0) {
			dup2(dn, STDIN_FILENO);
			close(dn);
		}

		dup2(pfd[1], STDOUT_FILENO);
		dup2(pfd[1], STDERR_FILENO);
		close(pfd[0]);
		close(pfd[1]);

		execl("/bin/sh", "sh", "-c", cmd, (char*)NULL);
		_exit(127);
	}

	setpgid(pid, pid);
	close(pfd[1]);

	int flags = fcntl(pfd[0], F_GETFL, 0);
	fcntl(pfd[0], F_SETFL, flags | O_NONBLOCK);

	int killed = 0, child_done = 0, pipe_eof = 0;
	int status = 0;
	char tmp[4096];

	while (!child_done || !pipe_eof) {
		if (!child_done) {
			pid_t r = waitpid(pid, &status, WNOHANG);
			if (r == pid)
				child_done = 1;
			else if (r == -1 && errno != EINTR)
				child_done = 1;
		}

		if (!killed && timeout_ms > 0 && now_ms() >= deadline) {
			kill(-pid, SIGKILL);
			killed = 1;
		}

		if (child_done && pipe_eof)
			break;

		struct pollfd p = { .fd = pfd[0], .events = POLLIN };
		int poll_ms = 50;
		if (!killed && timeout_ms > 0) {
			long long remain = deadline - now_ms();
			if (remain < poll_ms)
				poll_ms = remain > 0 ? (int)remain : 0;
		}

		int pr = poll(&p, 1, poll_ms);
		if (pr > 0) {
			ssize_t n;
			while ((n = read(pfd[0], tmp, sizeof tmp)) > 0) {
				buffer_append(buf, tmp, (size_t)n, 0);
			}
			if (n == 0)
				pipe_eof = 1;
			else if (n < 0 && errno != EAGAIN && errno != EINTR)
				pipe_eof = 1;
		}
	}

	if (!child_done) {
		while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {
		}
	}
	close(pfd[0]);

	buffer_append(buf, NULL, 0, 0);

	if (timed_out)
		*timed_out = killed;
	return killed ? 1 : 0;
}
#endif
void* tool_bash_exec(void* ctx, void* arg,void* buf) {
	(void)ctx;
	(void)arg;
	(void)buf;
#ifdef DEV_MODE
	return "you aren't have bash, here DEV_MODE";
#else
#ifdef __linux__
	json_object* command = json_tokener_parse(((buffer*)arg)->data);
	const char* cmd = json_object_get_string(json_object_object_get(command, "command"));
	const int timeout = json_object_get_int(json_object_object_get(command, "timeout"));
	int r = 0;
	if (run_cmd_to_buffer(cmd, timeout, buf, &r) == 1)
		buffer_append(buf, "\n\ntimeout", strlen("\n\ntimeout"), 1);
	else
		buffer_append(buf, "", 0, 1);
	json_object_put(command);
#endif // __linux__
	return ((buffer*)buf)->data;
#endif // DEV_MODE
}
// description by deepseek harness
tool_t* tool_bash_reg() {
	tool_t* bash = malloc(sizeof(tool_t));
	if (!bash)
		return NULL;
	bash->id = (enum tool_name_id)bash;
	bash->name = "bash";
	bash->run = tool_bash_exec;
	bash->tool = json_tokener_parse("{\"type\":\"function\",\
\"function\":{\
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
\",\"parameters\":{\
\"type\":\"object\",\
\"properties\":{\
\"command\":{\"type\":\"string\",\"description\":\"the command that will execute\"},\
\"timeout\":{\"type\":\"integer\",\"description\":\"timeout in milliseconds for the command\"}\
},\
\"required\":[\"command\",\"timeout\"]\
}\
}}");
	return bash;
}
