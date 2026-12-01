#ifndef MONITOR_H
#define MONITOR_H

#include <pthread.h>

#define EVENTS_COUNT 5

typedef struct {
    pthread_mutex_t mutex; // блокировка доступа
    pthread_cond_t condition; // условная переменная
    int ready; // наличие события
    int finished; // признак завершения поставщика
    void *data; // указатель на передаваемые данные
} Monitor;

// инициализация и уничтожение монитора
void monitor_init(Monitor *m);
void monitor_destroy(Monitor *m);

// функции потоков
void *producer(void *arg);
void *consumer(void *arg);

#endif
