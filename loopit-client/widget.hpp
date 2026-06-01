#pragma once
#include <string>
#include <vector>
#include <mutex>
#include <atomic>
#include <memory>
#include <rtxi/widgets.hpp>
#include <rtxi/rtos.hpp>
#include <unistd.h>
#include <pthread.h>
#include <lsl_cpp.h>

class QGroupBox;
class QLineEdit;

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

class Panel : public Widgets::Panel
{
  Q_OBJECT
public:
  Panel(QMainWindow* main_window, Event::Manager* ev_manager);
  void modify() override;

private:
  QGroupBox* listener_group = nullptr;
  QLineEdit* name_line_edit = nullptr;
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

  std::shared_ptr<lsl::stream_inlet> getInlet() const {
    std::lock_guard<std::mutex> lock(inlet_mutex_);
    return inlet_;
  }
  int getChannelCount() const {
    return streams.empty() ? 0 : streams[0].channel_count();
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

private:
  std::string stream_name = "";
  std::vector<lsl::stream_info> streams;
  std::shared_ptr<lsl::stream_inlet> inlet_;
  mutable std::mutex inlet_mutex_;
  int number_of_active_streams = 0;
};

}  // namespace loopit_client
