#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>

static volatile sig_atomic_t was_sighup = 0;

static void sighup_handler(int signal_number) {
    (void)signal_number;
    was_sighup = 1;
}

int main(int argc, char *argv[]) {
    int port = (argc > 1) ? atoi(argv[1]) : 8080;
    int server_fd = -1;
    int client_fd = -1;
    sigset_t blocked_mask, original_mask;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) { perror("socket"); return EXIT_FAILURE; }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("setsockopt"); close(server_fd); return EXIT_FAILURE;
    }

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons((uint16_t)port);
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind"); close(server_fd); return EXIT_FAILURE;
    }

    if (listen(server_fd, 16) == -1) {
        perror("listen"); close(server_fd); return EXIT_FAILURE;
    }

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = sighup_handler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    if (sigaction(SIGHUP, &action, NULL) == -1) {
        perror("sigaction"); close(server_fd); return EXIT_FAILURE;
    }

    sigemptyset(&blocked_mask);
    sigaddset(&blocked_mask, SIGHUP);
    if (sigprocmask(SIG_BLOCK, &blocked_mask, &original_mask) == -1) {
        perror("sigprocmask"); close(server_fd); return EXIT_FAILURE;
    }

    printf("Server started on port %d, PID: %d\n", port, getpid());

    char buffer[4096];
    for (;;) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(server_fd, &read_fds);
        
        int max_fd = server_fd;
        if (client_fd != -1) {
            FD_SET(client_fd, &read_fds);
            if (client_fd > max_fd) max_fd = client_fd;
        }

        int ready = pselect(max_fd + 1, &read_fds, NULL, NULL, NULL, &blocked_mask);
        
        if (ready == -1) {
            if (errno == EINTR) {
            } else {
                perror("pselect"); break;
            }
        }

        if (was_sighup) {
            was_sighup = 0;
            printf("[SIGHUP] Signal received and handled. Continuing...\n");
            fflush(stdout);
            if (ready <= 0) continue; 
        }

        if (FD_ISSET(server_fd, &read_fds)) {
            int new_fd = accept(server_fd, NULL, NULL);
            if (new_fd != -1) {
                printf("[ACCEPT] New connection, fd: %d\n", new_fd);
                fflush(stdout);
                
                if (client_fd == -1) {
                    client_fd = new_fd;
                    printf("[ACCEPT] Saved as client_fd\n");
                    fflush(stdout);
                } else {
                    printf("[ACCEPT] Closing extra connection\n");
                    fflush(stdout);
                    close(new_fd);
                }
            }
        }

        if (client_fd != -1 && FD_ISSET(client_fd, &read_fds)) {
            ssize_t received = recv(client_fd, buffer, sizeof(buffer), 0);
            
            if (received > 0) {
                printf("[RECV] Received %zd bytes\n", received);
                fflush(stdout);
            } else if (received == 0) {
                printf("[RECV] Client closed connection.\n");
                fflush(stdout);
                close(client_fd);
                client_fd = -1;
            } else {
                if (errno != EINTR && errno != EAGAIN) {
                    perror("recv");
                    close(client_fd);
                    client_fd = -1;
                }
            }
        }
    }

    if (client_fd != -1) {
        close(client_fd);
    }
    close(server_fd);
    
    if (sigprocmask(SIG_SETMASK, &original_mask, NULL) == -1) {
        perror("sigprocmask restore");
    }

    return EXIT_SUCCESS;
}