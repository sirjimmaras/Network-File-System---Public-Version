// programma gia ton nfs_client pou kanei LIST, PULL, PUSH
#include "common.h"
#include <dirent.h> // gia directories
#include <sys/stat.h> // gia file stats
#include <unistd.h> // gia read, write, close
#include <fcntl.h> // gia open flags

FILE *logfile = NULL; // global gia log arxeio

int main(int argc, char *argv[]) {
    int port = -1; // porta pou tha akousoume
    char *base_dir = NULL; // fakelos gia ta arxeia
    char *logfile_name = NULL; // onoma tou log arxeiou

    // psaxnoume ta arguments
    for (int i = 1; i < argc; i += 2) {
        if (strcmp(argv[i], "-p") == 0) {
            port = atoi(argv[i + 1]); // pairnoume tin porta
        } else if (strcmp(argv[i], "-d") == 0) {
            base_dir = argv[i + 1]; // pairnoume ton fakelo
        } else if (strcmp(argv[i], "-l") == 0) {
            logfile_name = argv[i + 1]; // pairnoume to log arxeio
        }
    }

    // an den exoume porta, fakelo i log, error
    if (port <= 0 || !base_dir || !logfile_name) {
        fprintf(stderr, "Xrhshmopoihsh: %s -p <port> -d <directory> -l <logfile>\n", argv[0]);
        return 1;
    }

    // anoigoume to log arxeio
    logfile = fopen(logfile_name, "a");
    if (!logfile) {
        fprintf(stderr, "[%s] Sfalma anoigmatos logfile %s: %s\n", get_timestamp(), logfile_name, strerror(errno));
        return 1;
    }

    // ftiaxnoume server socket
    int server_fd = create_server_socket(port);
    if (server_fd < 0) {
        fprintf(logfile, "[%s] Sfalma sto server socket\n", get_timestamp());
        fclose(logfile);
        return 1;
    }
    fprintf(logfile, "[%s] Akoume sto port %d\n", get_timestamp(), port);
    fflush(logfile);

    while (1) { // loop gia sindeseis
        // perimenoume client
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            fprintf(logfile, "[%s] Sfalma sto accept: %s\n", get_timestamp(), strerror(errno));
            fflush(logfile);
            continue;
        }

        int keep_connection = 1; // kratame tin sindesi anoikti mexri PUSH ... 0
        static int target_fd = -1; // kratame to file descriptor gia PUSH

        while (keep_connection) { // loop gia entoles mesa stin idia sindesi
            // diavazoume tin entoli
            char buffer[4096];
            int n = read(client_fd, buffer, sizeof(buffer) - 1);
            if (n <= 0) {
                fprintf(logfile, "[%s] Sfalma sto read apo client: %s\n", get_timestamp(), n < 0 ? strerror(errno) : "EOF");
                if (target_fd >= 0) {
                    close(target_fd);
                    target_fd = -1;
                }
                close(client_fd);
                client_fd = -1;
                keep_connection = 0;
                fflush(logfile);
                break;
            }
            buffer[n] = '\0'; // termatizoume to string

            // kanoume parse tin entolh
            char cmd[32], path[PATH_MAX];
            int chunk_size = 0;
            if (sscanf(buffer, "%31s %4095s %d", cmd, path, &chunk_size) < 2) {
                fprintf(logfile, "[%s] Lathos entolh: %s\n", get_timestamp(), buffer);
                write_all(client_fd, "-1 Lathos entolh\n", 17);
                if (target_fd >= 0) {
                    close(target_fd);
                    target_fd = -1;
                }
                close(client_fd);
                client_fd = -1;
                keep_connection = 0;
                fflush(logfile);
                break;
            }

            char full_path[PATH_MAX];
            if (strcmp(cmd, "LIST") == 0) {
                // gia LIST xrisimopoioume mono ton fakelo
                snprintf(full_path, sizeof(full_path), "%s", base_dir);
            } else {
                // gia PULL/PUSH pairnoume to onoma arxeiou
                char *filename = strrchr(path, '/');
                if (filename) {
                    filename++; // skip to '/'
                    snprintf(full_path, sizeof(full_path), "%s/%s", base_dir, filename);
                } else {
                    // gia PULL/PUSH an den yparxei '/', xrisimopoioume olo to path
                    full_path[0] = '\0'; // arxikopoioume to full_path
                    strncat(full_path, base_dir, sizeof(full_path) - 1); // prosthetoume base_dir
                    strncat(full_path, "/", sizeof(full_path) - strlen(full_path) - 1); // prosthetoume '/'
                    strncat(full_path, path, sizeof(full_path) - strlen(full_path) - 1); // prosthetoume path
                }
            }
            fprintf(logfile, "[%s] Received: %s %s\n", get_timestamp(), cmd, full_path);

            if (strcmp(cmd, "LIST") == 0) { // LIST entolh
                DIR *dir = opendir(full_path); // anoigoume ton fakelo
                if (!dir) {
                    // an den anoigei, stelnoume sfalma
                    char msg[256];
                    snprintf(msg, sizeof(msg), "-1 %s\n", strerror(errno));
                    write_all(client_fd, msg, strlen(msg));
                    fprintf(logfile, "[%s] LIST sfalma: %s\n", get_timestamp(), strerror(errno));
                } else {
                    // diavazoume ta arxeia
                    struct dirent *entry;
                    int error = 0;
                    while ((entry = readdir(dir))) {
                        // skip . kai ..
                        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                            continue;
                        }
                        // stelnoume to onoma arxeiou
                        if (write_all(client_fd, entry->d_name, strlen(entry->d_name)) < 0 ||
                            write_all(client_fd, "\n", 1) < 0) {
                            fprintf(logfile, "[%s] LIST sfalma sto write: %s\n", get_timestamp(), strerror(errno));
                            error = 1;
                            break;
                        }
                    }
                    // stelnoume telos me "."
                    if (!error && write_all(client_fd, ".\n", 2) < 0) {
                        fprintf(logfile, "[%s] LIST sfalma sto write telous: %s\n", get_timestamp(), strerror(errno));
                        error = 1;
                    }
                    if (!error) {
                        fprintf(logfile, "[%s] LIST epityxia: %s\n", get_timestamp(), full_path);
                    }
                    closedir(dir);
                }
                close(client_fd);
                client_fd = -1;
                keep_connection = 0;
            } else if (strcmp(cmd, "PULL") == 0) { // PULL entoli
                int fd = open(full_path, O_RDONLY); // anoigoume to arxeio
                if (fd < 0) {
                    // an den anoigei, stelnoume sfalma
                    char msg[256];
                    snprintf(msg, sizeof(msg), "-1 %s\n", strerror(errno));
                    write_all(client_fd, msg, strlen(msg));
                    fprintf(logfile, "[%s] PULL sfalma: %s\n", get_timestamp(), strerror(errno));
                } else {
                    // pairnoume to megethos
                    struct stat st;
                    if (fstat(fd, &st) < 0) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), "-1 %s\n", strerror(errno));
                        write_all(client_fd, msg, strlen(msg));
                        fprintf(logfile, "[%s] PULL sfalma sto fstat: %s\n", get_timestamp(), strerror(errno));
                        close(fd);
                    } else {
                        char header[32];
                        snprintf(header, sizeof(header), "%lld \n", (long long)st.st_size);
                        if (write_all(client_fd, header, strlen(header)) < 0) {
                            fprintf(logfile, "[%s] PULL sfalma sto write header: %s\n", get_timestamp(), strerror(errno));
                            close(fd);
                        } else {
                            // stelnoume ta dedomena
                            char buf[8192];
                            ssize_t nread;
                            while ((nread = read(fd, buf, sizeof(buf))) > 0) {
                                if (write_all(client_fd, buf, nread) < 0) {
                                    fprintf(logfile, "[%s] PULL sfalma sto write dedomena: %s\n", get_timestamp(), strerror(errno));
                                    break;
                                }
                            }
                            if (nread < 0) {
                                fprintf(logfile, "[%s] PULL sfalma sto read: %s\n", get_timestamp(), strerror(errno));
                            } else {
                                fprintf(logfile, "[%s] PULL epityxia: %s (%lld bytes)\n", get_timestamp(), full_path, (long long)st.st_size);
                            }
                        }
                        close(fd);
                    }
                }
                close(client_fd);
                client_fd = -1;
                keep_connection = 0;
            } else if (strcmp(cmd, "PUSH") == 0) { // PUSH entolh
                if (chunk_size == -1) { // anoigma arxeiou
                    if (target_fd >= 0) {
                        close(target_fd); // kleinoume proigoumeno an yparxei
                    }
                    target_fd = open(full_path, O_WRONLY | O_CREAT | O_TRUNC, 0644); // anoigoume me truncate
                    if (target_fd < 0) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), "-1 %s\n", strerror(errno));
                        write_all(client_fd, msg, strlen(msg));
                        fprintf(logfile, "[%s] PUSH sfalma: %s\n", get_timestamp(), strerror(errno));
                        close(client_fd);
                        client_fd = -1;
                        keep_connection = 0; // kleinoume ti sindesi
                    } else {
                        write_all(client_fd, "0 OK\n", 5); // stelnoume epityxia
                        fprintf(logfile, "[%s] PUSH anoigma: %s\n", get_timestamp(), full_path);
                    }
                } else if (chunk_size > 0) { // grafoume dedomena
                    if (target_fd >= 0) {
                        char data[8192];
                        ssize_t total_read = 0;
                        while (total_read < chunk_size) {
                            ssize_t nread = read(client_fd, data + total_read, chunk_size - total_read);
                            if (nread <= 0) {
                                fprintf(logfile, "[%s] PUSH sfalma sto read dedomena: %s\n", get_timestamp(), nread < 0 ? strerror(errno) : "EOF");
                                write_all(client_fd, "-1 Read error\n", 14);
                                close(target_fd);
                                target_fd = -1;
                                close(client_fd);
                                client_fd = -1;
                                keep_connection = 0;
                                break;
                            }
                            total_read += nread;
                        }
                        if (total_read == chunk_size) {
                            if (write(target_fd, data, chunk_size) < 0) {
                                fprintf(logfile, "[%s] PUSH sfalma sto write: %s\n", get_timestamp(), strerror(errno));
                                write_all(client_fd, "-1 Write error\n", 15);
                                close(target_fd);
                                target_fd = -1;
                                close(client_fd);
                                client_fd = -1;
                                keep_connection = 0;
                            } else {
                                fprintf(logfile, "[%s] PUSH grafei: %s (%d bytes)\n", get_timestamp(), full_path, chunk_size);
                                write_all(client_fd, "0 OK\n", 5); // stelnoume epityxia
                            }
                        }
                    } else {
                        write_all(client_fd, "-1 No file open\n", 16);
                        fprintf(logfile, "[%s] PUSH sfalma: Den exei anoiksei arxeio\n", get_timestamp());
                        close(client_fd);
                        client_fd = -1;
                        keep_connection = 0;
                    }
                } else if (chunk_size == 0) { // kleishmo arxeiou
                    if (target_fd >= 0) {
                        close(target_fd); // kleinoume to arxeio
                        target_fd = -1; // midenizoume to fd
                        write_all(client_fd, "0 OK\n", 5); // stelnoume epityxia
                        fprintf(logfile, "[%s] PUSH kleisimo: %s\n", get_timestamp(), full_path);
                    } else {
                        write_all(client_fd, "0 OK\n", 5); // stelnoume epityxia akomh ki an den yparxei fd
                        fprintf(logfile, "[%s] PUSH kleisimo: %s (den ypirxe anoixto arxeio)\n", get_timestamp(), full_path);
                    }
                    close(client_fd);
                    client_fd = -1;
                    keep_connection = 0; // kleinoume ti sindesi meta to kleisimo
                }
            } else {
                fprintf(logfile, "[%s] Agnwsti entolh: %s\n", get_timestamp(), buffer);
                write_all(client_fd, "-1 Agnwsti entolh\n", 18);
                close(client_fd); // kleinoume ti sindesi mono an prepei
                client_fd = -1; // midenizoume to client_fd
                keep_connection = 0;
            }
            fflush(logfile);
        }
    }

    // kleinoume to server socket (den ftanei pote edw)
    close(server_fd);
    fclose(logfile);
    return 0;
}