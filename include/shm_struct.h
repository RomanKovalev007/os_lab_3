
#define SHM_NAME "/shm"
#define SEM_FILL1_NAME "/fill1"
#define SEM_FILL2_NAME "/fill2"
#define SEM_EMPTY1_NAME "/empty1"
#define SEM_EMPTY2_NAME "/empty2"

typedef struct {
    char data1[1024];
    char data2[1024];
    int shutdown;
} shared_data_t;

#define SHM_SIZE sizeof(shared_data_t)