#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>
#define MAXLINE 1024
#define DATA_SIZE 1000
struct packet {
    unsigned int total_frag;
    unsigned int frag_no;
    unsigned int size;
    char filename[MAXLINE];
    char filedata[1000];
};
void serialize_packet(struct packet *pkt, char *packet_string, int max_size) {
    snprintf(packet_string, max_size, "%d:%d:%d:%s:%s",
             pkt->total_frag, pkt->frag_no, pkt->size, pkt->filename, pkt->filedata);
}
// Function to deserialize a string into a packet
int deserialize_packet(char *packet_string, struct packet *pkt) {
    return sscanf(packet_string, "%d:%d:%d:%[^:]:%s",
                  &pkt->total_frag, &pkt->frag_no, &pkt->size, pkt->filename, pkt->filedata);
}
int main(int argc, char* argv[]){
    // Read execution command and check for errors
    printf("%d\n", argc);
    if (argc != 3){
        perror("Usage of execution command 1:  deliver <server address> <server port number>\n");
        exit(EXIT_FAILURE);
    }
    
    if (strcmp(argv[0], "./deliver") != 0){
        perror("Usage of execution command 2:  deliver <server address> <server port number>\n");
        exit(EXIT_FAILURE);
    }
    const char *serverAddress = argv[1];
    int servePort;
    if (sscanf(argv[2], "%d", &servePort) != 1){
        perror("Usage of execution command 3:  deliver <server address> <server port number>\n");
        exit(EXIT_FAILURE);
    }
    printf("%d\n", servePort);
    // Create UDP socket
    int sockfd;
    char buffer [MAXLINE];
    char file_path[MAXLINE];
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0){
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(servePort);
    serv_addr.sin_addr.s_addr = inet_addr(serverAddress);
    bzero(buffer, MAXLINE);
    printf("Enter a message in the format 'ftp <file name>': ");
    fgets(buffer, MAXLINE, stdin);
    
   if (strncmp(buffer, "ftp ", 4) != 0) {
        printf("Invalid input format. It should be 'ftp <file name>'.\n");
        close(sockfd);
        exit(1);
    }
    strcpy(file_path, buffer + 4);
    file_path[strlen(file_path) - 1] = '\0'; // Remove the trailing newline character
    
    struct timeval start_time, end_time;
    
    if (access(file_path, F_OK) == 0) {
        printf("File '%s' exists.\n", file_path);
        if (sendto(sockfd, "ftp", strlen(buffer), 0, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0){
            perror("Error sending data");
            close(sockfd);
            exit(1);
        }
        gettimeofday(&start_time, NULL);
    } else {
        printf("File does not exist.\n");
        close(sockfd);
        exit(1);
    }
    
    
    int n, len;
    char recv[MAXLINE];
    n = recvfrom(sockfd, recv, MAXLINE, 0, (struct sockaddr *) &serv_addr, &len);
    if (n < 0){
        perror("Error receiving data");
        close(sockfd);
        exit(1);
    }
    gettimeofday(&end_time, NULL);
    double round_trip_time = (double)(end_time.tv_usec - start_time.tv_usec) / 1000000.0;
    printf("Round-trip time: %f seconds\n", round_trip_time);
    recv[n] = '\0';
    if (strcmp(recv, "yes") == 0) {
        printf("A file transfer can start.\n");
    } else {
        printf("Server response: %s\n", recv);
        close(sockfd);
        exit(1);
    }
    FILE *file = fopen(file_path, "rb"); // Open the file in binary read mode
    if (file == NULL) {
        perror("Error opening file");
        close(sockfd);
        exit(1);
    }
    struct packet data_packet;
    int frag_no = 1;
    int total_frag = 1;
    while (1) {
        data_packet.total_frag = total_frag;
        data_packet.frag_no = frag_no;
        // Read data from the file
        data_packet.size = fread(data_packet.filedata, 1, DATA_SIZE, file);
        if (data_packet.size < 0) {
            perror("Error reading from file");
            fclose(file);
            close(sockfd);
            exit(1);
        }
        // Set the filename
        strcpy(data_packet.filename, file_path);
        // Send the packet
        if (sendto(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1) {
            perror("Error sending data packet");
            fclose(file);
            close(sockfd);
            exit(1);
        }
        // Receive acknowledgment
        struct packet ack_packet;
        ssize_t recv_result = recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, NULL, NULL);
        if (recv_result == -1) {
            perror("Error receiving acknowledgment");
            fclose(file);
            close(sockfd);
            exit(1);
        }
        // Check if ACK was received for the current fragment
        if (ack_packet.frag_no == frag_no) {
            frag_no++;
            if (data_packet.size < DATA_SIZE) {
                // Reached the end of the file
                break;
            }
            total_frag++;
        }
    }
    fclose(file);
    close(sockfd);
    printf("File sent successfully.\n");

    return 0;
}