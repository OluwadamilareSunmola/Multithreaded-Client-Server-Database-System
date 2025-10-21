#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>  // For socket functions
#include <pthread.h>    // For threading
#include "msg.h"        // Message format definitions

/**
 * Client handler thread function
 */
void *handle_client(void *arg) {
    // Get client socket
    int sock = *((int *)arg);
    free(arg);
    
    struct msg msg;
    
    // Process messages until client disconnects
    while (read(sock, &msg, sizeof(msg)) > 0) {
        // Handle PUT request - store record
        if (msg.type == PUT) {
            FILE *file = fopen("database.txt", "a");
            if (file) {
                // Write record to database
                fwrite(&msg.rd, sizeof(struct record), 1, file);
                fclose(file);
                msg.type = SUCCESS;
            } else {
                msg.type = FAIL;
            }
            // Send response
            write(sock, &msg, sizeof(msg));
        } 
        // Handle GET request - find record by ID
        else if (msg.type == GET) {
            FILE *file = fopen("database.txt", "r");
            struct record rec;
            int found = 0;
            
            if (file) {
                // Search for record with matching ID
                while (fread(&rec, sizeof(struct record), 1, file)) {
                    if (rec.id == msg.rd.id) {
                        strcpy(msg.rd.name, rec.name);
                        msg.type = SUCCESS;
                        found = 1;
                        break;
                    }
                }
                fclose(file);
            }
            
            if (!found) msg.type = FAIL;
            // Send response
            write(sock, &msg, sizeof(msg));
        }
    }
    
    // Close connection and exit thread
    close(sock);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(1);
    }
    
    // Get port from command line
    int port = atoi(argv[1]);
    
    // Create server socket
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        perror("socket");
        exit(1);
    }
    
    // Set up server address
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;  // Accept any IP
    addr.sin_port = htons(port);
    
    // Bind socket to address
    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server);
        exit(1);
    }
    
    // Listen for connections
    if (listen(server, 10) < 0) {
        perror("listen");
        close(server);
        exit(1);
    }
    
    printf("Server listening on port %d...\n", port);
    
    // Main accept loop
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        
        // Accept new connection
        int client = accept(server, (struct sockaddr *)&client_addr, &len);
        if (client < 0) {
            perror("accept");
            continue;
        }
        
        // Create memory for client socket
        int *pclient = malloc(sizeof(int));
        if (pclient == NULL) {
            perror("malloc");
            close(client);
            continue;
        }
        
        // Store client socket
        *pclient = client;
        
        // Create thread to handle client
        pthread_t tid;
        if (pthread_create(&tid, NULL, handle_client, pclient) != 0) {
            perror("pthread_create");
            free(pclient);
            close(client);
            continue;
        }
        // Thread created successfully, continue accepting new connections
        pthread_detach(tid);
    }
    

    close(server);
    return 0;
}
