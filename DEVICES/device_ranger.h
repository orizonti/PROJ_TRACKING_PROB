#ifndef RANGER_CONTROL_CLASS_H
#define RANGER_CONTROL_CLASS_H

#include "debug_output_filter.h"
#include "device_generic_interface.h"


class RangerControlInterface
{
  public: 
    virtual void startWork() = 0;
    virtual void setRequestRanger() = 0; 
};

class RangerController : public QObject
{
  Q_OBJECT
  public:
  explicit RangerController(RangerControlInterface* Device): Ranger(Device) 
  {
    QObject::connect(&timer,&QTimer::timeout,this,&RangerController::slotRequestRange);
  };
  ~RangerController() {};
  RangerControlInterface* Ranger = nullptr;
  QTimer timer;
  void startWork() { timer.start(200); }
  public slots: 
  void slotRequestRange() { Ranger->setRequestRanger(); };
};


template<typename T_CONNECTION, typename T_COMMAND, typename T_MESSAGE>
class DeviceRangerControl : public DeviceGenericInterface<T_CONNECTION, T_COMMAND, T_MESSAGE> , public RangerControlInterface
{
    public:
    using DEVICE_INTERFACE = DeviceGenericInterface<T_CONNECTION, T_COMMAND, T_MESSAGE>; 

    explicit DeviceRangerControl(std::shared_ptr<T_CONNECTION> Connection, QString Name = "[ DEVICE ]"):
    DEVICE_INTERFACE(Connection,Name)
    {
    }

    ~DeviceRangerControl(){};

    std::string TAG_NAME{"[RANGER]"};

    T_COMMAND RequestRanger{{0x10,0x00,0x00,0x00,0x00,0x00}};
    int Distance = 0;

    public:
    void setParam(uint16_t ID, float Param) override {};
    void startWork() override { controller.startWork(); } 

    void putMessage(T_MESSAGE message) override 
    {
      Distance = message.DATA[2] * 256 + message.DATA[3];
      qDebug() << TAG_NAME << "[GET DISTANCE]" << Distance; 
    }

    public:
    void setRequestRanger() override { this->sendCommand(RequestRanger); };
 
    //========================================================
    bool getState() { return true; }
private:
    RangerController controller{this};
};

#endif
