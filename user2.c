#include "ksocket.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>

void save_file(int sock_fd, long sender_ip, int sender_port, const char *output_file) {
    char data_buffer[512];
    int file_fd = open(output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (file_fd < 0) {
        perror("Failed to open file");
        return;
    }

    while (1) {
        int recv_result = k_recvfrom(sock_fd, data_buffer, sizeof(data_buffer), 0, sender_ip, sender_port);
        while (recv_result < 0) {
            perror("recvfrom error");
            usleep(100000);
            recv_result = k_recvfrom(sock_fd, data_buffer, sizeof(data_buffer), 0, sender_ip, sender_port);
        }

        if (strcmp(data_buffer, "##########") == 0) {
            break; // Termination message received
        }

        write(file_fd, data_buffer, strlen(data_buffer));
        printf("Received message: %d bytes\n", recv_result);
        memset(data_buffer, '\0', sizeof(data_buffer));
    }

    close(file_fd);
}

int main(int argc, char *argv[]) {
    if (argc < 6) {
        fprintf(stderr, "Usage: %s <source_port> <dest_port> <source_IP> <dest_IP> <filename>\n", argv[0]);
        return -1;
    }

    int sock_fd = k_socket(AF_INET, SOCK_KTP, 0);
    if (sock_fd < 0) {
        perror("Socket creation error");
        return -1;
    }
    printf("Socket created with ID: %d\n", sock_fd);

    long sender_ip = inet_addr(argv[3]);
    int sender_port = htons(atoi(argv[1]));
    long receiver_ip = inet_addr(argv[4]);
    int receiver_port = htons(atoi(argv[2]));

    int bind_result = k_bind(sock_fd, sender_ip, sender_port, receiver_ip, receiver_port);
    if (bind_result < 0) {
        perror("Bind error");
        return -1;
    }
    printf("Bind successful with sender IP: %ld, sender port: %d\n", sender_ip, sender_port);

    save_file(sock_fd, receiver_ip, receiver_port, argv[5]);

    return 0;
}