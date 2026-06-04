#pragma once
#include <string>
#include <cstdint>

void establishConnection(int& cmd_fd, std::string ip_address, int64_t port, bool greeting);
void sendStringCommand(int& cmd_fd, const std::string& cmd, const std::string& terminator);
 