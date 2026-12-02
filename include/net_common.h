#pragma once
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

namespace net {
    int create_tcp_socket();
    bool send_string(int sock, const std::string& msg);
    bool recv_string(int sock, std::string& out_msg);
}