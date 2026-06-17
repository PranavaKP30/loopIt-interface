#include "widget.hpp"
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QWidget>
#include <QPushButton>
#include <QFileDialog>
#include <QRegularExpressionValidator>
#include <QIntValidator>
#include <fstream>

void loopit_client::Panel::rebuildParams(QWidget*& container, QVBoxLayout* parent_layout,
                                         const std::string& module_id, const Registry& registry)
{
  delete container;
  container = new QWidget();
  auto* form = new QFormLayout(container);
  form->setContentsMargins(0, 0, 0, 0);

  auto it = registry.find(module_id);
  if (it != registry.end()) {
    for (const auto& p : it->second) {
      auto* edit = new QLineEdit(QString::number(p.default_value), container);
      edit->setObjectName(p.label);
      edit->setPlaceholderText(p.placeholder);
      form->addRow(p.label, edit);
    }
  }
  parent_layout->addWidget(container);
}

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

  auto* net_group = new QGroupBox("Network Settings", this);
  auto* net_layout = new QGridLayout(net_group);
  ip_line_edit = new QLineEdit("10.75.14.188", net_group);
  ip_line_edit->setValidator(new QRegularExpressionValidator(
      QRegularExpression(
          R"(^((25[0-5]|2[0-4]\d|[01]?\d\d?)\.){3}(25[0-5]|2[0-4]\d|[01]?\d\d?)$)"),
      ip_line_edit));
  ip_line_edit->setPlaceholderText("e.g. 10.75.14.188");
  net_layout->addWidget(ip_line_edit);
  port_cmd_line_edit = new QLineEdit("1219", net_group);
  port_cmd_line_edit->setPlaceholderText("1219");
  port_cmd_line_edit->setValidator(new QIntValidator(1, 65535, port_cmd_line_edit));
  net_layout->addWidget(port_cmd_line_edit);
  token_line_edit = new QLineEdit("12345", net_group);
  token_line_edit->setPlaceholderText("12345");
  net_layout->addWidget(token_line_edit);
  net_group->setVisible(true);
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, net_group);

  auto* mode_group = new QGroupBox("Mode", this);
  auto* mode_layout = new QHBoxLayout(mode_group);
  mode_layout->addWidget(new QLabel("Mode:", mode_group));
  mode_select = new QComboBox(mode_group);
  mode_select->addItem("Query");
  mode_select->addItem("Parameterization");
  mode_select->addItem("Driver Deployment");
  mode_layout->addWidget(mode_select);
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, mode_group);

  query_group = new QGroupBox("Query", this);
  auto* query_layout = new QHBoxLayout(query_group);
  query_edit = new QLineEdit(query_group);
  query_edit->setPlaceholderText("conf or sockets");
  query_layout->addWidget(query_edit);
  query_group->setVisible(false);
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, query_group);

  param_type_group = new QGroupBox("Component", this);
  auto* param_type_layout = new QHBoxLayout(param_type_group);
  param_select = new QComboBox(param_type_group);
  param_select->addItem("General");
  param_select->addItem("Input");
  param_select->addItem("Compute");
  param_select->addItem("Output");
  param_type_layout->addWidget(param_select);
  param_type_group->setVisible(false);
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, param_type_group);

  gen_group = new QGroupBox("General Settings", this);
  auto* gen_vbox = new QVBoxLayout(gen_group);
  auto* gen_module_row = new QWidget(gen_group);
  auto* gen_module_hbox = new QHBoxLayout(gen_module_row);
  gen_module_hbox->setContentsMargins(0, 0, 0, 0);
  gen_module_hbox->addWidget(new QLabel("Module:", gen_module_row));
  gen_module_select = new QComboBox(gen_module_row);
  gen_module_select->addItem("general");
  gen_module_hbox->addWidget(gen_module_select);
  gen_vbox->addWidget(gen_module_row);
  rebuildParams(gen_params, gen_vbox, gen_module_select->currentText().toStdString(), GEN_PARAMS);
  connect(gen_module_select, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
    [this, gen_vbox](int) {
      rebuildParams(gen_params, gen_vbox, gen_module_select->currentText().toStdString(), GEN_PARAMS);
    });
  gen_group->setVisible(false);
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, gen_group);

  input_group = new QGroupBox("Input Settings", this);
  auto* input_vbox = new QVBoxLayout(input_group);
  auto* input_module_row = new QWidget(input_group);
  auto* input_module_hbox = new QHBoxLayout(input_module_row);
  input_module_hbox->setContentsMargins(0, 0, 0, 0);
  input_module_hbox->addWidget(new QLabel("Module:", input_module_row));
  input_module_select = new QComboBox(input_module_row);
  input_module_select->addItem("eeg");
  input_module_hbox->addWidget(input_module_select);
  input_vbox->addWidget(input_module_row);
  rebuildParams(input_params, input_vbox, input_module_select->currentText().toStdString(), INPUT_PARAMS);
  connect(input_module_select, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
    [this, input_vbox](int) {
      rebuildParams(input_params, input_vbox, input_module_select->currentText().toStdString(), INPUT_PARAMS);
    });
  input_group->setVisible(false);
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, input_group);

  compute_group = new QGroupBox("Compute Settings", this);
  auto* compute_vbox = new QVBoxLayout(compute_group);
  auto* compute_module_row = new QWidget(compute_group);
  auto* compute_module_hbox = new QHBoxLayout(compute_module_row);
  compute_module_hbox->setContentsMargins(0, 0, 0, 0);
  compute_module_hbox->addWidget(new QLabel("Module:", compute_module_row));
  compute_module_select = new QComboBox(compute_module_row);
  compute_module_select->addItem("iapf_alpha_phase_and_power");
  compute_module_hbox->addWidget(compute_module_select);
  compute_vbox->addWidget(compute_module_row);
  rebuildParams(compute_params, compute_vbox, compute_module_select->currentText().toStdString(), COMPUTE_PARAMS);
  connect(compute_module_select, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
    [this, compute_vbox](int) {
      rebuildParams(compute_params, compute_vbox, compute_module_select->currentText().toStdString(), COMPUTE_PARAMS);
    });
  compute_group->setVisible(false);
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, compute_group);

  output_group = new QGroupBox("Output Settings", this);
  auto* output_vbox = new QVBoxLayout(output_group);
  auto* output_module_row = new QWidget(output_group);
  auto* output_module_hbox = new QHBoxLayout(output_module_row);
  output_module_hbox->setContentsMargins(0, 0, 0, 0);
  output_module_hbox->addWidget(new QLabel("Module:", output_module_row));
  output_module_select = new QComboBox(output_module_row);
  output_module_select->addItem("tacs");
  output_module_hbox->addWidget(output_module_select);
  output_vbox->addWidget(output_module_row);
  rebuildParams(output_params, output_vbox, output_module_select->currentText().toStdString(), OUTPUT_PARAMS);
  connect(output_module_select, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
    [this, output_vbox](int) {
      rebuildParams(output_params, output_vbox, output_module_select->currentText().toStdString(), OUTPUT_PARAMS);
    });
  output_group->setVisible(false);
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, output_group);

  deploy_group = new QGroupBox("Driver Deployment and Usage", this);
  auto* deploy_layout = new QHBoxLayout(deploy_group);
  deploy_path_label = new QLabel("No file selected", deploy_group);
  auto* browse_btn = new QPushButton("Browse...", deploy_group);
  auto* start_btn = new QPushButton("Start Experiment", deploy_group);
  auto* end_btn = new QPushButton("End Experiment", deploy_group);
  deploy_layout->addWidget(deploy_path_label);
  deploy_layout->addWidget(browse_btn);
  deploy_layout->addWidget(start_btn);
  deploy_layout->addWidget(end_btn);
  deploy_group->setVisible(false);
  connect(browse_btn, &QPushButton::clicked, this, [this]() {
    QString path = QFileDialog::getOpenFileName(this, "Select Driver File");
    if (!path.isEmpty()) {
      deploy_path = path.toStdString();
      deploy_path_label->setText(path);
    }
  });
  connect(start_btn, &QPushButton::clicked, this, [this](){
    auto* p = dynamic_cast<loopit_client::Plugin*>(this->getHostPlugin());
    if (!p) return;
    p->connectToCmdPort(ip_line_edit->text().toStdString(), port_cmd_line_edit->text().toLongLong());
    p->sendTrigger(token_line_edit->text().toStdString(), true);
  });
  connect(end_btn, &QPushButton::clicked, this, [this](){
    auto* p = dynamic_cast<loopit_client::Plugin*>(this->getHostPlugin());
    if (!p) return;
    p->connectToCmdPort(ip_line_edit->text().toStdString(), port_cmd_line_edit->text().toLongLong());
    p->sendTrigger(token_line_edit->text().toStdString(), false);
  });
  if (root_layout) root_layout->insertWidget(root_layout->count() - 1, deploy_group);

  connect(mode_select, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
    [this](int idx) {
      query_group->setVisible(idx == 0);
      param_type_group->setVisible(idx == 1);
      int sub = param_select->currentIndex();
      gen_group->setVisible(idx == 1 && sub == 0);
      input_group->setVisible(idx == 1 && sub == 1);
      compute_group->setVisible(idx == 1 && sub == 2);
      output_group->setVisible(idx == 1 && sub == 3);
      deploy_group->setVisible(idx == 2);
      resizeMe();
    });

  connect(param_select, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
    [this](int sub) {
      gen_group->setVisible(sub == 0);
      input_group->setVisible(sub == 1);
      compute_group->setVisible(sub == 2);
      output_group->setVisible(sub == 3);
      resizeMe();
    });

  mode_select->setCurrentIndex(0);

  resizeMe();
}

void loopit_client::Panel::modify()
{
  auto* plugin = dynamic_cast<loopit_client::Plugin*>(this->getHostPlugin());
  if (!plugin) return;

  new_ip = ip_line_edit->text().toStdString();
  new_port_cmd = port_cmd_line_edit->text().toULongLong();
  new_token = token_line_edit->text().toStdString();
  plugin->connectToCmdPort(new_ip, new_port_cmd);

  switch (mode_select->currentIndex()) {
    case 0: // Query
    {
      std::string query = query_edit->text().toStdString();
      plugin->sendQuery(query);
      break;
    }
    case 1: // Parameterization
    {
      std::string stream_name = name_line_edit->text().toStdString();
      plugin->setStreamName(stream_name);
      plugin->setStreams();
      plugin->setNumberOfActiveStreams(10);

      auto collect = [](QWidget* container) {
        std::unordered_map<std::string, int64_t> out;
        for (auto* edit : container->findChildren<QLineEdit*>())
          out[edit->objectName().toStdString()] = edit->text().toLongLong();
        return out;
      };

      switch (param_select->currentIndex()) {
        case 0:
          gen_module = gen_module_select->currentText().toStdString();
          gen_values = collect(gen_params);
          plugin->sendGenParams(new_token, gen_values);
          break;
        case 1: // Input
          input_module = input_module_select->currentText().toStdString();
          input_values = collect(input_params);
          plugin->sendParameters(new_token, "input", input_module, input_values);
          break;
        case 2: // Compute
          compute_module = compute_module_select->currentText().toStdString();
          compute_values = collect(compute_params);
          plugin->sendParameters(new_token, "compute", compute_module, compute_values);
          break;
        case 3: // Output
          output_module = output_module_select->currentText().toStdString();
          output_values = collect(output_params);
          plugin->sendParameters(new_token, "output", output_module, output_values);
          break;
      }
      break;
    }
    case 2: // Driver Deployment
    {
      //deploy
      if (deploy_path.empty()) break;
      std::ifstream file(deploy_path);
      if (!file.is_open()) break;
      std::string contents((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
      plugin->sendDriver(contents);
      break;
    }
  }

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
  if (!plugin) return;
  switch (this->getState()) {
    case RT::State::EXEC:
    {
      int n = std::min(MAX_CHANNELS, plugin->getNumberOfActiveStreams());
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