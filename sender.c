#include<stdio.h>
#include<string.h>
#include<unistd.h>
#include<sys/types.h>
#include<arpa/inet.h>
#include<sys/socket.h>
#include<pthread.h>
#include<fcntl.h>
#include <stdlib.h>

#define BLOCK_SIZE 100000000

int size_file;
int numb_block;

typedef struct {
    int block_id;
    int offset;
    int size;
} block;

typedef struct{
    int thread_i;
    char ip[20];
    int port;
}sender_i;

void *thr_handle(void *arg){
    sender_i *info = (sender_i*)arg;

    block i;
    i.block_id = info->thread_i;
    i.offset = (i.block_id - 1)* BLOCK_SIZE;
    if(i.block_id == numb_block){
       i.size = size_file - (numb_block - 1) * BLOCK_SIZE;
    }
    else{
        i.size = BLOCK_SIZE;
    }

    int sock_fd;
    if ((sock_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket");
        return NULL;
    } 

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(info->port);

    if (inet_pton(AF_INET, info->ip, &serv_addr.sin_addr) <= 0) {
        perror("failed");
        return NULL;
    }

    if (connect(sock_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("connect");
        return NULL;
    }

    char *buf_send = NULL;
    buf_send = (char *) calloc(i.size, sizeof(char));
    if (!buf_send)
      return NULL;
    int fd = open("in.txt", O_RDONLY);
    lseek(fd, i.offset, SEEK_SET);
    int numb_read = read(fd, buf_send, i.size);
    close(fd);

    send(sock_fd, &i, sizeof(block), 0);
    send(sock_fd, buf_send, numb_read, 0);

    close(sock_fd);
    if (buf_send)
      free(buf_send);
    return NULL;
}
int main(){
    FILE *fp = fopen("in.txt", "r");
    fseek(fp, 0, SEEK_END);
    size_file = ftell(fp);
    printf("Tong so byte trong in.txt: %d\n", size_file);
    fclose(fp);

    numb_block = size_file/BLOCK_SIZE + (size_file % BLOCK_SIZE != 0);
    printf("So block la: %d\n", numb_block);

    pthread_t threads[numb_block];
    sender_i args[numb_block];
    for (int i = 0; i < numb_block; i++) {
        args[i].thread_i = i + 1;
        strcpy(args[i].ip, "127.0.0.1");
        args[i].port      = 6969;
        pthread_create(&threads[i], NULL, &thr_handle, &args[i]);
    }

    for (int i = 0; i < numb_block; i++) {
        pthread_join(threads[i], NULL);
    }
	return 0;
}
