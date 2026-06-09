#ifndef HTML_H
#define HTML_H

#include <stddef.h>

typedef struct {
	char* data;
	size_t size;
	size_t capacity;
} html_response_t;

html_response_t html_response();
bool html_response_is_valid(html_response_t* hr);

[[gnu::format(printf, 2, 3)]]
void html_response_printf(html_response_t* hr, const char* fmt, ...);

void html_response_destroy(html_response_t* hr);

#endif // !HTML_H
