#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <stdbool.h>
#include <time.h>

/* ========== 生产者-消费者 结构体与线程函数 ========== */
typedef struct {
    int id;
    int *buffer;
    int buf_size;
    int *in;
    int *out;
    sem_t *empty;
    sem_t *full;
    pthread_mutex_t *mutex;
    volatile bool *running;
} ProdConsArgs;

void* producer_thread(void *arg) {
    ProdConsArgs *a = (ProdConsArgs*)arg;
    while (*(a->running)) {
        int item = rand() % 100;
        sem_wait(a->empty);
        if (!*(a->running)) {          // 退出前归还信号量
            sem_post(a->empty);
            break;
        }
        pthread_mutex_lock(a->mutex);
        a->buffer[*(a->in)] = item;
        printf("生产者 %d 生产 %d (位置 %d)\n", a->id, item, *(a->in));
        *(a->in) = (*(a->in) + 1) % a->buf_size;
        pthread_mutex_unlock(a->mutex);
        sem_post(a->full);
        sleep(1);
    }
    return NULL;
}

void* consumer_thread(void *arg) {
    ProdConsArgs *a = (ProdConsArgs*)arg;
    while (*(a->running)) {
        sem_wait(a->full);
        if (!*(a->running)) {
            sem_post(a->full);
            break;
        }
        pthread_mutex_lock(a->mutex);
        int item = a->buffer[*(a->out)];
        printf("消费者 %d 消费 %d (位置 %d)\n", a->id, item, *(a->out));
        *(a->out) = (*(a->out) + 1) % a->buf_size;
        pthread_mutex_unlock(a->mutex);
        sem_post(a->empty);
        sleep(1);
    }
    return NULL;
}

void prod_cons_problem() {
    int buf_size, prod_num, cons_num;
    printf("\n【生产者-消费者问题】\n");
    printf("缓冲区大小: "); scanf("%d", &buf_size);
    printf("生产者数量: "); scanf("%d", &prod_num);
    printf("消费者数量: "); scanf("%d", &cons_num);

    int *buffer = malloc(buf_size * sizeof(int));
    int in = 0, out = 0;
    sem_t empty, full;
    pthread_mutex_t mutex;
    sem_init(&empty, 0, buf_size);
    sem_init(&full, 0, 0);
    pthread_mutex_init(&mutex, NULL);
    volatile bool running = true;

    ProdConsArgs *prod_args = malloc(prod_num * sizeof(ProdConsArgs));
    ProdConsArgs *cons_args = malloc(cons_num * sizeof(ProdConsArgs));
    pthread_t *prods = malloc(prod_num * sizeof(pthread_t));
    pthread_t *conss = malloc(cons_num * sizeof(pthread_t));

    for (int i = 0; i < prod_num; i++) {
        prod_args[i] = (ProdConsArgs){i+1, buffer, buf_size, &in, &out, &empty, &full, &mutex, &running};
        pthread_create(&prods[i], NULL, producer_thread, &prod_args[i]);
    }
    for (int i = 0; i < cons_num; i++) {
        cons_args[i] = (ProdConsArgs){i+1, buffer, buf_size, &in, &out, &empty, &full, &mutex, &running};
        pthread_create(&conss[i], NULL, consumer_thread, &cons_args[i]);
    }

    printf("运行中，按回车停止...\n");
    getchar(); getchar();

    running = false;
    // 唤醒阻塞的线程
    for (int i = 0; i < prod_num; i++) sem_post(&empty);
    for (int i = 0; i < cons_num; i++) sem_post(&full);

    for (int i = 0; i < prod_num; i++) pthread_join(prods[i], NULL);
    for (int i = 0; i < cons_num; i++) pthread_join(conss[i], NULL);

    sem_destroy(&empty);
    sem_destroy(&full);
    pthread_mutex_destroy(&mutex);
    free(buffer);
    free(prod_args);
    free(cons_args);
    free(prods);
    free(conss);
    printf("生产者-消费者模拟已结束。\n");
}

/* ========== 读者-写者 结构体与线程函数 ========== */
typedef struct {
    int id;
    sem_t *rw_mutex;
    sem_t *mutex;
    int *read_count;
    volatile bool *running;
} RWArgs;

void* reader_thread(void *arg) {
    RWArgs *a = (RWArgs*)arg;
    while (*(a->running)) {
        sem_wait(a->mutex);
        (*(a->read_count))++;
        if (*(a->read_count) == 1)
            sem_wait(a->rw_mutex);
        sem_post(a->mutex);

        if (!*(a->running)) {
            sem_wait(a->mutex);
            (*(a->read_count))--;
            if (*(a->read_count) == 0)
                sem_post(a->rw_mutex);
            sem_post(a->mutex);
            break;
        }
        printf("读者 %d 正在读取...\n", a->id);
        sleep(1);

        sem_wait(a->mutex);
        (*(a->read_count))--;
        if (*(a->read_count) == 0)
            sem_post(a->rw_mutex);
        sem_post(a->mutex);
        sleep(1);
    }
    return NULL;
}

void* writer_thread(void *arg) {
    RWArgs *a = (RWArgs*)arg;
    while (*(a->running)) {
        sem_wait(a->rw_mutex);
        if (!*(a->running)) {
            sem_post(a->rw_mutex);
            break;
        }
        printf("写者 %d 正在写入...\n", a->id);
        sleep(1);
        sem_post(a->rw_mutex);
        sleep(1);
    }
    return NULL;
}

void reader_writer_problem() {
    int reader_num, writer_num;
    printf("\n【读者-写者问题】\n");
    printf("读者数量: "); scanf("%d", &reader_num);
    printf("写者数量: "); scanf("%d", &writer_num);

    sem_t rw_mutex, mutex;
    sem_init(&rw_mutex, 0, 1);
    sem_init(&mutex, 0, 1);
    int read_count = 0;
    volatile bool running = true;

    RWArgs *r_args = malloc(reader_num * sizeof(RWArgs));
    RWArgs *w_args = malloc(writer_num * sizeof(RWArgs));
    pthread_t *readers = malloc(reader_num * sizeof(pthread_t));
    pthread_t *writers = malloc(writer_num * sizeof(pthread_t));

    for (int i = 0; i < reader_num; i++) {
        r_args[i] = (RWArgs){i+1, &rw_mutex, &mutex, &read_count, &running};
        pthread_create(&readers[i], NULL, reader_thread, &r_args[i]);
    }
    for (int i = 0; i < writer_num; i++) {
        w_args[i] = (RWArgs){i+1, &rw_mutex, &mutex, &read_count, &running};
        pthread_create(&writers[i], NULL, writer_thread, &w_args[i]);
    }

    printf("运行中，按回车停止...\n");
    getchar(); getchar();

    running = false;
    // 唤醒可能阻塞的写者
    sem_post(&rw_mutex);
    // 读者可能阻塞在 mutex 上，虽然无法直接 post mutex，但其它读者会释放 mutex，
    // 随后它们会检测到 running 并退出。等待它们自然结束即可。
    for (int i = 0; i < reader_num; i++) pthread_join(readers[i], NULL);
    for (int i = 0; i < writer_num; i++) pthread_join(writers[i], NULL);

    sem_destroy(&rw_mutex);
    sem_destroy(&mutex);
    free(r_args);
    free(w_args);
    free(readers);
    free(writers);
    printf("读者-写者模拟已结束。\n");
}

/* ========== 哲学家进餐 结构体与线程函数 ========== */
typedef struct {
    int id;               // 0~num-1
    int num;
    sem_t *chopsticks;
    volatile bool *running;
} PhiloArgs;

void* philosopher_thread(void *arg) {
    PhiloArgs *a = (PhiloArgs*)arg;
    int left = a->id;
    int right = (a->id + 1) % a->num;
    while (*(a->running)) {
        // 奇偶错位取筷，防止死锁
        if (a->id % 2 == 0) {
            sem_wait(&a->chopsticks[right]);
            if (!*(a->running)) { sem_post(&a->chopsticks[right]); break; }
            sem_wait(&a->chopsticks[left]);
            if (!*(a->running)) { sem_post(&a->chopsticks[left]); sem_post(&a->chopsticks[right]); break; }
        } else {
            sem_wait(&a->chopsticks[left]);
            if (!*(a->running)) { sem_post(&a->chopsticks[left]); break; }
            sem_wait(&a->chopsticks[right]);
            if (!*(a->running)) { sem_post(&a->chopsticks[right]); sem_post(&a->chopsticks[left]); break; }
        }
        if (!*(a->running)) break;

        printf("哲学家 %d 正在进餐...\n", a->id + 1);   // 显示时转为 1-based
        sleep(1);

        sem_post(&a->chopsticks[left]);
        sem_post(&a->chopsticks[right]);

        if (!*(a->running)) break;
        printf("哲学家 %d 思考中...\n", a->id + 1);
        sleep(1);
    }
    return NULL;
}

void dining_philosophers_problem() {
    int num;
    printf("\n【哲学家进餐问题】\n");
    printf("哲学家数量: "); scanf("%d", &num);

    sem_t *chopsticks = malloc(num * sizeof(sem_t));
    for (int i = 0; i < num; i++)
        sem_init(&chopsticks[i], 0, 1);

    volatile bool running = true;

    PhiloArgs *args = malloc(num * sizeof(PhiloArgs));
    pthread_t *phils = malloc(num * sizeof(pthread_t));
    for (int i = 0; i < num; i++) {
        args[i] = (PhiloArgs){i, num, chopsticks, &running};   // id 从 0 开始
        pthread_create(&phils[i], NULL, philosopher_thread, &args[i]);
    }

    printf("运行中，按回车停止...\n");
    getchar(); getchar();

    running = false;
    // 唤醒可能阻塞的哲学家
    for (int i = 0; i < num; i++) sem_post(&chopsticks[i]);

    for (int i = 0; i < num; i++) pthread_join(phils[i], NULL);

    for (int i = 0; i < num; i++) sem_destroy(&chopsticks[i]);
    free(chopsticks);
    free(args);
    free(phils);
    printf("哲学家进餐模拟已结束。\n");
}

/* ========== 主菜单 ========== */
int main() {
    srand(time(NULL));
    int choice;
    do {
        printf("========================================\n");
        printf("   操作系统经典同步问题模拟\n");
        printf("1. 生产者-消费者\n");
        printf("2. 读者-写者\n");
        printf("3. 哲学家进餐\n");
        printf("0. 退出\n");
        printf("========================================\n");
        printf("请选择: ");
        scanf("%d", &choice);
        switch (choice) {
            case 1: prod_cons_problem(); break;
            case 2: reader_writer_problem(); break;
            case 3: dining_philosophers_problem(); break;
        }
    } while (choice != 0);
    return 0;
}
