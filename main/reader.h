#pragma once
#include <stdbool.h>
typedef struct { int page; bool dark; } Reader;
static inline void press(Reader *r, int key, int count) {
    if (key == 0 && r->page > 0) r->page--;
    if (key == 1) r->dark = !r->dark;
    if (key == 2 && r->page + 1 < count) r->page++;
}
