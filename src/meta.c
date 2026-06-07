#include "meta.h"
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const u16 DEFAULT_PORT = 8080;

args_t meta_parse_args(int argc, char* argv[]) {
	static struct option long_opts[] = {
		{"help", no_argument, 0, 'h'}, {"port", optional_argument, 0, 'p'}, {"dbpath", required_argument, 0, 'd'}, {0, 0, 0, 0}};

	u16 port = DEFAULT_PORT;
	char* dbpath = nullptr;

	int opt;
	int index;
	while ((opt = getopt_long(argc, argv, "hp:", long_opts, &index)) != -1) {
		switch (opt) {
		case 'h':
			printf("Usage: webserver --dbpath <path> [options]\n");
			printf("options:\n");
			printf("  -p, --port <port>       Port to run the server on (optional, default: 8080)\n");
			printf("  -h, --help              Show this help message and exit\n");
			return (args_t){.port = 0, .dbpath = nullptr, .valid = false};
		case 'p':
			if (optarg)
				port = strtoul(optarg, nullptr, 10);
			break;
		case 'd':
			dbpath = strdup(optarg);
			break;
		}
	}
	return (args_t){.valid = dbpath != nullptr, .dbpath = dbpath, .port = port};
}

void meta_destroy_args(args_t args) {
	if (args.dbpath)
		free(args.dbpath);
}
