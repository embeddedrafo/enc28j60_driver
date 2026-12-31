/*
 * Simple HTTP-to-UDP bridge for STM32 + TMC2209 Ethernet Controller.
 * Note: This Web UI wrapper was generated with AI assistance based on my
 * custom binary UDP protocol and Linux C console application.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define HTTP_PORT 8080
#define STM32_IP  "10.10.10.35"
#define STM32_UDP_PORT 5000

static int udp_sock;
static struct sockaddr_in stm32_addr;

static void send_stm32_udp(const uint8_t *data, size_t len) {
    sendto(udp_sock, data, len, 0, (struct sockaddr *)&stm32_addr, sizeof(stm32_addr));
    printf("UDP -> STM32 (%zu bytes): ", len);
    for (size_t i = 0; i < len; i++) printf("%02X ", data[i]);
    printf("\n");
}

static const char *HTML_PAGE =
"HTTP/1.1 200 OK\r\n"
"Content-Type: text/html; charset=UTF-8\r\n"
"Connection: close\r\n\r\n"
"<!DOCTYPE html><html><head><meta charset='utf-8'>"
"<meta name='viewport' content='width=device-width,initial-scale=1'>"
"<title>STM32 TMC2209 Control</title>"
"<style>"
"body{font-family:sans-serif;background:#121212;color:#eee;max-width:480px;margin:20px auto;padding:0 15px;}"
"h2{text-align:center;color:#4fc3f7;}"
".card{background:#1e1e1e;padding:15px;border-radius:10px;margin-bottom:15px;box-shadow:0 2px 6px rgba(0,0,0,0.4);}"
"button{padding:10px 14px;border:none;border-radius:6px;font-size:15px;cursor:pointer;margin:4px;font-weight:bold;}"
".btn-on{background:#2e7d32;color:#fff;} .btn-off{background:#c62828;color:#fff;}"
".btn-act{background:#0277bd;color:#fff;} .btn-warn{background:#ef6c00;color:#fff;}"
"input[type=number],select{padding:8px;border-radius:6px;border:1px solid #444;background:#2c2c2c;color:#fff;width:110px;font-size:15px;}"
"label{display:inline-block;width:130px;}"
"#log{font-family:monospace;font-size:13px;color:#81c784;text-align:center;margin-top:10px;}"
"</style></head><body>"
"<h2>STM32 + TMC2209 Ethernet Panel</h2>"

"<div class='card'><b>Power & Reset</b><br><br>"
"<button class='btn-on' onclick=\"cmd('/cmd?c=1')\">Enable (0x01)</button>"
"<button class='btn-off' onclick=\"cmd('/cmd?c=2')\">Disable / Stop (0x02)</button>"
"<button class='btn-warn' onclick=\"cmd('/cmd?c=12')\">Init Default (0x0C)</button>"
"</div>"

"<div class='card'><b>STEP/DIR Frequency (TIM3)</b><br><br>"
"<label>Freq (16..25000 Hz):</label>"
"<input type='number' id='freq' value='1000' min='0' max='25000'>"
"<button class='btn-act' onclick=\"cmd('/cmd?c=3&v='+document.getElementById('freq').value)\">Set Freq (0x03)</button><br><br>"
"<button class='btn-act' onclick=\"cmd('/cmd?c=8&v=0')\">Dir Normal</button>"
"<button class='btn-act' onclick=\"cmd('/cmd?c=8&v=1')\">Dir Inverted</button>"
"</div>"

"<div class='card'><b>UART Velocity (VACTUAL)</b><br><br>"
"<label>Speed (+/-):</label>"
"<input type='number' id='vact' value='5000'>"
"<button class='btn-act' onclick=\"cmd('/cmd?c=11&v='+document.getElementById('vact').value)\">Set Vactual (0x0B)</button>"
"<button class='btn-off' onclick=\"cmd('/cmd?c=11&v=0')\">Vactual = 0</button>"
"</div>"

"<div class='card'><b>Driver Config</b><br><br>"
"<label>Chopper Mode:</label>"
"<select id='chop'><option value='0'>StealthChop</option><option value='1'>SpreadCycle</option></select>"
"<button class='btn-act' onclick=\"cmd('/cmd?c=9&v='+document.getElementById('chop').value)\">Set (0x09)</button><br><br>"
"<label>Microsteps:</label>"
"<select id='mres'>"
"<option value='0'>1/256</option><option value='1'>1/128</option><option value='2'>1/64</option>"
"<option value='3'>1/32</option><option value='4' selected>1/16</option><option value='5'>1/8</option>"
"<option value='6'>1/4</option><option value='7'>1/2</option><option value='8'>Fullstep</option>"
"</select>"
"<button class='btn-act' onclick=\"cmd('/cmd?c=10&v='+document.getElementById('mres').value)\">Set (0x0A)</button><br><br>"
"<label>IHOLD / IRUN (mA):</label>"
"<input type='number' id='ih' value='550' style='width:65px'> / "
"<input type='number' id='ir' value='1100' style='width:65px'>"
"<button class='btn-act' onclick=\"cmd('/cmd?c=4&ih='+document.getElementById('ih').value+'&ir='+document.getElementById('ir').value)\">Set (0x04)</button>"
"</div>"

"<div id='log'>Ready</div>"
"<script>"
"function cmd(url){fetch(url).then(r=>r.text()).then(t=>document.getElementById('log').innerText=t);}"
"</script></body></html>";

static int get_param(const char *query, const char *key, int *out_val) {
    char pattern[32];
    snprintf(pattern, sizeof(pattern), "%s=", key);
    const char *p = strstr(query, pattern);
    if (!p) return 0;
    *out_val = atoi(p + strlen(pattern));
    return 1;
}

static void handle_command(const char *url) {
    int c = 0, v = 0, ih = 550, ir = 1100;
    if (!get_param(url, "c", &c)) return;

    switch (c) {
        case 1: { uint8_t m[] = {0x01}; send_stm32_udp(m, sizeof(m)); break; }
        case 2: { uint8_t m[] = {0x02}; send_stm32_udp(m, sizeof(m)); break; }
        case 3: {
            if (get_param(url, "v", &v)) {
                uint16_t f = (uint16_t)v;
                uint8_t m[] = {0x03, (f >> 8) & 0xFF, f & 0xFF};
                send_stm32_udp(m, sizeof(m));
            }
            break;
        }
        case 4: {
            get_param(url, "ih", &ih);
            get_param(url, "ir", &ir);
            uint16_t h = (uint16_t)ih, r = (uint16_t)ir;
            uint8_t m[] = {0x04, (h >> 8) & 0xFF, h & 0xFF, (r >> 8) & 0xFF, r & 0xFF, 6};
            send_stm32_udp(m, sizeof(m));
            break;
        }
        case 8: {
            if (get_param(url, "v", &v)) {
                uint8_t m[] = {0x08, (uint8_t)v};
                send_stm32_udp(m, sizeof(m));
            }
            break;
        }
        case 9: {
            if (get_param(url, "v", &v)) {
                uint8_t m[] = {0x09, (uint8_t)v};
                send_stm32_udp(m, sizeof(m));
            }
            break;
        }
        case 10: {
            if (get_param(url, "v", &v)) {
                uint8_t m[] = {0x0A, (uint8_t)v, 1};
                send_stm32_udp(m, sizeof(m));
            }
            break;
        }
        case 11: {
            if (get_param(url, "v", &v)) {
                int32_t sp = (int32_t)v;
                uint8_t m[] = {0x0B, (sp >> 24) & 0xFF, (sp >> 16) & 0xFF, (sp >> 8) & 0xFF, sp & 0xFF};
                send_stm32_udp(m, sizeof(m));
            }
            break;
        }
        case 12: { uint8_t m[] = {0x0C}; send_stm32_udp(m, sizeof(m)); break; }
    }
}

int main(void) {
    
    udp_sock = socket(AF_INET, SOCK_DGRAM, 0);
    memset(&stm32_addr, 0, sizeof(stm32_addr));
    stm32_addr.sin_family = AF_INET;
    stm32_addr.sin_port = htons(STM32_UDP_PORT);
    inet_pton(AF_INET, STM32_IP, &stm32_addr.sin_addr);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in srv_addr = {0};
    srv_addr.sin_family = AF_INET;
    srv_addr.sin_addr.s_addr = INADDR_ANY;
    srv_addr.sin_port = htons(HTTP_PORT);

    if (bind(server_fd, (struct sockaddr *)&srv_addr, sizeof(srv_addr)) < 0) {
        perror("bind failed");
        return 1;
    }
    listen(server_fd, 10);

    printf("Web Server running on http://localhost:%d -> STM32 (%s:%d)\n",
           HTTP_PORT, STM32_IP, STM32_UDP_PORT);

    char buf[2048];
    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) continue;

        ssize_t n = read(client_fd, buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = '\0';
            if (strncmp(buf, "GET /cmd?", 9) == 0) {
                char *end = strchr(buf + 4, ' ');
                if (end) *end = '\0';
                handle_command(buf + 4);

                const char *ok_resp =
                    "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\nCommand sent to STM32!";
                write(client_fd, ok_resp, strlen(ok_resp));
            } else {
                write(client_fd, HTML_PAGE, strlen(HTML_PAGE));
            }
        }
        close(client_fd);
    }

    close(server_fd);
    close(udp_sock);
    return 0;
}
