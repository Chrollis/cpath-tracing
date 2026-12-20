#include "pt_assert.h"
#include <stdio.h>
#include <stdlib.h>

PT_NORETURN void pt_assertion_failed(
    const char* expression, const char* file, int line, const char* function) {
    fprintf(
        stderr,
        "PT_ASSERT failed: %s\n  at %s:%d (%s)\n",
        expression,
        file,
        line,
        function);
    fflush(stderr);
    exit(EXIT_FAILURE);
}
