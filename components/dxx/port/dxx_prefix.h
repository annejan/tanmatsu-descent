// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Included before every DXX-Rebirth source file (see CMakeLists.txt).

#pragma once

// riscv32-esp-elf GCC makes int32_t a long. Rebirth assumes that int32_t is
// int: it overloads functions for both, and passes int32_t pointers to
// PhysicsFS functions that take int pointers. Both are 32 bits here, so make
// int32_t an int again for the engine. The engine's C++ symbols are only
// seen by its own files, and C functions do not see the difference.
#undef __INT32_TYPE__
#define __INT32_TYPE__ int
#undef __UINT32_TYPE__
#define __UINT32_TYPE__ unsigned int
#undef __INT_LEAST32_TYPE__
#define __INT_LEAST32_TYPE__ int
#undef __UINT_LEAST32_TYPE__
#define __UINT_LEAST32_TYPE__ unsigned int

#ifdef __cplusplus
// port/fonts_tanmatsu.cpp, called from the copy of similar/arch/sdl/gr.cpp
void dxx_remap_color_fonts_if_changed();

// lwIP's mem.h declares mem_malloc() and mem_calloc(), and Rebirth's u_mem.h
// defines macros of those names. Read lwIP's headers first, before the
// macros exist. lwIP's global mem_init() would also make Rebirth's
// dcx::mem_init() ambiguous, so it is declared under another name.
#define mem_init lwip_mem_init
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#undef mem_init
#endif
