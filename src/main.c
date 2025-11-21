#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <semaphore.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>

#include <../include/shm_struct.h>



void clean() {
    sem_unlink(SEM_FILL1_NAME);
    sem_unlink(SEM_FILL2_NAME);
    sem_unlink(SEM_EMPTY1_NAME);
    sem_unlink(SEM_EMPTY2_NAME);
    shm_unlink(SHM_NAME);
}

int main() {
    clean();

    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("shm_open error");
        exit(1);
    }
    
    if (ftruncate(shm_fd, SHM_SIZE) == -1) {
        perror("ftruncate error");
        exit(1);
    }
    
    shared_data_t *shared_data = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shared_data == MAP_FAILED) {
        perror("mmap error");
        exit(1);
    }
    
    memset(shared_data, 0, SHM_SIZE);
    
    sem_t *sem_fill1 = sem_open(SEM_FILL1_NAME, O_CREAT, 0666, 0);
    sem_t *sem_fill2 = sem_open(SEM_FILL2_NAME, O_CREAT, 0666, 0);
    sem_t *sem_empty1 = sem_open(SEM_EMPTY1_NAME, O_CREAT, 0666, 1);
    sem_t *sem_empty2 = sem_open(SEM_EMPTY2_NAME, O_CREAT, 0666, 1);
    
    if (sem_fill1 == SEM_FAILED || sem_fill2 == SEM_FAILED || 
        sem_empty1 == SEM_FAILED || sem_empty2 == SEM_FAILED) {
        perror("sem_open error");
        exit(1);
    }

    pid_t pid1, pid2;
    pid1 = fork();
    if (pid1 == -1) {
        perror("fork error");
        exit(1);
    }
    
    if (pid1 == 0) {
        execl("./child1", "child1", NULL);
        perror("child1 exec error");
        exit(1);
    }
    
    pid2 = fork();
    if (pid2 == -1) {
        perror("fork error");
        exit(1);
    }
    
    if (pid2 == 0) {
        execl("./child2", "child2", NULL);
        perror("child2 exec error");
        exit(1);
    }
    
    char buffer[1024];
    printf("enter strings (ctrl+d to exit):\n");
    srand((unsigned)time(NULL));
    while (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        buffer[sizeof(buffer) - 1] = '\0';

        int rand_val = rand() % 100;

        if (rand_val < 80) {
            printf("parent: sending to child1: %s\n", buffer);
            sem_wait(sem_empty1);
            strcpy(shared_data->data1, buffer);
            sem_post(sem_fill1);
        } else {
            printf("parent: sending to child2: %s\n", buffer);
            sem_wait(sem_empty2);
            strcpy(shared_data->data2, buffer);
            sem_post(sem_fill2);
        }
    }
    
    shared_data->shutdown = 1;
    sem_post(sem_fill1);
    sem_post(sem_fill2);
    
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    sem_close(sem_fill1);
    sem_close(sem_fill2);
    sem_close(sem_empty1);
    sem_close(sem_empty2);
    munmap(shared_data, SHM_SIZE);
    close(shm_fd);
    clean();

    printf("program finished successfully\n");
    return 0;
}