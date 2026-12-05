#include <3ds.h>
#include "mythread.h"

// Use libctru's thread entry point, which sets up newlib reentrancy and TLS.
// Raw svcCreateThread omitted this and can panic inside libc/service functions.
Result MyThread_Create(MyThread *t, void (*entrypoint)(void *p), void *p,
                       void *stack, u32 stackSize, int prio, int affinity)
{
    (void)stack;
    t->thread = threadCreate(entrypoint, p, stackSize, prio, affinity, false);
    return t->thread ? 0 : -1;
}

Result MyThread_Join(MyThread *t, s64 timeout_ns)
{
    if (!t || !t->thread) return 0;
    Result ret = threadJoin(t->thread, timeout_ns);
    if (R_SUCCEEDED(ret)) {
        threadFree(t->thread);
        t->thread = NULL;
    }
    return ret;
}

void MyThread_Exit(void)
{
    threadExit(0);
}
