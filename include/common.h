#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define TIMESTAMP_FORMAT "%Y-%m-%d %H:%M:%S"    // p.x. 2025-04-23 12:34:56
#define DEFAULT_WORKER_LIMIT 5      // limit gia max workers
#define PATH_MAX 4096       // max size megethwn fakelwn

typedef enum { OP_PULL, OP_PUSH } SyncOperation; // PULL gia na parw arxeio, PUSH gia na steilw
typedef enum { RESULT_SUCCESS, RESULT_ERROR } SyncResult;  // apotelesma leitourgias (epityxia i sfalma)

// info fakelwn
typedef struct {
    char source_host[256]; // p.x. "192.168.1.1"
    int source_port;       // p.x. 8000
    char source_dir[PATH_MAX]; // path pigis
    char target_host[256]; // p.x. "192.168.1.1"
    int target_port;       // p.x. 8080
    char target_dir[PATH_MAX]; // path destination
    time_t last_sync;   // teleutaios sigxronismos
    int active;      // 1 watched, 0 stopped   
    int error_count; // arithmos sfalmatwn
} SyncInfo;

// douleia gia tin oura
typedef struct Task {
    SyncInfo *pair; // zeugos fakelwn
    char filename[PATH_MAX]; // onoma arxeiou (i ALL gia FULL)
    SyncOperation op; // leitourgia
    struct Task *next; // epomenos komvos stin oura
} Task;

// oura gia tis douleies
typedef struct {
    Task *head; // arxi tis ouras
    Task *tail; // telos tis ouras
    int size; // trexon megethos
    int max_size; // megisto orio
    pthread_mutex_t mutex; // kleidoma gia thread safety
    pthread_cond_t not_empty; // sima gia na min einai adeia
    pthread_cond_t not_full; // sima gia na min einai gemati
    volatile int shutdown; // flag gia termatismo
} TaskQueue;

// domi gia na pername dedomena stous workers
typedef struct {
    TaskQueue *queue; // i oura
    FILE *logfile; // to logfile
} WorkerArgs;

// global metablites gia workers
extern WorkerArgs *global_args;

// synartiseis pou xrisimopoiountai pantou
char *get_timestamp(void); // twrino timestamp
void log_message(FILE *logfile, const char *message);   // grafei sto logfile
int create_server_socket(int port); // dimiourgei socket gia server
int connect_to_host(const char *host, int port); // sindesi se server
void cleanup_resources(void); // diagrafei ta pipes
// sinartisi gia na stelnoume ola ta bytes
ssize_t write_all(int fd, const char *buf, size_t len);

// synartiseis gia tin oura
void task_queue_init(TaskQueue *queue, int max_size); // arxikopoiei tin oura
void task_queue_enqueue(TaskQueue *queue, Task *task); // prosthetei douleia stin oura
Task *task_queue_dequeue(TaskQueue *queue); // pairnei douleia apo tin oura
void task_queue_free(TaskQueue *queue); // eleutherwnei tin oura
void task_queue_shutdown(TaskQueue *queue); // shmatodotei termatismo tis ouras
void init_worker_pool(TaskQueue *queue, int worker_limit, FILE *logfile); // ftiaxnoume worker pool

#endif