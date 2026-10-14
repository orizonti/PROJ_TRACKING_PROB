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
#include <interface_node_signal_adapter.h>
#include <QTimer>
#include "thread_operation_nodes.h"


class WorkerMonitoring : public QObject
{
  Q_OBJECT
  public:
    WorkerMonitoring(PassCoordClass<float>* Source, PassCoordClass<float>* Sink, QObject* parent = nullptr): 
    QObject(parent)
    {
    CoordSink = Sink;
    CoordSource = Source;

    QObject::connect(&timerSendState, SIGNAL(timeout()), this, SLOT(slotWorker()));
    QObject::connect(this, SIGNAL(signalStart(bool)), this, SLOT(slotStartWork(bool)), Qt::QueuedConnection);
    timerSendState.setInterval(5);
    }
    ~WorkerMonitoring() {};

    QTimer timerSendState;
    PassCoordClass<float>* CoordSink = nullptr;
    PassCoordClass<float>* CoordSource = nullptr;
    NodeCoordPassFilterSame<float> PassFilter;
    void moveToThread(QThread* thread)
    {
            QObject::moveToThread(thread);
      timerSendState.moveToThread(thread);
    }

    void setFrequency(int8_t value) { timerSendState.setInterval(1000/value); }
    void startWork(bool OnOff) 
    { 
      timerSendState.start();
      //qDebug() << "[WORKER MONITORING]" << "[ START WORK ]" << "[PERIOD]" << timerSendState.interval(); 
    }  

    public slots:
    //void slotWorker() { *CoordSource >> PassFilter >> *CoordSink; }
    void slotWorker() { *CoordSource >> *CoordSink; }
    void slotStartWork(bool OnOff) { startWork(OnOff); }

    signals:
    void signalStart(bool OnOff);
};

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

	~ModuleCoordMonitoring() { };

	QString TAG_NAME{"[ AIMING_MONITOR ]"};

  std::shared_ptr<NodeCoordSignalAdapter> PortCoord = std::make_shared<NodeCoordSignalAdapter>();
                         WorkerMonitoring Worker{PortCoord.get(),this} ;
  CommandMonitoring<NUM> StateMonitoring;
  MeasurePeriodNode MeasurePeriod;

  void moveToThread(QThread* thread) { Worker.moveToThread(thread); }

  void setFrequency(int Freq) { Worker.setFrequency(Freq); }

	void setInput(const QPair<float, float>& Coord) override 
  {  
    MeasurePeriod++;
    //qDebug() << TAG_NAME.toStdString().c_str() << "[SEND]" << Coord.first << Coord.second << MeasurePeriod.getMilliseconds();

    StateMonitoring.Command = Coord; 
    this->sendCommand(StateMonitoring); };

  void linkToModule(std::shared_ptr<NodeCoordSignalAdapter> Module) 
  { 
    PortCoord->linkPeers(Module.get());
  }

  void startWork(bool OnOff) { emit Worker.signalStart(OnOff); }
};


//=========================================================

#endif
