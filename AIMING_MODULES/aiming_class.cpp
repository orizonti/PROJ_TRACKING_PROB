#include "aiming_class.h"
#include "debug_output_filter.h"
#include "interface_pass_coord.h"
#include "register_settings.h"
#include "rotate_vector_class.h"
#include "state_block_enum.h"
#include <QTimer>
#include <QFile>
#include "engine_statistics.h"
#include "thread_operation_nodes.h"
#include <QThread>



int AimingClass::ModuleCounter = 0;

AimingClass::~AimingClass() 
{ 
  qDebug() << TAG_NAME.c_str() << "DELETE";
}


const QPair<float,float>& AimingClass::getOutput() { return this->VectorOutput; }

AimingClass::AimingClass()
{
  ModuleCounter++; NumberChannel = ModuleCounter;

  TAG_NAME = QString("[%1_%2 ]").arg("AIMING",15).arg(NumberChannel).toStdString();
	//======================================================================
  PortSetAiming   = std::make_shared<PortAdapter<AimingClass>>();
  PortMoveAiming  = std::make_shared<PortAdapter<AimingClass>>();
  PortCalibration = std::make_shared<PortAdapter<AimingClass>>();
  PortCorrection  = std::make_shared<PortAdapter<AimingClass>>();
  PortCorrectionOutput = std::make_shared<PortAdapter<AimingClass>>();
  PortSetPosDevice = std::make_shared<PortAdapter<AimingClass>>();

  PortSignalSetAiming.linkToPort(PortSetAiming.get());

         PortSetAiming->linkAdapter(this,&AimingClass::SetAimingPosition,   &AimingClass::GetAimPosition);
        PortMoveAiming->linkAdapter(this,&AimingClass::MoveAimingCorrection,&AimingClass::GetAimPosition);
       PortCalibration->linkAdapter(this,&AimingClass::SetAimingPositionAbs,   &AimingClass::GetBeamPosition);

        PortCorrection->linkAdapter(this,&AimingClass::SetAimingCorrection, &AimingClass::GetAimingError);
  PortCorrectionOutput->linkAdapter(this,&AimingClass::SetOutputCorrection, &AimingClass::GetAimingError);
  PortSetPosDevice->linkAdapter(this,&AimingClass::SetDevicePos, &AimingClass::GetDevicePosition);


	//==================================================================

  auto path = QString("/home/%1/DATA/TrackingProject/MEASURES/MeasureData.txt").arg(SettingsRegister::GetString("USER"));
  Rotation.LoadRotationFromFile(path);

  qDebug() << TAG_NAME.c_str() << "[ROTATION FILE] " << path;
                                            
  QObject::connect(this, SIGNAL(signalStateIdle())  , this, SLOT(slotStopProcessing  ()), Qt::QueuedConnection); 
  QObject::connect(this, SIGNAL(signalStateActive()), this, SLOT(slotStartProcessing()) , Qt::QueuedConnection); 
  QObject::connect(this, SIGNAL(signalReset())      , this, SLOT(slotReset())           , Qt::QueuedConnection);


  qDebug() << TAG_NAME.c_str() << "[PERIOD INPUT  ]" << periodProcessInput; 
  qDebug() << TAG_NAME.c_str() << "[PERIOD PROCESS]" << periodProcess; 
  qDebug() << TAG_NAME.c_str() << "[AIMING SCHEME ]" << SettingsRegister::GetValue("AIMING_SCHEME"); 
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

	NodePID.setGainList(12.000, 0.1000, 0.0100, 1, 0.6);
	NodePID.setMaxList (18.000, 0.4000, 0.0100, 1, 0.5);
	NodePID.setIncList (0.1000, 0.0050, 0.0050, 0, 0.0);

  switch(Scheme)
  {
    case SCHEME_PID_SLOW  : QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop1()));
                            NodePID.setGainList(2.000, 0.0100, 0.0100, 1, 0.6);
                            break;
    case SCHEME_PID       : QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop2()));
                            break;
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

float AimingClass::GetAbsError() { return std::hypot(CoordAimingError.first, CoordAimingError.second); }

const QPair<float,float>& AimingClass::GetDevicePosition()  { return CoordDevicePos; }
const QPair<float,float>& AimingClass::GetAimPosition()  { return CoordAim; }
const QPair<float,float>& AimingClass::GetBeamPosition() { return CoordInput; }
const QPair<float,float>& AimingClass::GetAimingError()  
{ 
  CoordInput >> Substract;
   CoordAim >> Substract >> CoordAimingError;
                     return CoordAimingError; 
}

float AimingClass::GetAimingErrorAbs() { return std::hypot(CoordAimingError.first, CoordAimingError.second); }

void AimingClass::SetRangeCoords(const QPair<float, float>& Range)
{
  RANGE_COORDS = Range;
}

void AimingClass::SetAimingPosition(const QPair<float,float>& Coord)       
{ 
  CoordAim = QPair<float,float>(RANGE_COORDS.first*Coord.first, RANGE_COORDS.second*Coord.second); 
  qDebug() << TAG_NAME.c_str() << "[ COORD AIM ]" << CoordAim.first << CoordAim.second;
}

void AimingClass::SetAimingPositionAbs(const QPair<float,float>& Coord) { CoordAim = Coord; }
void AimingClass::SetDevicePos(const QPair<float, float>& Coord)        
{ 
  mutexInput2.lock(); CoordSensorInput = Coord; mutexInput2.unlock();
}


void AimingClass::SetAimingCorrection(const QPair<float,float>& Coord)     { CoordAimCorrection    = Coord; }
void AimingClass::SetOutputCorrection(const QPair<float,float>& Coord)     { CoordOutputCorrection = Coord; };

void AimingClass::MoveAimingCorrection(const QPair<float,float>& Velocity) { Velocity >> Integrator2 >> CoordAimCorrection; }


void AimingClass::PrintpassCoords(QPair<float,float> Coord)
{
    FrameMeasureInput++;
    qDebug() << OutputFilter::Filter(40)   << TAG_NAME.c_str() 
                              << "POS "     << CoordInput.first       << CoordInput.second 
                              << "ERROR "   << CoordAimingError.first << CoordAimingError.second 
                              << "OUTPUT"   << VectorOutput.first     << VectorOutput.second
                              << "PERIOD: " << FrameMeasureInput.getMilliseconds() << "[LOOP2]";
}

void AimingClass::BlockOutput(bool channelx, bool channely)
{
  if(channelx) VectorOutput.first = 0;
  if(channely) VectorOutput.second = 0;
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
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
   mutexInput2.lock(); CoordDevicePos = CoordSensorInput; mutexInput2.unlock();

                                                                              FrameMeasureControl++;
   if(isInputAvailable)
   {                                                                          FrameMeasureInput++;
   CoordInput >> Substract;
     CoordAim >> Substract >> CoordAimingError; 
   }

   if(isInputAvailable)
   {                                                                          
     //==========================================================================
        ErrorNorm =  StatisticCoord<float>::Norm(CoordAimingError);
     if(ErrorNorm < 150) NodePID.increment(); 
    //==========================================================================
    

     CoordAimingError >> GainPixelAngle >> NodePID >> Integrator1(120,60) >> AxisInversion(2) >> VectorOutput; 
     VectorOutput >> *NodesLinked[RELATIVE_CONTROL]; 

     qDebug() << OutputFilter::Filter(100)   << TAG_NAME.c_str() << "[LOOP_PID_SLOW]"  
                                           << "[PERIOD_CONTROL]" << FrameMeasureControl.getMilliseconds()
                                           << "[PERIOD_SET]"     << periodProcessInput << periodProcess
                                           << "[INPUT]"          << FrameMeasureInput.getMilliseconds()
                                           << "[PID]" << NodePID.GainList[0]
                                                      << NodePID.GainList[1]
                                                      << NodePID.GainList[2];


     AimingState = AimingLoop;
     return;
   }

   if(AimingState != AimingLoop) return;

     NodePID >> Gain(periodRatio) >> Integrator1(120,20) >> AxisInversion(2) >> VectorOutput; 
     VectorOutput >> *NodesLinked[RELATIVE_CONTROL]; 
}

//ErrorNorm =  StatisticCoord<float>::Norm(CoordAimingError);
//
void AimingClass::makeJump()
{
     qDebug() << Qt::endl << TAG_NAME.c_str() << "[AIMING MAKE JUMP]" << CoordInput.first << CoordInput.second
                                                                      << "[ERROR]" << ErrorNorm;

     CoordAimingError >> GainPixelAngle >> Gain(1) >> AxisInversion(2) >> VectorCorrection; 
     VectorPosJump = CoordDevicePos + VectorCorrection; 

     VectorPosJump >> *NodesLinked[ABSOLUTE_CONTROL];             
                            
     true >> NodeSignalJump; AimingState = AimingJump; 
     resetFilters();
     resetStats(); 
}

void AimingClass::waitJump()
{
     clearQueue();
    CoordDevicePos >> Substract;
     VectorPosJump >> Substract >> CoordAimingError >> Norm >> ErrorNorm2; 
     //qDebug() << OutputFilter::Filter(10) << TAG_NAME.c_str() << "[WAIT JUMP] [MISSMATCH]" << ErrorNorm2;

     if(ErrorNorm2 > 0.01) return;

     AimingState = AimingInit; false >> NodeSignalJump; setJumpBlocked(5000);

     qDebug() << TAG_NAME.c_str() << "[RESUME] [MISSMATCH]" << ErrorNorm2;
}

void AimingClass::slotProcessLoop2()
{
   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
   mutexInput2.lock(); CoordDevicePos = CoordSensorInput; mutexInput2.unlock();

                                                                              FrameMeasureControl++;
   if(isInputAvailable)
   {                                                                          FrameMeasureInput++;
   CoordInput >> Substract;
     CoordAim >> Substract >> CoordAimingError >> Norm >> ErrorNorm; }

   if(AimingState == AimingJump) { waitJump(); return; }

   if(isInputAvailable)
   {                                                                          
     if(ErrorNorm > 140 && JumpAllowed) { makeJump(); return; }
     if(ErrorNorm < 50) NodePID.increment(); 

     CoordAimingError >> GainPixelAngle >> NodePID >> Integrator1(120,60) >> AxisInversion(2) >> VectorOutput; 
     VectorOutput >> *NodesLinked[RELATIVE_CONTROL]; 

     AimingState = AimingLoop;

     //if(!JumpAllowed) qDebug() << TAG_NAME.c_str() << "[LOOP_PID]" << CoordInput.first << CoordInput.second;  

     return;
   }

   if(AimingState != AimingLoop) return;

     NodePID >> Gain(periodRatio) >> Integrator1(120,20) >> AxisInversion(2) >> VectorOutput; 
     VectorOutput >> *NodesLinked[RELATIVE_CONTROL]; 

}

//     qDebug() <<  TAG_NAME.c_str() << "[LOOP2 PROLONG]" << periodProcess << periodProcessInput << Ratio;  
//     qDebug() << OutputFilter::Filter(100)   << TAG_NAME.c_str() << "[LOOP_PID]"  
//                                           << "[PERIOD_CONTROL]" << FrameMeasureControl.getMilliseconds()
//                                           << "[PERIOD_SET]"     << periodProcessInput << periodProcess
//                                           << "[INPUT]"          << FrameMeasureInput.getMilliseconds()
//                                           << "[PID]" << NodePID.GainList[0]
//                                                      << NodePID.GainList[1]
//                                                      << NodePID.GainList[2];

void AimingClass::slotProcessLoop3() 
{ 
   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
   mutexInput2.lock(); CoordDevicePos = CoordSensorInput; mutexInput2.unlock();

   if(AimingState == AimingJump)
   {
      VectorPosJump >> Substract;
     CoordDevicePos >> Substract >> CoordAimingError >> Norm >> ErrorNorm; if(ErrorNorm < 1) AimingState = AimingInit;

     qDebug() << OutputFilter::Filter(20) << TAG_NAME.c_str() << "[WAIT STEP]" << ErrorNorm;
     return;
   }

   if(isInputAvailable)
   {
   FrameMeasureControl++;

   AimingState = AimingLoop;

   CoordInput >> Substract;
     CoordAim >> Substract >> CoordAimingError >> GainPixelAngle  >> Gain(GainList[0]*GainList[4])
                                                                  >> AxisInversion(2) 
                                                                  >> VectorCorrection; 
     //==========================================================================
        ErrorNorm =  StatisticCoord<float>::Norm(CoordAimingError);
     if(ErrorNorm > 140 && AimingState == AimingLoop) 
     { 
       qDebug() << TAG_NAME.c_str() << "[AIMING INIT MODE SET]";

       CoordAimingError >> GainPixelAngle >> Gain(1) >> AxisInversion(2) >> VectorCorrection; 
       VectorPosJump = CoordDevicePos + VectorCorrection; 
       VectorPosJump >> *NodesLinked[ABSOLUTE_CONTROL]; 

       true >> NodeSignalJump; FilterKalman3.reset();
                               FilterKalman2.reset(); AimingState = AimingJump; clearQueue(); return; }   

     if(ErrorNorm < 40 && AimingState == AimingInit) 
     { 
       qDebug() << TAG_NAME.c_str() << "[AIMING LOOP MODE SET]";
       //true >> NodeSignalJump; 
       AimingState = AimingLoop; 
     }   

    GainList[4] = 1; if(ErrorNorm > 60) GainList[4] = 0.6;
    //==========================================================================

    VectorOutput = CoordDevicePos + VectorCorrection; 
    VectorOutput >> FilterKalman3;
    VectorOutput >> FilterKalman2;
    VectorOutput >> AvarageStep;

    VectorOutput >> *NodesLinked[ABSOLUTE_CONTROL]; 
    //VectorOutput >> FilterKalman2 >> *NodesLinked[ABSOLUTE_CONTROL]; 

   
   //if(ErrorNorm > 100)
   //qDebug() << TAG_NAME.c_str() << "[OUTPUT]" << ErrorNorm
   //                                           << FilterKalman2.isLoaded << timerProcessAiming.interval() 
   //                                           << FrameMeasureControl.getMilliseconds();

    BlockOutput(false,false); 
    return;
   }

   if(AimingState != AimingLoop) return;

   if(ErrorNorm < 80 && FilterKalman2.isLoaded) 
   {
        auto vel = FilterKalman2.getVelocity();
        auto acc = FilterKalman2.getAcceleration();
     float param = StatisticCoord<float>::Norm(vel); 

     float tau = 1.0/freqProcess + (1.0/freqProcess)*param*GainList[1];

    if(param > 0.01) 
    { 
    VectorOutput.first  = VectorOutput.first  + vel.first *tau + 0.5*acc.first*tau*tau;
    VectorOutput.second = VectorOutput.second + vel.second*tau + 0.5*acc.second*tau*tau;
    }

   //qDebug() << TAG_NAME.c_str() << "[OUTPUT PROLONG]" << tau;
   VectorOutput >> *NodesLinked[ABSOLUTE_CONTROL]; 

   }

   //qDebug() << OutputFilter::Filter(200) << TAG_NAME.c_str() 
   //                                      << "[LOOP3]"
   //                                      << "[PERIOD INPUT]" << FrameMeasureInput.getMilliseconds()
   //                                      << "[CONTROL]" << FrameMeasureControl.getMilliseconds()
   //                                      << "[ERROR]" << std::hypot(CoordAimingError.first, CoordAimingError.second)
   //                                      << "[GAINS]" << GainList[0] << GainList[1] << GainList[2];

}

void AimingClass::slotProcessLoop4() //PID REMOTE
{
   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); WaitPeriod = 0; }
   mutexInput.unlock();

   mutexInput2.lock(); CoordDevicePos = CoordSensorInput; mutexInput2.unlock();


      WaitPeriod += periodProcess; 
   if(WaitPeriod > 1000 && AimingState == AimingLoop) 
   { 
     qDebug() << TAG_NAME.c_str() << "[WAIT PERIOD EXCEED LIMIT]" << WaitPeriod;
     true >> NodeSignalJump; AimingState = AimingInit; WaitPeriod = 0; return; 
   } 


   FrameMeasureControl++;

   if(isInputAvailable)
   {                                                                          FrameMeasureInput++;
     AimingState = AimingLoop;
     CoordInput >> GainRemote >> NodePID >> Integrator1(120,60) >> AxisInversion(1) >> VectorOutput; 
     VectorOutput >> *NodesLinked[RELATIVE_CONTROL]; 
     CoordInput >> Norm >> ErrorNorm; 

    qDebug() << OutputFilter::Filter(200)   << TAG_NAME.c_str() << "[LOOP PID_REMOTE]"  
                                            << "[PERIOD]"       << FrameMeasureInput.getMilliseconds()
                                            << WaitPeriod << "[ERROR]" << ErrorNorm << "[STATE]" << AimingState;

     if(ErrorNorm < 600) { false >> NodeSignalJump; AimingState = AimingLoop; } 
     //else                { true  >> NodeSignalJump; AimingState = AimingInit; return; } 

     qDebug() << OutputFilter::Filter(200)   << TAG_NAME.c_str() << "[LOOP PID_REMOTE]"  
                                             << "[PERIOD]"       << FrameMeasureInput.getMilliseconds()
                                             << "[ERR]"          << CoordInput.first << CoordInput.second
                                             << "[FRAMES]" << CoordsInput.size()
                                             << "[GAIN]" << GainRemote.GainFirst
                                             << "[PID]" << NodePID.GainList[0]
                                                       << NodePID.GainList[1]
                                                       << NodePID.GainList[2];


     return;
   }

   //if(AimingState != AimingLoop) return;
   //Ratio = float(periodProcess)/float(periodProcessInput);
   //NodePID >> Gain(Ratio) >> Integrator1(120,20) >> AxisInversion(1) >> VectorOutput; 
   //VectorOutput >> *NodesLinked[RELATIVE_CONTROL]; 
}

void AimingClass::slotProcessLoop5() //SENSOSR REMOTE
{

   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); WaitPeriod = 0; }
   mutexInput.unlock();
   mutexInput2.lock(); CoordDevicePos = CoordSensorInput; mutexInput2.unlock();


      WaitPeriod += periodProcess; 
   if(WaitPeriod > 1000 && AimingState == AimingLoop) 
   { 
     qDebug() << TAG_NAME.c_str() << "[WAIT PERIOD EXCEED LIMIT]" << WaitPeriod;
     true >> NodeSignalJump; AimingState = AimingInit; WaitPeriod = 0; return; 
   } 

   if(isInputAvailable)
   {                                                          FrameMeasureInput++; 

     CoordInput >> GainRemote >> Gain(GainList[0]*GainList[4]) >> AxisInversion(1) 
                                                               >> VectorCorrection; 
     CoordInput >> Norm >> ErrorNorm; 

   qDebug() << OutputFilter::Filter(200)   << TAG_NAME.c_str() << "[LOOP SENS_REMOTE]"  
                                         << "[PERIOD]"       << FrameMeasureInput.getMilliseconds()
                                         << WaitPeriod << "[ERROR]" << ErrorNorm << "[STATE]" << AimingState;

     if(ErrorNorm < 600) { false >> NodeSignalJump; AimingState = AimingLoop; } 
     //else                { true  >> NodeSignalJump; AimingState = AimingInit; return; } 

    VectorOutput = CoordDevicePos + VectorCorrection; 
    VectorOutput >> FilterKalman3;
    VectorOutput >> FilterKalman2;

    VectorOutput >> *NodesLinked[ABSOLUTE_CONTROL]; 

    return;
   }


   if(AimingState != AimingLoop) return;

   if(ErrorNorm < 80 && FilterKalman2.isLoaded) 
   {
        auto vel = FilterKalman2.getVelocity();
        auto acc = FilterKalman2.getAcceleration();
     float param = StatisticCoord<float>::Norm(vel); 

     float tau = 1.0/freqProcess + (1.0/freqProcess)*param*GainList[1];

    if(param > 0.01) 
    { VectorOutput.first  = VectorOutput.first  + vel.first *tau + 0.5*acc.first*tau*tau;
      VectorOutput.second = VectorOutput.second + vel.second*tau + 0.5*acc.second*tau*tau; }

      VectorOutput >> *NodesLinked[ABSOLUTE_CONTROL]; 
   }
}
   //qDebug() << OutputFilter::Filter(100) << TAG_NAME.c_str() << "[OUTPUT PROLONG]" << tau;



void AimingClass::clearQueue() { while(!CoordsInput.empty()) CoordsInput.pop(); }


void AimingClass::slotProcessCalibration() { slotProcessLoop2(); }


void AimingClass::slotProcessDirect1()
{
   if (this->StateBlock != StateBlockAtWork) return; 

   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
     
   if(isInputAvailable)
   {
    CoordOffset >> Substract;
    CoordInput  >> Substract >> Rotation >> Gain(GainList[5],GainList[5]) >> VectorOutput;
    BlockOutput(false,false); PassCoordClass::passCoord();

    qDebug() << OutputFilter::Filter(400)   << TAG_NAME.c_str() << "[DIRECT]"
                              << "AIM "     << CoordAim.first       << CoordAim.second 
                              << "OUTPUT"   << VectorOutput.first   << VectorOutput.second
                              << "PERIOD: " << FrameMeasureInput.getMilliseconds();
   }


}


void AimingClass::slotProcessDirect2()
{
   if (this->StateBlock != StateBlockAtWork) return; 

   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();

     
   if(isInputAvailable)
   {
   CoordOffset >> Substract;
     CoordAim  >> Substract >> Rotation >> Gain(GainList[5],GainList[5]) >> VectorOutput;
     //CoordAim  >> Substract >> Gain(GainList[5],GainList[5]) >> VectorOutput;
     
    qDebug() << OutputFilter::Filter(40)   << TAG_NAME.c_str() << "[DIRECT2]"
                              << "AIM "     << CoordAim.first       << CoordAim.second 
                              << "OFFSET "     << CoordOffset.first       << CoordOffset.second 
                              << "OUTPUT"   << VectorOutput.first   << VectorOutput.second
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

  AimingState = AimingInit;
  PassCoordClass::PassBlocked = false;  
  timerProcessAiming.start(periodProcess);
};

void AimingClass::slotStopProcessing() 
{ 
  qDebug() << TAG_NAME.c_str() << "[AIMING STOP]";
  PassCoordClass::PassBlocked = true;  
  AimingState = AimingHalt;
  timerProcessAiming.stop();
  slotReset();
};

void AimingClass::slotReset()
{
  qDebug() << TAG_NAME.c_str() << "[ AIMING RESET ]";
  resetOutput();
  resetFilters();
  resetStats();
}

void AimingClass::resetOutput() 
{
      VectorOutput = {0,0};
  CoordAimingError = {0,0};
}

void AimingClass::resetFilters() 
{ 
  NodePID.reset(); 
  Integrator1.reset();
  Integrator2.reset();
  FilterKalman2.reset();
  FilterKalman3.reset();
  //trackApprox1.reset();
} 


void AimingClass::setParam(uint16_t CommandID, float    CommandParam)
{
        if(CommandID > GainList.size()) return;   
  GainList[CommandID] = CommandParam;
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

void AimingClass::setGain(float Gain, int Number) 
{ 
     if(GainList.size() < Number) return;

     GainList[Number] = Gain; 
     qDebug() << TAG_NAME.c_str() << "[SET GAIN]" << Gain << Number;
}

void AimingClass::setOffset(int Offset, int Number) 
{
  qDebug() << TAG_NAME.c_str() << "[OFFSET]" << CoordOffset.first << CoordOffset.second;
  switch(Number)
  {
    case 1: CoordOffset.first  = Offset; break;
    case 2: CoordOffset.second = Offset; break;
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

          case 5  : setGain(Param,0); break;
          case 6  : setGain(Param,1); break;
          case 7  : setGain(Param,2); break;
          case 8  : setGain(Param,3); break;
          case 9  : setGain(Param,4); break;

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
{ periodProcessInput = period1; freqProcessInput = 1000/periodProcessInput; 
       periodProcess = period2;      freqProcess = 1000/periodProcess; }
       //CoordAimingError >> GainPixelAngle >> Gain(1) >> AxisInversion(2) >> VectorCorrection; 
       //VectorPosJump = CoordDevicePos + VectorCorrection; 
   //BlockOutput(false,false); 
   //if(PassBlocked)  
   //{
   //qDebug() <<  TAG_NAME.c_str() << "[LOOP2 BLOCK]"  << "[INPUT]" << CoordInput.first << CoordInput.second
   //                                                               << CoordAim.first << CoordAim.second 
   //                                                               << CoordAimingError.first << CoordAimingError.second; 
   //}
   
       //qDebug() << Qt::endl;
       //qDebug() << TAG_NAME.c_str() << "[STEP]" << VectorOutput.first << VectorOutput.second
       //                             << "[INT]"  << IntegratorInput.OutputCoord.first << IntegratorInput.OutputCoord.second;
       //

                                      //<< "[INPUT]" << CoordInput.first << CoordInput.second 
                                      //<< "[AIM]"  << CoordAim.first << CoordAim.second
