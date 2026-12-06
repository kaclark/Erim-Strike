#ifndef ERIM_CORE_H
#define ERIM_CORE_H

#ifdef __cplusplus
#error "Build the engine as C11 with cc or emcc."
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define ARRAY_TYPE(name, type)                                                 \
  typedef struct {                                                             \
    type *data;                                                                \
    size_t count, capacity;                                                    \
  } name
ARRAY_TYPE(IntArray, int);
ARRAY_TYPE(FloatArray, float);
static inline float minFloat(float a, float b) { return a < b ? a : b; }
static inline float maxFloat(float a, float b) { return a > b ? a : b; }
static inline int minInt(int a, int b) { return a < b ? a : b; }
static inline int maxInt(int a, int b) { return a > b ? a : b; }
#define MIN(a, b) _Generic((a) + (b), int: minInt, default: minFloat)((a), (b))
#define MAX(a, b) _Generic((a) + (b), int: maxInt, default: maxFloat)((a), (b))

static void *arrayGrow(void *data, size_t count, size_t *capacity,
                       size_t stride) {
  if (count < *capacity)
    return data;
  size_t next = *capacity ? *capacity * 2 : 16;
  if (next < *capacity || next > SIZE_MAX / stride) {
    fputs("Array capacity overflow\n", stderr);
    exit(EXIT_FAILURE);
  }
  void *grown = realloc(data, next * stride);
  if (!grown) {
    fputs("Out of memory\n", stderr);
    exit(EXIT_FAILURE);
  }
  *capacity = next;
  return grown;
}
#define PUSH(a, ...)                                                           \
  ((a).data = arrayGrow((a).data, (a).count, &(a).capacity, sizeof *(a).data), \
   (a).data[(a).count++] = (__VA_ARGS__))
#endif
