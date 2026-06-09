#include "html.h"
#include "types.h"
#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

static void s_hr_realloc(html_response_t* hr, size_t min_capacity) {
	if (hr->capacity - hr->size >= min_capacity)
		return;
	size_t new_capacity = (hr->capacity > 0) ? hr->capacity : 32;
	for (u32 i = 0; i < 64 && new_capacity - hr->size < min_capacity; ++i) {
		new_capacity *= 2;
	}
	char* new_data = nullptr;
	if (hr->capacity == 0) {
		new_data = malloc(new_capacity);
		assert(new_data && "malloc failed");
	} else {
		new_data = realloc(hr->data, new_capacity);
		assert(new_data && "realloc failed");
	}
	hr->data = new_data;
	hr->capacity = new_capacity;
}

// ==================== Public ====================

html_response_t html_response() { return (html_response_t){.data = nullptr, .size = 0, .capacity = 0}; }

bool html_response_is_valid(html_response_t* hr) { return hr->data != nullptr && hr->capacity > hr->size; }

void html_response_printf(html_response_t* hr, const char* fmt, ...) {
	s_hr_realloc(hr, 2);
	for (u32 i = 0; i < 16; ++i) {
		va_list args;
		va_start(args, fmt);
		int n = vsnprintf(hr->data + hr->size, hr->capacity - hr->size, fmt, args);
		va_end(args);
		assert(n >= 0 && "vsnprintf failed");
		if ((size_t)n < hr->capacity - hr->size) {
			printf("N: %u, C: %zu, S: %zu\n", n, hr->capacity, hr->size);
			hr->size += (size_t)n;
			printf("N: %u, C: %zu, S: %zu\n", n, hr->capacity, hr->size);
			break;
		}
		s_hr_realloc(hr, (size_t)n + 1);
	}
}

void html_response_destroy(html_response_t* hr) {
	if (hr->data)
		free(hr->data);
	hr->data = nullptr;
	hr->size = 0;
}
