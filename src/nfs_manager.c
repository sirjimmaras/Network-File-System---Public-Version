#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> // gia close
#include <fcntl.h> // gia open flags
#include <signal.h>

// megisto megethos gia paths kai filenames
#define MAX_PATH_COMPONENT 512

// domh gia ta arguments tou manager
typedef struct {
    char *logfile; // arxeio log
    char *config_file; // arxeio config
    int worker_limit; // arithmos workers
    int port; // porta gia console
    int buffer_size; // megethos ouras
} ManagerConfig;

// domh gia na kratame ta SyncInfo
typedef struct {
    SyncInfo *pairs; // pinakas me zeugaria
    int count; // plithos zeugariwn
    int capacity; // xwritikotita pinaka
} SyncInfoStore;

// global metablhtes gia shutdown
static volatile int shutting_down = 0;
static TaskQueue *global_queue = NULL;
static pthread_t *worker_threads = NULL;
static int worker_count = 0;

// sinartish gia na prosthetoume zeugos sto store
int add_sync_pair(SyncInfoStore *store, const char *source, const char *target, FILE *logfile, int client_fd) {
    char source_dir[PATH_MAX], target_dir[PATH_MAX];
    char source_host[256], target_host[256];
    int source_port, target_port;

    // kanoume parse to source kai target
    if (sscanf(source, "%255[^@]@%255[^:]:%d", source_dir, source_host, &source_port) != 3 ||
        sscanf(target, "%255[^@]@%255[^:]:%d", target_dir, target_host, &target_port) != 3) {
        char msg[16384];
        snprintf(msg, sizeof(msg), "[%s] Invalid format for add: %s %s\n", get_timestamp(), source, target);
        log_message(logfile, msg);
        write_all(client_fd, msg, strlen(msg));
        return -1;
    }

    // elegxoume an yparxei hdh to zeugos
    for (int i = 0; i < store->count; i++) {
        SyncInfo *pair = &store->pairs[i];
        if (strcmp(pair->source_dir, source_dir) == 0 &&
            strcmp(pair->source_host, source_host) == 0 &&
            pair->source_port == source_port) {
            char msg[16384];
            snprintf(msg, sizeof(msg), "[%s] Already in queue: %s\n", get_timestamp(), source);
            log_message(logfile, msg);
            write_all(client_fd, msg, strlen(msg));
            return -1;
        }
    }

    // prosthetoume neo zeugos
    if (store->count >= store->capacity) {
        store->capacity = store->capacity == 0 ? 4 : store->capacity * 2;
        store->pairs = realloc(store->pairs, store->capacity * sizeof(SyncInfo));
        if (!store->pairs) {
            char msg[16384];
            snprintf(msg, sizeof(msg), "[%s] Sfalma desmeusi SyncInfo\n", get_timestamp());
            log_message(logfile, msg);
            write_all(client_fd, msg, strlen(msg));
            return -1;
        }
    }

    SyncInfo *pair = &store->pairs[store->count];
    snprintf(pair->source_dir, sizeof(pair->source_dir), "%s", source_dir);
    snprintf(pair->source_host, sizeof(pair->source_host), "%s", source_host);
    pair->source_port = source_port;
    snprintf(pair->target_dir, sizeof(pair->target_dir), "%s", target_dir);
    snprintf(pair->target_host, sizeof(pair->target_host), "%s", target_host);
    pair->target_port = target_port;
    pair->last_sync = 0;
    pair->active = 1;
    pair->error_count = 0;
    store->count++;

    // kanoume LIST gia na paroume arxeia
    int fd = connect_to_host(source_host, source_port);
    if (fd < 0) {
        char msg[16384];
        snprintf(msg, sizeof(msg), "[%s] Sfalma sindesis sto %s:%d\n", get_timestamp(), source_host, source_port);
        log_message(logfile, msg);
        write_all(client_fd, msg, strlen(msg));
        return -1;
    }

    char cmd[PATH_MAX + 32];
    snprintf(cmd, sizeof(cmd), "LIST %s\n", source_dir);
    if (write_all(fd, cmd, strlen(cmd)) < 0) {
        char msg[16384];
        snprintf(msg, sizeof(msg), "[%s] Sfalma sto write LIST\n", get_timestamp());
        log_message(logfile, msg);
        write_all(client_fd, msg, strlen(msg));
        close(fd);
        return -1;
    }

    char buffer[4096];
    int bytes_read;
    while ((bytes_read = read(fd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[bytes_read] = '\0';
        char *line = strtok(buffer, "\n");
        while (line) {
            if (strcmp(line, ".") == 0) break;
            if (strncmp(line, "-1", 2) == 0) {
                char msg[16384];
                snprintf(msg, sizeof(msg), "[%s] LIST error: %s\n", get_timestamp(), line + 3);
                log_message(logfile, msg);
                write_all(client_fd, msg, strlen(msg));
                break;
            }

            // ftiaxnoume task gia PULL
            Task *task = malloc(sizeof(Task));
            if (!task) {
                char msg[16384];
                snprintf(msg, sizeof(msg), "[%s] Sfalma desmeusi task\n", get_timestamp());
                log_message(logfile, msg);
                write_all(client_fd, msg, strlen(msg));
                break;
            }
            task->pair = malloc(sizeof(SyncInfo));
            if (!task->pair) {
                free(task);
                char msg[16384];
                snprintf(msg, sizeof(msg), "[%s] Sfalma desmeusi SyncInfo\n", get_timestamp());
                log_message(logfile, msg);
                write_all(client_fd, msg, strlen(msg));
                break;
            }
            *task->pair = *pair;
            snprintf(task->filename, sizeof(task->filename), "%s", line);
            task->op = OP_PULL;

            task_queue_enqueue(global_queue, task);
            char msg[16384];
            snprintf(msg, sizeof(msg), "[%s] Added file: %s@%s:%d -> %s@%s:%d\n",
                     get_timestamp(), source_dir, source_host, source_port,
                     target_dir, target_host, target_port);
            log_message(logfile, msg);
            write_all(client_fd, msg, strlen(msg));

            line = strtok(NULL, "\n");
        }
        if (strcmp(line, ".") == 0) break;
    }

    close(fd);
    return 0;
}

// sinartish gia na akirwnoume sigxronismo
int cancel_sync(SyncInfoStore *store, const char *source, FILE *logfile, int client_fd) {
    char source_dir[PATH_MAX], source_host[256];
    int source_port;

    // kanoume parse to source
    if (sscanf(source, "%255[^@]@%255[^:]:%d", source_dir, source_host, &source_port) != 3) {
        char msg[16384];
        snprintf(msg, sizeof(msg), "[%s] Invalid format for cancel: %s\n", get_timestamp(), source);
        log_message(logfile, msg);
        write_all(client_fd, msg, strlen(msg));
        return -1;
    }

    // psaxnoume to zeugos
    int found = 0;
    for (int i = 0; i < store->count; i++) {
        SyncInfo *pair = &store->pairs[i];
        if (strcmp(pair->source_dir, source_dir) == 0 &&
            strcmp(pair->source_host, source_host) == 0 &&
            pair->source_port == source_port) {
            pair->active = 0; // stamataw sigxronismo
            found = 1;
            break;
        }
    }

    if (!found) {
        char msg[16384];
        snprintf(msg, sizeof(msg), "[%s] Directory not being synchronized: %s\n", get_timestamp(), source);
        log_message(logfile, msg);
        write_all(client_fd, msg, strlen(msg));
        return -1;
    }

    // afairoume tasks apo tin oura (den xreiazetai na psaxnoume tin oura, ta tasks tha agnoithoun an active=0)
    char msg[16384];
    snprintf(msg, sizeof(msg), "[%s] Synchronization stopped for %s\n", get_timestamp(), source);
    log_message(logfile, msg);
    write_all(client_fd, msg, strlen(msg));
    return 0;
}

// sinartish gia shutdown
void shutdown_manager(SyncInfoStore *store, FILE *logfile, int client_fd, int server_fd) {
    shutting_down = 1;

    char msg[16384];
    snprintf(msg, sizeof(msg), "[%s] Shutting down manager...\n", get_timestamp());
    log_message(logfile, msg);
    write_all(client_fd, msg, strlen(msg));

    snprintf(msg, sizeof(msg), "[%s] Waiting for all active workers to finish.\n", get_timestamp());
    log_message(logfile, msg);
    write_all(client_fd, msg, strlen(msg));

    // shmatodwtoume shutdown stin oura
    task_queue_shutdown(global_queue);

    // perimenoume tous workers na teleiwsoun
    for (int i = 0; i < worker_count; i++) {
        pthread_join(worker_threads[i], NULL);
    }

    snprintf(msg, sizeof(msg), "[%s] Processing remaining queued tasks.\n", get_timestamp());
    log_message(logfile, msg);
    write_all(client_fd, msg, strlen(msg));

    // katharizoume resources
    task_queue_free(global_queue);
    free(store->pairs);
    free(global_args);
    free(worker_threads);
    free(global_queue);
    close(server_fd);
    fclose(logfile);

    snprintf(msg, sizeof(msg), "[%s] Manager shutdown complete.\n", get_timestamp());
    log_message(logfile, msg);
    write_all(client_fd, msg, strlen(msg));

    exit(0);
}

// diavazoume to config arxeio
int load_config(const char *config_file, SyncInfoStore *store, FILE *logfile) {
    FILE *fp = fopen(config_file, "r");
    if (!fp) {
        char msg[16384];
        snprintf(msg, sizeof(msg), "[%s] Sfalma sto anoigma config: %s\n", get_timestamp(), strerror(errno));
        log_message(logfile, msg);
        return -1;
    }

    store->pairs = NULL;
    store->count = 0;
    store->capacity = 0;
    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\n")] = '\0'; // afairoume to \n
        if (strlen(line) == 0) continue; // agnooume kenes grammes

        char source[PATH_MAX], target[PATH_MAX];
        if (sscanf(line, "%255s %255s", source, target) != 2) {
            char msg[16384];
            snprintf(msg, sizeof(msg), "[%s] Lathos format config: %s\n", get_timestamp(), line);
            log_message(logfile, msg);
            continue;
        }

        if (add_sync_pair(store, source, target, logfile, -1) < 0) {
            continue; // logararame hdh sto add_sync_pair
        }
    }

    fclose(fp);
    return 0;
}

// arxiko sync gia na paroume arxeia
int initial_sync(SyncInfoStore *store, TaskQueue *queue, FILE *logfile) {
    for (int i = 0; i < store->count; i++) {
        SyncInfo *pair = &store->pairs[i];
        if (!pair->active) continue;

        int fd = connect_to_host(pair->source_host, pair->source_port);
        if (fd < 0) {
            char msg[16384];
            snprintf(msg, sizeof(msg), "[%s] Sfalma sindesis sto %s:%d\n",
                     get_timestamp(), pair->source_host, pair->source_port);
            log_message(logfile, msg);
            continue;
        }

        char cmd[PATH_MAX + 32];
        snprintf(cmd, sizeof(cmd), "LIST %s\n", pair->source_dir);
        if (write_all(fd, cmd, strlen(cmd)) < 0) {
            char msg[16384];
            snprintf(msg, sizeof(msg), "[%s] Sfalma sto write LIST\n", get_timestamp());
            log_message(logfile, msg);
            close(fd);
            continue;
        }

        // diavazoume apotelesmata
        char buffer[4096];
        int bytes_read;
        char msg[16384];
        snprintf(msg, sizeof(msg), "[%s] LIST start for %s\n", get_timestamp(), pair->source_dir);
        log_message(logfile, msg);

        while ((bytes_read = read(fd, buffer, sizeof(buffer) - 1)) > 0) {
            buffer[bytes_read] = '\0';
            char *line = strtok(buffer, "\n");
            while (line) {
                snprintf(msg, sizeof(msg), "[%s] LIST received: %s\n", get_timestamp(), line);
                log_message(logfile, msg);

                if (strcmp(line, ".") == 0) break; // telos LIST
                if (strncmp(line, "-1", 2) == 0) {
                    snprintf(msg, sizeof(msg), "[%s] LIST error: %s\n", get_timestamp(), line + 3);
                    log_message(logfile, msg);
                    break;
                }

                // elegxoume megethos filename
                if (strlen(line) >= MAX_PATH_COMPONENT) {
                    snprintf(msg, sizeof(msg), "[%s] Poly megalo filename: %s\n", get_timestamp(), line);
                    log_message(logfile, msg);
                    line = strtok(NULL, "\n");
                    continue;
                }

                // ftiaxnoume task gia PULL
                Task *task = malloc(sizeof(Task));
                if (!task) {
                    snprintf(msg, sizeof(msg), "[%s] Sfalma desmeusi task\n", get_timestamp());
                    log_message(logfile, msg);
                    break;
                }
                task->pair = malloc(sizeof(SyncInfo));
                if (!task->pair) {
                    free(task);
                    snprintf(msg, sizeof(msg), "[%s] Sfalma desmeusi SyncInfo\n", get_timestamp());
                    log_message(logfile, msg);
                    break;
                }
                *task->pair = *pair; // antigrafh SyncInfo
                snprintf(task->filename, sizeof(task->filename), "%s", line);
                task->op = OP_PULL;

                task_queue_enqueue(queue, task);
                snprintf(msg, sizeof(msg), "[%s] Added file: %s/%s@%s:%d -> %s/%s@%s:%d\n",
                         get_timestamp(), pair->source_dir, line, pair->source_host, pair->source_port,
                         pair->target_dir, line, pair->target_host, pair->target_port);
                log_message(logfile, msg);

                // prosthetoume PUSH task gia pushfile.txt
                if (strcmp(line, "pushfile.txt") == 0) {
                    Task *push_task = malloc(sizeof(Task));
                    if (!push_task) {
                        snprintf(msg, sizeof(msg), "[%s] Sfalma desmeusi push task\n", get_timestamp());
                        log_message(logfile, msg);
                    } else {
                        push_task->pair = malloc(sizeof(SyncInfo));
                        if (!push_task->pair) {
                            free(push_task);
                            snprintf(msg, sizeof(msg), "[%s] Sfalma desmeusi SyncInfo gia push\n", get_timestamp());
                            log_message(logfile, msg);
                        } else {
                            *push_task->pair = *pair;
                            snprintf(push_task->filename, sizeof(push_task->filename), "%s", line);
                            push_task->op = OP_PUSH;
                            task_queue_enqueue(queue, push_task);
                            snprintf(msg, sizeof(msg), "[%s] Added push file: %s/%s@%s:%d -> %s/%s@%s:%d\n",
                                     get_timestamp(), pair->source_dir, line, pair->source_host, pair->source_port,
                                     pair->target_dir, line, pair->target_host, pair->target_port);
                            log_message(logfile, msg);
                        }
                    }
                }

                line = strtok(NULL, "\n");
            }
            if (line && strcmp(line, ".") == 0) break;
        }

        if (bytes_read < 0) {
            snprintf(msg, sizeof(msg), "[%s] Sfalma sto read LIST\n", get_timestamp());
            log_message(logfile, msg);
        }
        snprintf(msg, sizeof(msg), "[%s] LIST complete for %s\n", get_timestamp(), pair->source_dir);
        log_message(logfile, msg);
        close(fd);
    }
    return 0;
}

// programma gia ton nfs_manager
int main(int argc, char *argv[]) {
    ManagerConfig config = {NULL, NULL, -1, -1, -1};

    signal(SIGPIPE, SIG_IGN); // agnooume SIGPIPE

    // diavazoume ta arguments
    for (int i = 1; i < argc; i += 2) {
        if (strcmp(argv[i], "-l") == 0) {
            config.logfile = argv[i + 1];
        } else if (strcmp(argv[i], "-c") == 0) {
            config.config_file = argv[i + 1];
        } else if (strcmp(argv[i], "-n") == 0) {
            config.worker_limit = atoi(argv[i + 1]);
        } else if (strcmp(argv[i], "-p") == 0) {
            config.port = atoi(argv[i + 1]);
        } else if (strcmp(argv[i], "-b") == 0) {
            config.buffer_size = atoi(argv[i + 1]);
        }
    }

    // elegxoume an einai ok ta arguments
    if (!config.logfile || !config.config_file || config.worker_limit <= 0 ||
        config.port <= 0 || config.buffer_size <= 0) {
        fprintf(stderr, "Xrhsimopoiisi: %s -l <logfile> -c <config> -n <workers> -p <port> -b <buffer>\n", argv[0]);
        return 1;
    }

    // anoigoume to logfile
    FILE *logfile = fopen(config.logfile, "w");
    if (!logfile) {
        fprintf(stderr, "[%s] Sfalma sto anoigma logfile: %s\n", get_timestamp(), strerror(errno));
        return 1;
    }

    // ftiaxnoume tin oura
    TaskQueue *queue = malloc(sizeof(TaskQueue));
    if (!queue) {
        char msg[16384];
        snprintf(msg, sizeof(msg), "[%s] Sfalma desmeusi ouras\n", get_timestamp());
        log_message(logfile, msg);
        fclose(logfile);
        return 1;
    }
    task_queue_init(queue, config.buffer_size);
    global_queue = queue;
    char msg[16384];
    snprintf(msg, sizeof(msg), "[%s] Oura arxikopoihthike me megethos %d\n", get_timestamp(), config.buffer_size);
    log_message(logfile, msg);

    // ftiaxnoume tous workers
    worker_threads = malloc(config.worker_limit * sizeof(pthread_t));
    worker_count = config.worker_limit;
    init_worker_pool(queue, config.worker_limit, logfile);
    snprintf(msg, sizeof(msg), "[%s] Worker pool me %d threads\n", get_timestamp(), config.worker_limit);
    log_message(logfile, msg);

    // fortwnoume to config
    SyncInfoStore store = {NULL, 0, 0};
    if (load_config(config.config_file, &store, logfile) < 0) {
        snprintf(msg, sizeof(msg), "[%s] Apotyxia fortwsis config\n", get_timestamp());
        log_message(logfile, msg);
        fclose(logfile);
        task_queue_free(queue);
        free(queue);
        return 1;
    }
    snprintf(msg, sizeof(msg), "[%s] Config fortwthike me %d zeugaria\n", get_timestamp(), store.count);
    log_message(logfile, msg);

    // kanoume arxiko sync mono mia fora
    static int initial_sync_done = 0;
    if (!initial_sync_done) {
        initial_sync(&store, queue, logfile);
        initial_sync_done = 1;
    }

    // ftiaxnoume server socket gia console
    int server_fd = create_server_socket(config.port);
    if (server_fd < 0) {
        snprintf(msg, sizeof(msg), "[%s] Sfalma sto server socket\n", get_timestamp());
        log_message(logfile, msg);
        free(store.pairs);
        fclose(logfile);
        task_queue_free(queue);
        free(queue);
        return 1;
    }
    snprintf(msg, sizeof(msg), "[%s] Server socket sto port %d\n", get_timestamp(), config.port);
    log_message(logfile, msg);

    // perimenoume entoles apo console
    while (!shutting_down) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            snprintf(msg, sizeof(msg), "[%s] Sfalma sto accept: %s\n", get_timestamp(), strerror(errno));
            log_message(logfile, msg);
            continue;
        }

        // diavazoume tin entolh
        char buffer[4096];
        int n = read(client_fd, buffer, sizeof(buffer) - 1);
        if (n <= 0) {
            snprintf(msg, sizeof(msg), "[%s] Sfalma sto read: %s\n", get_timestamp(), strerror(errno));
            log_message(logfile, msg);
            close(client_fd);
            continue;
        }
        buffer[n] = '\0';
        buffer[strcspn(buffer, "\n")] = '\0'; // afairw to \n

        snprintf(msg, sizeof(msg), "[%s] CONSOLE RECEIVED %s\n", get_timestamp(), buffer);
        log_message(logfile, msg);

        // kanoume parse tin entoli
        char cmd[32], source[PATH_MAX], target[PATH_MAX];
        if (sscanf(buffer, "%31s %255s %255s", cmd, source, target) == 3) {
            if (strcmp(cmd, "add") == 0) {
                add_sync_pair(&store, source, target, logfile, client_fd);
            } else {
                snprintf(msg, sizeof(msg), "[%s] Unknown command: %s\n", get_timestamp(), buffer);
                log_message(logfile, msg);
                write_all(client_fd, msg, strlen(msg));
            }
        } else if (sscanf(buffer, "%31s %255s", cmd, source) == 2) {
            if (strcmp(cmd, "cancel") == 0) {
                cancel_sync(&store, source, logfile, client_fd);
            } else {
                snprintf(msg, sizeof(msg), "[%s] Unknown command: %s\n", get_timestamp(), buffer);
                log_message(logfile, msg);
                write_all(client_fd, msg, strlen(msg));
            }
        } else if (sscanf(buffer, "%31s", cmd) == 1) {
            if (strcmp(cmd, "shutdown") == 0) {
                shutdown_manager(&store, logfile, client_fd, server_fd);
            } else {
                snprintf(msg, sizeof(msg), "[%s] Unknown command: %s\n", get_timestamp(), buffer);
                log_message(logfile, msg);
                write_all(client_fd, msg, strlen(msg));
            }
        } else {
            snprintf(msg, sizeof(msg), "[%s] Invalid command format: %s\n", get_timestamp(), buffer);
            log_message(logfile, msg);
            write_all(client_fd, msg, strlen(msg));
        }

        close(client_fd);
    }

    // katharismos (den ftanei pote edo logika)
    free(store.pairs);
    close(server_fd);
    fclose(logfile);
    task_queue_free(queue);
    free(queue);
    return 0;
}