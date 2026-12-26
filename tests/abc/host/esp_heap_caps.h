#pragma once
#include <cstdlib>
enum { MALLOC_CAP_INTERNAL=1, MALLOC_CAP_8BIT=2 };
inline void* heap_caps_malloc(size_t n,int){return std::malloc(n);}
inline void heap_caps_free(void* p){std::free(p);}
inline size_t heap_caps_get_largest_free_block(int){return 0;}
