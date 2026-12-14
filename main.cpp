
//#define NOMINMAX

#include <QApplication>
#include <QWidget>

#include "controller_process_class.h"

#include "widget_processing_image_generic.h"
#include "register_settings.h"
#include "widget_table_group.h"
#include "widget_device_control.h"

#include "SETTINGS_PATH.h"

//#define PROJECT_COMPLEX 1
#define PROJECT_SIMPLE 1 

#include "DataDisplay.h"
#include "DeviceWatcherGeneric.h"
#include <ftxui/component/screen_interactive.hpp>
#include <spdlog/spdlog.h>
#include <spdlog/cfg/env.h>   // support for loading levels from the environment variable
#include <spdlog/fmt/ostr.h>  // support for user defined types
                              //
#include "spdlog/sinks/stdout_color_sinks.h"
#include "SinkLoggerGroupFTXUI.h"


void OpenCL_Init();


template<> constinit const int TypeRegister<CommandSetPair<0>      >::TYPE_ID{0 };
template<> constinit const int TypeRegister<RequestPosRotary       >::TYPE_ID{1 };
template<> constinit const int TypeRegister<CommandAiming1         >::TYPE_ID{2 };
template<> constinit const int TypeRegister<CommandAiming2         >::TYPE_ID{3 };
template<> constinit const int TypeRegister<RequestAiming          >::TYPE_ID{4 };
template<> constinit const int TypeRegister<CommandCheckConnection >::TYPE_ID{5 };
template<> constinit const int TypeRegister<CommandMonitoring<0>   >::TYPE_ID{6 };
template<> constinit const int TypeRegister<CommandMonitoring<1>   >::TYPE_ID{7 };
template<> constinit const int TypeRegister<CommandSetTwoPair<0>   >::TYPE_ID{8 };
template<> constinit const int TypeRegister<RequestState<0,int32_t>>::TYPE_ID{9 };
template<> constinit const int TypeRegister<CommandSetPair<1>     >::TYPE_ID{10};
template<> constinit const int TypeRegister<CommandSetPair<2>     >::TYPE_ID{11};


template<> constinit const int TypeRegister<CommandDevice<0>   >::TYPE_ID{20 };
template<> constinit const int TypeRegister<CommandDevice<1>   >::TYPE_ID{21 };
template<> constinit const int TypeRegister<CommandDevice<2>   >::TYPE_ID{22 };
template<> constinit const int TypeRegister<CommandDevice<3>   >::TYPE_ID{23 };


template<> constinit const int TypeRegister<CommandDeviceLaserPointer>::TYPE_ID{0x110};
template<> constinit const int TypeRegister<CommandDeviceLaserPower  >::TYPE_ID{0x120};
template<> constinit const int TypeRegister<CommandDeviceFocusator   >::TYPE_ID{0x130};
template<> constinit const int TypeRegister<RequestDeviceLaserPointer>::TYPE_ID{0x210};
template<> constinit const int TypeRegister<RequestDeviceLaserPower  >::TYPE_ID{0x220};

template<> constinit const int TypeRegister<SystemState>              ::TYPE_ID{0xA001}; 
template<> constinit const int TypeRegister<ControlRX  >              ::TYPE_ID{0xA002};
template<> constinit const int TypeRegister<ControlTX  >              ::TYPE_ID{0xB001};
template<> constinit const int TypeRegister<MessageRotaryStateJson >  ::TYPE_ID{0x7B22};


template<> constinit const int TypeRegister<GenericFrame<0,6> >  ::TYPE_ID{0x76C}; //RANGER REQUEST
template<> constinit const int TypeRegister<GenericFrame<0,4> >  ::TYPE_ID{0x708}; //RANGER RESPONSE


template<> class TypeRegisterSizes<sizeof(MESSAGE_HEADER_GENERIC)>
{
  public:
      static constexpr std::array<int,100> SIZES
      {
          sizeof(CommandDevice<0>         ),
          sizeof(CommandSetPair<0>        ),
          sizeof(RequestPosRotary         ),
          sizeof(CommandAiming1           ),
          sizeof(CommandAiming2           ),
          sizeof(RequestAiming            ),
          sizeof(CommandDeviceLaserPower  ),
          sizeof(CommandDeviceLaserPointer),
          sizeof(CommandDeviceFocusator   ),
          sizeof(RequestDeviceLaserPower  ),
          sizeof(RequestDeviceLaserPointer),
          sizeof(CommandCheckConnection   ),
          sizeof(CommandSetTwoPair<0>   ),
          sizeof(RequestState<0,int32_t>   )
      };

      static constexpr int HEADER_SIZE = sizeof(MESSAGE_HEADER_GENERIC);
      static constexpr int MinSize = TypeRegisterSizes<0>::GetMinTypeSize(SIZES) + HEADER_SIZE; 
      static constexpr int MaxSize = TypeRegisterSizes<0>::GetMaxTypeSize(SIZES) + HEADER_SIZE; 
};



int main(int argc, char* argv[])
{

  QApplication app(argc,argv);
  SettingsRegister::LoadSettings(PATH_SETTINGS_INI);

  qRegisterMetaType<const QImage&>("QImage");
  qRegisterMetaType<std::pair<float,float>>("std::pair");

  MessageGenericExt<GenericFrame<0,4>,MESSAGE_HEADER_EXT> MessageInput2;
  qDebug() << "[TEST]" << "[RANGER MESSAGE CAN ID]" << Qt::hex << MessageInput2.HEADER.MESSAGE_IDENT;

  //std::string info = cv::getBuildInformation();
  qDebug() << "===========================================================";

  TypeRegister<CommandSetPair<0>  >      ::registerType("SET_POS_ROTARY"); 
  TypeRegister<CommandSetPair<1>  >      ::registerType("REMOTE_AIMING_ERROR"); 
  TypeRegister<CommandSetPair<2>  >      ::registerType("ROTARY_SENSOR_POS"); 
  TypeRegister<RequestPosRotary  >       ::registerType("REQUEST_POS_SCANATOR");
  TypeRegister<CommandAiming1>           ::registerType("COMMAND_AIMING1");
  TypeRegister<CommandAiming2>           ::registerType("COMMAND_AIMING2");
  TypeRegister<CommandMonitoring<0>>     ::registerType("COMMAND_MONITORING_0");
  TypeRegister<CommandMonitoring<1>>     ::registerType("COMMAND_MONITORING_1");
  TypeRegister<RequestAiming >           ::registerType("REQUEST_AIMING");
  TypeRegister<CommandDeviceLaserPower  >::registerType("COMMAND_LASER_POWER");
  TypeRegister<CommandDeviceLaserPointer>::registerType("COMMAND_LASER_POINTER");
  TypeRegister<CommandDeviceFocusator   >::registerType("COMMAND_LASER_FOCUSATOR");
  TypeRegister<RequestDeviceLaserPower  >::registerType("REQUEST_LASER_POWER");
  TypeRegister<RequestDeviceLaserPointer>::registerType("REQUEST_LASER_POINTER");
   TypeRegister<CommandCheckConnection  >::registerType("CHECK_CONNECTION");
     TypeRegister<CommandSetTwoPair<0>  >::registerType("COMMAND_ROTATE_CALIBRATION");

       TypeRegister<GenericFrame<0,6>  >::registerType("RANGER_REQUEST");
       TypeRegister<GenericFrame<0,4>  >::registerType("RANGER_RESPONSE");


                TypeRegister<SystemState>::registerType("SystemStateRotary"); 
               TypeRegister <ControlTX  >::registerType("ControlTXRotary");
                TypeRegister<ControlRX  >::registerType("ControlRXRotary");
                TypeRegister<CommandDevice<0>  >::registerType("CommandDevice0");
                TypeRegister<CommandDevice<1>  >::registerType("CommandDevice1");
                TypeRegister<CommandDevice<2>  >::registerType("CommandDevice2");
                TypeRegister<CommandDevice<3>  >::registerType("CommandDevice3");
                TypeRegister<RequestState<0,int32_t>>::registerType("PlatformState");

  TypeRegister<>::TYPES_INFO.printTypesSignature();
  qDebug() << "===========================================================";

  #ifdef PROJECT_SIMPLE
  auto WindowImageProcessingDisplay = new WidgetProcessingImage("ОБРАБОТКА");
 
  auto WindowProc1Control  = new WidgetDeviceControl("[ШАБЛОН  ]"); 
  auto WindowProc2Control  = new WidgetDeviceControl("[ЦЕНТРОИД]");
  auto WindowProc3Control  = new WidgetDeviceControl("[ДЕТЕКТОР]");
  auto WindowVideoControl  = new WidgetDeviceControl("[ЗАПИСЬ]");
  auto WindowAimingControl = new WidgetDeviceControl("[КОНТУР1 ]");
  auto WindowAimingControl2 = new WidgetDeviceControl("[КОНТУР2 ]");
  auto WindowCalibrationControl = new WidgetDeviceControl("[ПРИВЯЗКА]");

  WindowVideoControl->enableScheme(0,1,0,1,0);  WindowVideoControl->setScheme(0,1,0);
  WindowProc1Control->enableScheme(0,1,0,1,0);  WindowProc1Control->setScheme(0,2,0);
  WindowProc2Control->enableScheme(0,1,0,1,0);  WindowProc2Control->setScheme(0,4,0);
                                                WindowProc2Control->setAutoReset({2,3});

  WindowProc3Control->enableScheme(0,1,0,1,0);  WindowProc3Control->setScheme(0,2,0);
  WindowCalibrationControl->enableScheme(0,0,0,1,0);  WindowCalibrationControl->setScheme(0,2,0);

  WindowProc1Control->setButtonsMode({true,false});  
  WindowProc2Control->setButtonsMode({true,false,true,true}); 
  WindowProc3Control->setButtonsMode({true,false});
  WindowCalibrationControl->setButtonsMode({true,false});


  WindowAimingControl->enableScheme(1,0,0,1,0); WindowAimingControl->setScheme(0,2,0);
  WindowAimingControl->setButtonsMode({true,false});

  WindowAimingControl2->enableScheme(1,0,0,1,0); WindowAimingControl2->setScheme(0,2,0);
  WindowAimingControl2->setButtonsMode({true,false});

  WindowProc1Control->setParamList(1000,50,100);
  WindowProc2Control->setParamList(1000,50,100);
  WindowProc3Control->setParamList(1000,50,100);

  WindowProc1Control->setButtonsName({"ПУСК", "СБРОС"});
  WindowProc2Control->setButtonsName({"ПУСК", "СБРОС","ЯРКИЙ","ТЕМНЫЙ"});
  WindowProc3Control->setButtonsName({"ПУСК", "СБРОС"});
  WindowAimingControl->setButtonsName({"ПУСК", "СБРОС"});
  WindowAimingControl2->setButtonsName({"ПУСК", "СБРОС"});
  WindowCalibrationControl->setButtonsName({"ПУСК", "СБРОС"});
  WindowVideoControl->setButtonsName({"ПУСК"});

  WidgetTableGroup WindowTableGroup;
  WindowTableGroup.AddWidget(WindowImageProcessingDisplay);

//                          if(WindowImageProcessingDisplay->LinkedWidget)
//  WindowTableGroup.AddWidget(WindowImageProcessingDisplay->LinkedWidget);

  WindowTableGroup.AddWidget(WindowProc1Control);
  WindowTableGroup.AddWidget(WindowProc2Control);
  WindowTableGroup.AddWidget(WindowProc3Control);
  WindowTableGroup.AddWidget(WindowAimingControl);
  WindowTableGroup.AddWidget(WindowAimingControl2);
  WindowTableGroup.AddWidget(WindowCalibrationControl);
  WindowTableGroup.AddWidget(WindowVideoControl);

  //WindowTableGroup.setMinimumSize(720,1100);
  WindowTableGroup.setMaximumSize(720,1000);
  WindowTableGroup.move(2290,26);

  ProcessControllerClass*  ProcessController = ProcessControllerClass::GetInstance();
                           ProcessController->setParent(&WindowTableGroup);

  WindowProc1Control->linkToDevice(ProcessControllerClass::ModuleImageProc1);
  WindowProc2Control->linkToDevice(ProcessControllerClass::ModuleImageProc2);
  WindowProc3Control->linkToDevice(ProcessControllerClass::ModuleImageProc3);
  WindowCalibrationControl->linkToDevice(ProcessControllerClass::ModuleDataCollector);

  WindowAimingControl->linkToDevice(ProcessControllerClass::ModuleAiming1 );
  WindowAimingControl2->linkToDevice(ProcessControllerClass::ModuleAiming2 );

  WindowVideoControl->linkToDevice(ProcessControllerClass::DeviceCamera);

  for(auto module: ProcessController->ModulesActive)
  WindowImageProcessingDisplay->linkToModule(module);    

  WindowImageProcessingDisplay->linkToModule(ProcessControllerClass::DeviceCamera);

  auto AimingPort = &ProcessController->ModuleAiming1->PortSignalSetAiming; 
  QObject::connect(WindowImageProcessingDisplay->LabelImageAiming, SIGNAL(signalPosPressed2(QPair<float,float>)), 
                                                       AimingPort, SLOT  (slotSetCoord     (QPair<float,float>))) ;

  QObject::connect(WindowImageProcessingDisplay->LabelImageAiming,SIGNAL(signalPosPressed (QPair<float,float>)), 
                    ProcessControllerClass::ModuleImageProc1.get(),SLOT  (SlotSelectObject (QPair<float,float>))) ;

  QObject::connect(WindowImageProcessingDisplay->LabelImageAiming,SIGNAL(signalPosPressed (QPair<float,float>)), 
                   ProcessControllerClass::ModuleImageProc2.get(),SLOT  (SlotSelectObject (QPair<float,float>))) ;

  #endif


  //======================================================
  auto display = std::make_shared<DataDisplay>();
  QThread thread_watcher;
  DeviceWatcherGeneric watcher(display.get());

  watcher.linkDevice(ProcessControllerClass::ModuleAiming1); 
  watcher.linkDevice(ProcessControllerClass::ModuleAiming2); 
  watcher.linkDevice(ProcessControllerClass::ModuleImageProc1); 
  watcher.linkDevice(ProcessControllerClass::ModuleImageProc2); 
  watcher.linkDevice(ProcessControllerClass::ModuleImageProc3); 
  watcher.linkDevice(ProcessControllerClass::ModuleImageProc4); 

  watcher.moveToThread(&thread_watcher);
  thread_watcher.start();

    auto screen = ftxui::ScreenInteractive::Fullscreen();

    auto render_tick = ([&screen] 
    {
        while(true)
        {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        screen.PostEvent(ftxui::Event::Custom);
        }
    });

    std::thread thread{ [display,&screen]( ) { screen.Loop(display); } }; thread.detach();
    std::thread thread2{ render_tick}; thread2.detach();
  //======================================================
  

  //WindowTableGroup.show();
  #ifdef PROJECT_COMPLEX
  #endif 


  app.exec();
}


//class TestMessageTransmission
//{
//  using MessageType    = MessageGeneric<void*, MESSAGE_HEADER_GENERIC>;
//  using BufferType     = RingBufferGeneric<MESSAGE_HEADER_GENERIC, TypeRegister<>::GetMinTypeSize<sizeof(MESSAGE_HEADER_GENERIC)>(), 20,IteratorMode::Continous>; 
//  using DispatcherType = MessageDispatcher<MESSAGE_HEADER_GENERIC     ,BufferType>;
//  public:
//  TestMessageTransmission()
//  {
//            Connection = std::make_shared<UDPConnectionEngine>();
//            RingBuffer = std::make_shared<BufferType>();
//            Dispatcher = std::make_shared<DispatcherType>();
//   *Connection | RingBuffer | Dispatcher;
//
//    qDebug() << "[ TEST CONNECTION ] 192.168.1.75 3333 REMOTE: 192.168.1.59 2525";  
//    Connection->listenTo("192.168.1.58",3333);
//    Connection->connectTo("192.168.1.121",4444);
//  }
//
//  std::shared_ptr<UDPConnectionEngine>     Connection ;
//  std::shared_ptr<MessageStorageInterface> RingBuffer ;
//  std::shared_ptr<DispatcherType>          Dispatcher ;
//
//  template<typename T> void addType() 
//  { 
//    Dispatcher->AppendCallback<T> ( [](MessageType& Message)
//    {
//     auto data = DispatcherType::ExtractData<T>(&Message); qDebug() << "GET REQUEST: " << TypeRegister<T>::GetTypeName() << data->print();
//    });
//  };
//
//  template<typename T> void pushMessage(const T& Data)
//  {
//     auto Message = new MessageGeneric<T,MESSAGE_HEADER_GENERIC>;   
//          Message->DATA = Data;
//
//    qDebug() << "PUT MESSAGE: " << TypeRegister<T>::GetTypeName() 
//             << " ID: "   << Message->HEADER.MESSAGE_IDENT 
//             << " SIZE: " << Message->HEADER.DATA_SIZE << " SIZE_MESSAGE: " << Message->GetSizeMessage();
//             
//    Connection->slotSendMessage((const char*)Message, Message->GetSizeMessage(),0);
//    delete Message;
//  }
//};

              //====================================================
                //TestMessageTransmission TestTransmission;
                //TestTransmission.addType<CommandSetPair<0>>();
                //TestTransmission.addType<CommandSetPosScanator>();
                //TestTransmission.addType<RequestPosRotary>();
                //TestTransmission.addType<RequestPosScanator>();
                //TestTransmission.addType<CommandAiming1>();
                //TestTransmission.addType<CommandAiming2>();
                //TestTransmission.addType<CommandDeviceLaserPower>();
                //TestTransmission.addType<CommandDeviceLaserPointer>();
                //TestTransmission.addType<RequestDeviceLaserPower>();
                //TestTransmission.addType<RequestDeviceLaserPointer>();

                //TestTransmission.pushMessage(CommandSetPosScanator(20,33));
                //TestTransmission.pushMessage(CommandSetPosScanator(20.2,11.2));
                //TestTransmission.pushMessage(CommandSetPosScanator(2,3));
                //TestTransmission.pushMessage(CommandSetPosScanator(3,5));

                //TestTransmission.pushMessage(CommandAiming1(20,33,1,1));
                //TestTransmission.pushMessage(CommandAiming1(20.2,11.2,2,2));
                //TestTransmission.pushMessage(CommandAiming1(2,3,0,0));
                //TestTransmission.pushMessage(CommandAiming1(3,5,0,0));
                //====================================================

