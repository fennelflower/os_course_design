#ifndef _WIN32
#define _DEFAULT_SOURCE
#endif

#include "os_design.h"

#include <stdio.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
typedef HANDLE OsThread;
typedef LPTHREAD_START_ROUTINE OsThreadFunc;
typedef CRITICAL_SECTION OsMutex;
typedef HANDLE OsSem;
#define THREAD_RETURN DWORD WINAPI
#define THREAD_DONE return 0

static int os_thread_create(OsThread *thread, OsThreadFunc func, void *arg)
{
    *thread = CreateThread(NULL, 0, func, arg, 0, NULL);
    return *thread != NULL;
}

static void os_thread_join(OsThread thread)
{
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
}

static void os_mutex_init(OsMutex *mutex)
{
    InitializeCriticalSection(mutex);
}

static void os_mutex_lock(OsMutex *mutex)
{
    EnterCriticalSection(mutex);
}

static void os_mutex_unlock(OsMutex *mutex)
{
    LeaveCriticalSection(mutex);
}

static void os_mutex_destroy(OsMutex *mutex)
{
    DeleteCriticalSection(mutex);
}

static void os_sem_init(OsSem *sem, int value)
{
    *sem = CreateSemaphore(NULL, value, 32767, NULL);
}

static void os_sem_wait(OsSem *sem)
{
    WaitForSingleObject(*sem, INFINITE);
}

static void os_sem_post(OsSem *sem)
{
    ReleaseSemaphore(*sem, 1, NULL);
}

static void os_sem_destroy(OsSem *sem)
{
    CloseHandle(*sem);
}

static void os_sleep_ms(int milliseconds)
{
    Sleep((DWORD)milliseconds);
}
#else
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
typedef pthread_t OsThread;
typedef void *(*OsThreadFunc)(void *);
typedef pthread_mutex_t OsMutex;
typedef sem_t OsSem;
#define THREAD_RETURN void *
#define THREAD_DONE return NULL

static int os_thread_create(OsThread *thread, OsThreadFunc func, void *arg)
{
    return pthread_create(thread, NULL, func, arg) == 0;
}

static void os_thread_join(OsThread thread)
{
    (void)pthread_join(thread, NULL);
}

static void os_mutex_init(OsMutex *mutex)
{
    (void)pthread_mutex_init(mutex, NULL);
}

static void os_mutex_lock(OsMutex *mutex)
{
    (void)pthread_mutex_lock(mutex);
}

static void os_mutex_unlock(OsMutex *mutex)
{
    (void)pthread_mutex_unlock(mutex);
}

static void os_mutex_destroy(OsMutex *mutex)
{
    (void)pthread_mutex_destroy(mutex);
}

static void os_sem_init(OsSem *sem, int value)
{
    (void)sem_init(sem, 0, (unsigned int)value);
}

static void os_sem_wait(OsSem *sem)
{
    (void)sem_wait(sem);
}

static void os_sem_post(OsSem *sem)
{
    (void)sem_post(sem);
}

static void os_sem_destroy(OsSem *sem)
{
    (void)sem_destroy(sem);
}

static void os_sleep_ms(int milliseconds)
{
    usleep((useconds_t)milliseconds * 1000U);
}
#endif

#define PC_BUFFER_SIZE 5
#define PC_PRODUCERS 2
#define PC_CONSUMERS 2
#define PC_ITEMS_PER_PRODUCER 5

static int pc_buffer[PC_BUFFER_SIZE];
static int pc_in;
static int pc_out;
static OsMutex pc_mutex;
static OsSem pc_empty;
static OsSem pc_full;

typedef struct {
    int id;
    int items;
} PcArg;

static void pc_put(int value)
{
    os_sem_wait(&pc_empty);
    os_mutex_lock(&pc_mutex);
    pc_buffer[pc_in] = value;
    pc_in = (pc_in + 1) % PC_BUFFER_SIZE;
    os_mutex_unlock(&pc_mutex);
    os_sem_post(&pc_full);
}

static int pc_get(void)
{
    int value;

    os_sem_wait(&pc_full);
    os_mutex_lock(&pc_mutex);
    value = pc_buffer[pc_out];
    pc_out = (pc_out + 1) % PC_BUFFER_SIZE;
    os_mutex_unlock(&pc_mutex);
    os_sem_post(&pc_empty);
    return value;
}

static THREAD_RETURN producer_thread(void *raw)
{
    PcArg *arg = (PcArg *)raw;
    int i;

    for (i = 0; i < arg->items; i++) {
        int value = arg->id * 100 + i;
        pc_put(value);
        printf("Producer %d -> %d\n", arg->id, value);
        os_sleep_ms(60 + arg->id * 20);
    }

    THREAD_DONE;
}

static THREAD_RETURN consumer_thread(void *raw)
{
    PcArg *arg = (PcArg *)raw;

    for (;;) {
        int value = pc_get();
        if (value < 0) {
            printf("Consumer %d exits.\n", arg->id);
            break;
        }
        printf("Consumer %d <- %d\n", arg->id, value);
        os_sleep_ms(90 + arg->id * 25);
    }

    THREAD_DONE;
}

static void run_producer_consumer_demo(void)
{
    OsThread producers[PC_PRODUCERS];
    OsThread consumers[PC_CONSUMERS];
    PcArg producer_args[PC_PRODUCERS];
    PcArg consumer_args[PC_CONSUMERS];
    int i;

    printf("\nProducer-consumer demo\n");
    pc_in = 0;
    pc_out = 0;
    os_mutex_init(&pc_mutex);
    os_sem_init(&pc_empty, PC_BUFFER_SIZE);
    os_sem_init(&pc_full, 0);

    for (i = 0; i < PC_CONSUMERS; i++) {
        consumer_args[i].id = i + 1;
        consumer_args[i].items = 0;
        (void)os_thread_create(&consumers[i], consumer_thread, &consumer_args[i]);
    }
    for (i = 0; i < PC_PRODUCERS; i++) {
        producer_args[i].id = i + 1;
        producer_args[i].items = PC_ITEMS_PER_PRODUCER;
        (void)os_thread_create(&producers[i], producer_thread, &producer_args[i]);
    }

    for (i = 0; i < PC_PRODUCERS; i++) {
        os_thread_join(producers[i]);
    }
    for (i = 0; i < PC_CONSUMERS; i++) {
        pc_put(-1);
    }
    for (i = 0; i < PC_CONSUMERS; i++) {
        os_thread_join(consumers[i]);
    }

    os_sem_destroy(&pc_empty);
    os_sem_destroy(&pc_full);
    os_mutex_destroy(&pc_mutex);
}

#define RW_READERS 3
#define RW_WRITERS 2
#define RW_LOOPS 3

static int rw_reader_count;
static int rw_shared_value;
static OsMutex rw_count_mutex;
static OsSem rw_access;

typedef struct {
    int id;
    int loops;
} RwArg;

static THREAD_RETURN reader_thread(void *raw)
{
    RwArg *arg = (RwArg *)raw;
    int i;

    for (i = 0; i < arg->loops; i++) {
        os_mutex_lock(&rw_count_mutex);
        rw_reader_count++;
        if (rw_reader_count == 1) {
            os_sem_wait(&rw_access);
        }
        os_mutex_unlock(&rw_count_mutex);

        printf("Reader %d reads value %d\n", arg->id, rw_shared_value);
        os_sleep_ms(60 + arg->id * 15);

        os_mutex_lock(&rw_count_mutex);
        rw_reader_count--;
        if (rw_reader_count == 0) {
            os_sem_post(&rw_access);
        }
        os_mutex_unlock(&rw_count_mutex);

        os_sleep_ms(40 + arg->id * 10);
    }

    THREAD_DONE;
}

static THREAD_RETURN writer_thread(void *raw)
{
    RwArg *arg = (RwArg *)raw;
    int i;

    for (i = 0; i < arg->loops; i++) {
        os_sem_wait(&rw_access);
        rw_shared_value += arg->id;
        printf("Writer %d writes value %d\n", arg->id, rw_shared_value);
        os_sleep_ms(100 + arg->id * 20);
        os_sem_post(&rw_access);

        os_sleep_ms(70 + arg->id * 10);
    }

    THREAD_DONE;
}

static void run_readers_writers_demo(void)
{
    OsThread readers[RW_READERS];
    OsThread writers[RW_WRITERS];
    RwArg reader_args[RW_READERS];
    RwArg writer_args[RW_WRITERS];
    int i;

    printf("\nReaders-writers demo\n");
    rw_reader_count = 0;
    rw_shared_value = 0;
    os_mutex_init(&rw_count_mutex);
    os_sem_init(&rw_access, 1);

    for (i = 0; i < RW_READERS; i++) {
        reader_args[i].id = i + 1;
        reader_args[i].loops = RW_LOOPS;
        (void)os_thread_create(&readers[i], reader_thread, &reader_args[i]);
    }
    for (i = 0; i < RW_WRITERS; i++) {
        writer_args[i].id = i + 1;
        writer_args[i].loops = RW_LOOPS;
        (void)os_thread_create(&writers[i], writer_thread, &writer_args[i]);
    }

    for (i = 0; i < RW_READERS; i++) {
        os_thread_join(readers[i]);
    }
    for (i = 0; i < RW_WRITERS; i++) {
        os_thread_join(writers[i]);
    }

    os_sem_destroy(&rw_access);
    os_mutex_destroy(&rw_count_mutex);
}

#define DP_COUNT 5
#define DP_LOOPS 2

static OsSem dp_room;
static OsSem dp_forks[DP_COUNT];

typedef struct {
    int id;
} PhilosopherArg;

static THREAD_RETURN philosopher_thread(void *raw)
{
    PhilosopherArg *arg = (PhilosopherArg *)raw;
    int i;
    int left = arg->id;
    int right = (arg->id + 1) % DP_COUNT;

    for (i = 0; i < DP_LOOPS; i++) {
        printf("Philosopher %d thinks.\n", arg->id + 1);
        os_sleep_ms(80 + arg->id * 20);

        os_sem_wait(&dp_room);
        os_sem_wait(&dp_forks[left]);
        os_sem_wait(&dp_forks[right]);

        printf("Philosopher %d eats.\n", arg->id + 1);
        os_sleep_ms(90 + arg->id * 15);

        os_sem_post(&dp_forks[right]);
        os_sem_post(&dp_forks[left]);
        os_sem_post(&dp_room);
    }

    THREAD_DONE;
}

static void run_dining_philosophers_demo(void)
{
    OsThread threads[DP_COUNT];
    PhilosopherArg args[DP_COUNT];
    int i;

    printf("\nDining philosophers demo\n");
    os_sem_init(&dp_room, DP_COUNT - 1);
    for (i = 0; i < DP_COUNT; i++) {
        os_sem_init(&dp_forks[i], 1);
    }

    for (i = 0; i < DP_COUNT; i++) {
        args[i].id = i;
        (void)os_thread_create(&threads[i], philosopher_thread, &args[i]);
    }

    for (i = 0; i < DP_COUNT; i++) {
        os_thread_join(threads[i]);
    }

    for (i = 0; i < DP_COUNT; i++) {
        os_sem_destroy(&dp_forks[i]);
    }
    os_sem_destroy(&dp_room);
}

void run_sync_module(void)
{
    for (;;) {
        int choice;

        printf("\n================ Process Synchronization ================\n");
        printf("1. Producer-consumer\n");
        printf("2. Readers-writers\n");
        printf("3. Dining philosophers\n");
        printf("0. Back\n");
        choice = read_int("Select: ", 0, 3);

        switch (choice) {
        case 0:
            return;
        case 1:
            run_producer_consumer_demo();
            wait_for_enter();
            break;
        case 2:
            run_readers_writers_demo();
            wait_for_enter();
            break;
        case 3:
            run_dining_philosophers_demo();
            wait_for_enter();
            break;
        default:
            break;
        }
    }
}
