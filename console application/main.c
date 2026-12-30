#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif

#define IP_ADDRES "10.10.10.35"
#define UDP_PORT  5000

// sendto(sock, freq_msg, sizeof(freq_msg), 0, (struct sockaddr *)&addr, sizeof(addr));

void send_udp_packet(int sock, struct sockaddr_in *addr, const uint8_t *data, size_t len) {
    sendto(sock, data, len, 0, (struct sockaddr *)addr, sizeof(*addr));
    printf("UDP packet sent (%zu bytes)!\n\n", len);
}

int main(void) {

    #ifdef _WIN32
        WSADATA wsa;

        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            printf("WSAStartup failed!\n");
            return 1;
        }
        #endif

        int sock = socket(AF_INET, SOCK_DGRAM, 0);

        if (sock == -1) {
            perror("socket");
            return 1;
        }

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(UDP_PORT); 
    inet_pton(AF_INET, IP_ADDRES , &addr.sin_addr);

    // // int32_t sp = 5000;
    // // uint8_t speed[4] = { (sp >> 24) & 0xFF, (sp >> 16) & 0xFF, (sp >> 8) & 0xFF, sp & 0xFF };
    // // uint8_t msg[] = {0x03, speed[0], speed[1], speed[2], speed[3]};

    //     // uint8_t msg[] = {0x02};
    // // uint8_t msg[] = {0x05, 0};

    int cmd;
    int mode;
    int shaft;
    int frequency;
    int ihold_current;
    int irun_current;
    int ihold_delay;
    int intpol;
    int microstep;
    int32_t vactual;

    while (1)
    {
        printf("1.  Enable Motor\n"
               "2.  Disable Motor\n"
               "3.  Set Frequency\n"
               "4.  Set Current\n"
               "5.  Set Ihold_Delay\n"
               "6.  Set Irun\n"
               "7.  Set Ihold\n"
               "8.  Inverse Direction (for STEP/DIR mode)\n"
               "9.  Set Chopper_Mode\n"
               "10. Set Microsteps\n"
               "11. Set Vactual (+/- speed)\n"
               "12. Init_Default\n"
               "Enter '0' to exit\n");
            
        printf("\nChoose a Command: ");
        
        if (scanf("%d", &cmd) != 1) {
            while (getchar() != '\n');
            printf("\nInvalid input. Please enter a number.\n\n");
            continue;
        }

        switch (cmd) {
            case 1: {
                uint8_t ebable[1] = {0x01};
                send_udp_packet(sock, &addr, ebable, sizeof(ebable));
                break;
            }
            case 2: {
                uint8_t disable[1] = {0x02};
                send_udp_packet(sock, &addr, disable, sizeof(disable));
                break;
            }
            case 3: {
                printf("Enter frequency (Hz): ");
                scanf("%d", &frequency);
                uint8_t freq_msg[3] = {0x03, (frequency >> 8) & 0xFF, frequency & 0xFF};
                send_udp_packet(sock, &addr, freq_msg, sizeof(freq_msg));
                break;
            }
            case 4: {
                printf("Enter Ihold Current: ");
                scanf("%d", &ihold_current);
                printf("Enter Irun Current: ");
                scanf("%d", &irun_current);
                printf("Enter Ihold_Delay Current: ");
                scanf("%d", &ihold_delay);
                uint8_t set_current_msg[6] = {0x04, (ihold_current >> 8) & 0xFF, ihold_current & 0xFF,
                                                    (irun_current >> 8)  & 0xFF, irun_current  & 0xFF,
                                                    (ihold_delay & 0xFF)};
                send_udp_packet(sock, &addr, set_current_msg, sizeof(set_current_msg));
                break;
            }
            case 5: {
                printf("Enter Ihold_Delay Current: ");
                scanf("%d", &ihold_delay);
                uint8_t ihold_delay_msg[3] = {0x05, (ihold_delay >> 8) & 0xFF, ihold_delay & 0xFF};
                send_udp_packet(sock, &addr, ihold_delay_msg, sizeof(ihold_delay_msg));
                break;
            }
            case 6: {
                printf("Enter Irun Current: ");
                scanf("%d", &irun_current);
                uint8_t irun_current_msg[3] = {0x06, (irun_current >> 8) & 0xFF, irun_current & 0xFF};
                send_udp_packet(sock, &addr, irun_current_msg, sizeof(irun_current_msg));
                break;
            }
            case 7: {
                printf("Enter Ihold Current: ");
                scanf("%d", &ihold_current);
                uint8_t ihold_current_msg[3] = {0x07, (ihold_current >> 8) & 0xFF, ihold_current & 0xFF};
                send_udp_packet(sock, &addr, ihold_current_msg, sizeof(ihold_current_msg));
                break;
            }
            case 8: {
                printf("1. TMC2209_SHAFT_NORMAL\n"
                       "2. TMC2209_SHAFT_INVERTED\n\n");
                printf("\nChoose a Shaft: ");
                scanf("%d", &shaft);
                switch (shaft) {
                case 1: {
                    uint8_t shaft_normal[2] = {0x08, 0x00};
                    send_udp_packet(sock, &addr, shaft_normal, sizeof(shaft_normal));
                    break;
                }
                case 2: {
                    uint8_t shaft_inverted[2] = {0x08, 0x01};
                    send_udp_packet(sock, &addr, shaft_inverted, sizeof(shaft_inverted));
                    break;
                }
                default: {
                    printf("Invalid choice. Please try again\n\n");
                    break;
                }
                }
                break;
            }
            case 9: {
                printf("1. TMC2209_MODE_STEALTHCHOP\n"
                       "2. TMC2209_MODE_SPREADCYCLE\n\n");
                printf("\nChoose a Mode: ");
                scanf("%d", &mode);
                switch (mode)
                {
                case 1: {
                    uint8_t mode_stealthchop[2] = {0x09, 0x00};
                    send_udp_packet(sock, &addr, mode_stealthchop, sizeof(mode_stealthchop));
                    break;
                }
                case 2: {
                    uint8_t mode_spreadcycle[2] = {0x09, 0x01};
                    send_udp_packet(sock, &addr, mode_spreadcycle, sizeof(mode_spreadcycle));
                    break;
                }
                default: {
                    printf("Invalid choice. Please try again\n\n");
                    break;
                }
                }
                break;
            }
            case 10: {
                printf("1. TMC2209_INTPOL_DISABLE\n"
                       "2. TMC2209_INTPOL_ENABLE\n\n");
                printf("Choose a Mode: ");
                scanf("%d", &intpol);

                if (intpol != 1 && intpol != 2)
                {
                    printf("\nInvalid choice. Please try again\n\n");
                    break;
                }

                intpol--;

                printf("1.TMC2209_MICROSTEP_256\n"
                       "2.TMC2209_MICROSTEP_128\n"
                       "3.TMC2209_MICROSTEP_64\n"
                       "4.TMC2209_MICROSTEP_32\n"
                       "5.TMC2209_MICROSTEP_16\n"
                       "6.TMC2209_MICROSTEP_8\n"
                       "7.TMC2209_MICROSTEP_4\n"
                       "8.TMC2209_MICROSTEP_2\n"
                       "9.TMC2209_MICROSTEP_FULLSTEP\n");
                printf("Choose a Microstep: ");
                scanf("%d", &microstep);
                if (microstep < 1 || microstep > 9) {
                    printf("\nInvalid choice. Please try again\n\n");
                    break;
                }
                uint8_t microstep_msg[3] = {0x0A, (uint8_t)(microstep - 1), (uint8_t)intpol};
                send_udp_packet(sock, &addr, microstep_msg, sizeof(microstep_msg));
                break;
            }
            case 11: {
                printf("Enter VACTUAL speed: ");
                scanf("%d", &vactual);
                uint8_t vacaltul_msg[5] = {0x0B, (vactual >> 24) & 0xFF, (vactual >> 16) & 0xFF, (vactual >> 8) & 0xFF, vactual & 0xFF};
                send_udp_packet(sock, &addr, vacaltul_msg, sizeof(vacaltul_msg));
                break;
            }
            case 12: {
                uint8_t init_default[] = {0x0C};
                send_udp_packet(sock, &addr, init_default, sizeof(init_default));
                break;
            }
            case 0: {
                #ifdef _WIN32
                closesocket(sock);
                WSACleanup();
                #else
                close(sock);
                #endif
                return 0;
            }
            default: {
                printf("\nInvalid choice. Please try again\n\n");
                break;
            }        
        }
    }
}