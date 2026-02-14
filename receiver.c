#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <pthread.h>

#define PORT 6969

int file_length = 0;

typedef struct {
    int block_id;
    int offset;
    int size;
} block;

void *receiver_thread(void *arg){
    
    int sock = *(int*)arg;
    free(arg);

    block header;
    if (recv(sock, &header, sizeof(header), MSG_WAITALL) != sizeof(header)) {
        perror("receiver");
        close(sock);
        return NULL;
    }
    printf("block_id=%d offset=%d size=%d\n",header.block_id, header.offset, header.size);
    file_length += header.size;
    printf("Da ghi duoc %d bytes\n", file_length);
    char *buf = malloc(header.size);
    if (!buf) {
        perror("malloc");
        close(sock);
        return NULL;
    }
    if (recv(sock, buf, header.size, MSG_WAITALL) != header.size) {
        perror("receiver");
        free(buf);
        close(sock);
        return NULL;
    }
    int file_length;
    int fd = open("out.txt", O_WRONLY | O_CREAT, 0666);
    if (fd < 0) {
        perror("out.txt");
        free(buf);
        close(sock);
        return NULL;
    }
    lseek(fd, header.offset, SEEK_SET);
    write(fd, buf, header.size);
    close(fd);
    free(buf);
    close(sock);
    return NULL;
}
int main(){
    int server_fd, new_socket;
    struct sockaddr_in address;
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind");
        exit(EXIT_FAILURE);
    }
    listen(server_fd, 1000);
    printf("Listening on port %d...\n", PORT);
    while (1) {
        new_socket = accept(server_fd, NULL, NULL);
        if (new_socket < 0) {
            perror("accept");
            continue;
        }
        int *sock_ptr = malloc(sizeof(int));
        *sock_ptr = new_socket;
        pthread_t tid;
        pthread_create(&tid, NULL, receiver_thread, sock_ptr);
        pthread_detach(tid);
    }
    close(server_fd);
    return 0;
}
