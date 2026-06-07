#ifndef META_H
#define META_H

#include "types.h"

typedef struct {
	bool valid;
	u16 port;
	char* dbpath;
} args_t;

args_t meta_parse_args(int argc, char* argv[]);

void meta_destroy_args(args_t args);

#endif
