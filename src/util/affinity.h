#pragma once

#ifdef __linux__
#include <pthread.h>
#include <sched.h>
#elif __APPLE__
#include <pthread.h>
#include <mach/thread_policy.h>
#include <mach/thread_act.h>
#endif

inline void set_thread_affinity(int core_id) {
#ifdef __linux__
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
#elif __APPLE__
    thread_affinity_policy_data_t policy = { core_id };
    thread_policy_set(pthread_mach_thread_np(pthread_self()), 
                      THREAD_AFFINITY_POLICY, 
                      (thread_policy_t)&policy, 
                      THREAD_AFFINITY_POLICY_COUNT);
#endif
}
