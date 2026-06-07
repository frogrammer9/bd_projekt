#include "db.h"
#include "meta.h"
#include "mongoose.h"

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


	meta_destroy_args(args);
	return 0;
}
