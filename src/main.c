#include "db.h"
#include "meta.h"
#include "web.h"
#include <poll.h>
#include <stdio.h>

#define DB_LOG_ERR(err, c)                                                                                                       \
	do {                                                                                                                         \
		err = c;                                                                                                                 \
		if (err != DBERROR_NONE)                                                                                                 \
			fprintf(stderr, "DB operation error at %s:%d: %s\n", __FILE__, __LINE__, dberror_stringify(err));                    \
	} while (0)

int main(int argc, char* argv[]) {
	args_t args = meta_parse_args(argc, argv);
	if (!args.valid)
		return 1;

	if (db_open(args.dbpath) != DBERROR_NONE)
		return 1;

	struct mg_mgr mgr;
	web_start_server(args.port, args.webpath, &mgr);

	printf("Listening on http://0.0.0.0:%hu ...\n", args.port);
	printf("Admin page on http://0.0.0.0:%hu/admin ...\n", args.port);

	static struct pollfd pfd = {.fd = STDIN_FILENO, .events = POLLIN};
	bool server_runs = true;
	while (server_runs) {
		int ret = poll(&pfd, 1, 0);

		char* line = nullptr;
		size_t cap = 0;
		ssize_t len = 0;
		if (ret > 0 && (pfd.revents & POLLIN))
			len = getline(&line, &cap, stdin);
		if (len > 0)
			meta_handle_command(line, len, &server_runs);
		if (line)
			free(line);

		web_server_poll(&mgr);
	}

	web_stop_server(&mgr);
	meta_destroy_args(args);
	return 0;
}
