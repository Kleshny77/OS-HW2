#ifndef SHARED_MEM_H
#define SHARED_MEM_H

#include <semaphore.h>
#include <stdlib.h>

#define SHMEM_NAME "/my-mem"

typedef struct {
    int N;                  // количество поклонников
    int best_proposal;      // индекс лучшего предложения (-1 если не выбрано)
    int proposals_received; // количество полученных предложений
    int queue[50];         // очередь предложений
    size_t queue_size;     // текущий размер очереди
} shared_mem_t;

#endif