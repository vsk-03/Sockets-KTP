#include "ksocket.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <arpa/inet.h>

int total_messages = 0;

void transmit_file(int sock_fd, long receiver_ip, int receiver_port, const char *file_name) {
    char data_buffer[512];
    int file_fd = open(file_name, O_RDONLY);
    if (file_fd < 0) {
        perror("Failed to open file");
        return;
    }

    while (1) {
        int bytes_read = read(file_fd, data_buffer, sizeof(data_buffer) - 1);
        if (bytes_read <= 0) break;

        data_buffer[bytes_read] = '\0';
        int send_result = k_sendto(sock_fd, data_buffer, strlen(data_buffer) + 1, 0, receiver_ip, receiver_port);
        while (send_result < 0) {
            perror("sendto error");
            usleep(100000);
            send_result = k_sendto(sock_fd, data_buffer, strlen(data_buffer) + 1, 0, receiver_ip, receiver_port);
        }
        total_messages++;
        printf("Sent message: %d bytes\n", bytes_read);
    }

    close(file_fd);

    // Send termination message
    const char *end_message = "##########";
    int send_result = k_sendto(sock_fd, end_message, strlen(end_message), 0, receiver_ip, receiver_port);
    while (send_result < 0) {
        perror("sendto error");
        usleep(100000);
        send_result = k_sendto(sock_fd, end_message, strlen(end_message), 0, receiver_ip, receiver_port);
    }
    total_messages++;
}

int main(int argc, char *argv[]) {
    if (argc < 5) {
        fprintf(stderr, "Usage: %s <source_port> <dest_port> <source_IP> <dest_IP>\n", argv[0]);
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

    sleep(5); // Wait for receiver to be ready

    transmit_file(sock_fd, receiver_ip, receiver_port, "input.txt");

    // Calculate average transmission count
    key_t semaphore_key = ftok("initksocket.c", 1);
    int semaphore_id = semget(semaphore_key, 1, 0666 | IPC_CREAT);
    key_t shared_memory_key = ftok("initksocket.c", 2);
    int shared_memory_id = shmget(shared_memory_key, sizeof(SM) * 25, 0666 | IPC_CREAT);
    SM *shared_memory = (SM *)shmat(shared_memory_id, NULL, 0);

    sleep(60); // Wait for receiver to finish processing

    semwait(semaphore_id, 0);
    double avg_transmissions = (1.0 * shared_memory[sock_fd - 1].transmission_cnt) / total_messages;
    printf("Average transmission count: %lf\n", avg_transmissions);
    semsignal(semaphore_id, 0);

    shmdt(shared_memory);

    return 0;
}