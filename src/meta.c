#include "meta.h"
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const u16 DEFAULT_PORT = 8080;

void s_list_shell_commands() {
	printf("shell commands\n");
	printf("  h, help		  List shell commands\n");
	printf("  q, quit		  Exits the program\n");
}

args_t meta_parse_args(int argc, char* argv[]) {
	static struct option long_opts[] = {{"help", no_argument, 0, 'h'},
										{"port", optional_argument, 0, 'p'},
										{"dbpath", required_argument, 0, 'd'},
										{"webpath", required_argument, 0, 'w'},
										{0, 0, 0, 0}};

	u16 port = DEFAULT_PORT;
	char* dbpath = nullptr;
	char* webpath = nullptr;

	int opt;
	int index;
	while ((opt = getopt_long(argc, argv, "hp:d:w:", long_opts, &index)) != -1) {
		switch (opt) {
		case 'h':
			printf("Usage: webserver --dbpath (-d) <path> --webpath (-w) <path> [options]\n");
			printf("options:\n");
			printf("  -p, --port <port>       Port to run the server on (optional, default: 8080)\n");
			printf("  -h, --help              Show this help message and exit\n");
			s_list_shell_commands();
			return (args_t){.port = 0, .dbpath = nullptr, .valid = false};
		case 'p':
			if (optarg)
				port = strtoul(optarg, nullptr, 10);
			break;
		case 'd':
			dbpath = strdup(optarg);
			break;
		case 'w':
			webpath = strdup(optarg);
			break;
		}
	}
	if (!dbpath)
		fprintf(stderr, "dbpath is required but was not provided\n");
	if (!webpath)
		fprintf(stderr, "webpath is required but was not provided\n");

	return (args_t){.valid = (dbpath != nullptr && webpath != nullptr), .dbpath = dbpath, .port = port, .webpath = webpath};
}

void meta_destroy_args(args_t args) {
	if (args.dbpath)
		free(args.dbpath);
	if (args.webpath)
		free(args.webpath);
}

void meta_handle_command(cstr line, ssize_t len, bool* server_runs) {
	(void)len;
	if (strncmp(line, "quit", 4) == 0) {
		*server_runs = false;
		return;
	}
	if (strncmp(line, "q", 1) == 0) {
		*server_runs = false;
		return;
	}
	if (strncmp(line, "help", 4) == 0) {
		s_list_shell_commands();
		return;
	}
	if (strncmp(line, "h", 1) == 0) {
		s_list_shell_commands();
		return;
	}
}
