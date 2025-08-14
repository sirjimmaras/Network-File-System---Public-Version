#include "common.h"
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <signal.h>

// megisto megethos gia entoles kai paths
#define MAX_CMD_LEN 1024
#define MAX_PATH_LEN 1024
#define MAX_PATH_COMPONENT 512

// global metabliti gia args
WorkerArgs *global_args = NULL;

// katharizei resources
static void cleanup_task(Task *task, int fd, int source_fd, int target_fd, FILE *logfile, char *source_path, char *target_path, pid_t pid, const char *op_str) {
    char msg[16384];
    if (fd >= 0) {
        snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Kleinw fd=%d\n", get_timestamp(), source_path, target_path, pid, op_str, fd);
        log_message(logfile, msg);
        close(fd);
    }
    if (source_fd >= 0) {
        snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Kleinw source_fd=%d\n", get_timestamp(), source_path, target_path, pid, op_str, source_fd);
        log_message(logfile, msg);
        close(source_fd);
    }
    if (target_fd >= 0) {
        snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Kleinw target_fd=%d\n", get_timestamp(), source_path, target_path, pid, op_str, target_fd);
        log_message(logfile, msg);
        close(target_fd);
    }
    if (task && task->pair) {
        snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Eleutherwnw task->pair=%p\n", get_timestamp(), source_path, target_path, pid, op_str, (void*)task->pair);
        log_message(logfile, msg);
        free(task->pair);
        task->pair = NULL; // apofevgw double-free
    }
    if (task) {
        snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Eleutherwnw task=%p\n", get_timestamp(), source_path, target_path, pid, op_str, (void*)task);
        log_message(logfile, msg);
        free(task);
    }
}

// arxikopoihsh ouras me megisto megethos
void task_queue_init(TaskQueue *queue, int max_size) {
    queue->head = NULL;
    queue->tail = NULL;
    queue->size = 0;
    queue->max_size = max_size;
    queue->shutdown = 0; // arxikopoihsh shutdown flag
    pthread_mutex_init(&queue->mutex, NULL); // mutex gia thread safety
    pthread_cond_init(&queue->not_empty, NULL); // sima gia na min einai adeia
    pthread_cond_init(&queue->not_full, NULL); // sima gia na min einai gemati
}

// prosthiki douleias stin oura
void task_queue_enqueue(TaskQueue *queue, Task *task) {
    pthread_mutex_lock(&queue->mutex); // kleinoume tin oura
    while (queue->size >= queue->max_size && !queue->shutdown) {
        pthread_cond_wait(&queue->not_full, &queue->mutex); // perimenoume an einai gemati
    }
    if (queue->shutdown) {
        pthread_mutex_unlock(&queue->mutex);
        return;
    }
    task->next = NULL;

    // an einai adeia i oura, vazoyme head kai tail
    if (queue->size == 0) {
        queue->head = task;
        queue->tail = task;
    } else {
        // prosthetoume sto telos
        queue->tail->next = task;
        queue->tail = task;
    }
    queue->size++;
    pthread_cond_signal(&queue->not_empty); // leme oti i oura den einai adeia
    pthread_mutex_unlock(&queue->mutex); // kseklidonoume
}

// pairnoume douleia apo tin oura
Task *task_queue_dequeue(TaskQueue *queue) {
    pthread_mutex_lock(&queue->mutex); // kleinoume tin oura
    while (queue->size == 0 && !queue->shutdown) {
        pthread_cond_wait(&queue->not_empty, &queue->mutex); // perimenoume an einai adeia
    }
    if (queue->size == 0 && queue->shutdown) {
        pthread_mutex_unlock(&queue->mutex);
        return NULL;
    }
    Task *task = queue->head;
    queue->head = task->next;
    queue->size--;

    // an adeiasei i oura, katharizoume to tail
    if (queue->size == 0) {
        queue->tail = NULL;
    }
    pthread_cond_signal(&queue->not_full); // leme oti den einai gemati
    pthread_mutex_unlock(&queue->mutex); // kseklidonoume

    // katharizoume to next tou task
    task->next = NULL;
    return task;
}

// diagrafei tin oura kai ta resources
void task_queue_free(TaskQueue *queue) {
    pthread_mutex_lock(&queue->mutex); // kleinoume tin oura

    // diagrafei oles tis douleies
    Task *current = queue->head;
    while (current != NULL) {
        Task *next = current->next;
        if (current->pair) free(current->pair); // eleutheronoume to SyncInfo
        free(current); // eleutheronoume to Task
        current = next;
    }
    queue->head = NULL;
    queue->tail = NULL;
    queue->size = 0;
    pthread_mutex_unlock(&queue->mutex); // kseklidonoume
    pthread_mutex_destroy(&queue->mutex); // katastrefoume mutex
    pthread_cond_destroy(&queue->not_empty); // katastrefoume sima
    pthread_cond_destroy(&queue->not_full); // katastrefoume sima
}

// sinartisi gia worker threads pou kanei PULL kai PUSH
void *worker_thread(void *arg) {
    WorkerArgs *args = (WorkerArgs *)arg;
    TaskQueue *queue = args->queue;
    FILE *logfile = args->logfile;
    char msg[16384];
    pid_t pid = getpid(); // pairnoume to PID tou thread
    signal(SIGPIPE, SIG_IGN); // agnooume SIGPIPE

    while (1) {
        // pairnoume douleia apo tin oura
        pthread_mutex_lock(&queue->mutex);
        if (queue->shutdown && queue->size == 0) {
            pthread_mutex_unlock(&queue->mutex);
            snprintf(msg, sizeof(msg), "[%s] Worker thread %d exiting due to shutdown\n", get_timestamp(), pid);
            log_message(logfile, msg);
            break;
        }
        pthread_mutex_unlock(&queue->mutex);

        Task *task = task_queue_dequeue(queue);
        if (!task) {
            snprintf(msg, sizeof(msg), "[%s] NULL task dequeued, continuing\n", get_timestamp());
            log_message(logfile, msg);
            continue;
        }

        snprintf(msg, sizeof(msg), "[%s] Processing task %p, pair %p, op %s, filename %s\n",
                 get_timestamp(), (void*)task, (void*)task->pair, task->op == OP_PULL ? "PULL" : "PUSH", task->filename);
        log_message(logfile, msg);

        // ftiaxnoume source kai target paths
        char source_path[MAX_PATH_LEN] = "";
        char target_path[MAX_PATH_LEN] = "";
        strncat(source_path, task->pair->source_dir, MAX_PATH_LEN - strlen(source_path) - 1);
        strncat(source_path, "/", MAX_PATH_LEN - strlen(source_path) - 1);
        strncat(source_path, task->filename, MAX_PATH_LEN - strlen(source_path) - 1);
        strncat(source_path, "@", MAX_PATH_LEN - strlen(source_path) - 1);
        strncat(source_path, task->pair->source_host, MAX_PATH_LEN - strlen(source_path) - 1);
        char source_port_str[16];
        snprintf(source_port_str, sizeof(source_port_str), ":%d", task->pair->source_port);
        strncat(source_path, source_port_str, MAX_PATH_LEN - strlen(source_path) - 1);
        strncat(target_path, task->pair->target_dir, MAX_PATH_LEN - strlen(target_path) - 1);
        strncat(target_path, "/", MAX_PATH_LEN - strlen(target_path) - 1);
        strncat(target_path, task->filename, MAX_PATH_LEN - strlen(target_path) - 1);
        strncat(target_path, "@", MAX_PATH_LEN - strlen(target_path) - 1);
        strncat(target_path, task->pair->target_host, MAX_PATH_LEN - strlen(target_path) - 1);
        char target_port_str[16];
        snprintf(target_port_str, sizeof(target_port_str), ":%d", task->pair->target_port);
        strncat(target_path, target_port_str, MAX_PATH_LEN - strlen(target_path) - 1);

        // elegxoume an to zeugos einai active
        if (!task->pair->active) {
            snprintf(msg, sizeof(msg), "[%s] %s %s %d %s SKIPPED Inactive pair\n",
                     get_timestamp(), source_path, target_path, pid, task->op == OP_PULL ? "PULL" : "PUSH");
            log_message(logfile, msg);
            cleanup_task(task, -1, -1, -1, logfile, source_path, target_path, pid, task->op == OP_PULL ? "PULL" : "PUSH");
            continue;
        }

        const char *op_str = task->op == OP_PULL ? "PULL" : "PUSH";
        char *host = task->op == OP_PULL ? task->pair->source_host : task->pair->target_host;
        int port = task->op == OP_PULL ? task->pair->source_port : task->pair->target_port;
        char cmd[MAX_CMD_LEN];
        int fd = -1, source_fd = -1, target_fd = -1;

        // elegxoume megethi fakelwn kai arxeiou
        size_t source_dir_len = strlen(task->pair->source_dir);
        size_t target_dir_len = strlen(task->pair->target_dir);
        size_t filename_len = strlen(task->filename);
        if (source_dir_len >= MAX_PATH_COMPONENT || target_dir_len >= MAX_PATH_COMPONENT || filename_len >= MAX_PATH_COMPONENT) {
            snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Poly megalo path i onoma arxeiou\n",
                     get_timestamp(), source_path, target_path, pid, op_str);
            log_message(logfile, msg);
            cleanup_task(task, -1, -1, -1, logfile, source_path, target_path, pid, op_str);
            continue;
        }

        // sindesi me ton nfs_client
        fd = connect_to_host(host, port);
        if (fd < 0) {
            snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma sindesis %s:%d\n",
                     get_timestamp(), source_path, target_path, pid, op_str, host, port);
            log_message(logfile, msg);
            cleanup_task(task, -1, -1, -1, logfile, source_path, target_path, pid, op_str);
            continue;
        }

        if (task->op == OP_PULL) {
            // ftiaxnoume PULL entoli
            cmd[0] = '\0';
            strncat(cmd, "PULL ", MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, task->pair->source_dir, MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, "/", MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, task->filename, MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, "\n", MAX_CMD_LEN - strlen(cmd) - 1);
            if (strlen(cmd) >= MAX_CMD_LEN) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Poly megalo path gia PULL\n",
                         get_timestamp(), source_path, target_path, pid, op_str);
                log_message(logfile, msg);
                cleanup_task(task, fd, -1, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }
            if (write_all(fd, cmd, strlen(cmd)) < 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma sto write\n",
                         get_timestamp(), source_path, target_path, pid, op_str);
                log_message(logfile, msg);
                cleanup_task(task, fd, -1, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }

            // ftiaxnoume to path tou target
            char target_path_local[MAX_PATH_LEN];
            target_path_local[0] = '\0';
            strncat(target_path_local, task->pair->target_dir, MAX_PATH_LEN - strlen(target_path_local) - 1);
            strncat(target_path_local, "/", MAX_PATH_LEN - strlen(target_path_local) - 1);
            strncat(target_path_local, task->filename, MAX_PATH_LEN - strlen(target_path_local) - 1);
            target_fd = open(target_path_local, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (target_fd < 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma anoigmatos %s\n",
                         get_timestamp(), source_path, target_path, pid, op_str, target_path_local);
                log_message(logfile, msg);
                cleanup_task(task, fd, -1, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }

            // diavazoume tin apantisi
            char buffer[8192];
            int bytes_read;
            long long file_size = 0;
            int header_read = 0;
            long long total_bytes = 0;
            while ((bytes_read = read(fd, buffer, sizeof(buffer) - 1)) > 0) {
                buffer[bytes_read] = '\0';
                if (!header_read) {
                    if (strncmp(buffer, "-1", 2) == 0) {
                        snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR %s\n",
                                 get_timestamp(), source_path, target_path, pid, op_str, buffer + 3);
                        log_message(logfile, msg);
                        break;
                    }
                    char *space = strchr(buffer, ' ');
                    if (space && sscanf(buffer, "%lld", &file_size) == 1) {
                        header_read = 1;
                        size_t header_len = space + 1 - buffer;
                        if ((size_t)bytes_read > header_len) {
                            write(target_fd, space + 1, bytes_read - header_len);
                            total_bytes += bytes_read - header_len;
                        }
                    } else {
                        snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Lathos header\n",
                                 get_timestamp(), source_path, target_path, pid, op_str);
                        log_message(logfile, msg);
                        break;
                    }
                } else {
                    write(target_fd, buffer, bytes_read);
                    total_bytes += bytes_read;
                }
            }
            if (bytes_read < 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma sto read\n",
                         get_timestamp(), source_path, target_path, pid, op_str);
                log_message(logfile, msg);
            } else if (header_read) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s SUCCESS %lld bytes pulled\n",
                         get_timestamp(), source_path, target_path, pid, op_str, total_bytes);
                log_message(logfile, msg);
            }
            cleanup_task(task, fd, -1, target_fd, logfile, source_path, target_path, pid, op_str);
        } else { // PUSH
            // ftiaxnoume to path tou source
            char source_path_local[MAX_PATH_LEN] = "";
            strncat(source_path_local, task->pair->source_dir, MAX_PATH_LEN - strlen(source_path_local) - 1);
            strncat(source_path_local, "/", MAX_PATH_LEN - strlen(source_path_local) - 1);
            strncat(source_path_local, task->filename, MAX_PATH_LEN - strlen(source_path_local) - 1);
            source_fd = open(source_path_local, O_RDONLY);
            if (source_fd < 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma anoigmatos %s: %s\n",
                         get_timestamp(), source_path, target_path, pid, op_str, source_path_local, strerror(errno));
                log_message(logfile, msg);
                cleanup_task(task, fd, -1, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }

            // stelnoume PUSH -1
            cmd[0] = '\0';
            strncat(cmd, "PUSH ", MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, task->pair->target_dir, MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, "/", MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, task->filename, MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, " -1\n", MAX_CMD_LEN - strlen(cmd) - 1);
            snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Sending: %s", get_timestamp(), source_path, target_path, pid, op_str, cmd);
            log_message(logfile, msg);
            if (write_all(fd, cmd, strlen(cmd)) < 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma sto write PUSH -1: %s\n",
                         get_timestamp(), source_path, target_path, pid, op_str, strerror(errno));
                log_message(logfile, msg);
                cleanup_task(task, fd, source_fd, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }

            // diavazoume apantisi
            char buffer[8192];
            int bytes_read = read(fd, buffer, sizeof(buffer) - 1);
            if (bytes_read <= 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma read apantisis PUSH -1: %s\n",
                         get_timestamp(), source_path, target_path, pid, op_str, bytes_read < 0 ? strerror(errno) : "EOF");
                log_message(logfile, msg);
                cleanup_task(task, fd, source_fd, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }
            buffer[bytes_read] = '\0';
            snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Received: %s\n", get_timestamp(), source_path, target_path, pid, op_str, buffer);
            log_message(logfile, msg);
            if (strncmp(buffer, "0 OK", 4) != 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma anoigmatos target: %s\n",
                         get_timestamp(), source_path, target_path, pid, op_str, buffer);
                log_message(logfile, msg);
                cleanup_task(task, fd, source_fd, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }

            // stelnoume dedomena
            ssize_t nread;
            long long total_bytes = 0;
            int success = 1;
            while ((nread = read(source_fd, buffer, sizeof(buffer))) > 0) {
                // ftiaxnoume PUSH entoli me megethos
                cmd[0] = '\0';
                strncat(cmd, "PUSH ", MAX_CMD_LEN - strlen(cmd) - 1);
                strncat(cmd, task->pair->target_dir, MAX_CMD_LEN - strlen(cmd) - 1);
                strncat(cmd, "/", MAX_CMD_LEN - strlen(cmd) - 1);
                strncat(cmd, task->filename, MAX_CMD_LEN - strlen(cmd) - 1);
                char size_str[32];
                snprintf(size_str, sizeof(size_str), " %ld\n", nread);
                strncat(cmd, size_str, MAX_CMD_LEN - strlen(cmd) - 1);
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Sending: %s", get_timestamp(), source_path, target_path, pid, op_str, cmd);
                log_message(logfile, msg);
                if (write_all(fd, cmd, strlen(cmd)) < 0 || write_all(fd, buffer, nread) < 0) {
                    snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma sto write dedomena: %s\n",
                             get_timestamp(), source_path, target_path, pid, op_str, strerror(errno));
                    log_message(logfile, msg);
                    success = 0;
                    break;
                }
                bytes_read = read(fd, buffer, sizeof(buffer) - 1);
                if (bytes_read <= 0) {
                    snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma read apantisis dedomena: %s\n",
                             get_timestamp(), source_path, target_path, pid, op_str, bytes_read < 0 ? strerror(errno) : "EOF");
                    log_message(logfile, msg);
                    success = 0;
                    break;
                }
                buffer[bytes_read] = '\0';
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Received: %s\n", get_timestamp(), source_path, target_path, pid, op_str, buffer);
                log_message(logfile, msg);
                if (strncmp(buffer, "0 OK", 4) != 0) {
                    snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma apantis dedomena: %s\n",
                             get_timestamp(), source_path, target_path, pid, op_str, buffer);
                    log_message(logfile, msg);
                    success = 0;
                    break;
                }
                total_bytes += nread;
            }
            if (nread < 0 || !success) {
                if (nread < 0) {
                    snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma sto read apo source: %s\n",
                             get_timestamp(), source_path, target_path, pid, op_str, strerror(errno));
                    log_message(logfile, msg);
                }
                cleanup_task(task, fd, source_fd, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }

            // stelnoume PUSH 0
            cmd[0] = '\0';
            strncat(cmd, "PUSH ", MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, task->pair->target_dir, MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, "/", MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, task->filename, MAX_CMD_LEN - strlen(cmd) - 1);
            strncat(cmd, " 0\n", MAX_CMD_LEN - strlen(cmd) - 1);
            snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Sending: %s", get_timestamp(), source_path, target_path, pid, op_str, cmd);
            log_message(logfile, msg);
            if (write_all(fd, cmd, strlen(cmd)) < 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma sto write PUSH 0: %s\n",
                         get_timestamp(), source_path, target_path, pid, op_str, strerror(errno));
                log_message(logfile, msg);
                cleanup_task(task, fd, source_fd, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }
            bytes_read = read(fd, buffer, sizeof(buffer) - 1);
            if (bytes_read <= 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma read apantisis PUSH 0: %s\n",
                         get_timestamp(), source_path, target_path, pid, op_str, bytes_read < 0 ? strerror(errno) : "EOF");
                log_message(logfile, msg);
                cleanup_task(task, fd, source_fd, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }
            buffer[bytes_read] = '\0';
            snprintf(msg, sizeof(msg), "[%s] %s %s %d %s DEBUG Received: %s\n", get_timestamp(), source_path, target_path, pid, op_str, buffer);
            log_message(logfile, msg);
            if (strncmp(buffer, "0 OK", 4) != 0) {
                snprintf(msg, sizeof(msg), "[%s] %s %s %d %s ERROR Sfalma apantis PUSH 0: %s\n",
                         get_timestamp(), source_path, target_path, pid, op_str, buffer);
                log_message(logfile, msg);
                cleanup_task(task, fd, source_fd, -1, logfile, source_path, target_path, pid, op_str);
                continue;
            }
            snprintf(msg, sizeof(msg), "[%s] %s %s %d %s SUCCESS %lld bytes pushed\n",
                     get_timestamp(), source_path, target_path, pid, op_str, total_bytes);
            log_message(logfile, msg);
            cleanup_task(task, fd, source_fd, -1, logfile, source_path, target_path, pid, op_str);
        }
    }
    return NULL;
}

// ftiaxnoume pool me worker threads
void init_worker_pool(TaskQueue *queue, int worker_limit, FILE *logfile) {
    pthread_t *workers = malloc(worker_limit * sizeof(pthread_t));
    global_args = malloc(worker_limit * sizeof(WorkerArgs));
    if (!workers || !global_args) {
        fprintf(stderr, "[%s] Sfalma stin desmeusi worker threads: %s\n", get_timestamp(), strerror(errno));
        free(workers);
        free(global_args);
        return;
    }

    // ftiaxnoume tous workers
    for (int i = 0; i < worker_limit; i++) {
        global_args[i].queue = queue;
        global_args[i].logfile = logfile;
        if (pthread_create(&workers[i], NULL, worker_thread, &global_args[i]) != 0) {
            fprintf(stderr, "[%s] Sfalma stin dimiourgia worker %d: %s\n", get_timestamp(), i, strerror(errno));
        }
    }

    // eleutheronoume ton pinaka workers, afou den perimenoume join
    free(workers);
}

void task_queue_shutdown(TaskQueue *queue) {
    pthread_mutex_lock(&queue->mutex);
    queue->shutdown = 1;
    pthread_cond_broadcast(&queue->not_empty); // kseblokaroume ola ta threads
    pthread_cond_broadcast(&queue->not_full);
    pthread_mutex_unlock(&queue->mutex);
}