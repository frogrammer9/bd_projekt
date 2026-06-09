#ifndef META_H
#define META_H

#include "types.h"
#include <sys/types.h>

typedef struct {
	bool valid;
	u16 port;
	char* dbpath;
	char* webpath;
} args_t;

args_t meta_parse_args(int argc, char* argv[]);

void meta_destroy_args(args_t args);
void meta_handle_command(cstr line, ssize_t len, bool* server_runs);

#endif
