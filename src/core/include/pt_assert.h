#ifndef PT_ASSERT_H
#define PT_ASSERT_H

#if defined(__cplusplus)
#define PT_NORETURN [[noreturn]]
#elif defined(_MSC_VER)
#define PT_NORETURN __declspec(noreturn)
#else
#define PT_NORETURN _Noreturn
#endif

PT_NORETURN void pt_assertion_failed(
    const char* expression, const char* file, int line, const char* function);

#define PT_ASSERT(condition)                                                     \
    do {                                                                         \
        if (!(condition)) {                                                      \
            pt_assertion_failed(#condition, __FILE__, __LINE__, __func__);       \
        }                                                                        \
    } while (0)

#endif  // PT_ASSERT_H
