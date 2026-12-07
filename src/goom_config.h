#ifndef GOOM_CONFIG_H
#define GOOM_CONFIG_H

#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#undef USE_JITC_X86
#endif
#include <math.h>
#include <stdint.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Standard headers & Lex/Yacc flags */
#define HAVE_STDINT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_MEMORY_H 1
#define HAVE_MATH_H 1
#define YY_NO_UNISTD_H 1

/* GLib-compatible integer typedefs */
typedef int8_t   gint8;
typedef uint8_t  guint8;
typedef int16_t  gint16;
typedef uint16_t guint16;
typedef int32_t  gint32;
typedef uint32_t guint32;
typedef int64_t  gint64;
typedef uint64_t guint64;
typedef int      gboolean;
typedef char     gchar;
typedef unsigned char guchar;
typedef int      gint;
typedef unsigned int guint;
typedef float    gfloat;
typedef double   gdouble;
typedef void*    gpointer;

/* Windows GDI 32-bit DIB byte order (BGRA) */
#undef WORDS_BIGENDIAN
#define COLOR_BGRA
#ifndef BLEU
#define BLEU  0
#define VERT  1
#define ROUGE 2
#define ALPHA 3
#endif

/* Disable GCC/Linux inline assembly & JIT */
#undef HAVE_MMX
#undef CPU_X86
#undef USE_ASM

#define VERSION "2k4-0"

#ifdef _MSC_VER
#include <string.h>
#include <stdlib.h>
#ifndef __cplusplus
#define inline __inline
#endif
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#define random() rand()
#define bzero(ptr, size) memset((ptr), 0, (size))
#endif



#endif /* GOOM_CONFIG_H */
