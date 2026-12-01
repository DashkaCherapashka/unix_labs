#include <stdio.h>
#include <stdlib.h>
#include "monitor.h"

void *consumer(void *arg) {
    Monitor *m = (Monitor *)arg;

    for (int i = 0; i < EVENTS_COUNT; i++) {
        pthread_mutex_lock(&m->mutex);

        // ждём событие или завершение поставщика
        while (!m->ready && !m->finished) {
            pthread_cond_wait(&m->condition, &m->mutex);
        }

        // если поставщик завершился и события нет
        if (!m->ready && m->finished) {
            pthread_mutex_unlock(&m->mutex);
            break;
        }
        int *event = (int *)m->data;

        printf("Потребитель: событие %d обработано\n", *event);
        fflush(stdout);

        free(event);
        m->data = NULL;
        m->ready = 0;

        // сообщаем поставщику, что событие обработано
        pthread_cond_signal(&m->condition);
        pthread_mutex_unlock(&m->mutex);
    }

    return NULL;
}
