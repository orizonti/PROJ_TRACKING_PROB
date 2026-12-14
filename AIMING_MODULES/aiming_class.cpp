#include "aiming_class.h"
#include "debug_output_filter.h"


#include <QFile>
#include <QThread>

#include "engine_statistics.h"
#include "register_settings.h"
#include "node_logger_class.h"

int AimingClass::ModuleCounter = 0;

AimingClass::~AimingClass() { qDebug() << TAG_NAME.c_str() << "DELETE"; }


const QPair<float,float>& AimingClass::getOutput() { return this->ListCoord[OUTPUT]; }

AimingClass::AimingClass(): 
	NumberChannel(ModuleCounter++),
	DeviceGenericSetting(QString("[%1_%2 ]").arg("AIMING",15).arg(ModuleCounter).toStdString())
{
  qDebug() << TAG_NAME.c_str() << "[INIT]" << NumberChannel;

  RANGE_COORDS = SettingsRegister::GetPair("CAMERA_SIZE_ACTIVE");

	//======================================================================
  PortSetAiming    = std::make_shared<PortAdapter<AimingClass>>();
  PortMoveAiming   = std::make_shared<PortAdapter<AimingClass>>();
  PortCalibration  = std::make_shared<PortAdapter<AimingClass>>();
  PortSetPosDevice = std::make_shared<PortAdapter<AimingClass>>();
  PortCorrection   = std::make_shared<PortAdapter<AimingClass>>();

  PortSignalSetAiming.linkToPort(PortSetAiming.get());

         PortSetAiming->linkAdapter(this,&AimingClass::SetAimingPosition,   &AimingClass::GetAimPosition);
       PortCalibration->linkAdapter(this,&AimingClass::SetAimingPositionAbs,   &AimingClass::GetBeamPosition);
        PortCorrection->linkAdapter(this,&AimingClass::SetAimingCorrection, &AimingClass::GetAimingError);

  PortSetPosDevice->linkAdapter(this,&AimingClass::SetDevicePos, &AimingClass::GetDevicePosition);
	//==================================================================

  //auto path = QString("/home/%1/DATA/TrackingProject/MEASURES/MeasureData.txt").arg(SettingsRegister::GetString("USER"));
  //Rotation.LoadRotationFromFile(path);
  //qDebug() << TAG_NAME.c_str() << "[ROTATION FILE] " << path;
                                            
  QObject::connect(this, SIGNAL(signalStateIdle())  , this, SLOT(slotStopProcessing  ()), Qt::QueuedConnection); 
  QObject::connect(this, SIGNAL(signalStateActive()), this, SLOT(slotStartProcessing()) , Qt::QueuedConnection); 
  QObject::connect(this, SIGNAL(signalReset())      , this, SLOT(slotReset())           , Qt::QueuedConnection);


  ListParam[GAIN0] = SettingsRegister::GetValue("GAIN0"); //GAIN STEP DIRECT CONTROL 
  ListParam[GAIN1] = SettingsRegister::GetValue("GAIN1"); //GAIN KALMAN EXTRAPOLATION TIME
  ListParam[GAIN2] = SettingsRegister::GetValue("GAIN2"); //GAIN DIRECT CONTROL CORRECTION
  ListParam[GAIN3] = SettingsRegister::GetValue("GAIN3");
  ListParam[GAIN4] = SettingsRegister::GetValue("GAIN4");
  ListParam[GAIN5] = SettingsRegister::GetValue("GAIN5");

  //ListParam[PERIOD_INPUT]   = SettingsRegister::GetValue("PERIOD0");
  //ListParam[PERIOD_PROCESS] = SettingsRegister::GetValue("PERIOD1");
  //ListParam[PERIOD_SENSOR]  = SettingsRegister::GetValue("PERIOD2"); 

  ListParam[PERIOD_INPUT]   = 1;
  ListParam[PERIOD_PROCESS] = 1;
  ListParam[PERIOD_SENSOR]  = 1; 
  ListParam[FREQ_INPUT]     = 1000.0/ListParam[PERIOD_INPUT]; 
  ListParam[FREQ_PROCESS]   = 1000.0/ListParam[PERIOD_INPUT]; 
  ListParam[PERIOD_RATIO]   = ListParam[PERIOD_PROCESS]/ListParam[PERIOD_INPUT]; //PERIOD RATIO
                                                                                 
  ListCoord[AIM]    = {0,0};
  ListCoord[INPUT]  = {0,0};
  ListCoord[ERROR]  = {0,0};
  ListCoord[OFFSET] = SettingsRegister::GetPair("AIMING_OFFSET");
  ListCoord[SENSOR] = {0,0};
  ListCoord[SENSOR_INPUT] = {0,0};

  ListCoord[OUTPUT]     = {0,0};
  ListCoord[OUTPUT_REL] = {0,0};
  ListCoord[JUMP]   = {0,0};


  qDebug() << TAG_NAME.c_str() << "[PERIOD INPUT  ]" << ListParam[PERIOD_INPUT]; 
  qDebug() << TAG_NAME.c_str() << "[PERIOD PROCESS]" << ListParam[PERIOD_PROCESS]; 
  qDebug() << TAG_NAME.c_str() << "[AIMING SCHEME ]" << SettingsRegister::GetValue("AIMING_SCHEME"); 

  QObject::connect(&timerImitator, SIGNAL(timeout()), this, SLOT(slotImitateWork()));
  timerImitator.start(1000);
}
void AimingClass::slotImitateWork()
{
	if(ListParam[0] == 10 || ListParam[0] == 0) dir = -dir;

	ListParam[0] += dir;
	ListParam[1] += dir;
	ListParam[2] += dir;
	ListParam[3] += dir;
	mapInputOutput();

	node_logger->slotSendMessage(TAG_NAME + std::string("OUTPUT: ") + std::to_string(ListParam[0]));
//	*node_logger << std::string("OUTPUT: ") + std::to_string(ListParam[0]);
}

void AimingClass::setJumpBlocked(int delay)
{
  JumpAllowed = false;
  QTimer::singleShot(delay,[this]() { JumpAllowed = true; qDebug() << TAG_NAME.c_str() << "[JUMP RESUME]"; } );
}


void AimingClass::setProcessScheme(int Scheme)
{
  timerProcessAiming.disconnect(nullptr,nullptr,nullptr);

  qDebug() << TAG_NAME.c_str() << "[SET SCHEME]" << Scheme;


  switch(Scheme)
  {
    case SCHEME_PID_SLOW  : QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop1()));
                            NodePID.setGainList(1.000, 0.0100, 0.0100, 1, 0.6);
                            break;
    case SCHEME_PID       : QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop2()));
                            break;
    //case SCHEME_PID       : QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoopVel()));
    //                        break;
    case SCHEME_SENSOR    : QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop3()));
                            break;
    case SCHEME_PID_REMOTE    : QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop4()));
                            break;
    case SCHEME_SENSOR_REMOTE    : QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop5()));
                            break;
    case SCHEME_DIRECT: QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessDirect1()));
                        break;
    case SCHEME_DIRECT_MANUAL: QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessDirect2()));
                        break;
    case SCHEME_CALIBRATION: 
    QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessCalibration())); break;
  }

}

void AimingClass::setLink(PassCoordClass<float>* Device) 
{
              if(Device->getPorts().empty()) return;
  for(auto port: Device->getPorts()) NodesLinked.push_back(port.get());

  qDebug() << TAG_NAME.c_str() << "[LINK TO SINK]" << "[PORTS]" << Device->getPorts().size();
}


bool AimingClass::isAimingFault()
{
  return StateBlock == StateBlockDisabled || StateBlock == StateBlockFault || StateBlock == StateBlockBroken;
}

float AimingClass::GetAbsError() { return std::hypot(ListCoord[ERROR].first, ListCoord[ERROR].second); }

const QPair<float,float>& AimingClass::GetDevicePosition()  { return ListCoord[SENSOR]; }
const QPair<float,float>& AimingClass::GetAimPosition()     { return ListCoord[AIM]   ; }
const QPair<float,float>& AimingClass::GetBeamPosition()    { return ListCoord[INPUT] ; }
const QPair<float,float>& AimingClass::GetAimingError()     { return ListCoord[ERROR] ; }

float AimingClass::GetAimingErrorAbs() { return std::hypot(ListCoord[ERROR].first, ListCoord[ERROR].second); }
void AimingClass::SetRangeCoords(const QPair<float, float>& Range)
{
  RANGE_COORDS = Range;
}

void AimingClass::SetAimingPosition(const QPair<float,float>& Coord)       
{ 
  ListCoord[AIM] = QPair<float,float>(RANGE_COORDS.first*Coord.first, RANGE_COORDS.second*Coord.second); 
  qDebug() << TAG_NAME.c_str() << "[ COORD AIM ]" << ListCoord[AIM].first << ListCoord[AIM].second;
}

void AimingClass::SetAimingPositionAbs(const QPair<float,float>& Coord) { ListCoord[AIM] = Coord; }
void AimingClass::SetDevicePos(const QPair<float, float>& Coord)        
{ 
  mutexInput2.lock(); ListCoord[SENSOR_INPUT] = Coord; mutexInput2.unlock();
}

void AimingClass::SetAimingCorrection(const QPair<float,float>& Coord)     { ListCoord[OFFSET] = Coord; }


void AimingClass::PrintpassCoords(QPair<float,float> Coord)
{
    FrameMeasureInput++;
    qDebug() << OutputFilter::Filter(40)   << TAG_NAME.c_str() 
                              << "POS "     << ListCoord[INPUT].first << ListCoord[INPUT].second 
                              << "ERROR "   << ListCoord[ERROR].first << ListCoord[ERROR].second 
                              << "OUTPUT"   << ListCoord[OUTPUT].first     << ListCoord[OUTPUT].second
                              << "PERIOD: " << FrameMeasureInput.getMilliseconds() << "[LOOP2]";
}

void AimingClass::BlockOutput(bool channelx, bool channely)
{
  if(channelx) ListCoord[OUTPUT].first = 0;
  if(channely) ListCoord[OUTPUT].second = 0;
};
   

void AimingClass::setInput(const QPair<float,float>& Coord) 
{ 
  if(this->AimingState == AimingHalt) return; 
  //qDebug() << TAG_NAME.c_str() << "[ INPUT PERIOD ]" << FrameMeasureInput.getMilliseconds();
  //
  //if(!JumpAllowed) qDebug() << TAG_NAME.c_str() << "[AIMING_INPUT]" << Coord.first << Coord.second;  

  mutexInput.lock(); CoordsInput.push(Coord); if(CoordsInput.size() > 5) clearQueue();  mutexInput.unlock(); 
}

void AimingClass::slotProcessLoop1()
{
   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  ListCoord[INPUT] = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
   mutexInput2.lock(); ListCoord[SENSOR] = ListCoord[SENSOR_INPUT]; mutexInput2.unlock();

                                                                              FrameMeasureControl++;
   if(isInputAvailable)
   {                                                                          FrameMeasureInput++;
   ListCoord[INPUT] >> Substract;
     ListCoord[AIM] >> Substract >> ListCoord[ERROR]; 
   }

   if(isInputAvailable)
   {                                                                          
     //==========================================================================
        ListProcess[ERROR0] =  StatisticCoord<float>::Norm(ListCoord[ERROR]);
     if(ListProcess[ERROR0] < 150) NodePID.increment(); 
    //==========================================================================
    

     ListCoord[ERROR] >> GainPixelAngle >> NodePID >> Integrator1(120,60) >> AxisInversion(2) >> ListCoord[OUTPUT]; 
     ListCoord[OUTPUT] >> *NodesLinked[RELATIVE_CONTROL]; 


     AimingState = AimingLoop;
     return;
   }

   if(AimingState != AimingLoop) return;

     NodePID >> Gain(ListParam[PERIOD_RATIO]) >> Integrator1(120,20) >> AxisInversion(2) >> ListCoord[OUTPUT]; 
     ListCoord[OUTPUT] >> *NodesLinked[RELATIVE_CONTROL]; 
}

void AimingClass::makeJump()
{
     qDebug() << TAG_NAME.c_str() << "[AIMING PREPARE JUMP]" << ListCoord[INPUT].first << ListCoord[INPUT].second
                                                                         << "[ERROR]" << ListProcess[ERROR0]
                                                                         << "[GAIN0]" << ListParam[GAIN0];
     if(!FilterKalman2.isLoaded || !JumpAllowed) return; 

     ListCoord[INPUT] = FilterKalman2.getExtrapolation(ListParam[GAIN0]);

     ListCoord[INPUT] >> Substract;
       ListCoord[AIM] >> Substract >> ListCoord[ERROR] >>
                                  GainPixelAngle >> Gain(1) >> AxisInversion(2) >> ListCoord[OUTPUT_REL]; 

     ListCoord[JUMP] = ListCoord[SENSOR] + ListCoord[OUTPUT_REL]; 
     ListCoord[JUMP] >> *NodesLinked[ABSOLUTE_CONTROL];             

     qDebug() << Qt::endl << TAG_NAME.c_str() << "[AIMING MAKE JUMP]" << ListCoord[INPUT].first << ListCoord[INPUT].second
                                                                      << "[ERROR]" << ListProcess[ERROR0];

                            
     true >> NodeSignalJump; AimingState = AimingJump; 
     resetFilters();
     resetStats(); 
}

void AimingClass::waitJump()
{
     clearQueue();
    ListCoord[SENSOR] >> Substract;
     ListCoord[JUMP] >> Substract >> ListCoord[ERROR] >> Norm >> ListProcess[ERROR1]; 

     if(ListProcess[ERROR1] > 0.01) return;

     AimingState = AimingInit; false >> NodeSignalJump; setJumpBlocked(2000);

     qDebug() << TAG_NAME.c_str() << "[RESUME] [MISSMATCH]" << ListProcess[ERROR1];
}

void AimingClass::slotProcessLoop2()
{
   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  ListCoord[INPUT] = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
   mutexInput2.lock(); ListCoord[SENSOR] = ListCoord[SENSOR_INPUT]; mutexInput2.unlock();

                                                                              FrameMeasureControl++;
   if(isInputAvailable)
   {                                                                          FrameMeasureInput++;
   ListCoord[INPUT] >> Substract;
     ListCoord[AIM] >> Substract >> ListCoord[ERROR] >> Norm >> ListProcess[ERROR0]; }

   //if(AimingState == AimingJump) { waitJump(); return; }

   if(isInputAvailable)
   {                                                                          
     NodePID.increment(); 

     ListCoord[ERROR] >> GainPixelAngle >> NodePID >> Integrator1(120,60) >> AxisInversion(2) >> ListCoord[OUTPUT]; 
     ListCoord[OUTPUT] >> *NodesLinked[RELATIVE_CONTROL]; 


     if(!NodesSync.empty()) for(auto Node: NodesSync) this->synchronizeNode(Node);

     //if(ListProcess[ERROR0] > 100) { NodePID.reset(); ListCoord[INPUT] >> FilterKalman2; makeJump(); return; }

     //if(!JumpAllowed) qDebug() << TAG_NAME.c_str() << "[LOOP_PID]" << ListCoord[INPUT].first << ListCoord[INPUT].second;  
     AimingState = AimingLoop;

     //qDebug() << OutputFilter::Filter(30) 
     //  << TAG_NAME.c_str() << "[LOOP_PID]" << NodePID.GainList[0] << NodePID.GainList[1] << NodePID.GainList[2];
     qDebug() << OutputFilter::Filter(20) << TAG_NAME.c_str() 
              << "[LOOP_PID]" << ListCoord[ERROR].first << ListCoord[ERROR].second  
              << "[INT  ]" << Integrator1.OutputCoord.first << Integrator1.OutputCoord.second;

     return;
   }

   if(AimingState != AimingLoop) return;

     NodePID >> Gain(ListParam[PERIOD_RATIO]) >> Integrator1(120,20) >> AxisInversion(2) >> ListCoord[OUTPUT]; 
     ListCoord[OUTPUT] >> *NodesLinked[RELATIVE_CONTROL]; 

}

void AimingClass::slotProcessLoopVel()
{
   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  ListCoord[INPUT] = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
   mutexInput2.lock(); ListCoord[SENSOR] = ListCoord[SENSOR]; mutexInput2.unlock();

                                                                              FrameMeasureControl++;
   if(isInputAvailable)
   {                                                                          FrameMeasureInput++;
   ListCoord[INPUT] >> Substract;
     ListCoord[AIM] >> Substract >> ListCoord[ERROR] >> Norm >> ListProcess[ERROR0]; 

     NodePID.increment(); 

     ListCoord[ERROR] >> GainPixelAngle >> NodePID >> AxisInversion(2) >> ListCoord[OUTPUT]; 
     ListCoord[OUTPUT] >> *NodesLinked[VELOCITY_CONTROL]; 

     AimingState = AimingLoop;

     qDebug() << OutputFilter::Filter(50) << TAG_NAME.c_str() 
              << "[LOOP_PID_VEL] [ERROR]" << ListCoord[ERROR].first << ListCoord[ERROR].second  
                            << "[OUTPUT]" << ListCoord[OUTPUT].first << ListCoord[OUTPUT].second;

     return;
   }


}

void AimingClass::slotProcessLoop3() 
{ 
   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  ListCoord[INPUT] = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
   mutexInput2.lock(); ListCoord[SENSOR] = ListCoord[SENSOR]; mutexInput2.unlock();

   if(AimingState == AimingJump)
   {
      ListCoord[JUMP] >> Substract;
     ListCoord[SENSOR] >> Substract >> ListCoord[ERROR] >> Norm >> ListProcess[ERROR0]; if(ListProcess[ERROR0] < 1) AimingState = AimingInit;

     qDebug() << OutputFilter::Filter(20) << TAG_NAME.c_str() << "[WAIT STEP]" << ListProcess[ERROR0];
     return;
   }

   if(isInputAvailable)
   {
   FrameMeasureControl++;

   AimingState = AimingLoop;

   ListCoord[INPUT] >> Substract;
     ListCoord[AIM] >> Substract >> ListCoord[ERROR] >> GainPixelAngle  >> Gain(ListParam[GAIN0])
                                                            >> AxisInversion(2) 
                                                            >> ListCoord[OUTPUT_REL]; 
     //==========================================================================
        ListProcess[ERROR0] =  StatisticCoord<float>::Norm(ListCoord[ERROR]);
     if(ListProcess[ERROR0] > 140 && AimingState == AimingLoop) 
     { 
       qDebug() << TAG_NAME.c_str() << "[AIMING INIT MODE SET]";

       ListCoord[ERROR] >> GainPixelAngle >> Gain(1) >> AxisInversion(2) >> ListCoord[OUTPUT_REL]; 
       ListCoord[JUMP] = ListCoord[SENSOR] + ListCoord[OUTPUT_REL]; 
       ListCoord[JUMP] >> *NodesLinked[ABSOLUTE_CONTROL]; 

       true >> NodeSignalJump; FilterKalman3.reset();
                               FilterKalman2.reset(); AimingState = AimingJump; clearQueue(); return; }   

     if(ListProcess[ERROR0] < 40 && AimingState == AimingInit) 
     { 
       qDebug() << TAG_NAME.c_str() << "[AIMING LOOP MODE SET]";
       //true >> NodeSignalJump; 
       AimingState = AimingLoop; 
     }   

    //==========================================================================

    ListCoord[OUTPUT] = ListCoord[SENSOR] + ListCoord[OUTPUT_REL]; 
    ListCoord[OUTPUT] >> FilterKalman3;
    ListCoord[OUTPUT] >> FilterKalman2;
    ListCoord[OUTPUT] >> AvarageStep;

    ListCoord[OUTPUT] >> *NodesLinked[ABSOLUTE_CONTROL]; 
    //ListCoord[OUTPUT] >> FilterKalman2 >> *NodesLinked[ABSOLUTE_CONTROL]; 

   
   //if(ListProcess[ERROR0] > 100)
   //qDebug() << TAG_NAME.c_str() << "[OUTPUT]" << ListProcess[ERROR0]
   //                                           << FilterKalman2.isLoaded << timerProcessAiming.interval() 
   //                                           << FrameMeasureControl.getMilliseconds();

    BlockOutput(false,false); 
    return;
   }

   if(AimingState != AimingLoop) return;

   if(ListProcess[ERROR0] < 80 && FilterKalman2.isLoaded) 
   {
     float tau = 1.0/ListParam[FREQ_PROCESS] + (1.0/ListParam[FREQ_PROCESS])*ListParam[GAIN1];
     ListCoord[OUTPUT] = FilterKalman2.getExtrapolation(tau);
     ListCoord[OUTPUT] >> *NodesLinked[ABSOLUTE_CONTROL]; 
   }
}

void AimingClass::slotProcessLoop4() //PID REMOTE
{
   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  ListCoord[INPUT] = CoordsInput.front(); CoordsInput.pop(); ListParam[PERIOD_DELAY] = 0; }
   mutexInput.unlock();

   mutexInput2.lock(); ListCoord[SENSOR] = ListCoord[SENSOR]; mutexInput2.unlock();


      ListParam[PERIOD_DELAY] += ListParam[PERIOD_PROCESS]; 
   if(ListParam[PERIOD_DELAY] > 1000 && AimingState == AimingLoop) 
   { 
     qDebug() << TAG_NAME.c_str() << "[WAIT PERIOD EXCEED LIMIT]" << ListParam[PERIOD_DELAY];
     true >> NodeSignalEnable; AimingState = AimingInit; ListParam[PERIOD_DELAY] = 0; return; 
   } 


   FrameMeasureControl++;

   if(isInputAvailable)
   {                                                                          FrameMeasureInput++;
     AimingState = AimingLoop;
     ListCoord[INPUT] >> GainRemote >> NodePID >> Integrator1(120,60) >> AxisInversion(1) >> ListCoord[OUTPUT]; 
     ListCoord[INPUT] >> Norm >> ListProcess[ERROR0]; 

     ListCoord[OUTPUT] >> *NodesLinked[RELATIVE_CONTROL]; 

     false >> NodeSignalEnable; AimingState = AimingLoop; NodePID.increment();  




     return;
   }

   //if(AimingState != AimingLoop) return;
   //Ratio = float(periodProcess)/float(periodProcessInput);
   //NodePID >> Gain(Ratio) >> Integrator1(120,20) >> AxisInversion(1) >> ListCoord[OUTPUT]; 
   //ListCoord[OUTPUT] >> *NodesLinked[RELATIVE_CONTROL]; 
}
                                             //<< "[FRAMES]" << CoordsInput.size()

void AimingClass::slotProcessLoop5() //SENSOSR REMOTE
{

   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  ListCoord[INPUT] = CoordsInput.front(); CoordsInput.pop(); ListParam[PERIOD_DELAY] = 0; }
   mutexInput.unlock();
   mutexInput2.lock(); ListCoord[SENSOR] = ListCoord[SENSOR]; mutexInput2.unlock();


      ListParam[PERIOD_DELAY] += ListParam[PERIOD_PROCESS]; 
   if(ListParam[PERIOD_DELAY] > 1000 && AimingState == AimingLoop) 
   { 
     qDebug() << TAG_NAME.c_str() << "[WAIT PERIOD EXCEED LIMIT]" << ListParam[PERIOD_DELAY];
     true >> NodeSignalJump; AimingState = AimingInit; ListParam[PERIOD_DELAY] = 0; return; 
   } 

   if(isInputAvailable)
   {                                                          FrameMeasureInput++; 

     ListCoord[INPUT] >> GainRemote >> Gain(ListParam[GAIN0]) >> AxisInversion(1) >> ListCoord[OUTPUT_REL]; 
     ListCoord[INPUT] >> Norm >> ListProcess[ERROR0]; 

   qDebug() << OutputFilter::Filter(200)   << TAG_NAME.c_str() << "[LOOP SENS_REMOTE]"  
                                         << "[PERIOD]"       << FrameMeasureInput.getMilliseconds()
                                         << ListParam[PERIOD_DELAY] << "[ERROR]" << ListProcess[ERROR0] << "[STATE]" << AimingState;

     if(ListProcess[ERROR0] < 600) { false >> NodeSignalJump; AimingState = AimingLoop; } 
     //else                { true  >> NodeSignalJump; AimingState = AimingInit; return; } 

    ListCoord[OUTPUT] = ListCoord[SENSOR] + ListCoord[OUTPUT_REL]; 
    ListCoord[OUTPUT] >> FilterKalman3;
    ListCoord[OUTPUT] >> FilterKalman2;

    ListCoord[OUTPUT] >> *NodesLinked[ABSOLUTE_CONTROL]; 

    return;
   }


   if(AimingState != AimingLoop) return;

   if(ListProcess[ERROR0] < 80 && FilterKalman2.isLoaded) 
   {
        auto vel = FilterKalman2.getVelocity();
        auto acc = FilterKalman2.getAcceleration();
     float param = StatisticCoord<float>::Norm(vel); 

     float tau = 1.0/ListParam[FREQ_PROCESS] + (1.0/ListParam[FREQ_PROCESS])*param*ListParam[GAIN1];

    if(param > 0.01) 
    { ListCoord[OUTPUT].first  = ListCoord[OUTPUT].first  + vel.first *tau + 0.5*acc.first*tau*tau;
      ListCoord[OUTPUT].second = ListCoord[OUTPUT].second + vel.second*tau + 0.5*acc.second*tau*tau; }

      ListCoord[OUTPUT] >> *NodesLinked[ABSOLUTE_CONTROL]; 
   }
}
   //qDebug() << OutputFilter::Filter(100) << TAG_NAME.c_str() << "[OUTPUT PROLONG]" << tau;



void AimingClass::clearQueue() { while(!CoordsInput.empty()) CoordsInput.pop(); }


void AimingClass::slotProcessCalibration() { slotProcessLoop2(); }


void AimingClass::slotProcessDirect1()
{
   if (this->StateBlock != StateBlockAtWork) return; 

   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  ListCoord[INPUT] = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
     
   if(isInputAvailable)
   {
    ListCoord[OFFSET] >> Substract;
    ListCoord[INPUT]  >> Substract >> Rotation >> Gain(ListParam[GAIN2],ListParam[GAIN2]) >> ListCoord[OUTPUT];
    BlockOutput(false,false); PassCoordClass::passCoord();

    qDebug() << OutputFilter::Filter(400)   << TAG_NAME.c_str() << "[DIRECT]"
                              << "AIM "     << ListCoord[AIM].first       << ListCoord[AIM].second 
                              << "OUTPUT"   << ListCoord[OUTPUT].first   << ListCoord[OUTPUT].second
                              << "PERIOD: " << FrameMeasureInput.getMilliseconds();
   }


}


void AimingClass::slotProcessDirect2()
{
   if (this->StateBlock != StateBlockAtWork) return; 

   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  ListCoord[INPUT] = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();

     
   if(isInputAvailable)
   {
   ListCoord[OFFSET] >> Substract;
     ListCoord[AIM]  >> Substract >> Rotation >> Gain(ListParam[GAIN2],ListParam[GAIN2]) >> ListCoord[OUTPUT];
     
    qDebug() << OutputFilter::Filter(40)    << TAG_NAME.c_str() << "[DIRECT2]"
                              << "AIM "     << ListCoord[AIM].first      << ListCoord[AIM].second 
                              << "OFFSET "  << ListCoord[OFFSET].first   << ListCoord[OFFSET].second 
                              << "OUTPUT"   << ListCoord[OUTPUT].first   << ListCoord[OUTPUT].second
                              << "PERIOD: " << FrameMeasureInput.getMilliseconds();
   }

    BlockOutput(false,false); 
    PassCoordClass::passCoord();
}


void AimingClass::setState(int state)
{
  //qDebug() << TAG_NAME.c_str() << "[SET STATE]" << state;
  if(state == 0) SetStateReset();
  if(state == 1) SetStateActive();
}

void AimingClass::SetStateReset  () { emit signalStateIdle(); }
void AimingClass::SetReset()       { emit signalReset(); }
void AimingClass::SetStateActive() { emit signalStateActive(); }

void AimingClass::slotStartProcessing() 
{ 
  qDebug() << TAG_NAME.c_str() << "[AIMING START]";

  clearQueue();
  AimingState = AimingInit;
  PassCoordClass::PassBlocked = false;  
  timerProcessAiming.start(ListParam[PERIOD_PROCESS]);
};

void AimingClass::slotStopProcessing() 
{ 
  qDebug() << TAG_NAME.c_str() << "[AIMING STOP]";
  PassCoordClass::PassBlocked = true;  
  AimingState = AimingHalt;
  timerProcessAiming.stop();

  for(int n = 0; n < 5; n++) std::pair<float,float>{0,0} >> *NodesLinked[VELOCITY_CONTROL]; 

  resetOutput();
  resetFilters();
  resetStats();
};

void AimingClass::slotReset()
{
  qDebug() << TAG_NAME.c_str() << "[ AIMING RESET ]";
  counter = 50;
  resetOutput();
  resetFilters();
  resetStats();
  resetIntegrators();

  std::pair<float,float>(0,0) >> *NodesLinked[RELATIVE_CONTROL]; 
  std::pair<float,float>(0,0) >> *NodesLinked[RELATIVE_CONTROL]; 

  //for(int n = 0; n < 5; n++) std::pair<float,float>{0,0} >> *NodesLinked[VELOCITY_CONTROL]; 
}

void AimingClass::resetOutput() 
{
      ListCoord[OUTPUT] = {0,0};
  ListCoord[ERROR] = {0,0};
}

void AimingClass::resetFilters() 
{ 
  NodePID.reset(); 
  FilterKalman2.reset();
  FilterKalman3.reset();

  //trackApprox1.reset();
} 

void AimingClass::resetIntegrators() 
{
  Integrator1.reset();
  Integrator2.reset();
}




void AimingClass::moveToThread(QThread* thread)
{
  qDebug() << TAG_NAME.c_str() << "[ MOVE TO THREAD ]" << thread;

           QObject::moveToThread(thread);
 timerProcessAiming.moveToThread(thread);
}

void AimingClass::setZoom(float Pos) 
{
  auto Gain = 0.0604 - 0.1091*Pos + 0.0508*std::pow(Pos,2);
  GainPixelAngle.setGain(Gain);
  qDebug() << TAG_NAME.c_str() << "[SET ZOOM]" << Pos << "[PIXEL_GAIN]" << Gain;
};


void AimingClass::setEnable(bool OnOff, uint16_t Number)
{
  //qDebug() << TAG_NAME.c_str() << "[GOT SIGNAL]" << Number << OnOff ;
  switch(Number)
  {
    case 0: if(OnOff) SetStateActive(); else SetStateReset(); break;
    case 1:           SetReset(); break;
  }
}

void AimingClass::setParam(uint16_t CommandID, float    CommandParam)
{
        if(CommandID > ListParam.size()) return;   
  ListParam[CommandID] = CommandParam;
}

void AimingClass::setOffset(int Offset, int Number) 
{
  qDebug() << TAG_NAME.c_str() << "[OFFSET]" << ListCoord[OFFSET].first << ListCoord[OFFSET].second;
  switch(Number)
  {
    case 1: ListCoord[OFFSET].first  = Offset; break;
    case 2: ListCoord[OFFSET].second = Offset; break;
  }
}

void AimingClass::setPID(float Gain, int Number) { NodePID.setGain(Gain,Number); }


void AimingClass::setCommand(CommandDevice<0> Command)
{
      auto ID    = Command.Command; 
      auto Param = Command.CommandParam.ParamFloat;
         
        qDebug() << TAG_NAME.c_str() << "[SET COMMAND]" << Command.Command 
                                     << "[PARAM]" << Command.CommandParam.ParamFloat;
        switch(Command.Command)
        {
          case 0  : setPID (Param,0); break;
          case 1  : setPID (Param,1); break;
          case 2  : setPID (Param,2); break;
          case 3  : setPID (Param,3); break;
          case 4  : setPID (Param,4); break;

          case 5  : setParam(Param,0); break;
          case 6  : setParam(Param,1); break;
          case 7  : setParam(Param,2); break;
          case 8  : setParam(Param,3); break;
          case 9  : setParam(Param,4); break;

          case 10 : setState(Param) ; break;
          case 11 : SetReset()      ; break;

          case 12 : setOffset(Param,0); break;
          case 13 : setOffset(Param,1); break;

          case 20 : setZoom(Param)  ; break; //20 ID_ZOOM_DEVICE
          default: qDebug() << TAG_NAME.c_str() << "[ SET PARAM ]" << Command.CommandParam.ParamFloat;
        }
}


//std::chrono::time_point<std::chrono::high_resolution_clock> TimePoint = std::chrono::high_resolution_clock::now();
//std::chrono::time_point<std::chrono::high_resolution_clock> TimePoint2 = std::chrono::high_resolution_clock::now();
//auto StepPeriod = std::chrono::duration<double>((TimePoint2 - TimePoint)).count();
//
//
//
//
  

void PrintOutput6(std::pair<float,float> Coord1,
                  std::pair<float,float> Coord2,
                  std::pair<float,float> Coord3 , float Value1, float Value2)
{
    //qDebug() << "[LOOP 6]"
    qDebug() << OutputFilter::Filter(50)   << "[LOOP 7]"
             << "[DEVICE]"   << Coord1.first << Coord1.second 
             << "[OUTPUT]"   << Coord2.first << Coord2.second 
             << "[STEP]"     << Coord3.first << Coord3.second 
             << "[GAIN 0]" << Value1
             << "[GAIN 1]" << Value2;
}

void AimingClass::setPeriodProcess(int period1, int period2)
{ ListParam[PERIOD_INPUT]   = period1; ListParam[FREQ_INPUT]   = 1000/ListParam[PERIOD_INPUT]; 
  ListParam[PERIOD_PROCESS] = period2; ListParam[FREQ_PROCESS] = 1000/ListParam[PERIOD_PROCESS]; }


void AimingClass::synchronizeNode(std::shared_ptr<AimingClass> NodeAiming)
{
  //NodeAiming->NodePID = this->NodePID;
  NodeAiming->Integrator1.OutputCoord = this->Integrator1.OutputCoord;
  NodeAiming->Integrator1.OutputCoord.first *= -1;

  NodeAiming->Integrator2 = this->Integrator2;
}

       //ListCoord[ERROR] >> GainPixelAngle >> Gain(1) >> AxisInversion(2) >> ListCoord[OUTPUT_REL]; 
       //CoordPosJump = ListCoord[SENSOR] + ListCoord[OUTPUT_REL]; 
   //BlockOutput(false,false); 
   //if(PassBlocked)  
   //{
   //qDebug() <<  TAG_NAME.c_str() << "[LOOP2 BLOCK]"  << "[INPUT]" << ListCoord[INPUT].first << ListCoord[INPUT].second
   //                                                               << ListCoord[AIM].first << ListCoord[AIM].second 
   //                                                               << ListCoord[ERROR].first << ListCoord[ERROR].second; 
   //}
   
       //qDebug() << Qt::endl;
       //qDebug() << TAG_NAME.c_str() << "[STEP]" << ListCoord[OUTPUT].first << ListCoord[OUTPUT].second
       //                             << "[INT]"  << IntegratorInput.OutputCoord.first << IntegratorInput.OutputCoord.second;
       //

                                      //<< "[INPUT]" << ListCoord[INPUT].first << ListCoord[INPUT].second 
                                      //<< "[AIM]"  << ListCoord[AIM].first << ListCoord[AIM].second
//     qDebug() <<  TAG_NAME.c_str() << "[LOOP2 PROLONG]" << periodProcess << periodProcessInput << Ratio;  
//     qDebug() << OutputFilter::Filter(100)   << TAG_NAME.c_str() << "[LOOP_PID]"  
//                                           << "[PERIOD_CONTROL]" << FrameMeasureControl.getMilliseconds()
//                                           << "[PERIOD_SET]"     << periodProcessInput << periodProcess
//                                           << "[INPUT]"          << FrameMeasureInput.getMilliseconds()
//                                           << "[PID]" << NodePID.GainList[0]
//                                                      << NodePID.GainList[1]
//                                                      << NodePID.GainList[2];
//     qDebug() << OutputFilter::Filter(20) 
//       << TAG_NAME.c_str() << "[PID_REMOTE]"  << "[INPUT]" << ListCoord[INPUT].first << ListCoord[INPUT].second
//                           << "[INT  ]" << Integrator1.OutputCoord.first << Integrator1.OutputCoord.second
//                           << "[PID]"   << NodePID.GainList[0]
//                                        << NodePID.GainList[1]
//                                        << NodePID.GainList[2];
   //qDebug() << OutputFilter::Filter(200) << TAG_NAME.c_str() 
   //                                      << "[LOOP3]"
   //                                      << "[PERIOD INPUT]" << FrameMeasureInput.getMilliseconds()
   //                                      << "[CONTROL]" << FrameMeasureControl.getMilliseconds()
   //                                      << "[ERROR]" << std::hypot(ListCoord[ERROR].first, ListCoord[ERROR].second)
   //                                      << "[GAINS]" << GainList[0] << GainList[1] << GainList[2];
//     qDebug() << OutputFilter::Filter(100)   << TAG_NAME.c_str() << "[LOOP_PID_SLOW]"  
//                                           << "[PERIOD_CONTROL]" << FrameMeasureControl.getMilliseconds()
//                                           << "[PERIOD_SET]"     << periodProcessInput << periodProcess
//                                           << "[INPUT]"          << FrameMeasureInput.getMilliseconds()
//                                           << "[PID]" << NodePID.GainList[0]
//                                                      << NodePID.GainList[1]
//                                                      << NodePID.GainList[2];
//
