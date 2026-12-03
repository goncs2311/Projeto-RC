#include "includes.h"

void handle_login(const char *input, char *uid, char *password, const char *tcpport, const char *dsip, const char *dsport,
    int *session_state, int *fd) {

    char new_uid[10];
    char new_password[20];
    char msg[128];
    char response[128];
    char extra[2];

    if (sscanf(input, "%*s %9s %19s %1s",new_uid, new_password, extra) != 2) {
        printf("Syntax error in login.\n");
        return;
    }

    if (!valid_uid(new_uid)) {
        printf("Invalid UID.\n");
        return;
    }

    if (!valid_password(new_password)) {
        printf("Invalid password.\n");
        return;
    }

    if (*session_state == LOGGED_IN) {
        printf("User already logged in.\n");
        return;
    }

    // Protocol: LIN UID password tcpport
    snprintf(msg, sizeof(msg), "LIN %s %s %s\n", new_uid, new_password, tcpport);

    if (send_receive_udp(fd, dsip, dsport, msg, response, sizeof(response)) == 0) {
        if (strcmp(response, "RLI OK\n") == 0) {
            *session_state = LOGGED_IN;
            strcpy(uid, new_uid);
            strcpy(password, new_password);
            printf("Successful login.\n");
        } else if (strcmp(response, "RLI NOK\n") == 0) {
            printf("Incorrect login attempt.\n");
        } else if (strcmp(response, "RLI REG\n") == 0) {
            *session_state = LOGGED_IN;
            strcpy(uid, new_uid);
            strcpy(password, new_password);
            printf("New user registered.\n");
        } else if (strcmp(response, "RLI ERR\n") == 0) {
            printf("Syntax error in login.\n");
            printf("Usage: login <uid> <password>\n");
        } else {
            fprintf(stderr, "Invalid response from DS.\n");
        }
    }
}

void handle_logout(const char *uid, const char *password, const char *dsip, const char *dsport, int *session_state, int *fd) {

    char msg[128];
    char response[128];

    if (*session_state == LOGGED_OUT) {
        printf("User not logged in.\n");
        return;
    }
    
    // Protocol: LOU UID password
    snprintf(msg, sizeof(msg), "LOU %s %s\n", uid, password);         
    
    if (send_receive_udp(fd, dsip, dsport, msg, response, sizeof(response)) == 0) {
        if (strcmp(response, "RLO OK\n") == 0) {
            *session_state = LOGGED_OUT;
            printf("Successful logout.\n");
        } else if (strcmp(response, "RLO NLG\n") == 0) {
            printf("User not logged in.\n");
        } else if (strcmp(response, "RLO WRP\n") == 0) {
            printf("Incorrect password.\n");
        } else if (strcmp(response, "RLO UNR\n") == 0) {
            printf("User not registered.\n");
        } else if (strcmp(response, "RLO ERR\n") == 0) {
            printf("Sintax error in logout.\n");
            printf("Usage: logout\n");
        } else {
            fprintf(stderr, "Invalid response from DS.\n");
        }
    }
}

void handle_unregister(const char *uid, const char *password, const char *dsip, const char *dsport, int *session_state, int *fd) {

    char msg[128];
    char response[128];

    if (*session_state == LOGGED_OUT) {
        printf("User not logged in.\n");
        return;
    }

    // Protocol: UNR UID password
    snprintf(msg, sizeof(msg), "UNR %s %s\n", uid, password);

    if (send_receive_udp(fd, dsip, dsport, msg, response, sizeof(response)) == 0) {
        if (strcmp(response, "RUR OK\n") == 0) {
            *session_state = LOGGED_OUT;
            printf("Successful unregister.\n");
        } else if (strcmp(response, "RUR NOK\n") == 0) {
            printf("User not logged in.\n");
        } else if (strcmp(response, "RUR UNR\n") == 0) {
            printf("Unknown user.\n");
        } else if (strcmp(response, "RUR WRP\n") == 0) {
            printf("Incorrect unregister attempt.\n");
        } else if (strcmp(response, "RUR ERR\n") == 0) {
            printf("Sintax error in unregister.\n");
            printf("Usage: unregister\n");
        } else {
            fprintf(stderr, "Invalid response from DS.\n");
        }
    }
}

void handle_publish(const char *input, const char *uid, const char *password, char *filename, char *label, const char *dsip,
    const char *dsport, int *session_state, int *fd) {
    
    char msg[512];
    char response[128];
    char extra[2];
    FILE *file;

    if (sscanf(input, "%*s %127s %20s %1s", filename, label, extra) != 2) {
        printf("Syntax error in publish.\n");
        return;
    }

    // Validate filename
    if (!valid_filename(filename)) {
        printf("Invalid filename.\n");
        return;
    }

    // Validate label
    if (!valid_label(label)) {
        printf("Invalid label.\n");
        return;
    }

    // check if file exists in directory
    file = fopen(filename, "rb");

    if (file == NULL) {
        printf("File not found.\n");
        return;
    }

    // get file size
    if (fseek(file, 0, SEEK_END) != 0) {
        printf("Could not determine file size.\n");
        fclose(file);
        return;
    }

    long fsize = ftell(file);

    if (fsize < 0) {
        printf("Could not determine file size.\n");
        fclose(file);
        return;
    }

    if (fclose(file) != 0) {
        perror("fclose");
        return;
    }

    // Check file size
    if (fsize > 10000000) {
        printf("File is too long.\n");
        return;
    }

    if (*session_state == LOGGED_OUT) {
        printf("User not logged in.\n");
        return;
    }

    // Protocol: PUB UID password filename fsize label
    snprintf(msg, sizeof(msg), "PUB %s %s %s %ld %s\n", uid, password, filename, fsize, label);

    if (send_receive_udp(fd, dsip, dsport, msg, response, sizeof(response)) == 0) {
        if (strcmp(response, "RPB OK\n") == 0) {
            printf("Successful publication.\n");
        } else if (strcmp(response, "RPB NLG\n") == 0) {
            printf("User not logged in.\n");
        } else if (strcmp(response, "RPB UNR\n") == 0) {
            printf("User not registered.\n");
        } else if (strcmp(response, "RPB WRP\n") == 0) {
            printf("Incorrect password.\n");
        } else if (strcmp(response, "RPB NOK\n") == 0) {
            printf("Unsuccessful publication.\n");
        } else if (strcmp(response, "RPB ERR\n") == 0) {
            printf("Syntax error in publish.\n");
            printf("Usage: publish <filename> <label>\n");
        } else {
            fprintf(stderr, "Invalid response from DS.\n");
        }
    }
}

void handle_remove(const char *input, const char *uid, const char *password, char *filename, const char *dsip, const char *dsport,
    int *session_state, int *fd) {
    
    char msg[512];
    char response[128];
    char extra[2];

    if (sscanf(input, "%*s %127s %1s", filename, extra) != 1) {
        printf("Syntax error in remove.\n");
        return;
    }

    // Validate filename
    if (!valid_filename(filename)) {
        printf("Invalid filename.\n");
        return;
    }

    // Check if user is logged in
    if (*session_state == LOGGED_OUT) {
        printf("User not logged in.\n");
        return;
    }

    // Protocol: REM UID password filename
    snprintf(msg, sizeof(msg), "REM %s %s %s\n", uid, password, filename);

    if (send_receive_udp(fd, dsip, dsport, msg, response, sizeof(response)) == 0) {
        if (strcmp(response, "RRM OK\n") == 0) {
            printf("Successful removal.\n");
        } else if (strcmp(response, "RRM NLG\n") == 0) {
            printf("User not logged in.\n");
        } else if (strcmp(response, "RRM UNR\n") == 0) {
            printf("User not registered.\n");
        } else if (strcmp(response, "RRM WRP\n") == 0) {
            printf("Incorrect password.\n");
        } else if (strcmp(response, "RRM NOK\n") == 0) {
            printf("Resource was not published by this user.\n");
        } else if (strcmp(response, "RRM ERR\n") == 0) {
            printf("Syntax error in remove.\n");
            printf("Usage: remove <filename>\n");
        } else {
            fprintf(stderr, "Invalid response from DS.\n");
        }
    }
}

void handle_list(const char *dsip, const char *dsport, int *fd) {
    
    char msg[128];
    char response[2024];

    // Protocol: LST
    snprintf(msg, sizeof(msg), "LST\n");

    if (send_receive_udp(fd, dsip, dsport, msg, response, sizeof(response)) == 0) {
        if (strncmp(response, "RLS OK ", 7) == 0) {
            printf("List of resources:\n");

            char *resources = response + 7;
            char *token = strtok(resources, " \n");
            int i = 1;

            while (token != NULL) {
                printf("%d: %s\n", i, token);
                token = strtok(NULL, " \n");
                i++;
            }
        } else if (strcmp(response, "RLS NOK\n") == 0) {
            printf("No resources available.\n");
        } else if (strcmp(response, "RLS ERR\n") == 0) {
            printf("Syntax error in list.\n");
            printf("Usage: list\n");
        } else {
            fprintf(stderr, "Invalid response from DS.\n");
        }
    }
}

void handle_versions(const char *input, char *filename, const char *dsip, const char *dsport, char *uid_peer, bool show) {
    
    char msg[512];
    char response[8192];
    char extra[2];

    uid_peer[0] = '\0';

    if (sscanf(input, "%*s %127s %1s", filename, extra) != 1) {
        printf("Syntax error in versions.\n");
        return;
    }

    // Validate filename
    if (!valid_filename(filename)) {
        printf("Invalid filename.\n");
        return;
    }

    // Protocol: VRS filename
    snprintf(msg, sizeof(msg), "VRS %s\n", filename);

    if (send_receive_tcp(dsip, dsport, msg, response, sizeof(response)) == 0) {
        if (strncmp(response, "RVR OK ", 7) == 0) {
            char *versions = response + 7;
            char *token = strtok(versions, " \n");

            if (show) {
                printf("%-8s %-10s %-12s %-22s %s\n",
                    "UID", "FSize", "Label", "Publication Time", "Status");
            }

            bool uid_peer_not_set = true;

            while (token != NULL) {

                char *uid = token;
                char *fsize = strtok(NULL, " \n");
                char *label = strtok(NULL, " \n");
                char *publication_time = strtok(NULL, " \n");
                char *availability = strtok(NULL, " \n");

                if (fsize == NULL || label == NULL ||
                    publication_time == NULL || availability == NULL) {
                    break;
                }

                if (show) {
                    printf("%-8s %-10s %-12s %-22s %s\n",
                        uid, fsize, label, publication_time, availability);
                }

                if (uid_peer_not_set && strcmp(availability, "AVL") == 0) {
                    strncpy(uid_peer, uid, 9);
                    uid_peer[9] = '\0';
                    uid_peer_not_set = false;
                }

                token = strtok(NULL, " \n");
            }
        } else if (strcmp(response, "RVR NOK\n") == 0) {
            printf("No peer available for such resource: %s.\n", filename);
        } else if (strcmp(response, "RVR ERR\n") == 0) {
            printf("Syntax error in versions.\n");
            printf("Usage: versions <filename>\n");
        } else {
            fprintf(stderr, "Invalid response from DS.\n");
        }
    }
}

void handle_get(const char *input, char *filename, const char *dsip, const char *dsport, int *fd, int *session_state) {
    
    char msg[512];
    char response[512];
    char extra[2];
    char uid_peer[10];

    if (sscanf(input, "%*s %127s %1s", filename, extra) != 1) {
        printf("Syntax error in get.\n");
        return;
    }

    if(*session_state == LOGGED_OUT) {
        printf("User not logged in.\n");
        return;
    }

    // Validate filename
    if (!valid_filename(filename)) {
        printf("Invalid filename.\n");
        return;
    }

    // Find an available peer for this file
    handle_versions(input, filename, dsip, dsport, uid_peer, false);

    if (uid_peer[0] == '\0') {
        printf("No available peer found for %s.\n", filename);
        return;
    }

    // Protocol: WHR filename uid_peer
    snprintf(msg, sizeof(msg), "WHR %s %s\n", filename, uid_peer);

    if(send_receive_udp(fd, dsip, dsport, msg, response, sizeof(response)) == 0) {
        if (strncmp(response, "RWH OK ", 7) == 0) {
            char *peer_ip = strtok(response + 7, " \n");
            char *peer_port = strtok(NULL, " \n");
            char *extra_field = strtok(NULL, " \n");

            if (peer_ip != NULL && peer_port != NULL && extra_field == NULL) {
                printf("Peer found: %s:%s\n", peer_ip, peer_port);

                long file_size = 0;
                
                if (download_file(peer_ip, peer_port, filename, &file_size) == 0) {
                    printf("File downloaded successfully: %s (%ld bytes)\n", filename, file_size);
                } else {
                    printf("Failed to download file: %s\n", filename);
                }
            } else {
                printf("No peer available for such resource: %s.\n", filename);
            }
        } else if (strcmp(response, "RWH NOK\n") == 0) {
            printf("No peer or resource available.\n");
        } else if (strcmp(response, "RWH ERR\n") == 0) {
            printf("Syntax error in get.\n");
            printf("Usage: get <filename>\n");
        }
    }
}

void handle_peer_request(int new_peer_fd, const char *uid, const char *dsip, const char *dsport, int *fd, int *session_state) {
    
    char request[128];
    char filename[128];
    char extra[2];

    // Configure socket timeout
    if (set_socket_timeout(new_peer_fd) < 0) {
        perror("Failed to set socket timeout");
        return;
    }

    // Receive GET request from peer
    int n = read_line(new_peer_fd, request, sizeof(request));
    if (n <= 0) {
        printf("Failed to read request from peer.\n");
        write_all(new_peer_fd, "RGT ERR\n", 8);
        return;
    }

    // Validate request
    if (request[n - 1] != '\n' || strncmp(request, "GET ", 4) != 0 || 
        sscanf(request, "%*s %127s %1s", filename, extra) != 1 || 
        !valid_filename(filename)) {

        write_all(new_peer_fd, "RGT ERR\n", 8);
        return;
    }

    // check if user is logged in
    if (*session_state == LOGGED_OUT) {
        printf("User not logged in.\n");
        write_all(new_peer_fd, "RGT NOK\n", 8);
        return;
    }

    // Verify if the file is published and available for download
    if (!is_file_published(filename, uid, dsip, dsport, fd)) {
        printf("File %s is not published or not available for download.\n", filename);
        write_all(new_peer_fd, "RGT NOK\n", 8);
        return;
    }

    // Send requested file to peer
    if (send_file_to_peer(new_peer_fd, filename) < 0) {
        printf("Failed to send file to peer: %s\n", filename);
    } else {
        printf("File %s sent to peer successfully.\n", filename);
    }
}