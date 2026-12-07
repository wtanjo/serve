#ifndef VECTORS_H_
#define VECTORS_H_

typedef
struct
{
    size_t len;
    size_t capacity;
} vec_header;

#ifdef VECTORS_IMPLEMENTATION_
#include <stdio.h>
#include <stdlib.h>

#ifndef VECTORS_INIT_CAPACITY
#define VECTORS_INIT_CAPACITY (256)
#endif // VECTORS_INIT_CAPACITY

#ifndef VECTORS_AUTO_REALLOC
#define VECTORS_AUTO_REALLOC false
#endif // VECTORS_AUTO_REALLOC

// init: `type *vec = NULL;`

#define vec_len(vec) (vec == NULL ? 0 : ((vec_header*)vec - 1)->len)
#define _vec_len__unsafe(vec) (((vec_header*)vec - 1)->len)

#define _vec_header_init__unsafe(vec)                               \
    do {                                                            \
        ((vec_header*)vec - 1)->len = 0;                            \
        ((vec_header*)vec - 1)->capacity = VECTORS_INIT_CAPACITY;   \
    } while (0)                                                     \

#define vec_push(vec, new_item)                                                                                                \
    do {                                                                                                                       \
        if (vec == NULL) {                                                                                                     \
            vec = (void*)((vec_header*)malloc(sizeof(vec_header) + VECTORS_INIT_CAPACITY * sizeof(*vec)) + 1);                 \
            if (!vec) { perror("malloc"); exit(69); }                                                                          \
            _vec_header_init__unsafe(vec);                                                                                     \
        }                                                                                                                      \
        if (_vec_len__unsafe(vec) >= ((vec_header*)vec - 1)->capacity) {                                                       \
            void *vectmp = (vec_header*)realloc((vec_header*)vec - 1,                                                          \
                                                sizeof(vec_header) + 2 * ((vec_header*)vec - 1)->capacity * sizeof(*vec)) + 1; \
            if (!vectmp) { perror("realloc"); free(vec); exit(69); }                                                           \
            vec = (void*)vectmp;                                                                                               \
        }                                                                                                                      \
        vec[_vec_len__unsafe(vec)] = new_item;                                                                                 \
        _vec_len__unsafe(vec) += 1;                                                                                            \
    } while (0)

#define vec_free(vec)                           \
    do {                                        \
        if (vec != NULL) {                      \
            free((vec_header*)vec - 1);         \
            vec = NULL;                         \
        }                                       \
    } while (0)

// use this function only when all the entries of the vec were manually allocated
#define vec_liberate(vec)                       \
    do {                                        \
        if (vec != NULL) {                      \
            size_t len = _vec_len__unsafe(vec); \
            for (size_t i = 0; i < len; ++i) {  \
                free(vec[i]);                   \
            }                                   \
            free((vec_header*)vec - 1);         \
            vec = NULL;                         \
        }                                       \
    } while (0)                                 \

#endif // VECTORS_IMPLEMENTATION_

#endif // VECTORS_H_
