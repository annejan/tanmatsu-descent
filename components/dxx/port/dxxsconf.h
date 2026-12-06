// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// DXX-Rebirth's configuration header for the ESP32-P4 badges. Upstream's
// SConstruct writes this file from compiler and library tests; those cannot
// run for a cross build, so this is the result written by hand. It started
// from a native build's output (opengl=0 sdl2=0 use_tracker=0 editor=0
// adlmidi=none screenshot=none) and was adapted to riscv32-esp-elf GCC and
// the Tanmatsu shims.

#ifndef DXX_TANMATSU_DXXSCONF_H
#define DXX_TANMATSU_DXXSCONF_H

#define DXX_WORDS_BIGENDIAN 0
#define DXX_WORDS_NEED_ALIGNMENT 0
#define DXX_USE_OGL 0
#define DXX_USE_OGLES 0
#define DXX_USE_DEBUG_MEMORY_ALLOCATOR 0
#define DXX_USE_EDITOR 0
#define DXX_USE_IPv6 0
#define DXX_USE_STEREOSCOPIC_RENDER 0
// Upstream does not build without multiplayer; LAN play over lwIP.
#define DXX_USE_MULTIPLAYER 1
#define DXX_USE_UDP 1
#define DXX_USE_TRACKER 0
#define DXX_USE_ADLMIDI 0
#define DXX_USE_SCREENSHOT_FORMAT_PNG 0
#define DXX_USE_SCREENSHOT_FORMAT_LEGACY 0
#define DXX_USE_SCREENSHOT 0
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
// One USB gamepad (port/sdl12_events.c, port/usb_hid.c): 4 axes, 1 hat and
// 32 buttons. joy.cpp keeps the hat's 4 directions and 2 directions per axis
// as more buttons after the real ones, in an array of
// DXX_MAX_BUTTONS_PER_JOYSTICK: that must hold 32 + 4 * 1 + 2 * 4 = 44.
// A player file can hold axis numbers from a build with more axes; the
// kconfig.cpp copy ignores those (components/dxx/CMakeLists.txt).
#define DXX_MAX_JOYSTICKS 1
#define DXX_MAX_AXES_PER_JOYSTICK 4
#define DXX_MAX_BUTTONS_PER_JOYSTICK 48
#define DXX_MAX_HATS_PER_JOYSTICK 1
// No CD drive.
#define DXX_USE_SDL_REDBOOK_AUDIO 0
// The shim's SDL_image reads PCX only (port/sdl12_image.c).
#define DXX_USE_SDLIMAGE 1
#define DXX_USE_SDLMIXER 0
#define DXX_HAVE_ATTRIBUTE_ERROR
#define dxx_compiler_attribute_error(M) __attribute__((__error__(M)))

#ifndef DXX_SCONF_NO_INCLUDES
dxx_compiler_attribute_error("must never be called")
void DXX_ALWAYS_ERROR_FUNCTION(const char *);
#endif
#define DXX_HAVE_BUILTIN_CONSTANT_P
#define DXX_CONSTANT_TRUE(E) (__builtin_constant_p((E)) && (E))
#define dxx_builtin_constant_p(A) __builtin_constant_p(A)
#define likely(A) __builtin_expect(!!(A), 1)
#define unlikely(A) __builtin_expect(!!(A), 0)
#define DXX_HAVE_CXX_BUILTIN_FILE_LINE 1
#define DXX_HAVE_BUILTIN_OBJECT_SIZE 1
#define DXX_BEGIN_COMPOUND_STATEMENT
#define DXX_END_COMPOUND_STATEMENT
#define dxx_compiler_attribute_always_inline() [[gnu::always_inline]]
#define dxx_compiler_attribute_cold [[gnu::cold]]
#define dxx_compiler_attribute_format_arg(A) __attribute__((format_arg(A)))
#define dxx_compiler_attribute_format_printf(A,B) __attribute__((format(printf,A,B)))
#define dxx_compiler_attribute_nonnull(...) __attribute__((nonnull __VA_ARGS__))
#define dxx_compiler_attribute_used __attribute__((used))
#define dxx_compiler_attribute_unused __attribute__((unused))
#define DXX_HAVE_CXX_DISAMBIGUATE_USING_NAMESPACE
#define DXX_HAVE_POISON_OVERWRITE 0
#define DXX_HAVE_POISON_VALGRIND 0
#define DXX_HAVE_POISON 0
// size_t is unsigned int on riscv32.
#define DXX_PRI_size_type "u"
// ptrdiff_t and size_t are int-sized on riscv32, so these casts are not
// needed, but they are harmless.
#define DXX_ptrdiff_cast_int static_cast<int>
#define DXX_size_t_cast_unsigned_int static_cast<unsigned>
#define DXX_HAVE_STRCASECMP
#define DXX_HAVE_STRUCT_TIMESPEC
#define DXX_HAVE_STDCXX_CONSTEXPR_BITSET_MODIFIER_METHODS 1

#endif
