#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <signal.h>
#include <stdbool.h>
#include <time.h>
#include "shared_mem.h"

#define MAX_PROPOSALS 50

static int shm_id = -1;
static int sem_id = -1;
static shared_mem_t *shared_mem = NULL;
static volatile sig_atomic_t is_running = 1;
static volatile sig_atomic_t resources_freed = 0;

// Операции с семафорами System V
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

void sem_operation(int sem_id, int sem_num, int op) {
    struct sembuf sb = {sem_num, op, 0};
    if (semop(sem_id, &sb, 1) == -1) {
        perror("semop");
        exit(1);
    }
}

void cleanup() {
    if (resources_freed) return;
    resources_freed = 1;

    if (shared_mem) {
        shmdt(shared_mem);
    }
    if (shm_id != -1) {
        shmctl(shm_id, IPC_RMID, NULL);
    }
    if (sem_id != -1) {
        semctl(sem_id, 0, IPC_RMID);
    }
}

void signal_handler(int signum) {
    is_running = 0;
    cleanup();
    exit(0);
}

// Функция для студентки
void run_student(shared_mem_t *mem) {
    printf("Студентка ждет валентинок...\n");
    
    while (is_running) {
        sem_operation(sem_id, STUDENT_SEM, -1);  // wait
        if (!is_running) break;
        
        sem_operation(sem_id, MUTEX_SEM, -1);    // lock
        if (mem->proposals_received == mem->N) {
            // Выбираем лучшее предложение
            int best_idx = 0;
            for (int i = 1; i < mem->queue_size; i++) {
                if (mem->queue[i] > mem->queue[best_idx]) {
                    best_idx = i;
                }
            }
            mem->best_proposal = best_idx;
            printf("Студентка выбрала поклонника %d!\n", best_idx + 1);
            is_running = 0;
        }
        sem_operation(sem_id, MUTEX_SEM, 1);     // unlock
        
        usleep(100000); // Небольшая задержка
    }
}

// Функция для поклонника
void run_admirer(int id) {
    srand(time(NULL) + id);
    printf("Поклонник %d готовит валентинку...\n", id + 1);
    
    // Генерируем случайную оценку предложения (1-100)
    int proposal_value = rand() % 100 + 1;
    
    sem_operation(sem_id, MUTEX_SEM, -1);    // lock
    if (shared_mem->queue_size < MAX_PROPOSALS) {
        shared_mem->queue[shared_mem->queue_size] = proposal_value;
        shared_mem->queue_size++;
        shared_mem->proposals_received++;
        printf("Поклонник %d отправил валентинку (привлекательность: %d)\n", 
               id + 1, proposal_value);
        
        if (shared_mem->proposals_received == shared_mem->N) {
            sem_operation(sem_id, STUDENT_SEM, 1);  // signal
        }
    }
    sem_operation(sem_id, MUTEX_SEM, 1);     // unlock
}

int main(int argc, char *argv[]) {
    signal(SIGINT, signal_handler);
    
    if (argc != 2) {
        printf("Использование: %s <N или id>\n", argv[0]);
        return 1;
    }
    
    int id = atoi(argv[1]);
    
    // Инициализация для студентки (id = -1)
    if (id == -1) {
        // Создаем набор семафоров
        sem_id = semget(SEM_KEY, 2, IPC_CREAT | 0666);
        if (sem_id == -1) {
            perror("semget");
            return 1;
        }
        
        // Инициализируем семафоры
        union semun sem_union;
        sem_union.val = 1;  // мьютекс
        if (semctl(sem_id, MUTEX_SEM, SETVAL, sem_union) == -1) {
            perror("semctl: MUTEX_SEM");
            return 1;
        }
        
        sem_union.val = 0;  // семафор студентки
        if (semctl(sem_id, STUDENT_SEM, SETVAL, sem_union) == -1) {
            perror("semctl: STUDENT_SEM");
            return 1;
        }
        
        // Создаем разделяемую память
        shm_id = shmget(SHM_KEY, sizeof(shared_mem_t), IPC_CREAT | 0666);
        if (shm_id == -1) {
            perror("shmget");
            return 1;
        }
        
        shared_mem = shmat(shm_id, NULL, 0);
        if (shared_mem == (void *)-1) {
            perror("shmat");
            return 1;
        }
        
        shared_mem->N = 5; // По умолчанию 5 поклонников
        shared_mem->best_proposal = -1;
        shared_mem->proposals_received = 0;
        shared_mem->queue_size = 0;
        
        printf("Память и семафоры инициализированы.\n");
        return 0;
    }
    
    // Подключение к разделяемой памяти
    sem_id = semget(SEM_KEY, 2, 0666);
    if (sem_id == -1) {
        perror("semget");
        return 1;
    }
    
    shm_id = shmget(SHM_KEY, sizeof(shared_mem_t), 0666);
    if (shm_id == -1) {
        perror("shmget");
        return 1;
    }
    
    shared_mem = shmat(shm_id, NULL, 0);
    if (shared_mem == (void *)-1) {
        perror("shmat");
        return 1;
    }
    
    if (id == -2) { // Студентка
        run_student(shared_mem);
    } else if (id >= 0) { // Поклонник
        run_admirer(id);
    }
    
    cleanup();
    return 0;
}