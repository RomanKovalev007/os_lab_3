#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <semaphore.h>
#include <ctype.h>
#include <stdarg.h>

#include <../include/shm_struct.h>

void remove_vowels(char *str) {
    char *src = str;
    char *dst = str;
    
    while (*src) {
        char c = tolower(*src);
        if (!(c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y')) {
            *dst++ = *src;
        }
        src++;
    }
    *dst = '\0';
}

int main() {
    
    int shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("child2: shm_open error");
        exit(1);
    }
    
    shared_data_t *shared_data = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shared_data == MAP_FAILED) {
        perror("child2: mmap error");
        exit(1);
    }
    
    sem_t *sem_empty = sem_open(SEM_EMPTY2_NAME, 0);
    sem_t *sem_full = sem_open(SEM_FILL2_NAME, 0);
    
    if (sem_empty == SEM_FAILED || sem_full == SEM_FAILED) {
        perror("child2: sem_open error");
        exit(1);
    }
    
    while (1) {
        sem_wait(sem_full);
        
        if (shared_data->shutdown) {
            break;
        }
        
        char buffer[1024];
        strcpy(buffer, shared_data->data2);
        sem_post(sem_empty);
        
        remove_vowels(buffer);
        printf("child2: processed: %s\n", buffer);
    }
    
    sem_close(sem_empty);
    sem_close(sem_full);
    munmap(shared_data, sizeof(shared_data_t));
    close(shm_fd);
    
    printf("child2: finished\n");
    return 0;
}