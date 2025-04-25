#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <stdbool.h>
#include <time.h>
#include "shared_mem.h"

#define SHMEM_NAME "/valentine-mem"
#define MAX_PROPOSALS 50

static int shm_fd = -1;
static shared_mem_t *shared_mem = NULL;
static volatile sig_atomic_t is_running = 1;
static volatile sig_atomic_t resources_freed = 0;

void cleanup() {
    if (resources_freed) return;
    resources_freed = 1;

    if (shared_mem) {
        sem_destroy(&shared_mem->mutex);
        sem_destroy(&shared_mem->student_sem);
        munmap(shared_mem, sizeof(shared_mem_t));
    }
    if (shm_fd != -1) {
        close(shm_fd);
    }
    
    shm_unlink(SHMEM_NAME);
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
        sem_wait(&mem->student_sem);
        if (!is_running) break;
        
        sem_wait(&mem->mutex);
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
        sem_post(&mem->mutex);
        
        usleep(100000); // Небольшая задержка
    }
}

// Функция для поклонника
void run_admirer(int id) {
    srand(time(NULL) + id);
    printf("Поклонник %d готовит валентинку...\n", id + 1);
    
    // Генерируем случайную оценку предложения (1-100)
    int proposal_value = rand() % 100 + 1;
    
    sem_wait(&shared_mem->mutex);
    if (shared_mem->queue_size < MAX_PROPOSALS) {
        shared_mem->queue[shared_mem->queue_size] = proposal_value;
        shared_mem->queue_size++;
        shared_mem->proposals_received++;
        printf("Поклонник %d отправил валентинку (привлекательность: %d)\n", 
               id + 1, proposal_value);
        
        if (shared_mem->proposals_received == shared_mem->N) {
            sem_post(&shared_mem->student_sem);
        }
    }
    sem_post(&shared_mem->mutex);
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
        shm_fd = shm_open(SHMEM_NAME, O_CREAT | O_RDWR, 0666);
        ftruncate(shm_fd, sizeof(shared_mem_t));
        shared_mem = mmap(NULL, sizeof(shared_mem_t), PROT_READ | PROT_WRITE, 
                         MAP_SHARED, shm_fd, 0);
        
        shared_mem->N = 5; // По умолчанию 5 поклонников
        shared_mem->best_proposal = -1;
        shared_mem->proposals_received = 0;
        shared_mem->queue_size = 0;
        
        // Инициализация неименованных семафоров
        sem_init(&shared_mem->mutex, 1, 1);
        sem_init(&shared_mem->student_sem, 1, 0);
        
        printf("Память и семафоры инициализированы.\n");
        return 0;
    }
    
    // Подключение к разделяемой памяти
    shm_fd = shm_open(SHMEM_NAME, O_RDWR, 0666);
    shared_mem = mmap(NULL, sizeof(shared_mem_t), PROT_READ | PROT_WRITE, 
                     MAP_SHARED, shm_fd, 0);
    
    if (id == -2) { // Студентка
        run_student(shared_mem);
    } else if (id >= 0) { // Поклонник
        run_admirer(id);
    }
    
    cleanup();
    return 0;
}