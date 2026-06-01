#include "widget.hpp"
#include <unistd.h>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <pthread.h>
#include <lsl_cpp.h>


loopit_client::Plugin::Plugin(Event::Manager* ev_manager)
    : Widgets::Plugin(ev_manager, std::string(loopit_client::MODULE_NAME))
{
}

loopit_client::Panel::Panel(QMainWindow* main_window, Event::Manager* ev_manager)
    : Widgets::Panel(std::string(loopit_client::MODULE_NAME), main_window, ev_manager)
{
  setWhatsThis("loopit-client Plugin");
  createGUI(loopit_client::get_default_vars(), {});

  auto* root_layout = qobject_cast<QVBoxLayout*>(this->layout());

  listener_group = new QGroupBox("Listener Settings", this);
  auto* listener_layout = new QHBoxLayout(listener_group);
  name_line_edit = new QLineEdit("neuroConn-LoopIT-v2.1.0", listener_group);
  name_line_edit->setPlaceholderText("e.g. neuroConn-LoopIT-v2.1.0");
  listener_layout->addWidget(name_line_edit);
  listener_group->setVisible(true);
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, listener_group);

  resizeMe();
}

void loopit_client::Panel::modify()
{
  std::string stream_name = name_line_edit->text().toStdString();

  auto* plugin = dynamic_cast<loopit_client::Plugin*>(this->getHostPlugin());
  plugin->setStreamName(stream_name);
  plugin->setStreams();
  plugin->setNumberOfActiveStreams(2); //dynamically change this based on driver selection by user

  Widgets::Panel::modify();
}

loopit_client::Component::Component(Widgets::Plugin* hplugin)
    : Widgets::Component(hplugin,
                         std::string(loopit_client::MODULE_NAME),
                         loopit_client::get_default_channels(),
                         loopit_client::get_default_vars())
{
  pthread_create(&thread_id, NULL, &Component::thread_bridge, this);
}

loopit_client::Component::~Component(){
  thread_running = false;
  pthread_join(thread_id, NULL);
}

void* loopit_client::Component::thread_bridge(void* arg){
  Component* comp = static_cast<Component*>(arg);
  comp->recieveData();
  return NULL;
}

void loopit_client::Component::recieveData(){
  auto* plugin = dynamic_cast<loopit_client::Plugin*>(this->getHostPlugin());
  if (!plugin) return;

  std::vector<float> sample;

  while (thread_running) {
    auto inlet = plugin->getInlet();
    if (!inlet) {
      usleep(10000);
      continue;
    }

    double ts = 0.0;
    try {
      ts = inlet->pull_sample(sample, 0.1);
      if (ts == 0.0) continue;
    } catch (const std::exception&) {
      usleep(10000);
      continue;
    }

    int n = std::min(static_cast<int>(sample.size()), MAX_CHANNELS);
    for (int i = 0; i < n; ++i)
      latest_frame[i].store(sample[i], std::memory_order_relaxed);
  }
}

void loopit_client::Component::execute()
{
  auto* plugin = dynamic_cast<loopit_client::Plugin*>(this->getHostPlugin());
  switch (this->getState()) {
    case RT::State::EXEC:
    {
      int n = std::min(plugin->getChannelCount(), plugin->getNumberOfActiveStreams());
      for (int i = 0; i < n; ++i)
        writeoutput(i, static_cast<double>(latest_frame[i].load(std::memory_order_relaxed)));
      break;
    }
    case RT::State::INIT:{
      for (int i = 0; i < MAX_CHANNELS; ++i) latest_frame[i].store(0.0f);
      this->setState(RT::State::EXEC);
      break;
    }
    case RT::State::MODIFY:
    {
      for (int i = 0; i < MAX_CHANNELS; ++i) latest_frame[i].store(0.0f);
      this->setState(RT::State::EXEC);
      break;
    }
    case RT::State::PAUSE:
    {
      for (int i = 0; i < MAX_CHANNELS; ++i) latest_frame[i].store(0.0f);
      break;
    }
    case RT::State::UNPAUSE:
    {
      this->setState(RT::State::INIT);
      break;
    }
    default:
      break;
  }
}

///////// DO NOT MODIFY BELOW //////////
// The exception is if your plugin is not going to need real-time functionality. 
// For this case just replace the craeteRTXIComponent return type to nullptr. RTXI
// will automatically handle that case and won't attach a component to the real
// time thread for your plugin.

std::unique_ptr<Widgets::Plugin> createRTXIPlugin(Event::Manager* ev_manager)
{
  return std::make_unique<loopit_client::Plugin>(ev_manager);
}

Widgets::Panel* createRTXIPanel(QMainWindow* main_window,
                                Event::Manager* ev_manager)
{
  return new loopit_client::Panel(main_window, ev_manager);
}

std::unique_ptr<Widgets::Component> createRTXIComponent(
    Widgets::Plugin* host_plugin)
{
  return std::make_unique<loopit_client::Component>(host_plugin);
}

Widgets::FactoryMethods fact;

extern "C"
{
Widgets::FactoryMethods* getFactories()
{
  fact.createPanel = &createRTXIPanel;
  fact.createComponent = &createRTXIComponent;
  fact.createPlugin = &createRTXIPlugin;
  return &fact;
}
};

//////////// END //////////////////////