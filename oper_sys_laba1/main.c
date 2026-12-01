
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "monitor.h"

int main(void) {
    Monitor m;
    monitor_init(&m);

    pthread_t prod, cons;

    // создаём потребителя
    int result = pthread_create(&cons, NULL, consumer, &m);

    if (result != 0) {
        fprintf(stderr, "Ошибка создания потребителя: %s\n",
                strerror(result));
        monitor_destroy(&m);
        return 1;
    }

    // создаём поставщика
    result = pthread_create(&prod, NULL, producer, &m);

    if (result != 0) {
        fprintf(stderr, "Ошибка создания поставщика: %s\n",
                strerror(result));

        // сообщаем потребителю о завершении
        pthread_mutex_lock(&m.mutex);
        m.finished = 1;
        pthread_cond_broadcast(&m.condition);
        pthread_mutex_unlock(&m.mutex);

        pthread_join(cons, NULL);
        monitor_destroy(&m);

        return 1;
    }

    // ожидаем завершения потоков
    pthread_join(prod, NULL);
    pthread_join(cons, NULL);

    // уничтожаем монитор
    monitor_destroy(&m);

    return 0;
}
