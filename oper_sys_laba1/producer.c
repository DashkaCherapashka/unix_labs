#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "monitor.h"

void *producer(void *arg) {
    Monitor *m = (Monitor *)arg;

    for (int i = 0; i < EVENTS_COUNT; i++) {
        sleep(1); // задержка 1 секунда

        int *event = malloc(sizeof(int));

        if (!event) {
            // сообщаем о завершении при ошибке выделения памяти
            pthread_mutex_lock(&m->mutex);
            m->finished = 1;
            pthread_cond_broadcast(&m->condition);
            pthread_mutex_unlock(&m->mutex);

            return NULL;
        }

        *event = i;

        pthread_mutex_lock(&m->mutex);

        // ждём обработки предыдущего события
        while (m->ready) {
            pthread_cond_wait(&m->condition, &m->mutex);
        }

        m->data = event;
        m->ready = 1;

        printf("Поставщик: событие %d отправлено\n", i);
        fflush(stdout);

        pthread_cond_signal(&m->condition);

        pthread_mutex_unlock(&m->mutex);
    }

    // сообщаем потребителю о завершении работы
    pthread_mutex_lock(&m->mutex);
    m->finished = 1;
    pthread_cond_broadcast(&m->condition);
    pthread_mutex_unlock(&m->mutex);

    return NULL;
}
