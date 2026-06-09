#pragma once
#include <string>
#include <vector>
#include <mutex>
#include <atomic>
#include <memory>
#include <unistd.h>
#include <pthread.h>
#include <unordered_map>
#include <rtxi/widgets.hpp>
#include <rtxi/rtos.hpp>
#include <lsl_cpp.h>
#include "tcp.h"

class QGroupBox;
class QLineEdit;
class QWidget;
class QVBoxLayout;
class QLabel;
class QComboBox;
class QPushButton;

namespace loopit_client
{  

constexpr std::string_view MODULE_NAME = "loopit-client";

enum PARAMETER : Widgets::Variable::Id
{
};

inline std::vector<Widgets::Variable::Info> get_default_vars()
{
  return {
  };
}

inline std::vector<IO::channel_t> get_default_channels()
{
  return { //figure out better naming
      {"Stream Data 1", "Data stream for stream 1", IO::OUTPUT},
      {"Stream Data 2", "Data stream for stream 2", IO::OUTPUT},
      {"Stream Data 3", "Data stream for stream 3", IO::OUTPUT},
      {"Stream Data 4", "Data stream for stream 4", IO::OUTPUT},
      {"Stream Data 5", "Data stream for stream 5", IO::OUTPUT},
      {"Stream Data 6", "Data stream for stream 6", IO::OUTPUT},
      {"Stream Data 7", "Data stream for stream 7", IO::OUTPUT},
      {"Stream Data 8", "Data stream for stream 8", IO::OUTPUT},
      {"Stream Data 9", "Data stream for stream 9", IO::OUTPUT},
      {"Stream Data 10", "Data stream for stream 10", IO::OUTPUT}
  };
}

struct ParamDef {
  const char* label;
  const char* default_value;
  const char* placeholder;
};

using ParamList = std::vector<ParamDef>;
using Registry  = std::unordered_map<std::string, ParamList>;

static const Registry INPUT_PARAMS = {
  {"EEG", {
    {"Channel selection",  "1-8",  "e.g. 1-8"},
    {"Sampling rate",      "250",  "e.g. 250"},
    {"Reference electrode","Cz",   "e.g. Cz"},
  }}
};

static const Registry COMPUTE_PARAMS = {
  {"iAPF + alpha phase", {
    {"Frequency band bounds",  "8-12", "e.g. 8-12"},
    {"Extraction window length","60",  "e.g. 60 (seconds)"},
    {"Target phase",           "0",   "e.g. 0 (degrees)"},
    {"Phase offset",           "0",   "e.g. 0 (degrees)"},
    {"Stimulation Condition",  "in-phase",  "e.g. in-phase, anti-phase" }
  }}
};

static const Registry OUTPUT_PARAMS = {
  {"tACS", {
    {"Amplitude",    "1",    "e.g. 1 (mA)"},
    {"Duration",     "1000", "e.g. 1000 (ms)"},
    {"Fade-in time", "100",  "e.g. 100 (ms)"},
    {"Fade-out time","100",  "e.g. 100 (ms)"},
    {"Fade type",    "linear",   "e.g. linear"}
  }}
};


class Panel : public Widgets::Panel
{
  Q_OBJECT
public:
  Panel(QMainWindow* main_window, Event::Manager* ev_manager);
  void modify() override;

private:
  void rebuildParams(QWidget*& container, QVBoxLayout* parent_layout,
                     const std::string& module_id, const Registry& registry);

  // mode
  QComboBox* mode_select = nullptr;
  QGroupBox* query_group = nullptr;
  QLineEdit* query_edit = nullptr;
  QGroupBox* deploy_group = nullptr;
  QLabel*    deploy_path_label = nullptr;
  std::string deploy_path = "";

  QGroupBox* listener_group = nullptr;
  QLineEdit* ip_line_edit = nullptr;
  QLineEdit* port_cmd_line_edit = nullptr;
  QLineEdit* name_line_edit = nullptr;
  QLineEdit* token_line_edit = nullptr;

  // input
  QGroupBox* input_group = nullptr;
  QComboBox* input_module_select = nullptr;
  QWidget*   input_params = nullptr;

  // compute
  QGroupBox* compute_group = nullptr;
  QComboBox* compute_module_select = nullptr;
  QWidget*   compute_params = nullptr;

  // output
  QGroupBox* output_group = nullptr;
  QComboBox* output_module_select = nullptr;
  QWidget*   output_params = nullptr;

  //storage
  std::unordered_map<std::string, std::string> input_values;
  std::unordered_map<std::string, std::string> compute_values;
  std::unordered_map<std::string, std::string> output_values;

  std::string input_module = "";
  std::string compute_module = "";
  std::string output_module = "";

  std::string new_ip = "";
  uint64_t new_port_cmd = 0;
  std::string new_token = "";

};

class Plugin;

class Component : public Widgets::Component
{
public:
  explicit Component(Widgets::Plugin* hplugin);
  ~Component();
  void execute() override;

private:
  static void* thread_bridge(void* arg);
  void recieveData();
  static constexpr int MAX_CHANNELS = 10;

  pthread_t thread_id = 0;
  std::atomic<bool> thread_running{true};
  std::atomic<float> latest_frame[MAX_CHANNELS];
};

class Plugin : public Widgets::Plugin
{
public:
  explicit Plugin(Event::Manager* ev_manager);
  ~Plugin() { if (cmd_fd >= 0) close(cmd_fd); }

  std::shared_ptr<lsl::stream_inlet> getInlet() const {
    std::lock_guard<std::mutex> lock(inlet_mutex_);
    return inlet_;
  }
  int getNumberOfActiveStreams() const { return number_of_active_streams; }

  void setStreamName(const std::string& name) { stream_name = name; }
  void setStreams() {
    streams = lsl::resolve_stream("name", stream_name, 1, 5.0);
    std::lock_guard<std::mutex> lock(inlet_mutex_);
    if (!streams.empty())
      inlet_ = std::make_shared<lsl::stream_inlet>(streams[0]);
  }
  void setNumberOfActiveStreams(int count) { number_of_active_streams = count; }

  void connectToCmdPort(std::string new_ip, int64_t new_port){
    if (new_ip != this->current_ip || new_port != this->current_port_cmd || this->cmd_fd == -1) {
      if(this->cmd_fd != -1) close(this->cmd_fd);

      this->current_ip = new_ip;
      this->current_port_cmd = new_port;
      establishConnection(this->cmd_fd, this->current_ip,  this->current_port_cmd, true);
    }
  }

  void sendParameters(const std::string& token, const std::unordered_map<std::string, std::string>& input_values,
                   const std::unordered_map<std::string, std::string>& compute_values,
                   const std::unordered_map<std::string, std::string>& output_values,
                   const std::string& input_module = "",
                   const std::string& compute_module = "",
                   const std::string& output_module = "") {
    for(const auto& [key, value] : input_values){ 
      std::string cmd = parameterSerilization(token, input_module, key, value);
      sendStringCommand(this->cmd_fd, cmd);
    }
    for(const auto& [key, value] : compute_values){ 
      std::string cmd = parameterSerilization(token, compute_module, key, value);
      sendStringCommand(this->cmd_fd, cmd);
    }
    for(const auto& [key, value] : output_values){
      std::string cmd = parameterSerilization(token, output_module, key, value);
      sendStringCommand(this->cmd_fd, cmd);
    }
  }

  void sendQuery(const std::string& query){
    std::string cmd = querySerilization(query);
    sendStringCommand(this->cmd_fd, cmd);
  }

  void sendDriver(const std::string& driver_content){
    std::string cmd = driverSerilization(driver_content);
    sendStringCommand(this->cmd_fd, cmd);
  }

private:
  std::string stream_name = "";
  std::vector<lsl::stream_info> streams;
  std::shared_ptr<lsl::stream_inlet> inlet_;
  mutable std::mutex inlet_mutex_;
  int number_of_active_streams = 0;

  int cmd_fd = -1;
  std::string current_ip = "";
  int64_t current_port_cmd = 0;

};

}  // namespace loopit_client
