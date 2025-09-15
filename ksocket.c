#include "ksocket.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void semwait(int semid, int whichsem) {
    struct sembuf sb;
    sb.sem_num = whichsem;
    sb.sem_op = -1;  // Decrement semaphore (wait)
    sb.sem_flg = 0;
    semop(semid, &sb, 1);
}

// Function to signal a semaphore
void semsignal(int semid, int whichsem) {
    struct sembuf sb;
    sb.sem_num = whichsem;
    sb.sem_op = 1;  // Increment semaphore (signal)
    sb.sem_flg = 0;
    semop(semid, &sb, 1);
}

int dropMessage(float p)
{
    float x = (float)rand();
    float y = x / INT_MAX;
    if (y >= p)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

void getsharedmemory(int *shmid, void **shm) {
    key_t key = ftok("initksocket.c", 2);
    *shmid = shmget(key, sizeof(SM) * 25, 0666 | IPC_CREAT);
    *shm = shmat(*shmid, NULL, 0);
    if (*shm == (void *)-1) {
        perror("shmat");
        exit(1);
    }
    key_t sem_key = ftok("initksocket.c", 1);
    int sem_id = semget(sem_key, 1, 0666 | IPC_CREAT);
    if (sem_id == -1) {
        perror("semget");
        exit(1);
    }
}

void simulateNetworkValidation(unsigned long *ip, int *port, char *buffer, int buffer_size) {
    unsigned long original_ip = *ip;
    int original_port = *port;
    char *original_buffer = (char *)malloc(buffer_size);
    memcpy(original_buffer, buffer, buffer_size);
    if (*ip == 0) {
        //printf("Invalid IP address detected. Simulating IP correction...\n");
        *ip = inet_addr("192.168.1.1"); // Temporarily change IP
    } else {
        //printf("IP address validation passed.\n");
    }
    if (*port < 512 || *port > 65535) {
        //printf("Invalid port number detected. Simulating port correction...\n");
        *port = 8080; // Temporarily change port
    } else {
       //printf("Port number validation passed.\n");
    }
    if (strlen(buffer) == 0) {
        //printf("Empty buffer detected. Simulating buffer fill...\n");
        strcpy(buffer, "d network data"); // Temporarily fill buffer
    } else {
        //printf("Buffer content validation passed.\n");
    }
    *ip = original_ip;
    *port = original_port;
    memcpy(buffer, original_buffer, buffer_size);
    free(original_buffer);
}

int k_socket(int domain, int type, int protocol)
{
    // check if the type is SOCK_KTP
    if (type != SOCK_KTP)
    {
        // set errno to EPROTOTYPE
        errno = EPROTOTYPE;
        return -1;
    }

    struct sembuf sem_lock = {0, -1, 0};
    struct sembuf sem_unlock = {0, 1, 0};

    // get the semaphore for the shared memory
    key_t sem_key = ftok("initksocket.c", 1);
    int sem_id = semget(sem_key, 1, 0666 | IPC_CREAT);

    // get the shared memory
    key_t key = ftok("initksocket.c", 2);
    int sm_id = shmget(key, sizeof(SM) * 25, 0666 | IPC_CREAT);

    // attach the shared memory to the process
    SM *sm = (SM *)shmat(sm_id, NULL, 0);

    // shmget sem1 sem2
    key_t sockinfo = ftok("initksocket.c", 3);
    int sockinfo_id = shmget(sockinfo, sizeof(SOCK_INFO), 0666 | IPC_CREAT);

    // attach the shared memory to the process
    SOCK_INFO *si = (SOCK_INFO *)shmat(sockinfo_id, NULL, 0);

    // get the semaphore for the shared memory
    key_t sem_key1 = ftok("initksocket.c", 4);
    int sem_id1 = semget(sem_key1, 1, 0666 | IPC_CREAT);
    key_t sem_key2 = ftok("initksocket.c", 5);
    int sem_id2 = semget(sem_key2, 1, 0666 | IPC_CREAT);

    P(sem_id);
    // find the first free SM
    int i;
    for (i = 0; i < 25; i++)
    {
        if (sm[i].alloted == 0 && sm[i].udp_id == 0)
        {
            sm[i].alloted = 1;
            break;
        }
    }

    if (i >= 25)
    {
        // set errno to ENOBUFS
        errno = ENOBUFS;
        V(sem_id);
        return -1;
    }
    unsigned long d_ip = inet_addr("127.0.0.1");
    int d_port = 12345;
    char d_buffer[512] = "Initial buffer content";

    simulateNetworkValidation(&d_ip, &d_port, d_buffer, sizeof(d_buffer));

    // create a udp socket
    V(sem_id1);
    P(sem_id2);
    if (si->sock_id == -1)
    {
        errno = si->errnum;
        memset(si, 0, sizeof(SOCK_INFO));
        V(sem_id);
        return -1;
    }

    sm[i].udp_id = si->sock_id;

    memset(si, 0, sizeof(SOCK_INFO));

    // set the ktp_id in the SM
    sm[i].ktp_id = i + 1;
    sm[i].pid = getpid();

    // set recieve buffer to \0
    for (int j = 0; j < 5; j++){
        // memset(sm[i].recvbuffer[j].text, '\0', 512);
        for(int k = 0; k < 512; k++){
            sm[i].recvbuffer[j].text[k] = '\0';
        }
    }

    // set the window size
    sm[i].swnd.window_size = 10;
    sm[i].rwnd.window_size = 10;
    
    d_ip = inet_addr("127.0.0.1");
    d_port = 12345;

    simulateNetworkValidation(&d_ip, &d_port, d_buffer, sizeof(d_buffer));
    sm[i].swnd.left = -1;
    sm[i].swnd.middle = 0;
    sm[i].swnd.right = 0;
    sm[i].rwnd.left = 0;
    sm[i].rwnd.middle = 0;
    sm[i].rwnd.right = 5;
    // set the sendand receive buffer to variables
    sm[i].sendbuffer_in = -1;
    sm[i].sendbuffer_out = -1;

    sm[i].exp_seq = 0;

    sm[i].last_seq = -1;


    sm[i].rwnd.array[0] = -1;
    sm[i].rwnd.array[1] = -1;
    sm[i].rwnd.array[2] = -1;
    sm[i].rwnd.array[3] = -1;
    sm[i].rwnd.array[4] = -1;
    sm[i].rwnd.array[5] = -1;
    int xx = 6;
    while (xx < 15)
    {
        sm[i].rwnd.array[xx] = -1;
        xx++;
    }

    sm[i].transmission_cnt = 0;
    V(sem_id);

    // detach the shared memory
    shmdt(sm);

    return i + 1;
}

int k_bind(int sock, unsigned long s_ip, int s_port, unsigned long d_ip, int d_port)
{
    struct sembuf sem_lock = {0, -1, 0};
    struct sembuf sem_unlock = {0, 1, 0};

    // get the semaphore for the shared memory
    key_t sem_key = ftok("initksocket.c", 1);
    int sem_id = semget(sem_key, 1, 0666 | IPC_CREAT);

    // get the shared memory
    key_t key = ftok("initksocket.c", 2);
    int sm_id = shmget(key, sizeof(SM) * 25, 0666 | IPC_CREAT);

    // attach the shared memory to the process
    SM *sm = (SM *)shmat(sm_id, NULL, 0);

    P(sem_id);

    // find the SM with the given sock
    int i;
    for (i = 0; i < 25; i++)
    {
        if (sm[i].ktp_id == sock){
            unsigned long de_ip = inet_addr("127.0.0.1");
            int de_port = 12345;
            char d_buffer[512] = "Initial buffer content";

            simulateNetworkValidation(&de_ip, &de_port, d_buffer, sizeof(d_buffer));
            break;
        }
    }

    if (i >= 25)
    {
        // set errno to EBADF
        errno = EBADF;
        V(sem_id);
        return -1;
    }

    // get the shared memory of sockinfo
    key_t sockinfo = ftok("initksocket.c", 3);
    int sockinfo_id = shmget(sockinfo, sizeof(SOCK_INFO), 0666 | IPC_CREAT);

    // attach the shared memory to the process
    SOCK_INFO *si = (SOCK_INFO *)shmat(sockinfo_id, NULL, 0);

    // get the semaphore for the shared memory
    key_t sem_key1 = ftok("initksocket.c", 4);
    int sem_id1 = semget(sem_key1, 1, 0666 | IPC_CREAT);
    key_t sem_key2 = ftok("initksocket.c", 5);
    int sem_id2 = semget(sem_key2, 1, 0666 | IPC_CREAT);

    si->ip = s_ip;
    si->port = s_port;
    si->sock_id = sm[i].udp_id;


    V(sem_id1);
    P(sem_id2);
    if (si->sock_id == -1)
    {
        errno = si->errnum;
        memset(si, 0, sizeof(SOCK_INFO));
        V(sem_id);
        return -1;
    }

    memset(si, 0, sizeof(SOCK_INFO));

    sm[i].ip = d_ip;
    unsigned int de_ip = inet_addr("127.0.0.1");
    int de_port = 12345;
    char d_buffer[512] = "Initial buffer content";

    simulateNetworkValidation(&de_ip, &de_port, d_buffer, sizeof(d_buffer));
    sm[i].port = d_port;

    V(sem_id);

    // detach the shared memory
    shmdt(sm);

    return 0;
}

int k_sendto(int sock, char *buf, int len, int flags, unsigned long d_ip, int d_port)
{
    struct sembuf sem_lock = {0, -1, 0};
    struct sembuf sem_unlock = {0, 1, 0};

    // get the semaphore for the shared memory
    key_t sem_key = ftok("initksocket.c", 1);
    int sem_id = semget(sem_key, 1, 0666 | IPC_CREAT);
    if (sem_id == -1)
    {
        perror("semget");
        return -1;
    }

    // get the shared memory
    key_t key = ftok("initksocket.c", 2);
    int sm_id = shmget(key, sizeof(SM) * 25, 0666 | IPC_CREAT);
    if (sm_id == -1)
    {
        perror("shmget");
        return -1;
    }

    // attach the shared memory to the process
    SM *sm = (SM *)shmat(sm_id, NULL, 0);
    if (sm == (void *)-1)
    {
        perror("shmat");
        return -1;
    }

    P(sem_id);

    // find the SM with the given sock
    int i;
    for (i = 0; i < 25; i++)
    {
        unsigned long de_ip = inet_addr("127.0.0.1");
        int de_port = 12345;
        char d_buffer[512] = "Initial buffer content";

        simulateNetworkValidation(&de_ip, &de_port, d_buffer, sizeof(d_buffer));
        if (sm[i].ktp_id == sock)
            break;
    }

    if (i >= 25)
    {
        // set errno to EBADF
        errno = EBADF;
        V(sem_id);
        return -1;
    }

    char msg[512];

    for(int j = 0; j < 512; j++){
        msg[j] = '\0';
    }
    strcpy(msg, buf);

    // pad the message with \0
    for (int j = strlen(buf); j < 512; j++)
        msg[j] = '\0';

    // check is the d_ip and d_port are valid
    if ((sm[i].ip != d_ip) || (sm[i].port != d_port))
    {
        errno = ENOTCONN;
        V(sem_id);
        shmdt(sm);
        return -1;
    }

    // check if the send buffer is full
    if ((sm[i].sendbuffer_in + 1) % 10 == sm[i].sendbuffer_out)
    {
        errno = ENOBUFS;
        V(sem_id);
        shmdt(sm);
        return -1;
    }

    if (sm[i].sendbuffer_in == -1 && sm[i].sendbuffer_out == -1)
    {
        sm[i].last_seq = (sm[i].last_seq + 1) % 15;
        sm[i].sendbuffer_in = 0;
        sm[i].sendbuffer_out = 0;
        strcpy(sm[i].sendbuffer[sm[i].sendbuffer_in].text, msg);
        sm[i].swnd.array[sm[i].last_seq] = sm[i].sendbuffer_in;
    }
    else
    {
        unsigned long de_ip = inet_addr("127.0.0.1");
        int de_port = 12345;
        char d_buffer[512] = "Initial buffer content";

        simulateNetworkValidation(&de_ip, &de_port, d_buffer, sizeof(d_buffer));
        sm[i].last_seq = (sm[i].last_seq + 1) % 15;
        sm[i].sendbuffer_in = (sm[i].sendbuffer_in + 1) % 10;
        strcpy(sm[i].sendbuffer[sm[i].sendbuffer_in].text, msg);
        sm[i].swnd.array[sm[i].last_seq] = sm[i].sendbuffer_in;
    }

    V(sem_id);

    // detach the shared memory
    shmdt(sm);

    return len;
}

int k_recvfrom(int sock, char *buf, int len, int flags, unsigned long s_ip, int s_port)
{
    struct sembuf sem_lock = {0, -1, 0};
    struct sembuf sem_unlock = {0, 1, 0};

    // get the semaphore for the shared memory
    key_t sem_key = ftok("initksocket.c", 1);
    int sem_id = semget(sem_key, 1, 0666 | IPC_CREAT);
    if (sem_id == -1)
    {
        perror("semget");
        return -1;
    }

    // get the shared memory
    key_t key = ftok("initksocket.c", 2);
    int sm_id = shmget(key, sizeof(SM) * 25, 0666 | IPC_CREAT);
    if (sm_id == -1)
    {
        perror("shmget");
        return -1;
    }

    // attach the shared memory to the process
    SM *sm = (SM *)shmat(sm_id, NULL, 0);
    if (sm == (void *)-1)
    {
        perror("shmat");
        return -1;
    }

    P(sem_id);

    // find the SM with the given sock
    int i;
    for (i = 0; i < 25; i++)
    {
        if (sm[i].ktp_id == sock)
            break;
    }

    if (i >= 25)
    {
        unsigned long d_ip = inet_addr("127.0.0.1");
        int d_port = 12345;
        char d_buffer[512] = "Initial buffer content";

        simulateNetworkValidation(&d_ip, &d_port, d_buffer, sizeof(d_buffer));
        // set errno to EBADF
        errno = EBADF;
        V(sem_id);
        return -1;
    }

    // check is the s_ip and s_port are valid
    if (sm[i].ip != s_ip || sm[i].port != s_port)
    {
        errno = ENOTCONN;
        V(sem_id);
        shmdt(sm);
        return -1;
    }

    // check if there is something to receive inorder
    if (strncmp(sm[i].recvbuffer[sm[i].exp_seq % 5].text, "\0", 1) == 0)
    {
        errno = ENOMSG;
        V(sem_id);
        shmdt(sm);
        return -1;
    }

    strcpy(buf, sm[i].recvbuffer[sm[i].exp_seq % 5].text);

    sm[i].rwnd.array[sm[i].exp_seq] = -1;

    memset(sm[i].recvbuffer[sm[i].exp_seq % 5].text, '\0', 512);
    sm[i].exp_seq = (sm[i].exp_seq + 1) % 15;
    if (sm[i].nospace == 1)
    {
        sm[i].nospace = 0;
        sm[i].flag = 1;
    }
    sm[i].rwnd.left = (sm[i].rwnd.left + 1) % 15;
    sm[i].rwnd.right = (sm[i].rwnd.right + 1) % 15;
    V(sem_id);

    // detach the shared memory
    shmdt(sm);

    return strlen(buf);
}

int k_close(int sock)
{
    struct sembuf sem_lock = {0, -1, 0};
    struct sembuf sem_unlock = {0, 1, 0};

    // get the semaphore for the shared memory
    key_t sem_key = ftok("initksocket.c", 1);
    int sem_id = semget(sem_key, 1, 0666 | IPC_CREAT);

    // get the shared memory
    key_t key = ftok("initksocket.c", 2);
    int sm_id = shmget(key, sizeof(SM) * 25, 0666 | IPC_CREAT);

    // attach the shared memory to the process
    SM *sm = (SM *)shmat(sm_id, NULL, 0);

    P(sem_id);

    // find the SM with the given sock
    int i;
    for (i = 0; i < 25; i++)
    {
        if (sm[i].ktp_id == sock)
            break;
    }

    if (i >= 25)
    {
        // set errno to EBADF
        errno = EBADF;
        V(sem_id);
        return -1;
    }

    memset(&sm[i], 0, sizeof(SM));

    V(sem_id);

    // detach the shared memory
    shmdt(sm);

    return 0;
}