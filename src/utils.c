#include "common.h"
#include <sys/stat.h>
#include <unistd.h>
#include <sys/socket.h>
#include <pthread.h>

// mutex gia na grafoume sto log xwris na mperdeuontai ta threads
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

// ftiaxnei string me to timestamp
char *get_timestamp(void) {
    static char buf[32]; // buffer gia to timestamp
    time_t now = time(NULL); // pairnoume tin wra
    strftime(buf, sizeof(buf), TIMESTAMP_FORMAT, localtime(&now)); // formataroume
    return buf; // epistrefoume to string
}

// grafei minima sto logfile me timestamp kai thread safety
void log_message(FILE *logfile, const char *message) {
    pthread_mutex_lock(&log_mutex); // kleinoume gia na min mperdeuontai
    if (strncmp(message, "[", 1) == 0) {
        // message idi exei timestamp, grafoume xwris kainourgio
        fprintf(logfile, "%s", message);
    } else {
        // prosthetoume timestamp
        fprintf(logfile, "[%s] %s", get_timestamp(), message);
    }
    if (message[strlen(message) - 1] != '\n') {
        fprintf(logfile, "\n");
    }
    fflush(logfile); // sigoureuomaste oti grafike
    pthread_mutex_unlock(&log_mutex); // ksekleidonoume
}

// ftiaxnoume socket gia server pou akouei se porta
int create_server_socket(int port) {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0); // ftiaxnoume TCP socket
    if (sock_fd < 0) {
        fprintf(stderr, "[%s] Sfalma sth dhmiourgia socket: %s\n", get_timestamp(), strerror(errno));
        return -1; // sfalma
    }

    // epitrepoume ksana-xrhshmopoihsh portas
    int opt = 1;
    if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        fprintf(stderr, "[%s] Sfalma sto setsockopt: %s\n", get_timestamp(), strerror(errno));
        close(sock_fd);
        return -1; // sfalma sto setsockopt
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr)); // katharizoume t domh
    addr.sin_family = AF_INET; // xrhshmopoioume IPv4
    addr.sin_addr.s_addr = INADDR_ANY; // akoume se oles tis IP
    addr.sin_port = htons(port); // orizoume tin porta

    if (bind(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { // desmeuoume porta
        fprintf(stderr, "[%s] Sfalma sto bind: %s\n", get_timestamp(), strerror(errno));
        close(sock_fd); // kleinoume to socket
        return -1; // sfalma sto bind
    }

    if (listen(sock_fd, 10) < 0) { // akoume, max 10 sindeseis
        fprintf(stderr, "[%s] Sfalma sto listen: %s\n", get_timestamp(), strerror(errno));
        close(sock_fd); // kleinoume to socket
        return -1; // sfalma sto listen
    }

    return sock_fd; // epistrefoume to socket descriptor
}

// sindesh se server pou trexei se host:port
int connect_to_host(const char *host, int port) {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0); // TCP socket
    if (sock_fd < 0) {
        fprintf(stderr, "[%s] Sfalma sti dhmiourgia socket: %s\n", get_timestamp(), strerror(errno));
        return -1; // sfalma sti dhmiourgia
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr)); // katharizoume domh
    addr.sin_family = AF_INET; // xrhshmopoioume IPv4
    addr.sin_port = htons(port); // orizoume tin porta
    if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) { // metatropi IP se binary
        fprintf(stderr, "[%s] Lathos dieuthinsh: %s\n", get_timestamp(), host);
        close(sock_fd); // kleinoume to socket
        return -1; // sfalma stin IP
    }

    if (connect(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { // sindesi
        fprintf(stderr, "[%s] Sfalma sindesis se %s:%d: %s\n", get_timestamp(), host, port, strerror(errno));
        close(sock_fd); // kleinoume to socket
        return -1; // sfalma sti sindesi
    }

    return sock_fd; // epistrefoume to socket
}

// sinartisi gia na stelnoume ola ta bytes
ssize_t write_all(int fd, const char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(fd, buf + total, len - total);
        if (n < 0) {
            return n; // sfalma
        }
        total += n;
    }
    return total;
}

// katharizei resources (tha prostethoun an xreiazetai)
void cleanup_resources(void) {
}