#include "aiming_class.h"
#include "debug_output_filter.h"
#include "interface_pass_coord.h"
#include "rotate_vector_class.h"
#include "state_block_enum.h"
#include <QTimer>
#include <QFile>
#include "engine_statistics.h"
#include <QThread>



OutputFilter FilterOutput50{20};
OutputFilter FilterOutput2{100};
OutputFilter FilterOutput3{2};
OutputFilter FilterOutput4{200};

int AimingClass::ModuleCounter = 0;

AimingClass::~AimingClass() 
{ 
  qDebug() << TAG_NAME.c_str() << "DELETE";
}


const QPair<float,float>& AimingClass::getOutput() { return this->VectorOutput; }

AimingClass::AimingClass()
{
  ModuleCounter++; NumberChannel = ModuleCounter;

  TAG_NAME = QString("[%1_%2]").arg("AIMING",14).arg(NumberChannel).toStdString();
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
                                            

  QObject::connect(this, SIGNAL(signalStateIdle())  , this, SLOT(slotStopProcessing  ()), Qt::QueuedConnection); 
  QObject::connect(this, SIGNAL(signalStateActive()), this, SLOT(slotStartProcessing()) , Qt::QueuedConnection); 
  QObject::connect(this, SIGNAL(signalReset())      , this, SLOT(slotReset())           , Qt::QueuedConnection);

  setProcessScheme(TypeAimingSchemeUsed);

  qDebug() << TAG_NAME.c_str() << "[PERIOD INPUT  ]" << periodProcessInput; 
  qDebug() << TAG_NAME.c_str() << "[PERIOD PROCESS]" << periodProcess; 
  qDebug() << TAG_NAME.c_str() << "[AIMING SCHEME ]" << TypeAimingSchemeUsed; 
}

void AimingClass::setHaltDelayed(int Delay)
{
  qDebug() << TAG_NAME.c_str() << "[SET HALT DELAY]" << Delay;
  BlockInput = true;
  QTimer::singleShot(Delay,[this]() { BlockInput = false; qDebug() << TAG_NAME.c_str() << "[RESUME]"; } );
}

void AimingClass::setProcessScheme(int Scheme)
{
  timerProcessAiming.disconnect(nullptr,nullptr,nullptr);

  qDebug() << TAG_NAME.c_str() << "[SET SCHEME]" << Scheme;

	ModulePID1.setGainList(1.00,0.10,0.030,1);
	ModulePID2.setGainList(0.30,0.02,0.004,1);
	ModulePID3.setGainList(1,0,0,1);

  switch(Scheme)
  {
    case AIMING_SCHEME_1: QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop1()));
                          break;
    case AIMING_SCHEME_2: QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop2()));
                          break;
    case AIMING_SCHEME_3: QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop3()));
                          break;
    case AIMING_SCHEME_4: QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop4()));
                          break;
    case AIMING_SCHEME_5: QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessLoop7()));
	                        ModulePID1.setGainList(0.85, 0.07, 0.0001, 1);
                          break;
    case AIMING_SCHEME_CALIBRATION: 
    QObject::connect(&timerProcessAiming, SIGNAL(timeout()), this, SLOT(slotProcessCalibration())); break;
  }

}


bool AimingClass::isAimingFault()
{
  return StateBlock == StateBlockDisabled || StateBlock == StateBlockFault || StateBlock == StateBlockBroken;
}

float AimingClass::GetAbsError() { return std::hypot(CoordAimingError.first, CoordAimingError.second); }



void AimingClass::setAimingRegim(TypeEnumAiming Aiming)
{
  AimingState = Aiming;
}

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
void AimingClass::SetDevicePos(const QPair<float, float>& Coord)        { CoordDevicePos = Coord; }

void AimingClass::SetAimingCorrection(const QPair<float,float>& Coord)     { CoordAimCorrection    = Coord; }
void AimingClass::SetOutputCorrection(const QPair<float,float>& Coord)     { CoordOutputCorrection = Coord; };

void AimingClass::MoveAimingCorrection(const QPair<float,float>& Velocity) { Velocity >> Integrator >> CoordAimCorrection; }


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

  if(this->StateBlock != StateBlockAtWork) return; 
  //FrameMeasureInput++;
  //qDebug() << OutputFilter::Filter(50) << TAG_NAME.c_str() << "[ INPUT PERIOD ]" << FrameMeasureInput.getMilliseconds();

  mutexInput.lock(); CoordsInput.push(Coord); mutexInput.unlock(); 
}

void AimingClass::slotProcessLoop1()
{
   //LOOP FOR FAST CONTOUR
   if (this->StateBlock != StateBlockAtWork) return; 

                                                          GainList[4] = 1; 
   if(StatisticCoord<float>::Norm(CoordAimingError) < 40) GainList[4] = 1.3;
   if(StatisticCoord<float>::Norm(CoordAimingError) < 10) GainList[4] = 1.4;
   if(StatisticCoord<float>::Norm(CoordAimingError) < 5 ) GainList[4] = 1.5;
   GainList[0] = GainList[3]*GainList[4];

   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();


   if(isInputAvailable)
   {
     CoordInput >> Substract;
       CoordAim >> Substract >> CoordAimingError >> Gain(GainList[0]) >> IntegratorInput(30000) 
                                                                      >> AxisInversion(2) 
                                                                      >> VectorOutput; 
     PrintpassCoords(CoordInput); 
     BlockOutput(true,true); 
     PassCoordClass::passCoord();
   }

   //if(false) { Reset(); true >> NodeSignalFault; } 
}

void AimingClass::slotProcessLoop2()
{
   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();


   FrameMeasureControl++;
   

   if(isInputAvailable)
   {

   CoordInput >> Substract;
     CoordAim >> Substract >> CoordAimingError; 
     ErrorNorm =  StatisticCoord<float>::Norm(CoordAimingError);

   //if(BlockInput && ErrorNorm < 90) { BlockInput = false; }
   if(BlockInput) return;

     FrameMeasureInput++;

     //qDebug() << TAG_NAME.c_str() 
     //  << "[ERROR]" << CoordAimingError.first << CoordAimingError.second
     //  << "[DEVICE]" << CoordDevicePos.first << CoordDevicePos.second
     //  << "[INT]" << IntegratorInput.OutputCoord.first << IntegratorInput.OutputCoord.second;


     if(ErrorNorm > 90) 
     { 
       CoordAimingError >> GainPixelAngle >> VectorOutput; 
                   IntegratorInput.setOffset(VectorOutput) ;
                   IntegratorInput >> AxisInversion(2) >> VectorOutput; 

       qDebug() << Qt::endl;
       qDebug() << TAG_NAME.c_str() << "[STEP]" << VectorOutput.first << VectorOutput.second
       << "[INT]" << IntegratorInput.OutputCoord.first << IntegratorInput.OutputCoord.second;

       PassCoordClass::passCoord(); setHaltDelayed(500); 
       true >> NodeSignalStep; 
       return;
     }   

     CoordAimingError >> GainPixelAngle >> ModulePID1 >> IntegratorInput(120,60) >> AxisInversion(2) >> VectorOutput; 

    //PrintpassCoords(CoordInput); 
    //BlockOutput(false,false);
    
     qDebug() << OutputFilter::Filter(100)   << TAG_NAME.c_str() << "[PERIOD_CONTROL]" << FrameMeasureControl.getMilliseconds()
                                                                 << "[INPUT]"         << FrameMeasureInput.getMilliseconds()
                                                                 << "[GAIN]" << GainPixelAngle.GainFirst;
     PassCoordClass::passCoord();
   }


   if(BlockInput) return;

   auto Ratio = float(periodProcess)/float(periodProcessInput);
   CoordAimingError >> Gain(Ratio) >> ModulePID1 >> IntegratorInput(120,20) >> AxisInversion(2) >> VectorOutput; 
   PassCoordClass::passCoord();


}


void AimingClass::slotProcessLoop3()
{
   if (this->StateBlock != StateBlockAtWork) return; 

   CoordOutputCorrection = ZeroCoord;
   decltype(CoordInput) RotatedCoord;

   CoordInput >> Substract;
     CoordAim >> Substract >> CoordAimingError >> Rotation >>  Gain(GainList[0]) >> VectorOutput;
                              CoordAimingError >> Rotation >>  Gain(GainList[1]) >> IntegratorInput >> CoordOutputCorrection;

                             VectorOutput.second *= GainList[2];
                             VectorOutput = VectorOutput + CoordOutputCorrection; 
    PassCoordClass::passCoord();
}

void AimingClass::slotProcessLoop4() 
{
   if (this->StateBlock != StateBlockAtWork) return; 

   CoordInput >> Substract;
     CoordAim >> Substract >> CoordAimingError >> PassFilter >> ModulePID1 >> IntegratorInput >> Saturation >> VectorOutput;
     PassCoordClass::passCoord();
}

//================================================================================
//WORK IN LOOP5
//================================================================================

void AimingClass::slotProcessLoop5() 
{ 
  if (this->StateBlock != StateBlockAtWork) return; 


   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();
   
   float GainZoom2 = 0.013;
   float GainZoom3 = 0.0051;
   float GainSmooth = 0.00051;
   float GainWork = GainZoom3;

   if(isInputAvailable)
   {
      CoordInput >> Substract;
        CoordAim >> Substract >> CoordAimingError; 

        if(std::hypot(CoordAimingError.first, CoordAimingError.second) < 40) GainWork = GainZoom3;
        if(std::hypot(CoordAimingError.first, CoordAimingError.second) > 40) GainWork = GainSmooth;

        CoordAimingError >> Gain2(GainWork) >> Gain(GainList[0]) >> AxisInversion(2) >> VectorCorrection; 

    VectorOutput = CoordDevicePos + VectorCorrection; 

    if(std::abs(CoordAimingError.first) > 2)
    {
    qDebug() << OutputFilter::Filter(20)   << TAG_NAME.c_str() << "[ LOOP 5]"
                              << "DEVICE "   << CoordDevicePos.first   << CoordDevicePos.second 
                              << "ERROR "    << CoordAimingError.first << CoordAimingError.second 
                              << "OUTPUT "   << VectorOutput.first     << VectorOutput.second;
                              //<< "CORRECT"   << VectorCorrection.first << VectorCorrection.second 
    }

    PassCoordClass::passCoord();

    //BlockOutput(true,true); 
   }

}

void PrintOutput6(std::pair<float,float> Coord1,
                  std::pair<float,float> Coord2,
                  std::pair<float,float> Coord3 , float Value1, float Value2)
{
    //qDebug() << "[LOOP 6]"
    qDebug() << OutputFilter::Filter(50)   << "[LOOP 6]"
             << "[DEVICE]"   << Coord1.first << Coord1.second 
             << "[OUTPUT]"   << Coord2.first << Coord2.second 
             << "[PROLONG]"  << Coord3.first << Coord3.second
             << "[GAIN 0]" << Value1
             << "[GAIN 1]" << Value2;
}

void AimingClass::slotProcessLoop6() 
{ 
  if (this->StateBlock != StateBlockAtWork) return; 


   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();

   if(isInputAvailable)
   {

    if(std::hypot(CoordAimingError.first, CoordAimingError.second) < 60) GainList[2] = GainList[0];
    if(std::hypot(CoordAimingError.first, CoordAimingError.second) > 60) GainList[2] = GainList[1];

   CoordInput >> Substract;
     CoordAim >> Substract >> CoordAimingError >> Gain2(GainList[2]) >> ModulePID1
                                                               >> AxisInversion(2) 
                                                               >> VectorCorrection; 
    VectorOutput = CoordDevicePos + VectorCorrection; 

    VectorOutput >> SplitToTime1(0) >> trackApproximation1 >> PickValue(1) >> JoinValue;
    VectorOutput >> SplitToTime1(1) >> trackApproximation2 >> PickValue(1) >> JoinValue >> VectorOutputProlong;

    if(std::hypot(CoordAimingError.first, CoordAimingError.second) < 10) 
    {

    auto VectorTemp = VectorOutputProlong - VectorOutput;
    VectorOutput = VectorOutput + VectorTemp*0.3;
    }


    //PrintOutput6(CoordDevicePos,VectorOutput,VectorOutputProlong, 
    //             std::hypot(CoordAimingError.first, CoordAimingError.second) );

    PassCoordClass::passCoord();

    BlockOutput(false,false); 
    return;
   }

    if(std::hypot(CoordAimingError.first, CoordAimingError.second) < 10) 
    {
    trackApproximation1 >> PickValue(1) >> JoinValue;
    trackApproximation2 >> PickValue(1) >> JoinValue >> VectorOutputProlong;

    auto VectorTemp = VectorOutputProlong - VectorOutput;
    VectorOutput = VectorOutput + VectorTemp*0.3*(2.0/55.0);
    //PrintOutput6(CoordDevicePos,VectorOutput,VectorOutputProlong);
    PassCoordClass::passCoord();
    }

}

void AimingClass::slotProcessLoop7() 
{ 
  if (this->StateBlock != StateBlockAtWork) return; 


   mutexInput.lock();         isInputAvailable=false;
   if(!CoordsInput.empty()) { isInputAvailable=true;  CoordInput = CoordsInput.front(); CoordsInput.pop(); }
   mutexInput.unlock();

   if(isInputAvailable)
   {

   CoordInput >> Substract;
     CoordAim >> Substract >> CoordAimingError >> GainPixelAngle  >> ModulePID3
                                                                  >> AxisInversion(2) 
                                                                  >> VectorCorrection; 

    VectorOutput = CoordDevicePos + VectorCorrection; 
    VectorOutput >> AvarageStep >> VectorStep;

    PrintOutput6(CoordDevicePos,VectorOutput,VectorStep, ModulePID1.GainList[0], ModulePID1.GainList[1]);

    PassCoordClass::passCoord();

    BlockOutput(false,false); 
    return;
   }

   //if(std::hypot(CoordAimingError.first, CoordAimingError.second) < 40) 
   //{
   //VectorOutput = VectorOutput + VectorStep*GainList[3]*(1.0/20.0);
   //qDebug() << OutputFilter::Filter(20) << TAG_NAME.c_str() 
   //         << "[MOVE BY STEP]" << VectorStep.second << VectorStep.second << "[GAIN]" << GainList[3];
   //PassCoordClass::passCoord();
   //}

}
//>> IntegratorInput(20,20)


void AimingClass::slotProcessCalibration() { slotProcessLoop2(); }


void AimingClass::setState(int state)
{
  qDebug() << TAG_NAME.c_str() << "[SET STATE]" << state;
  if(state == 0) SetStateIdle();
  if(state == 1) SetStateActive();
}

void AimingClass::SetStateIdle  () { emit signalStateIdle(); }
void AimingClass::SetReset()       { emit signalReset(); }
void AimingClass::SetStateActive() { emit signalStateActive(); }

void AimingClass::slotStartProcessing() 
{ 
  qDebug() << TAG_NAME.c_str() << "[AIMING START]";
  //slotReset();
  //
  ModulePID1.Reset();
  StateBlock = StateBlockAtWork; PassCoordClass::PassBlocked = false;  
  timerProcessAiming.start(periodProcess);
  BlockInput = false;
};

void AimingClass::slotStopProcessing() 
{ 
  qDebug() << TAG_NAME.c_str() << "[AIMING STOP]";
  StateBlock = StateBlockDisabled; PassCoordClass::PassBlocked = true;  
  timerProcessAiming.stop();
  BlockInput = true;
};

void AimingClass::slotReset()
{
  qDebug() << TAG_NAME.c_str() << "[ AIMING RESET ]";

  VectorOutput = QPair<float,float>(0,0);

  AimingStatistic.reset();

        ModulePID1.Reset();
       Integrator.Reset();
  IntegratorInput.Reset();
  PassCoordClass<float>::passCoord(); //RESET ROTARY DEVICE

}


void AimingClass::setParam(uint16_t CommandID, float    CommandParam)
{
        if(CommandID > GainList.size()) return;   
  GainList[CommandID] = CommandParam;
}

void AimingClass::setEnable(bool OnOff, uint16_t Number)
{
  qDebug() << TAG_NAME.c_str() << "[SET ENABLE]" << Number;
  switch(Number)
  {
    case 1: if(OnOff) SetStateActive(); else SetStateIdle(); break;
    case 2:           SetReset(); break;
  }
}

void AimingClass::moveToThread(QThread* thread)
{
  qDebug() << TAG_NAME.c_str() << "[ MOVE TO THREAD ]" << thread;

           QObject::moveToThread(thread);
 timerProcessAiming.moveToThread(thread);
    NodeSignalFault.moveToThread(thread);
   NodeSignalEnable.moveToThread(thread);
}

void AimingClass::setZoom(float Pos) 
{
  auto Gain = 0.0604 - 0.1091*Pos + 0.0508*std::pow(Pos,2);
  GainPixelAngle.setGain(Gain);
  qDebug() << TAG_NAME.c_str() << "[SET ZOOM]" << Pos << "[PIXEL_GAIN]" << Gain;
};

void AimingClass::setGain(float Gain, int Number) 
{ 
     if(GainList.size() < Number) return;
     qDebug() << TAG_NAME.c_str() << "[SET GAIN]" << Gain << Number;

     //GainList[Number] = Gain; 
     ModulePID1.setGain(Gain,Number);
}
void AimingClass::setGainList(float Gain1, float Gain2, float Gain3, float Gain4)
{
  GainList[0] = Gain1;
  GainList[1] = Gain2;
  GainList[2] = Gain3;
  GainList[3] = Gain4; 
}

void AimingClass::setCommand(CommandDevice<0> Command)
{
      auto ID    = Command.Command; 
      auto Param = Command.CommandParam.ParamFloat;
         
        qDebug() << TAG_NAME.c_str() << "[SET COMMAND]" << Command.Command 
                                     << "[PARAM]" << Command.CommandParam.ParamFloat;
        switch(Command.Command)
        {
          case 0: setGain(Param,0); break;
          case 1: setGain(Param,1); break;
          case 2: setGain(Param,2); break;
          case 3: setGain(Param,3); break;
          case 4: setState(Param); break;
          case 5: SetReset(); break;
          case 6: 
                  trackApproximation1.setStepsForecasting(Param);
                  trackApproximation2.setStepsForecasting(Param);
                  break;
          case 7: 
                  GainList[3] = Param;
                  break;
          case 8: setZoom(Param); break;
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
  

