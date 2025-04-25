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

#define SEM_STUDENT "/student-sem"
#define SEM_QUEUE "/queue-sem"
#define MAX_PROPOSALS 50

static sem_t *student_sem = NULL;
static sem_t *queue_sem = NULL;
static int shm_fd = -1;
static shared_mem_t *shared_mem = NULL;
static volatile sig_atomic_t is_running = 1;
static volatile sig_atomic_t resources_freed = 0;

void cleanup() {
    if (resources_freed) return;
    resources_freed = 1;

    if (shared_mem) {
        munmap(shared_mem, sizeof(shared_mem_t));
    }
    if (shm_fd != -1) {
        close(shm_fd);
    }
    if (student_sem) {
        sem_close(student_sem);
    }
    if (queue_sem) {
        sem_close(queue_sem);
    }
    
    shm_unlink(SHMEM_NAME);
    sem_unlink(SEM_STUDENT);
    sem_unlink(SEM_QUEUE);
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
        sem_wait(student_sem);
        if (!is_running) break;
        
        sem_wait(queue_sem);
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
        sem_post(queue_sem);
        
        usleep(100000); // Небольшая задержка
    }
}

// Функция для поклонника
void run_admirer(int id) {
    srand(time(NULL) + id);
    printf("Поклонник %d готовит валентинку...\n", id + 1);
    
    // Генерируем случайную оценку предложения (1-100)
    int proposal_value = rand() % 100 + 1;
    
    sem_wait(queue_sem);
    if (shared_mem->queue_size < MAX_PROPOSALS) {
        shared_mem->queue[shared_mem->queue_size] = proposal_value;
        shared_mem->queue_size++;
        shared_mem->proposals_received++;
        printf("Поклонник %d отправил валентинку (привлекательность: %d)\n", 
               id + 1, proposal_value);
        
        if (shared_mem->proposals_received == shared_mem->N) {
            sem_post(student_sem);
        }
    }
    sem_post(queue_sem);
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
        
        student_sem = sem_open(SEM_STUDENT, O_CREAT, 0666, 0);
        queue_sem = sem_open(SEM_QUEUE, O_CREAT, 0666, 1);
        
        printf("Память и семафоры инициализированы.\n");
        return 0;
    }
    
    // Подключение к разделяемой памяти
    shm_fd = shm_open(SHMEM_NAME, O_RDWR, 0666);
    shared_mem = mmap(NULL, sizeof(shared_mem_t), PROT_READ | PROT_WRITE, 
                     MAP_SHARED, shm_fd, 0);
    
    student_sem = sem_open(SEM_STUDENT, 0);
    queue_sem = sem_open(SEM_QUEUE, 0);
    
    if (id == -2) { // Студентка
        run_student(shared_mem);
    } else if (id >= 0) { // Поклонник
        run_admirer(id);
    }
    
    cleanup();
    return 0;
}