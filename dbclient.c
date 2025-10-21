#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>  // For socket functions
#include "msg.h"        // Message format definitions

int main(int argc, char *argv[]) {
    printf("Running MY dbclient binary!\n");
    
    // Check command line arguments
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <server_address> <port>\n", argv[0]);
        exit(1);
    }
    
    // Get server address and port
    char *server_ip = argv[1];
    int port = atoi(argv[2]);
    
    // Handle localhost address
    if (strcmp(server_ip, "localhost") == 0) {
        server_ip = "127.0.0.1";
        printf("Using IP 127.0.0.1 for localhost\n");
    }
    
    // Create socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        exit(1);
    }
    
    // Set up server address
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    
    // Convert IP address from text to binary
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        perror("inet_pton");
        close(sock);
        exit(1);
    }
    
    printf("Attempting to connect to %s on port %d...\n", server_ip, port);
    
    // Connect to server
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(sock);
        exit(1);
    }
    
    printf("Connection established successfully!\n");
    
    // Main client loop
    while (1) {
        int choice;
        printf("Enter your choice (1 to put, 2 to get, 0 to quit): ");
        scanf("%d", &choice);
        getchar();  // consume newline
        
        // Exit loop if user chooses to quit
        if (choice == 0) break;
        
        struct msg msg;
        memset(&msg, 0, sizeof(msg));
        
        // Handle PUT request
        if (choice == 1) {
            msg.type = PUT;
            
            // Get record data from user
            printf("Enter the name: ");
            fgets(msg.rd.name, sizeof(msg.rd.name), stdin);
            msg.rd.name[strcspn(msg.rd.name, "\n")] = '\0'; // Remove newline
            
            printf("Enter the id: ");
            scanf("%u", &msg.rd.id);
            getchar();  // consume newline
            
            // Send request to server
            if (write(sock, &msg, sizeof(msg)) < 0) {
                perror("write");
                break;
            }
            
            // Get response from server
            if (read(sock, &msg, sizeof(msg)) > 0 && msg.type == SUCCESS)
                printf("Put success.\n");
            else
                printf("Put failed.\n");
        } 
        // Handle GET request
        else if (choice == 2) {
            msg.type = GET;
            
            // Get record ID from user
            printf("Enter the id: ");
            scanf("%u", &msg.rd.id);
            getchar();  // consume newline
            
            // Send request to server
            if (write(sock, &msg, sizeof(msg)) < 0) {
                perror("write");
                break;
            }
            
            // Get response from server
            if (read(sock, &msg, sizeof(msg)) > 0 && msg.type == SUCCESS)
                printf("name: %s\nid: %u\n", msg.rd.name, msg.rd.id);
            else
                printf("Get failed.\n");
        } 
        else {
            printf("Invalid choice.\n");
        }
    }
    
    // Close connection
    close(sock);
    return 0;
}
