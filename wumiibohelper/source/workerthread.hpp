#pragma once
#include <functional>
#include <tuple>
#include <atomic>
#include <utility>
#include <3ds.h>

// Copy value arguments and retain only explicitly declared references.
// The owner alone joins and frees the thread.
template<typename ... Ts> class WorkerThread {
public:
    WorkerThread() = default;
    WorkerThread(const WorkerThread&) = delete;
    WorkerThread& operator=(const WorkerThread&) = delete;
    ~WorkerThread() { Join(); }
    bool CreateThread(std::function<void(Ts...)> cb, Ts... args, size_t stacksize = 64 * 1024) {
        Join();
        auto bound = std::tuple<Ts...>(args...);
        auto* params = new ThreadFuncParams{
            [cb = std::move(cb), bound = std::move(bound)]() mutable { std::apply(cb, bound); }, this
        };
        s32 prio = 0x30;
        svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
        m_done.store(false, std::memory_order_release);
        m_threadhandle = threadCreate(&_entrypoint, params, stacksize, prio, -2, false);
        if (!m_threadhandle) {
            delete params;
            m_done.store(true, std::memory_order_release);
            return false;
        }
        return true;
    }
    void Join() {
        if (m_threadhandle) {
            threadJoin(m_threadhandle, U64_MAX);
            threadFree(m_threadhandle);
            m_threadhandle = nullptr;
        }
    }
    bool IsDone() const { return m_done.load(std::memory_order_acquire); }
private:
    struct ThreadFuncParams { std::function<void()> func; WorkerThread* self; };
    static void _entrypoint(void* arg) {
        auto* params = static_cast<ThreadFuncParams*>(arg);
        auto* self = params->self;
        params->func();
        delete params;
        self->m_done.store(true, std::memory_order_release);
    }
    Thread m_threadhandle = nullptr;
    std::atomic<bool> m_done{true};
};
