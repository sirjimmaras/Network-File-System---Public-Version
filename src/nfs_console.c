// programma gia tin konsola pou stelnei entoles ston nfs_manager
#include "common.h"
#include <unistd.h> // gia read, write, close
#include <string.h> // gia strcmp, strlen
#include <signal.h> // gia signal handling

// global metablhtes gia na figoume me Ctrl+C
static int client_fd = -1;
static FILE *logfile = NULL;

// sinartish gia na katharizw ta sockets otan kanw exit
static void cleanup(void) {
    if (client_fd >= 0) {
        close(client_fd); // kleinw to socket
    }
    if (logfile) {
        fclose(logfile); // kleinw to logfile
    }
}

// sinartish gia na xeirizomai to Ctrl+C
static void handle_sigint(int sig __attribute__((unused))) {
    fprintf(stderr, "[%s] Pira SIGINT, kano exit\n", get_timestamp());
    cleanup();
    exit(0);
}

// sinartish gia na katharizw to input buffer
static void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

int main(int argc, char *argv[]) {
    char *logfile_name = NULL;
    char *host = NULL;
    int port = -1;

    // pairnw ta arguments
    for (int i = 1; i < argc; i += 2) {
        if (strcmp(argv[i], "-l") == 0) {
            logfile_name = argv[i + 1]; // logfile
        } else if (strcmp(argv[i], "-h") == 0) {
            host = argv[i + 1]; // host IP
        } else if (strcmp(argv[i], "-p") == 0) {
            port = atoi(argv[i + 1]); // porta
        }
    }

    // elegxw an exw ola ta arguments
    if (!logfile_name || !host || port <= 0) {
        fprintf(stderr, "Xrhsimopoiish: %s -l <logfile> -h <host> -p <port>\n", argv[0]);
        return 1;
    }

    // anoigw to logfile
    logfile = fopen(logfile_name, "w"); // katharizw palio logfile
    if (!logfile) {
        fprintf(stderr, "[%s] Sfalma sto anoigma logfile: %s\n", get_timestamp(), strerror(errno));
        return 1;
    }

    // sindesh ston nfs_manager
    client_fd = connect_to_host(host, port);
    if (client_fd < 0) {
        fprintf(stderr, "[%s] Sfalma sindesis sto %s:%d\n", get_timestamp(), host, port);
        fclose(logfile);
        return 1;
    }
    fprintf(stderr, "[%s] Sindethika sto manager %s:%d\n", get_timestamp(), host, port);

    // orizw signal handler gia Ctrl+C
    signal(SIGINT, handle_sigint);

    // loop gia entoles apo ton user
    char cmd[4096];
    while (1) {
        printf("> "); // prompt
        if (!fgets(cmd, sizeof(cmd), stdin)) { // diavazw entolh
            if (feof(stdin)) {
                fprintf(stderr, "[%s] EOF, kano exit\n", get_timestamp());
                cleanup();
                return 0;
            }
            continue;
        }
        cmd[strcspn(cmd, "\n")] = '\0'; // afairw to \n

        if (strlen(cmd) == 0) {
            continue; // agnow kenes entoles
        }

        // logarw tin entoli
        char log_msg[16384];
        snprintf(log_msg, sizeof(log_msg), "Command %s", cmd);
        log_message(logfile, log_msg);

        // stelnw tin entoli ston manager
        if (write_all(client_fd, cmd, strlen(cmd)) < 0) {
            fprintf(stderr, "[%s] Sfalma sto stelimo entolis: %s\n", get_timestamp(), strerror(errno));
            cleanup();
            return 1;
        }
        if (write_all(client_fd, "\n", 1) < 0) {
            fprintf(stderr, "[%s] Sfalma sto stelimo newline: %s\n", get_timestamp(), strerror(errno));
            cleanup();
            return 1;
        }

        // diavazw apantish apo manager
        char buffer[4096];
        int n = read(client_fd, buffer, sizeof(buffer) - 1);
        if (n <= 0) {
            fprintf(stderr, "[%s] Sfalma sto read apantisis: %s\n", get_timestamp(), strerror(errno));
            cleanup();
            return 1;
        }
        buffer[n] = '\0';

        // tiponw kai logarw tin apantisi
        printf("%s", buffer);
        snprintf(log_msg, sizeof(log_msg), "Response %s", buffer);
        log_message(logfile, log_msg);

        // an einai shutdown, kanw exit
        if (strstr(cmd, "shutdown") != NULL && strstr(buffer, "Manager shutdown complete") != NULL) {
            fprintf(stderr, "[%s] Exw shutdown, kano exit\n", get_timestamp());
            cleanup();
            return 0;
        }

        // katharizw to input buffer an xreiazetai
        if (strchr(cmd, '\n') == NULL) {
            clear_input_buffer();
        }
    }

    cleanup();
    return 0;
}