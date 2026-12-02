#include "net_common.h"
#include <iostream>
#include <cerrno>

namespace net {

int create_tcp_socket() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) perror("socket failed");
    return sock;
}

bool send_string(int sock, const std::string& msg) {
    std::string data = msg + "\n";
    size_t total_sent = 0;
    while (total_sent < data.size()) {
        ssize_t sent = send(sock, data.c_str() + total_sent, data.size() - total_sent, 0);
        if (sent < 0) {
            if (errno == EINTR) continue;
            perror("send failed");
            return false;
        }
        total_sent += sent;
    }
    return true;
}

bool recv_string(int sock, std::string& out_msg) {
    out_msg.clear();
    char ch;
    while (true) {
        ssize_t bytes = recv(sock, &ch, 1, 0);
        if (bytes < 0) {
            if (errno == EINTR) continue;
            perror("recv failed");
            return false;
        }
        if (bytes == 0) return false;
        if (ch == '\n') break;
        out_msg += ch;
    }
    return true;
}

}