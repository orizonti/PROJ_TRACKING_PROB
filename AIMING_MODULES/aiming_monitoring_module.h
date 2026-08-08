#ifndef AIMING_MONITORING
#define AIMING_MONITORING
#include "device_generic_interface.h"
#include "message_command_structures.h"
#include "module_image_processing.h"
#include "aiming_class.h"
#include <QTimer>
#include <thread>
#include <atomic>
#include <chrono>
#include <interface_pass_coord.h>

template<int NUM>
using MessageCoordMonitoring = MessageGenericExt<CommandMonitoring<NUM>,MESSAGE_HEADER_GENERIC>;

template<typename T_CONNECTION, int NUM>
class ModuleCoordMonitoring : public DeviceGenericInterface<T_CONNECTION, MessageCoordMonitoring<NUM>,
                                                                          MessageCoordMonitoring<NUM>>,
                              public PassCoordClass<float>
{
public:
    using DEVICE_INTERFACE = DeviceGenericInterface<T_CONNECTION, MessageCoordMonitoring<NUM>, MessageCoordMonitoring<NUM>>; 

  explicit ModuleCoordMonitoring(std::shared_ptr<T_CONNECTION> Connection, int NumberModule): 
    DEVICE_INTERFACE(Connection, QString("[COORD_MONITOR_%1]").arg(NumberModule))
	{

  StateMonitoring.Number = NumberModule;
	}
	~ModuleCoordMonitoring() { FLAG_END = true; };

	QString TAG_NAME{"[ AIMING_MONITOR ]"};
  std::jthread* thread_watch = nullptr;

  std::atomic_bool FLAG_END = false;
  std::atomic_bool FLAG_WORK = false;
  std::atomic_bool FLAG_INIT_DONE = false;
  std::atomic_int8_t frequency = 50;

  std::shared_ptr<PassCoordClass<float>> ModuleControl = nullptr;

  void linkToModule(std::shared_ptr<PassCoordClass<float>> Module) { ModuleControl = Module; }

	void setParam (uint16_t CommandID, float    CommandParam) override { }


  void setFrequency(int8_t value) { frequency = value; }
  void startWork(bool OnOff) 
  { 
    qDebug() << TAG_NAME.toStdString().c_str() << "[ START WORK ]"; 
    FLAG_WORK = OnOff; if(!FLAG_INIT_DONE) init();
  }  

  CommandMonitoring<NUM> StateMonitoring;
  CommandMonitoring<NUM> StateRemote;

	void setInput(const QPair<float, float>& Coord) override { PassCoordClass::setInput(Coord); StateRemote.Command = Coord; };

  void init()
  {
    qDebug() << TAG_NAME.toStdString().c_str() << "[ INIT ] [ FREQUENCY ]" << frequency; 
    thread_watch = new std::jthread([this] () 
        {
            while(!FLAG_END)
            {
            StateMonitoring.Command = ModuleControl->getOutput(); 

            this->sendCommand(StateMonitoring);
            std::this_thread::sleep_for(std::chrono::milliseconds(1000/frequency));
            } 
        });

    FLAG_INIT_DONE = true;
    thread_watch->detach();
  }

};
//=========================================================

#endif
