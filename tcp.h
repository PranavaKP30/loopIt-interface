#pragma once
#include <string>
#include <cstdint>

void establishConnection(int& cmd_fd, std::string ip_address, int64_t port, bool greeting);
std::string parameterSerilization(std::string token, std::string module_type, std::string module_name, std::string parameter, int64_t value);
std::string querySerilization(std::string query);
std::string driverSerilization(std::string driver_content);
void sendStringCommand(int& cmd_fd, const std::string& cmd);
std::string triggerSerialization(std::string token, bool value);
std::string genParamSerilization(std::string token, std::string parameter, int64_t value);
