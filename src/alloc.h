/*
 * alloc.h - allocation that ends the game when memory runs out
 * (src/alloc.c), for Rogue's sources (through src/config.h) and
 * rogue16's own.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_ALLOC_H
#define ROGUE16_ALLOC_H

#include <stddef.h>

void *rogue16_malloc(size_t n);
void *rogue16_calloc(size_t n, size_t size);

#endif
