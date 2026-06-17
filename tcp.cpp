#include "tcp.h"
#include <stdlib.h>
#include <string>
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <nlohmann/json.hpp>
using json = nlohmann::json;

#define BUF_SIZE 10000

void establishConnection(int& cmd_fd, std::string ip_address, int64_t port, bool greeting){
    cmd_fd = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in server_addr_cmd;
    server_addr_cmd.sin_family = AF_INET;
    server_addr_cmd.sin_port = htons(port);
    inet_pton(AF_INET, ip_address.c_str(), &server_addr_cmd.sin_addr);

    if (connect(cmd_fd, (struct sockaddr*)&server_addr_cmd, sizeof(server_addr_cmd)) < 0) {
        close(cmd_fd);
        cmd_fd = -1;
        return;
    }

    if(greeting == true){
        usleep(2000000);

        char greeting_buf[BUF_SIZE];
        int bytes = recv(cmd_fd, greeting_buf, sizeof(greeting_buf) - 1, 0);
        if (bytes > 0) {
            greeting_buf[bytes] = '\0';
            printf("Server Greeting: %s\n", greeting_buf);
        }
    }
}

std::string triggerSerialization(std::string token, bool value){
    json cmd;
    cmd["token"] = token;
    cmd["ral"]["enable"] = value;
    return cmd.dump();
}

std::string genParamSerilization(std::string token, std::string parameter, int64_t value){
    json cmd;
    cmd["token"] = token;
    cmd["ral"][parameter] = value;
    return cmd.dump();
}

std::string parameterSerilization(std::string token, std::string module_type, std::string module_name, std::string parameter, int64_t value){
    json cmd;
    cmd["token"] = token;
    cmd["ral"]["0"][module_type][module_name][parameter] = value;
    return cmd.dump();
}

std::string querySerilization(std::string query){
    json cmd;
    cmd["?"]["!"] = query;
    return cmd.dump();
}

std::string driverSerilization(std::string driver_content){
    json cmd;
    cmd["ral"]["0"][".protocol"] = driver_content;
    return cmd.dump();
}

void sendStringCommand(int& cmd_fd, const std::string& cmd){
    if (cmd_fd < 0) return;
    send(cmd_fd, cmd.c_str(), cmd.size(), 0);
    printf("Sent Command\n");

    std::string buf;
    char chunk[4096];
    while (true) {
        int n = recv(cmd_fd, chunk, sizeof(chunk), 0);
        if (n <= 0) {
            close(cmd_fd);
            cmd_fd = -1;
            break;
        }
        buf.append(chunk, n);
        try {
            json::parse(buf);
            close(cmd_fd);
            cmd_fd = -1;
            break;
        } catch (...) {
            continue;
        }
    }
    if (!buf.empty())
        printf("Response: %s\n", buf.c_str());
}
