#ifndef PROCESS_CONTROLLER_H
#define PROCESS_CONTROLLER_H

#include <QSettings>
#include <QTimer>
#include <QSharedPointer>

//#include "CAMERA_INTERFACE/camera_interface_class.h"
#include "CAMERA_INTERFACE/interface_camera_hik.h"
#include "aiming_class.h"
//#include "rotation_find_executor.h"

#include "tracker_centroid.h"
#include "tracker_template.h"
#include "tracker_neural.h"

#include "engine_udp_interface.h"
#include "engine_can_interface.h"
#include "engine_canopen_interface.h"
#include "engine_uart_interface.h"

#include "module_image_processing.h"
#include "message_command_structures.h"
#include "device_rotary_interface.h"
#include "device_laser_interface.h"
#include "aiming_monitoring_module.h"
//#include "engine_uart_interface.h"
#include "rotation_data_collector.h"

#include "SETTINGS_PATH.h"
#include PATH_SETTINGS_DEFINES

enum class ProcessStateList  { ProcessAiming, ProcessImitation, ProcessTestSignal, ProcessCalibration}; 
//#define USE_HIK_CAMERA 1

#if USE_CAMERA_TYPE == CAMERA_TYPE_HIK
#include "interface_camera_hik.h"
using TypeCamera = CameraInterfaceHIK;
#endif

#if USE_CAMERA_TYPE == CAMERA_TYPE_RTSP
#include "interface_camera_rtsp.h"
using TypeCamera = CameraInterfaceUniversal;
#endif

//=================================================================================================
using CommandPlatform = MessageGenericExt<ControlTX, MESSAGE_HEADER_ROTARY>;

using TypeRotaryPlatform     = DeviceRotaryControl<UDPConnectionEngine    , CommandPlatform, ControlRX>;
using TypeRotaryPlatform2    = DeviceRotaryControl<CANOpenConnectionEngine, CommandSetPair<0>, RequestPosRotaryInt>;
using TypeRotaryMirrorRemote = DeviceRotaryControl<EmptyConnectionEngine  , CommandSetPair<0>, RequestPosRotary>;

using TypeRotaryScanator = DeviceRotaryControl<CANConnectionEngine  , CommandSetPair<0>, CommandSetPair<0>>;

#if(USE_ROTARY_TYPE == ROTARY_TYPE_PLATFORM)
using TypeDeviceRotary    = TypeRotaryPlatform;
#endif

#if(USE_ROTARY_TYPE == ROTARY_TYPE_PLATFORM_2)
using TypeDeviceRotary    = TypeRotaryPlatform2;
#endif

#if(USE_ROTARY_TYPE == ROTARY_TYPE_SCANATOR)
using TypeDeviceRotary    = TypeRotaryScanator;
#endif

//=================================================================================================
using TypeDeviceLaserPower = DeviceLaserInterface<UDPConnectionEngine,0>;
using TypeDeviceLaserIllum = DeviceLaserInterface<UDPConnectionEngine,1>; 
//=================================================================================================
using MessageType    = MessageGeneric<void*, MESSAGE_HEADER_GENERIC>;
using BufferType     = RingBufferGeneric<MESSAGE_HEADER_GENERIC, 12, 20,IteratorMode::Continous>; 
using DispatcherType = MessageDispatcher<MESSAGE_HEADER_GENERIC  ,BufferType>;

using MessageType2   = MessageGenericExt<ControlRX          , MESSAGE_HEADER_ROTARY     >;

using BufferType2     = RingBufferGeneric<MESSAGE_HEADER_ROTARY , MessageType2::GetSizeMessage(), 12,IteratorMode::Chunked>; 
using DispatcherType2 = MessageDispatcher<MESSAGE_HEADER_ROTARY , BufferType2>;

//=================================================================================================
using TypeAimingMonitoring = ModuleCoordMonitoring<UDPConnectionEngine,0>;


class VideoStreamRTSP;

class ProcessControllerClass : public QObject
{
    Q_OBJECT
public:
      ~ProcessControllerClass();
std::string TAG_NAME = QString("[%1 ]").arg("CONTROLLER",17).toStdString();
static ProcessControllerClass* GetInstance(QObject* parent = nullptr);
void printInfo();
void initMessageDispatchers();
void initProcessCalibration();

MeasurePeriodNode MeasurePeriod;

//=============================================================
static std::shared_ptr<TypeCamera>      DeviceCamera;
static constexpr int TypeCameraUsed = USE_CAMERA_TYPE; 
//=============================================================
static std::shared_ptr<TypeDeviceLaserPower> DeviceLaserPower;
static std::shared_ptr<TypeDeviceLaserIllum> DeviceLaserIllum;
//=============================================================
static std::shared_ptr<TypeDeviceRotary>       DeviceRotary;
static std::shared_ptr<TypeRotaryMirrorRemote> DeviceRotaryMirror;
static constexpr int TypeRotaryUsed = USE_ROTARY_TYPE; 
                 int TypeProcessingUsed = 0; 
//=============================================================
static std::shared_ptr<ModuleImageProcessing > ModuleImageProc1;
static std::shared_ptr<ModuleImageProcessing>  ModuleImageProc2;
static std::shared_ptr<ModuleImageProcessing>  ModuleImageProc3;
static std::shared_ptr<ModuleImageProcessing>  ModuleImageProc4;

static std::shared_ptr<AimingClass>            ModuleAiming1;
static std::shared_ptr<AimingClass>            ModuleAiming2;
//=============================================================
static std::shared_ptr<UDPConnectionEngine    > ConnectionControlUDP;
static std::shared_ptr<UDPConnectionEngine    > ConnectionRotaryUDP;
static std::shared_ptr<UDPConnectionEngine    > ConnectionProcessorUDP;

static std::shared_ptr<CANConnectionEngine    > ConnectionCAN;
static std::shared_ptr<CANConnectionEngine    > ConnectionCAN2;

static std::shared_ptr<CANOpenConnectionEngine> ConnectionCAN_OPEN;
static std::shared_ptr<UARTConnectionEngine   > ConnectionUART;
static std::shared_ptr<EmptyConnectionEngine   > ConnectionEmpty;

static std::shared_ptr<MessageStorageInterface> RingBuffer ;
static std::shared_ptr<DispatcherType>          Dispatcher ;

static std::shared_ptr<MessageStorageInterface> RingBuffer2 ;
static std::shared_ptr<DispatcherType>          Dispatcher2 ;

static std::shared_ptr<MessageStorageInterface> RingBuffer3 ;
static std::shared_ptr<DispatcherType>          Dispatcher3 ;

static std::shared_ptr<MessageStorageInterface> RingBuffer4 ;
static std::shared_ptr<DispatcherType>          Dispatcher4 ;
//static std::shared_ptr<DispatcherType2>          Dispatcher3 ; //PLATFORM MAGNITOGORSK
//=============================================================
static std::shared_ptr<VideoStreamRTSP>      ModuleVideoOutput;
static std::shared_ptr<TypeAimingMonitoring> ModuleAimingMonitor1;
static std::shared_ptr<TypeAimingMonitoring> ModuleAimingMonitor2;
static std::shared_ptr<TypeAimingMonitoring> ModuleAimingMonitor3;

static std::shared_ptr<RotationDataCollector> ModuleDataCollector;

std::vector<std::shared_ptr<ModuleImageProcessing>> ModulesActive;

    ProcessControllerClass(QObject* parrent = 0);
    ProcessControllerClass(const ProcessControllerClass& Copy) = delete;
    void operator=(const ProcessControllerClass& Copy) = delete;

ProcessStateList ProcessState{ProcessStateList::ProcessAiming};

private:
    static ProcessControllerClass* ProcessControllerInstance;

QThread ThreadProcess1;
QThread ThreadProcess2;
QThread ThreadProcess3;
QThread ThreadProcess4;

QThread ThreadProcessAiming;
QThread ThreadCamera;
QThread ThreadUtilite;
StatisticValue<float> Stat1{20};

void setScheme1(); //MAIN SCHEME
void setScheme2(); //CONTROL CENTOID
void setScheme3(); //CONTROL TEMPLATE
void setScheme4(); //AIMING_REMOTE
void setScheme5(); //AIMING_REMOTE TWO PIPE

public:

void setProcessCamera();
void setProcessAiming();
void setProcessRTSP();

void setProcessCalibration(std::shared_ptr<PassCoordClass<float>> In, 
                           std::shared_ptr<PassCoordClass<float>> Out, 
                           std::pair<int,int> Null, float Ampl, float Tolerance);

void setSchemeCalibration(int number);


signals:
void SignalProcessEnd();

};


#endif //PROCESS_CONTROLLER_H


