// programma gia test tis ouras
#ifdef TEST_QUEUE
int main() {
    TaskQueue queue;
    task_queue_init(&queue, 5); // oura me max 5 douleies

    // anoigoume logfile gia test
    FILE *logfile = fopen("test_queue.log", "a");
    if (!logfile) {
        fprintf(stderr, "[%s] Sfalma sto anoigma test_queue.log\n", get_timestamp());
        return 1;
    }

    // ftiaxnoume 2 workers
    init_worker_pool(&queue, 2, logfile);

    // ftiaxnoume 2 producer threads
    pthread_t producer1, producer2;

    void *producer(void *arg) {
        TaskQueue *q = (TaskQueue *)arg;
        for (int i = 0; i < 3; i++) {
            // ftiaxnoume douleia
            Task *task = malloc(sizeof(Task));
            task->pair = malloc(sizeof(SyncInfo));
            snprintf(task->pair->source_host, sizeof(task->pair->source_host), "192.168.1.%d", i);
            task->pair->source_port = 8000;
            snprintf(task->pair->source_dir, sizeof(task->pair->source_dir), "/source");
            snprintf(task->pair->target_host, sizeof(task->pair->target_host), "192.168.1.%d", i + 100);
            task->pair->target_port = 8080;
            snprintf(task->pair->target_dir, sizeof(task->pair->target_dir), "/target");
            task->pair->last_sync = time(NULL);
            task->pair->active = 1;
            task->pair->error_count = 0;
            snprintf(task->filename, sizeof(task->filename), "file%d.txt", i);
            task->op = i % 2 == 0 ? OP_PULL : OP_PUSH;

            fprintf(stderr, "[%s] Vazo douleia: %s %s\n", get_timestamp(), task->op == OP_PULL ? "PULL" : "PUSH", task->filename);
            task_queue_enqueue(q, task);
            sleep(1); // kanoume ligo delay
        }
        return NULL;
    }

    // ftiaxnoume producers
    pthread_create(&producer1, NULL, producer, &queue);
    pthread_create(&producer2, NULL, producer, &queue);

    // perimenoume na teleiwsoun
    pthread_join(producer1, NULL);
    pthread_join(producer2, NULL);

    // afhnoume workers na doulepsoun ligo
    sleep(5);

    fclose(logfile);
    // workers trexoun gia panta, ara den katharizoume tin oura
    return 0;
}
#endif