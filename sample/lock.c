#include "sample.h"

#if defined(_WIN32)

#include <windows.h>

static SRWLOCK sample_guard = SRWLOCK_INIT;
static CONDITION_VARIABLE sample_changed = CONDITION_VARIABLE_INIT;

void sample_lock(void)
{
	AcquireSRWLockExclusive(&sample_guard);
}

void sample_unlock(void)
{
	ReleaseSRWLockExclusive(&sample_guard);
}

void sample_notify(void)
{
	WakeAllConditionVariable(&sample_changed);
}

void sample_wait(uint64_t timeout_ns)
{
	const uint64_t milliseconds = timeout_ns / 1000000u + (timeout_ns % 1000000u != 0);
	const DWORD limit = timeout_ns == vehiqlabs_VCI_WAIT_FOREVER || milliseconds >= INFINITE ? INFINITE : (DWORD)milliseconds;
	(void)SleepConditionVariableSRW(&sample_changed, &sample_guard, limit, 0);
}

#else

#include <pthread.h>
#include <time.h>

static pthread_mutex_t sample_guard = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t sample_changed = PTHREAD_COND_INITIALIZER;

void sample_lock(void)
{
	(void)pthread_mutex_lock(&sample_guard);
}

void sample_unlock(void)
{
	(void)pthread_mutex_unlock(&sample_guard);
}

void sample_notify(void)
{
	(void)pthread_cond_broadcast(&sample_changed);
}

void sample_wait(uint64_t timeout_ns)
{
	struct timespec deadline = {0, 0};
	(void)timespec_get(&deadline, TIME_UTC);
	const uint64_t day = UINT64_C(86400000000000);
	const uint64_t limit = timeout_ns < day ? timeout_ns : day;
	const uint64_t nanoseconds = (uint64_t)deadline.tv_nsec + limit % 1000000000u;
	deadline.tv_sec += (time_t)(limit / 1000000000u + nanoseconds / 1000000000u);
	deadline.tv_nsec = (long)(nanoseconds % 1000000000u);
	(void)pthread_cond_timedwait(&sample_changed, &sample_guard, &deadline);
}

#endif
