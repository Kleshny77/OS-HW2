#ifndef SHARED_MEM_H
#define SHARED_MEM_H

#include <stdlib.h>
#include <semaphore.h>

typedef struct {
    int N;                  // количество поклонников
    int best_proposal;      // индекс лучшего предложения (-1 если не выбрано)
    int proposals_received; // количество полученных предложений
    int queue[50];         // очередь предложений
    size_t queue_size;     // текущий размер очереди
    sem_t mutex;           // мьютекс для доступа к разделяемой памяти
    sem_t student_sem;     // семафор для сигнализации студентке
} shared_mem_t;

#endif