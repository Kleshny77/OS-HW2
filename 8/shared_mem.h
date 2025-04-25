#ifndef SHARED_MEM_H
#define SHARED_MEM_H

#include <stdlib.h>

typedef struct {
    int N;                  // количество поклонников
    int best_proposal;      // индекс лучшего предложения (-1 если не выбрано)
    int proposals_received; // количество полученных предложений
    int queue[50];         // очередь предложений
    size_t queue_size;     // текущий размер очереди
} shared_mem_t;

#define SEM_KEY 1234       // ключ для семафоров
#define SHM_KEY 5678       // ключ для разделяемой памяти
#define MUTEX_SEM 0        // индекс семафора-мьютекса
#define STUDENT_SEM 1      // индекс семафора студентки

#endif