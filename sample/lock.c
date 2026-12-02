#include "example_vci.h"

#if defined(_WIN32)

#include <windows.h>

static SRWLOCK example_guard = SRWLOCK_INIT;
static CONDITION_VARIABLE example_changed = CONDITION_VARIABLE_INIT;

void example_lock(void)
{
	AcquireSRWLockExclusive(&example_guard);
}

void example_unlock(void)
{
	ReleaseSRWLockExclusive(&example_guard);
}

void example_notify(void)
{
	WakeAllConditionVariable(&example_changed);
}

void example_wait(uint64_t timeout_ns)
{
	const uint64_t milliseconds = timeout_ns / EXAMPLE_NS_PER_MILLISECOND + (timeout_ns % EXAMPLE_NS_PER_MILLISECOND != 0);
	const DWORD limit = timeout_ns == vehiqlabs_VCI_WAIT_FOREVER || milliseconds >= INFINITE ? INFINITE : (DWORD)milliseconds;
	(void)SleepConditionVariableSRW(&example_changed, &example_guard, limit, 0);
}

#else

#include <pthread.h>
#include <time.h>

static pthread_mutex_t example_guard = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t example_changed = PTHREAD_COND_INITIALIZER;

void example_lock(void)
{
	(void)pthread_mutex_lock(&example_guard);
}

void example_unlock(void)
{
	(void)pthread_mutex_unlock(&example_guard);
}

void example_notify(void)
{
	(void)pthread_cond_broadcast(&example_changed);
}

void example_wait(uint64_t timeout_ns)
{
	struct timespec deadline = {0, 0};
	(void)timespec_get(&deadline, TIME_UTC);
	const uint64_t limit = timeout_ns < EXAMPLE_LONGEST_WAIT_NS ? timeout_ns : EXAMPLE_LONGEST_WAIT_NS;
	const uint64_t nanoseconds = (uint64_t)deadline.tv_nsec + limit % EXAMPLE_NS_PER_SECOND;
	deadline.tv_sec += (time_t)(limit / EXAMPLE_NS_PER_SECOND + nanoseconds / EXAMPLE_NS_PER_SECOND);
	deadline.tv_nsec = (long)(nanoseconds % EXAMPLE_NS_PER_SECOND);
	(void)pthread_cond_timedwait(&example_changed, &example_guard, &deadline);
}

#endif
