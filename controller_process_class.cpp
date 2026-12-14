#include "controller_process_class.h"
#include "interface_pass_coord.h"
#include "message_command_structures.h"
#include "message_header_generic.h"
#include "register_settings.h"
#include "tracker_template.h"
#include "module_finder_moving.h"

#include "interface_camera_hik.h"

//#include "interface_image_source.h"
//#include "thread_operation_nodes.h"

#include "tracker_centroid.h"
#include "tracker_template.h"
#include "tracker_neural.h"


#undef signals
#include "stream_video_rtsp.h"
#define signals Q_SIGNALS
using namespace std;

std::shared_ptr<MessageStorageInterface> ProcessControllerClass::RingBuffer  = nullptr;
std::shared_ptr<DispatcherType>          ProcessControllerClass::Dispatcher  = nullptr;

std::shared_ptr<MessageStorageInterface> ProcessControllerClass::RingBuffer2  = nullptr;
std::shared_ptr<DispatcherType>          ProcessControllerClass::Dispatcher2  = nullptr;

std::shared_ptr<MessageStorageInterface> ProcessControllerClass::RingBuffer3 = nullptr;
std::shared_ptr<DispatcherType>          ProcessControllerClass::Dispatcher3 = nullptr;

std::shared_ptr<MessageStorageInterface> ProcessControllerClass::RingBuffer4 = nullptr;
std::shared_ptr<DispatcherType>          ProcessControllerClass::Dispatcher4 = nullptr;

//std::shared_ptr<MessageStorageInterface> ProcessControllerClass::RingBuffer3 = nullptr;
//std::shared_ptr<DispatcherType2>         ProcessControllerClass::Dispatcher3 = nullptr;

ProcessControllerClass* ProcessControllerClass::ProcessControllerInstance = nullptr;
shared_ptr<ModuleImageProcessing>    ProcessControllerClass::ModuleImageProc1  = nullptr;
shared_ptr<ModuleImageProcessing>    ProcessControllerClass::ModuleImageProc2 = nullptr;
shared_ptr<ModuleImageProcessing>    ProcessControllerClass::ModuleImageProc3 = nullptr;
shared_ptr<ModuleImageProcessing>    ProcessControllerClass::ModuleImageProc4 = nullptr;

   std::shared_ptr<TypeCamera>       ProcessControllerClass::DeviceCamera = nullptr;

shared_ptr<TypeDeviceLaserPower> ProcessControllerClass::DeviceLaserPower = nullptr;
shared_ptr<TypeDeviceLaserIllum> ProcessControllerClass::DeviceLaserIllum = nullptr;

    shared_ptr<AimingClass>          ProcessControllerClass::ModuleAiming1 = nullptr;
    shared_ptr<AimingClass>          ProcessControllerClass::ModuleAiming2 = nullptr;

    shared_ptr<TypeAimingMonitoring> ProcessControllerClass::ModuleAimingMonitor1 = nullptr;
    shared_ptr<TypeAimingMonitoring> ProcessControllerClass::ModuleAimingMonitor2 = nullptr;
    shared_ptr<TypeAimingMonitoring> ProcessControllerClass::ModuleAimingMonitor3 = nullptr;

    shared_ptr<RotationDataCollector> ProcessControllerClass::ModuleDataCollector = nullptr;

          shared_ptr<TypeRanger> ProcessControllerClass::DeviceRanger      = nullptr;
    shared_ptr<TypeDeviceRotary> ProcessControllerClass::DeviceRotary      = nullptr;
    shared_ptr<TypeRotaryMirrorRemote> ProcessControllerClass::DeviceRotaryMirror  = nullptr;

    shared_ptr<VideoStreamRTSP>  ProcessControllerClass::ModuleVideoOutput = nullptr;

std::shared_ptr<UDPConnectionEngine> ProcessControllerClass::ConnectionControlUDP = nullptr;
std::shared_ptr<UDPConnectionEngine> ProcessControllerClass::ConnectionRotaryUDP = nullptr;
std::shared_ptr<UDPConnectionEngine> ProcessControllerClass::ConnectionProcessorUDP = nullptr;

std::shared_ptr<UARTConnectionEngine> ProcessControllerClass::ConnectionUART = nullptr;
std::shared_ptr<EmptyConnectionEngine> ProcessControllerClass::ConnectionEmpty = nullptr;

std::shared_ptr<CANConnectionEngine    > ProcessControllerClass::ConnectionCAN      = nullptr;
std::shared_ptr<CANConnectionEngine    > ProcessControllerClass::ConnectionCAN2      = nullptr;
std::shared_ptr<CANOpenConnectionEngine> ProcessControllerClass::ConnectionCAN_OPEN = nullptr;

ProcessControllerClass* ProcessControllerClass::GetInstance(QObject* parent)
{
    if(ProcessControllerInstance == nullptr) ProcessControllerInstance = new ProcessControllerClass(parent);
                                      return ProcessControllerInstance;
}

ProcessControllerClass::ProcessControllerClass(QObject* parrent): QObject(parrent)
{

qDebug() << "======================================================" << Qt::endl;
qDebug() << TAG_NAME.c_str() << "[ CREATE PROCESS CONTROLLER ]";
std::string path_model("/home/orangepi/MODELS/YOLO26_MODEL3.rknn");

ModuleImageProc1   = make_shared<ImageTrackerTemplate>();
ModuleImageProc2   = make_shared<ImageTrackerCentroid>();
ModuleImageProc3   = make_shared<FinderObjectMoving>();
ModuleImageProc4   = make_shared<TrackerNeural>(path_model);

//================================================================================================
qDebug() << "======================================================" << Qt::endl;
qDebug() << TAG_NAME.c_str() << "[ CONNECTIONS ]" ;

auto SocketTerminal1 = SettingsRegister::GetString("TERMINAL_REMOTE").split(":");
auto SocketTerminal2 = SettingsRegister::GetString("TERMINAL_LOCAL").split(":");

auto SocketPlatform1 = SettingsRegister::GetString("PLATFORM_REMOTE").split(":");
auto SocketPlatform2 = SettingsRegister::GetString("PLATFORM_LOCAL").split(":");

auto SocketControl1 = SettingsRegister::GetString("PROCESSOR_REMOTE").split(":");
auto SocketControl2 = SettingsRegister::GetString("PROCESSOR_LOCAL").split(":");

QString ip_control1 = SocketControl1[0]; int port_control1 = SocketControl1[1].toInt();
QString ip_control2 = SocketControl2[0]; int port_control2 = SocketControl2[1].toInt();

QString ip_terminal1 = SocketTerminal1[0]; int port_terminal1 = SocketTerminal1[1].toInt();
QString ip_terminal2 = SocketTerminal2[0]; int port_terminal2 = SocketTerminal2[1].toInt();

QString ip_platform1 = SocketPlatform1[0]; int port_platform1 = SocketPlatform1[1].toInt();
QString ip_platform2 = SocketPlatform2[0]; int port_platform2 = SocketPlatform2[1].toInt();

ConnectionControlUDP   = make_shared<UDPConnectionEngine>(ip_terminal1,port_terminal1,ip_terminal2,port_terminal2);
ConnectionProcessorUDP = make_shared<UDPConnectionEngine>(ip_control1 ,port_control1 ,ip_control2 ,port_control2);

if(TypeRotaryUsed == ROTARY_TYPE_PLATFORM)
ConnectionRotaryUDP    = make_shared<UDPConnectionEngine>(ip_platform1,port_platform1,ip_platform2,port_platform2);
                                                                              qDebug() << Qt::endl;

ConnectionEmpty  = make_shared<EmptyConnectionEngine>();
//ConnectionUART   = make_shared<UARTConnectionEngine>("/dev/ttyS3", 115200);


ConnectionCAN2          = make_shared<CANConnectionEngine>("can1");
ConnectionCAN2->moveToThread(&ThreadProcess1);

#if(USE_ROTARY_TYPE == ROTARY_TYPE_SCANATOR)
ConnectionCAN          = make_shared<CANConnectionEngine>("can0");
#endif

#if(USE_ROTARY_TYPE == ROTARY_TYPE_PLATFORM_2)
ConnectionCAN_OPEN     = make_shared<CANOpenConnectionEngine>("can0");
#endif

                  RingBuffer = make_shared<BufferType    >();
                  Dispatcher = make_shared<DispatcherType>();

                  RingBuffer2 = make_shared<BufferType    >();
                  Dispatcher2 = make_shared<DispatcherType>();

                  RingBuffer3 = make_shared<BufferType    >();
                  Dispatcher3 = make_shared<DispatcherType>();

                  RingBuffer4 = make_shared<BufferType    >();
                  Dispatcher4 = make_shared<DispatcherType>();

 *ConnectionControlUDP   | RingBuffer  | Dispatcher;
 *ConnectionProcessorUDP | RingBuffer2 | Dispatcher2;
   *ConnectionCAN_OPEN   | RingBuffer3 | Dispatcher3;
       *ConnectionCAN2   | RingBuffer4 | Dispatcher4;

  initMessageDispatchers();

// if(TypeRotaryUsed == ROTARY_TYPE_PLATFORM) *ConnectionRotaryUDP | RingBuffer3 | Dispatcher3;
qDebug() << "======================================================";
 //================================================================================================
 //
DeviceLaserIllum  = make_shared<TypeDeviceLaserIllum>(ConnectionControlUDP);
DeviceLaserPower  = make_shared<TypeDeviceLaserPower>(ConnectionControlUDP);

ModuleAiming1       = make_shared<AimingClass>();
ModuleAiming2       = make_shared<AimingClass>();
ModuleAimingMonitor1 = make_shared<TypeAimingMonitoring>(ConnectionControlUDP  ,0);
ModuleAimingMonitor2 = make_shared<TypeAimingMonitoring>(ConnectionProcessorUDP,1);
ModuleAimingMonitor3 = make_shared<TypeAimingMonitoring>(ConnectionControlUDP  ,2);

ModuleAimingMonitor1->linkToModule(ModuleImageProc2->PortOutputCoord[0]);
ModuleAimingMonitor2->linkToModule(ModuleImageProc2->PortOutputCoord[0]);
 

DeviceRanger = std::make_shared<TypeRanger>(ConnectionCAN2, "[RANGER]");
   
#if(USE_ROTARY_TYPE == ROTARY_TYPE_SCANATOR)
{
DeviceRotary = std::make_shared<TypeRotaryScanator>(ConnectionCAN, CONTROL_PARAM::POS, "[SCANATOR]");
//DeviceRotary->setLimits();
DeviceRotary->moveToPos(QPair<float,float>(0,0));
QTimer::singleShot(100,[this]() { DeviceRotary->moveToPos(QPair<float,float>(0,0)); });
QTimer::singleShot(200,[this]() { DeviceRotary->moveToPos(QPair<float,float>(0,0)); });
}
#endif

#if(USE_ROTARY_TYPE == ROTARY_TYPE_PLATFORM)
{
DeviceRotary = std::make_shared<TypeRotaryPlatform>(ConnectionRotaryUDP, CONTROL_PARAM::POS, "[PLATFORM]");
DeviceRotary->setLimits({0,360},{-20,80});
DeviceRotary->setNull(QPair<float,float>(66,5.3));

}
#endif



auto ROTARY_NULL_X = SettingsRegister::GetValue("ROTARY_NULL_X");
auto ROTARY_NULL_Y = SettingsRegister::GetValue("ROTARY_NULL_Y");
qDebug() << TAG_NAME.c_str() << "[ROTARY NULL]" << ROTARY_NULL_X << ROTARY_NULL_Y;

#if(USE_ROTARY_TYPE == ROTARY_TYPE_PLATFORM_2)
{
DeviceRotary = std::make_shared<TypeRotaryPlatform2>(ConnectionCAN_OPEN, CONTROL_PARAM::POS, "[PLATFORM]");
DeviceRotary->setLimits({0,220 },{-20,20});
DeviceRotary->setNull  ({-180,0});
DeviceRotary->setGainDevice(5000);
DeviceRotary->setPositionInit({ROTARY_NULL_X,ROTARY_NULL_Y});
//DeviceRotary->linkTo(ConnectionCAN2);

//DeviceRotary->ModuleMoveSinus.setFreq(0.2);
//DeviceRotary->ModuleMoveSinus.setAmplitude(20*5000);
//DeviceRotary->ModuleMoveSinus.enableMove(true);
QObject::connect(ModuleAiming1.get(),&AimingClass::signalReset, &DeviceRotary->ModuleReset, &ResetModule::slotReset);
}
#endif



//DeviceCamera  = make_shared<TypeCamera>("[HIK CAMERA]", 0);
//if(TypeCameraUsed == CAMERA_TYPE_HIK)  DeviceCamera  = make_shared<TypeCamera>("[HIK CAMERA]", 0);
if(TypeCameraUsed == CAMERA_TYPE_RTSP) DeviceCamera  = make_shared<TypeCamera>(SettingsRegister::GetString("CAMERA_LINK").toStdString());


ModuleVideoOutput   = make_shared<VideoStreamRTSP>();
ModuleDataCollector = std::make_shared<RotationDataCollector>(ModuleAiming1->PortCalibration,DeviceRotary);


ModuleImageProc1->SetPeriodProcess(SettingsRegister::GetValue("PERIOD3"));
ModuleImageProc4->SetPeriodProcess(SettingsRegister::GetValue("PERIOD3"));

ModuleImageProc2->setModeProcessing(ModuleImageProcessing::ModesProcessing::ModeProcess2);
ModuleImageProc2->SetPeriodProcess(SettingsRegister::GetValue("PERIOD4"));


//QObject::connect(this, SIGNAL(SignalProcessEnd()), DeviceCamera.get()   , SLOT(SlotDeinitCamera())  , Qt::QueuedConnection);
QObject::connect(this, SIGNAL(SignalProcessEnd()), ModuleImageProc1.get(), SLOT(SlotStopProcessing()), Qt::QueuedConnection);
QObject::connect(this, SIGNAL(SignalProcessEnd()), ModuleImageProc2.get(), SLOT(SlotStopProcessing()), Qt::QueuedConnection);
QObject::connect(this, SIGNAL(SignalProcessEnd()), ModuleImageProc3.get(), SLOT(SlotStopProcessing()), Qt::QueuedConnection);


qDebug() << TAG_NAME.c_str() << "[ CREATE MODULES END ]";
qDebug() << "======================================================" << Qt::endl;

          setProcessCamera();

switch((int)SettingsRegister::GetValue("CONTROL_MODE"))
{
  case 0: setProcessAiming(); break;
  case 1: setSchemeCalibration((int)SettingsRegister::GetValue("CONTROl_CALIBRATION_SCHEME")); break;
}
qDebug() << TAG_NAME.c_str() << "[ INIT END ]";
qDebug() << "======================================================" << Qt::endl;

}


ProcessControllerClass::~ProcessControllerClass()
{
  qDebug() << TAG_NAME.c_str() << "DELETE PROCESS CONTROLLER" << QThread::currentThread();
  emit SignalProcessEnd(); QThread::sleep(2);

  ThreadProcess1.quit(); ThreadProcess1.deleteLater();
  ThreadProcess2.quit(); ThreadProcess2.deleteLater();
  ThreadProcess3.quit(); ThreadProcess3.deleteLater();
    ThreadCamera.quit();   ThreadCamera.deleteLater();
  ThreadProcessAiming.quit();  ThreadProcessAiming.deleteLater();

                           QThread::sleep(2);

  qDebug() << TAG_NAME.c_str() << "DELETE PROCESS CONTROLLER END";
  qDebug() << Qt::endl;
}

void ProcessControllerClass::setProcessCamera () 
{ 
 DeviceCamera->moveToThread(&ThreadCamera); ThreadCamera.start(QThread::NormalPriority);       
 DeviceCamera->CameraStartStream(true);
}

void ProcessControllerClass::setProcessRTSP() 
{ 
  DeviceCamera | ModuleVideoOutput;

  QTimer::singleShot(2000,[this]() 
  {
  MessageGenericExt<CommandCheckConnection, MESSAGE_HEADER_GENERIC> CheckConnection;
  ConnectionControlUDP->slotSendMessage(CheckConnection.toByteArray()); });
}

void ProcessControllerClass::initProcessCalibration()
{
  qDebug() << Qt::endl << TAG_NAME.c_str() << "[SET PROCESS CALIBRATION]";
  ModuleImageProc1->moveToThread(&ThreadProcess1);
  ModuleImageProc2->moveToThread(&ThreadProcess2);
     ModuleAiming1->moveToThread(&ThreadProcessAiming);
      DeviceCamera->moveToThread(&ThreadCamera);

  ModuleImageProc2->SetPeriodProcess(10);

  ModuleAiming1->SetAimingPosition(std::pair<float,float>(0.5,0.5));
  ModuleAiming1->setProcessScheme(AimingClass::SCHEME_CALIBRATION);

  ModuleAimingMonitor1->setFrequency(40);
  ModuleAimingMonitor2->setFrequency(40);

  ModuleAimingMonitor1->moveToThread(&ThreadProcess1);
  ModuleAimingMonitor2->moveToThread(&ThreadProcess1);


  QTimer::singleShot(100, [this]() { ThreadProcess1.start(QThread::NormalPriority);       }) ;
  QTimer::singleShot(200, [this]() { ThreadProcess2.start(QThread::HighestPriority);       }) ;
  QTimer::singleShot(400, [this]() { ThreadCamera.start(QThread::LowPriority);       }) ;
  QTimer::singleShot(500, [this]() { ThreadProcessAiming.start(QThread::NormalPriority);}) ;

  DeviceCamera->CameraStartStream(true); setProcessRTSP();
  ModuleAimingMonitor1->startWork(true);
  //ModuleAimingMonitor2->startWork(true);

  ModuleImageProc1->printInfo();
  ModuleImageProc2->printInfo();
              this->printInfo();

  qDebug() << Qt::endl << "======================================================" << Qt::endl;
}


void ProcessControllerClass::setProcessCalibration(std::shared_ptr<PassCoordClass<float>> In , 
                                                   std::shared_ptr<PassCoordClass<float>> Out, 
                                                   std::pair<int,int> Null, float Ampl, float Tolerance)
{
  initProcessCalibration();

if(ModuleDataCollector)
   ModuleDataCollector = std::make_shared<RotationDataCollector>(In, Out, ConnectionControlUDP);
   ModuleDataCollector->GenerateTestPoints(Ampl, Null,ModuleDataCollector->data_size);
   ModuleDataCollector->setTolerance(Tolerance);
   ModuleDataCollector->moveToThread(&ThreadProcessAiming);

   setScheme2();
}

void ProcessControllerClass::setSchemeCalibration(int number)
{
  QThread::msleep(100);
  switch(number)
  {
    case 0: setProcessCalibration(ModuleAiming1->PortCalibration,DeviceRotary        ,{640/2,480/2},120,2); break;
    case 1: setProcessCalibration(ModuleAiming1->PortCalibration,ModuleAimingMonitor2,{640/2,480/2},20 ,1); break;
  }
}


void ProcessControllerClass::setScheme1()
{
  qDebug() << TAG_NAME.c_str() << "[SET SCHEME]" << 1;
                  DeviceRotary | ModuleAiming1->PortSetPosDevice;
                  DeviceRotary | ModuleAiming2->PortSetPosDevice;

   //DeviceCamera | ModuleImageProc1;                     
   DeviceCamera | ModuleImageProc2;                     

   //DeviceCamera | ModuleImageProc4 | ModuleImageProc1; 
   DeviceCamera | ModuleImageProc4 | ModuleImageProc2 | ModuleAiming1 | DeviceRotary;
                                                        ModuleAiming2 | DeviceRotary;

   ModuleAiming2->NodeSignalEnable | ModuleAiming1->NodeSignalEnable;
                  
   //ModuleImageProc2->PortOutput[0] | ModuleImageProc1->PortInput[0];
   //ModuleAiming1->NodeSignalReset | ModuleImageProc1->NodeSignalReset;
   
   ModuleAiming1->NodeSignalJump | ModuleImageProc2->NodeSignalReset;
   ModuleAiming1->NodeSignalJump | ModuleImageProc4->NodeSignalJump;

     //ModuleImageProc1->SetStateWork(); ModulesActive.push_back(ModuleImageProc1);
     ModuleImageProc2->SetStateWork(); ModulesActive.push_back(ModuleImageProc2);
     ModuleImageProc4->SetStateWork(); ModulesActive.push_back(ModuleImageProc4);

     
  ModuleAiming1->SetAimingPosition(std::pair<float,float>(0.5,0.5));
  ModuleAiming2->SetAimingPosition(std::pair<float,float>(0.5,0.5));

  ModuleAiming1->setProcessScheme(SettingsRegister::GetValue("AIMING_SCHEME_1"));
  ModuleAiming2->setProcessScheme(SettingsRegister::GetValue("AIMING_SCHEME_2"));
  ModuleAiming2->SetStateActive();

	//ModuleAiming1->NodePID.setGainList(0.500 , 0.0020, 0.0010, 1, 0.6);
	//ModuleAiming1->NodePID.setMaxList (3.000 , 0.0400, 0.0080, 1, 0.6);
	//ModuleAiming1->NodePID.setIncList (0.100 , 0.001 , 0.0001, 0, 0.0);

	ModuleAiming1->NodePID.setGainList(2.000 , 0.0400, 0.0100, 1, 0.6);
	ModuleAiming1->NodePID.setMaxList (22.000, 0.8000, 0.0100, 1, 0.6);
	ModuleAiming1->NodePID.setIncList (0.100 , 0.001 , 0.0001, 0, 0.0);

	ModuleAiming2->NodePID.setGainList(1.000 , 0.1000, 0.0010, 1, 0.6);
	ModuleAiming2->NodePID.setMaxList (8.000,  0.8000, 0.1000, 1, 0.6);
	ModuleAiming2->NodePID.setIncList (0.100 , 0.010 , 0.0010, 0, 0.0);
  ModuleAiming1->setSynchronize(ModuleAiming2);
}


void ProcessControllerClass::setScheme2()
{
   DeviceCamera | ModuleImageProc1 | ModuleAiming1 | DeviceRotary;                     

                           ModuleImageProc1->SetStateWork();
   ModulesActive.push_back(ModuleImageProc1);
}

void ProcessControllerClass::setScheme3()
{
   DeviceCamera | ModuleImageProc2 | ModuleAiming1 | DeviceRotary;                     
   DeviceCamera | ModuleImageProc1 | ModuleImageProc2; 

                           ModuleImageProc1->SetStateWork();
                           ModuleImageProc2->SetStateWork();
   ModulesActive.push_back(ModuleImageProc1);
   ModulesActive.push_back(ModuleImageProc2);
}

void ProcessControllerClass::setScheme4()
{

   DeviceCamera | ModuleImageProc2;                     
                  DeviceRotary | ModuleAiming1->PortSetPosDevice;

   DeviceCamera | ModuleImageProc4 | ModuleImageProc2; ModuleAiming1 | DeviceRotary;
                  
   //ModuleImageProc2->PortOutput[0] | ModuleImageProc1->PortInput[0];
   //ModuleAiming1->NodeSignalReset | ModuleImageProc1->NodeSignalReset;
   
   ModuleAiming1->NodeSignalJump | ModuleImageProc2->NodeSignalReset;
   ModuleAiming1->NodeSignalJump | ModuleImageProc4->NodeSignalReset;

     //ModuleImageProc1->SetStateWork(); ModulesActive.push_back(ModuleImageProc1);
     ModuleImageProc2->SetStateWork(); ModulesActive.push_back(ModuleImageProc2);
     ModuleImageProc4->SetStateWork(); ModulesActive.push_back(ModuleImageProc4);
}
                                          

void ProcessControllerClass::setProcessAiming()
{
  QThread::msleep(100);
  ModuleImageProc1->moveToThread(&ThreadProcess1);
  ModuleImageProc2->moveToThread(&ThreadProcess2);
  ModuleImageProc3->moveToThread(&ThreadProcess3);
  ModuleImageProc4->moveToThread(&ThreadProcess4);
     ModuleAiming1->moveToThread(&ThreadProcessAiming);
     ModuleAiming2->moveToThread(&ThreadProcessAiming);
      DeviceCamera->moveToThread(&ThreadCamera);

  //=====================================================
  qDebug() << "========================================";
         TypeProcessingUsed = SettingsRegister::GetValue("PROCESSING_SCHEME"); 
  switch(TypeProcessingUsed)
  {
    case 0:  setScheme1(); break;
    case 1:  setScheme2(); break;
    case 2:  setScheme3(); break;
  }
  qDebug() << "========================================";
  //=====================================================

  ModuleAimingMonitor1->setFrequency(40);
  ModuleAimingMonitor2->setFrequency(40);

  ModuleAimingMonitor1->moveToThread(&ThreadProcess1);
  ModuleAimingMonitor2->moveToThread(&ThreadProcess1);

  ThreadProcess1.start(QThread::NormalPriority);
  ThreadProcess2.start(QThread::HighPriority);
  ThreadProcess3.start(QThread::LowPriority);
  ThreadProcess4.start(QThread::LowPriority);
  ThreadCamera.start(QThread::HighPriority);
  ThreadProcessAiming.start(QThread::HighPriority);

  ModuleAimingMonitor1->startWork(true);
   
  ModuleImageProc1->printInfo();
  ModuleImageProc2->printInfo();
  ModuleImageProc3->printInfo();
              this->printInfo();

  qDebug() << Qt::endl << "======================================================" << Qt::endl;
}

//ModuleAiming1->SetStateActive();
//ModuleAiming1->NodeSignalFault |  ModuleImageProc->NodeSignalFault;
//ModuleAiming1->NodeSignalFault | ModuleImageProc2->NodeSignalFault;
   
void ProcessControllerClass::printInfo()
{
  if(TypeCameraUsed == CAMERA_TYPE_HIK)      qDebug() << TAG_NAME.c_str() << "[ USES CAMERA TYPE HIK ]";
  if(TypeCameraUsed == CAMERA_TYPE_RTSP)     qDebug() << TAG_NAME.c_str() << "[ USES CAMERA TYPE RTSP]";
  if(TypeRotaryUsed == ROTARY_TYPE_PLATFORM) qDebug() << TAG_NAME.c_str() << "[ USES ROTARY TYPE PLATFORM]";
  if(TypeRotaryUsed == ROTARY_TYPE_SCANATOR) qDebug() << TAG_NAME.c_str() << "[ USES ROTARY TYPE SCANATOR]";

  qDebug() << TAG_NAME.c_str() << "[ PROCESSING SCHEME]" << TypeProcessingUsed; 
  qDebug() << TAG_NAME.c_str() << "[ AIMING SCHEME]" 
                               << ModuleAiming1->SCHEME_NAMES[SettingsRegister::GetValue("AIMING_SCHEME")]; 
}


void ProcessControllerClass::initMessageDispatchers()
{
qDebug() << "===============================================";

Dispatcher->AppendCallback<CommandSetPair<0>>( [this](MessageType& message)
                  {
                     auto data = DispatcherType::ExtractData<CommandSetPair<0>>(&message);
                     this->DeviceRotary->moveToPos(data->Command); 
                     //qDebug() << OutputFilter::Filter(10) << "SET POS ROTARY: " << data->Command.first << data->Command.second;
                     qDebug() << "[ SET POS ROTARY ]" << data->Command.first << data->Command.second;
                  }
                  );

Dispatcher->AppendCallback<CommandDeviceLaserPower>( [this](MessageType& message)
                  {
                     DeviceLaserPower->transmitMessage(reinterpret_cast<const char*>(&message), 
                                                            message.GetSize(), 
                                                            message.HEADER.MESSAGE_IDENT);

                     auto data = DispatcherType::ExtractData<CommandDeviceLaserPower>(&message);
                     qDebug() << "COMMAND LASER POWER: " << message.HEADER.MESSAGE_IDENT << Qt::hex << data->Command;
                  }
                  );


Dispatcher->AppendCallback<CommandDeviceLaserPointer>( [this](MessageType& message)
                  {
                     DeviceLaserIllum->transmitMessage(reinterpret_cast<const char*>(&message), 
                                                            message.GetSize(), 
                                                            message.HEADER.MESSAGE_IDENT);

                     auto data = DispatcherType::ExtractData<CommandDeviceLaserPointer>(&message);
                     qDebug() << "COMMAND LASER ILLUM: " << message.HEADER.MESSAGE_IDENT << Qt::hex << data->Command;
                  }
                  );


Dispatcher->AppendCallback<CommandAiming1>( [this](MessageType& message)
                  {
                     auto data = DispatcherType::ExtractData<CommandAiming2>(&message);
                     qDebug() << "[ COMMAND SECELT AIM ]"  << data->Command.first << data->Command.second;
                     ModuleImageProc1->SlotSelectObject(data->Command);;
                  }
                  );

Dispatcher->AppendCallback<CommandAiming2>( [this](MessageType& message)
                  {
                     auto data = DispatcherType::ExtractData<CommandAiming1>(&message);
                     qDebug() << "[ COMMAND AIMING SET AIM ]" << data->Command.first << data->Command.second;
                     if(data->CommandType == 0) data->Command >> *ModuleAiming1->PortSetAiming;
                     if(data->CommandType == 0) data->Command >> *ModuleAiming1->PortCorrection;
                  }
                  );

Dispatcher->AppendCallback<CommandDevice<0>>( [this](MessageType& message)
                  {
                     auto data = DispatcherType::ExtractData<CommandDevice<0>>(&message);
                     qDebug() << "[ COMMAND DEVICE 0 ]" << data->Command << data->CommandParam.ParamFloat;
                       ModuleAiming1->setCommand(*data);
                     //ModuleAiming2->setCommand(*data);
                  }
                  );

Dispatcher->AppendCallback<CommandDevice<1>>( [this](MessageType& message)
                  {
                     auto data = DispatcherType::ExtractData<CommandDevice<1>>(&message);
                     qDebug() << "[ COMMAND DEVICE 1 ]" << data->Command << data->CommandParam.ParamFloat;

                     if(data->Command == 0)
                     {
                     ModuleImageProc1->SetThreshold(data->CommandParam.ParamFloat);
                     ModuleImageProc2->SetThreshold(data->CommandParam.ParamFloat);
                     ModuleImageProc3->SetThreshold(data->CommandParam.ParamFloat);
                     }
                     
                     if(data->Command == 1)
                     {
                     qDebug() << "[ IMAGE TRACKERS RESET  ]";
                     //ModuleImageProc1->SetStateReset();
                     ModuleImageProc2->SetStateReset();
                     ModuleAiming1->SetReset();
                     //ModuleImageProc3->SetStateWork();
                     }
                  }
                  );


Dispatcher->AppendCallback<CommandDevice<2>>( [this](MessageType& message)
                  {
                     auto data = DispatcherType::ExtractData<CommandDevice<2>>(&message);
                     qDebug() << "[ COMMAND DEVICE 2 ]" << data->Command << data->CommandParam.ParamFloat;
                  }
                  );

Dispatcher->AppendCallback<CommandDevice<3>>( [this](MessageType& message)
                  {
                     auto data = DispatcherType::ExtractData<CommandDevice<2>>(&message);
                     qDebug() << "[ COMMAND DEVICE 3 ]" << data->Command << data->CommandParam.ParamFloat;
                  }
                  );




Dispatcher3->AppendCallback<RequestState<0,int32_t>>( [this](MessageType& message)
             {
                auto data = DispatcherType::ExtractData<RequestState<0,int32_t>>(&message);
                //qDebug() << OutputFilter::Filter(200) << "[ ROTARY POS ]" << data->Param1/5000 << data->Param2/5000;
                DeviceRotary->putMessage(*data);
             }
             );


Dispatcher4->AppendCallback<CommandSetPair<1>>( [this](MessageType& message)
            {
             auto data = DispatcherType::ExtractData<CommandSetPair<1>>(&message);

             MeasurePeriod++;
             MeasurePeriod.getMilliseconds() >> Stat1;
             //qDebug() << OutputFilter::Filter(30) << "[REMOTE AIMING]" << data->Command.first << data->Command.second 
             //         << "[PERIOD]" << MeasurePeriod.getMilliseconds() << Stat1.GetAvarageValue();
             
             data->Command >> *ModuleAiming2;
            }
            );

Dispatcher4->AppendCallback<GenericFrame<0,4>>( [this](MessageType& message)
            {
             auto data = DispatcherType::ExtractData<GenericFrame<0,4>>(&message);

             DeviceRanger->putMessage(*data);
             //qDebug() << OutputFilter::Filter(30) << "[REMOTE AIMING]" << data->Command.first << data->Command.second 
             //         << "[PERIOD]" << MeasurePeriod.getMilliseconds() << Stat1.GetAvarageValue();
             
             //data->Command >> *ModuleAiming2;
            }
            );



qDebug() << "===============================================";
}
