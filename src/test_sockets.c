// programma gia na dokimasoume ta sockets
#include "common.h"
#include <unistd.h> // gia to close kai fork
#include <sys/wait.h> // gia to wait

int main() {
    pid_t pid = fork(); // ftiaxnoume neo process

    if (pid < 0) {
        printf("Sfalm sto fork: %s\n", strerror(errno));
        return 1;
    }

    if (pid == 0) { // paidi process - server
        // ftiaxnoume server socket
        int server_fd = create_server_socket(8000);
        if (server_fd < 0) {
            printf("Sfalm sto server socket\n");
            return 1;
        }
        printf("Server akouei sto port 8000\n");

        // perimenoume sindesi
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            printf("Sfalm sto accept: %s\n", strerror(errno));
            close(server_fd);
            return 1;
        }
        printf("Server: Exw sindesi apo client\n");

        // lambanoume minima
        char buffer[256];
        int n = read(client_fd, buffer, sizeof(buffer) - 1);
        if (n < 0) {
            printf("Sfalm sto read: %s\n", strerror(errno));
        } else {
            buffer[n] = '\0';
            printf("Server: Minima apo client: %s\n", buffer);
        }

        // kleinoume ta panta
        close(client_fd);
        close(server_fd);
        return 0;
    } else { // goneas process - client
        // perimenoume ligo na arxisei o server
        sleep(1);

        // dokimazoume sindesi
        int client_fd = connect_to_host("127.0.0.1", 8000);
        if (client_fd < 0) {
            printf("Sfalm sti sindesi\n");
            wait(NULL); // perimenoume to paidi
            return 1;
        }
        printf("Client: Sindethika sto server\n");

        // stelnoume minima
        const char *msg = "Geia apo client!";
        if (write(client_fd, msg, strlen(msg)) < 0) {
            printf("Sfalm sto write: %s\n", strerror(errno));
        } else {
            printf("Client: Estila minima: %s\n", msg);
        }

        // kleinoume to client socket
        close(client_fd);

        // perimenoume to paidi na teleiwsei
        wait(NULL);
        return 0;
    }
}