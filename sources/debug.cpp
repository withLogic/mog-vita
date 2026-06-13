#ifdef _WIN32
#include "windows.h"
#endif

#ifdef __vita__
#include <psp2/kernel/clib.h> 
#endif

#include <stdio.h>
#include <stdarg.h>

#include "filehandling.h"

#ifdef KITSCHY_DEBUG_MEMORY
#include "debug_memorymanager.h"
#endif

FILE *fp = 0;

void output_debug_message(const char *fmt, ...)
{
    #if defined(__vita__)
        sceClibPrintf(fmt);
    #else
        char text[256];
        va_list ap;

        if (fmt == 0)
            return ;

        va_start(ap, fmt);
        vsnprintf(text, sizeof(text), fmt, ap);
        va_end(ap);

        if (fp == 0)
            fp = f1open("mog.dbg", "w", USERDATA);

        fprintf(fp, "%s", text);
        fflush(fp);
    #endif
} /* glprintf */




void close_debug_messages(void)
{
    fclose(fp);
    fp = 0;
} /* close_debug_messages */
