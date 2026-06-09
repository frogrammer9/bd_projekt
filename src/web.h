#ifndef WEB_H
#define WEB_H

#include "mongoose.h"
#include "types.h"

[[gnu::nonnull(3)]]
void web_start_server(u16 port, cstr webdir, struct mg_mgr* mgrOUT);

void web_server_poll(struct mg_mgr* mgr);

void web_stop_server(struct mg_mgr* mgr);

#endif // !WEB_H
