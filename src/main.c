#include "mongoose.h"
#include "types.h"
#include <getopt.h>
#include <stdio.h>

int main(int argc, char* argv[]) {
	static struct option long_opts[] = {
		{"help", no_argument, 0, 'h'},
		{"port", optional_argument, 0, 'p'},
		{"dbpath", required_argument, 0, 'd'},
		{0, 0, 0, 0}
	};

	u16 port = 8080;
	char* dbpath;

	int opt;
	int index;
	while ((opt = getopt_long(argc, argv, "hp:", long_opts, &index)) != -1) {
		switch (opt) {
		case 'h':
			printf("Usage: webserver --dbpath <path> [options]\n");
			printf("options:\n");
			printf("  -p, --port <port>       Port to run the server on (optional, default: 8080)\n");
			printf("  -h, --help              Show this help message and exit\n");
			exit(0);
		case 'p':
			if (optarg) port = strtoul(optarg, nullptr, 10);
			break;
		case 'd':
			dbpath = strdup(optarg);
			break;
		}
	}



	printf("Hello World\n");

	free(dbpath);
	return 0;
}
