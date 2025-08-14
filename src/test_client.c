// programma gia na dokimasoume ton nfs_client
#include "common.h"
#include <unistd.h> // gia close
#include <string.h> // gia memset, strstr
#include <stdlib.h> // gia atoi

int main() {
    char buffer[4096]; // buffer gia diavasma
    int n;

    // Test 1: LIST entoli
    int client_fd = connect_to_host("127.0.0.1", 8000);
    if (client_fd < 0) {
        fprintf(stderr, "Sfalma sti sindesi gia LIST\n");
        return 1;
    }
    fprintf(stderr, "Sindethika ston nfs_client gia LIST\n");
    char *cmd = "LIST /tmp\n";
    write(client_fd, cmd, strlen(cmd));
    fprintf(stderr, "Estila: %s", cmd);
    fprintf(stderr, "Apantisi LIST:\n");
    while (1) {
        memset(buffer, 0, sizeof(buffer));
        n = read(client_fd, buffer, sizeof(buffer) - 1);
        if (n <= 0) {
            fprintf(stderr, "Sfalma sto read gia LIST: %s\n", strerror(errno));
            break;
        }
        buffer[n] = '\0';
        fprintf(stderr, "%s", buffer); // tiponoume kathe kommataki
        if (strstr(buffer, ".\n")) { // vrethike to telos
            break;
        }
    }
    close(client_fd);
    sleep(1); // perimenoume ligo

    // Test 2: PULL entoli
    client_fd = connect_to_host("127.0.0.1", 8000);
    if (client_fd < 0) {
        fprintf(stderr, "Sfalm sti sindesi gia PULL\n");
        return 1;
    }
    fprintf(stderr, "Sindethika ston nfs_client gia PULL\n");
    cmd = "PULL /tmp/testfile\n";
    write(client_fd, cmd, strlen(cmd));
    fprintf(stderr, "Estila: %s", cmd);
    memset(buffer, 0, sizeof(buffer));
    n = read(client_fd, buffer, sizeof(buffer) - 1);
    if (n <= 0) {
        fprintf(stderr, "Sfalm sto read gia PULL\n");
        close(client_fd);
        return 1;
    }
    buffer[n] = '\0';
    // pairnoume to megethos apo tin apantisi
    long long file_size;
    char *data_start = strchr(buffer, ' ');
    if (data_start && sscanf(buffer, "%lld", &file_size) == 1) {
        data_start++; // parakamptoume to keno
        size_t header_len = data_start - buffer;
        size_t data_len = n - header_len;
        fprintf(stderr, "Apantisi PULL:\n%.*s", (int)data_len, data_start);
        // diavazoume ta ypoloipa dedomena an xreiazontai
        while (data_len < file_size) {
            n = read(client_fd, buffer, sizeof(buffer) - 1);
            if (n <= 0) {
                fprintf(stderr, "Sfalm sto read dedomenwn gia PULL\n");
                break;
            }
            buffer[n] = '\0';
            fprintf(stderr, "%s", buffer);
            data_len += n;
        }
        fprintf(stderr, "\n");
    } else {
        fprintf(stderr, "Apantisi PULL:\n%s\n", buffer); // sfalma i -1 apantisi
    }
    close(client_fd);
    sleep(1); // perimenoume ligo

    // Test 3: PUSH entoli (-1)
    client_fd = connect_to_host("127.0.0.1", 8000);
    if (client_fd < 0) {
        fprintf(stderr, "Sfalm sti sindesi gia PUSH -1\n");
        return 1;
    }
    fprintf(stderr, "Sindethika ston nfs_client gia PUSH -1\n");
    cmd = "PUSH /tmp/newfile -1\n";
    write(client_fd, cmd, strlen(cmd));
    fprintf(stderr, "Estila: %s", cmd);
    memset(buffer, 0, sizeof(buffer));
    n = read(client_fd, buffer, sizeof(buffer) - 1);
    if (n > 0) {
        buffer[n] = '\0';
        fprintf(stderr, "Apantisi PUSH (-1):\n%s\n", buffer);
    }
    close(client_fd);
    sleep(1); // perimenoume ligo

    // Test 4: PUSH entoli (5 bytes)
    client_fd = connect_to_host("127.0.0.1", 8000);
    if (client_fd < 0) {
        fprintf(stderr, "Sfalm sti sindesi gia PUSH 5\n");
        return 1;
    }
    fprintf(stderr, "Sindethika ston nfs_client gia PUSH 5\n");
    cmd = "PUSH /tmp/newfile 5 hello\n";
    write(client_fd, cmd, strlen(cmd));
    fprintf(stderr, "Estila: %s", cmd);
    memset(buffer, 0, sizeof(buffer));
    n = read(client_fd, buffer, sizeof(buffer) - 1);
    if (n > 0) {
        buffer[n] = '\0';
        fprintf(stderr, "Apantisi PUSH (5):\n%s\n", buffer);
    }
    close(client_fd);
    sleep(1); // perimenoume ligo

    // Test 5: PUSH entoli (0)
    client_fd = connect_to_host("127.0.0.1", 8000);
    if (client_fd < 0) {
        fprintf(stderr, "Sfalm sti sindesi gia PUSH 0\n");
        return 1;
    }
    fprintf(stderr, "Sindethika ston nfs_client gia PUSH 0\n");
    cmd = "PUSH /tmp/newfile 0\n";
    write(client_fd, cmd, strlen(cmd));
    fprintf(stderr, "Estila: %s", cmd);
    memset(buffer, 0, sizeof(buffer));
    n = read(client_fd, buffer, sizeof(buffer) - 1);
    if (n > 0) {
        buffer[n] = '\0';
        fprintf(stderr, "Apantisi PUSH (0):\n%s\n", buffer);
    }
    close(client_fd);

    return 0;
}