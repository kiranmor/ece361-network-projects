#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#define MAXLINE 1024
struct packet {
    unsigned int total_frag;
    unsigned int frag_no;
    unsigned int size;
    char filename[MAXLINE];
    char filedata[1000];
};
// Function to deserialize a received packet into a struct packet
int deserialize_packet(char *packet_str, struct packet *pkt) {
    // Use sscanf to parse the received packet
    int fields_read = sscanf(packet_str, "%u:%u:%u:%1023[^:]:%999s",
                            &pkt->total_frag, &pkt->frag_no, &pkt->size, pkt->filename, pkt->filedata);
    if (fields_read != 5) {
        return -1; // Failed to parse the packet
    }
    return 0; // Successful deserialization
}

int main(int argc, char* argv[]){
    //printf("%s", argv[1]);
    // Read execution command and check for errors
    if (argc != 2){
        perror("Usage of execution command:  server <UPD listen port>\n");
        printf("error 1");
        return 1;
    }
    
    if (strcmp(argv[0], "./server") != 0){
        perror("Usage of execution command:  server <UPD listen port>\n");
        printf("error 2");
        return 1;
    }
    int udpPort;
    if (sscanf(argv[1], "%d", &udpPort) != 1){
        perror("Usage of execution command:  server <UPD listen port>\n");
        printf("error 3");
        return 1;
    }
    printf("%d\n", udpPort);
    // Create UDP socket
    int sockfd;
    char buffer [MAXLINE];
    struct sockaddr_in serv_addr, cli_addr;
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0){
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    memset(&serv_addr, 0, sizeof(serv_addr));
   // memset(&cli_addr, 0, sizeof(cli_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(udpPort);
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    // Bind
    printf("socket ok");
    if (bind(sockfd, (const struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0){
        perror("Bind failed");
        exit (EXIT_FAILURE);
    }
    // Receive message
    int n, len;
    // socklen_t len;
    printf("bind ok");
    len = sizeof(cli_addr);
    n = recvfrom(sockfd, (char*) buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *) &cli_addr, &len); 
    if (n < 0) {
        perror("recvfrom failed");
        exit(EXIT_FAILURE);
    }
    buffer[n] = '\0';
    printf("Client: %s\n", buffer);
 
    if (strcmp(buffer, "ftp") == 0){
        const char * reply = "yes";
        sendto(sockfd, reply, 3, 0, (struct sockaddr *) &cli_addr, len);
        printf("yes message sent");
    }
    else{
        const char * reply = "no";
        sendto(sockfd, reply, 2, 0, (struct sockaddr *) &cli_addr, len);
        printf("no message sent");
        exit(1);
    }
    // section 3
   while (1) {
        struct packet data_packet;
        socklen_t len = sizeof(serv_addr);
        // Receive a packet from the client
        ssize_t recv_result = recvfrom(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *)&serv_addr, &len);
        if (recv_result == -1) {
            perror("Error receiving data packet");
            exit(1);
        } else if (recv_result == 0) {
            // No more data to receive, exit the loop
            break;
        }
        if (data_packet.frag_no == 1) {
            // The first packet contains the file name, create a corresponding file stream
            FILE *file = fopen(data_packet.filename, "wb"); // Open the file in binary write mode
            if (file == NULL) {
                perror("Error creating the file");
                exit(1);
            }
            // Write the data to the file
            size_t bytes_written = fwrite(data_packet.filedata, 1, data_packet.size, file);
            if (bytes_written != data_packet.size) {
                perror("Error writing to file");
                fclose(file);
                exit(1);
            }
            // Receive the rest of the fragments
            int frag_no = 2;
            while (frag_no <= data_packet.total_frag) {
                recv_result = recvfrom(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *)&serv_addr, &len);
                if (recv_result == -1) {
                    perror("Error receiving data packet");
                    fclose(file);
                    exit(1);
                }
                bytes_written = fwrite(data_packet.filedata, 1, data_packet.size, file);
                if (bytes_written != data_packet.size) {
                    perror("Error writing to file");
                    fclose(file);
                    exit(1);
                }
                frag_no++;
            }
            fclose(file);
            printf("File received and saved successfully.\n");
        }
    }

    close(sockfd);
    return 0;
}