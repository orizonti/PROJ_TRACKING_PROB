#ifndef AIMINGCLASS_H
#define AIMINGCLASS_H

#include <QSettings>
#include <QTimer>
#include <queue>

#include "interface_pass_coord.h"
#include "pid_param_struct.h"
#include "rotate_vector_class.h"
#include "type_block_enum.h"
#include "state_block_enum.h"
#include "pid_class.h"
#include "register_settings.h"
#include "engine_statistics.h"
#include "thread_operation_nodes.h"
#include "module_period_measure.h"
#include "interface_node_signal_adapter.h"
#include "nodes_track_approximation.h"
#include "node_kalman_filter.h"
#include "interface_node_signal_adapter.h"
#include "module_ranger_image.h"
#include "device_rotary_interface.h"

#include "SETTINGS_PATH.h"
#include PATH_SETTINGS_DEFINES

template<typename T>
class TimeIntegratorClass : public PassCoordClass<T>
{
	public:
  PassCoordClass<T>& operator()(float Value) {Saturation.setLimit(Value); return *this; };
  PassCoordClass<T>& operator()(float Value, float Value2) {Saturation.setLimit(Value, Value2); return *this; };
	QPair<T,T> CoordTemp{0,0};
  NodeCoordSaturation<float> Saturation{30000};
  

    std::chrono::time_point<std::chrono::high_resolution_clock> LastTimePoint;
	         float StepPeriod = 0;
  void Reset() { StepPeriod = 0; PassCoordClass<float>::OutputCoord = {0,0}; }

	void setInput(const QPair<T,T>& Coord) override
	{
	auto TimePoint = std::chrono::high_resolution_clock::now();
	    StepPeriod = std::chrono::duration<float>((TimePoint - LastTimePoint)).count(); 

	LastTimePoint = TimePoint; if(StepPeriod*1000 > 50) return;

    //PassCoordClass<float>::OutputCoord = PassCoordClass<float>::OutputCoord + Coord*StepPeriod;
    CoordTemp = PassCoordClass<float>::OutputCoord + Coord*StepPeriod;
    CoordTemp >> Saturation >> PassCoordClass<float>::OutputCoord;
	}
  void setOffset(std::pair<float,float> Coord) { PassCoordClass<float>::OutputCoord += Coord; }  

};

template<typename T>
class IntegratorClass : public PassCoordClass<T>
{
	public:
	void setInput(const QPair<float,float>& Coord) override 
  { PassCoordClass<T>::OutputCoord = PassCoordClass<float>::OutputCoord + Coord; }
  void reset() { PassCoordClass<T>::OutputCoord = {0,0}; }
};


class SignalPortAdapter : public QObject
{
Q_OBJECT
public:
    SignalPortAdapter(){};
    SignalPortAdapter(PassCoordClass<float>* Port){ linkToPort(Port);};
    PassCoordClass<float>* SetCoordPort = 0;
    void linkToPort(PassCoordClass<float>* Port) { SetCoordPort = Port;};

public slots: 
void slotSetCoord(QPair<float,float> Coord) 
{ 
  if(SetCoordPort != 0) Coord >> *SetCoordPort; 
}

};




class AimingClass : public QObject, public PassCoordClass<float>, public DeviceGenericHandleControl
  {
  Q_OBJECT
  public:
  using PairType = QPair<float,float>;
  enum PORTS_OUTPUT { ABSOLUTE_CONTROL = 0, RELATIVE_CONTROL = 1};
  enum AIMING_SCHEME_LIST { SCHEME_INTEGRATOR = 0, SCHEME_PID = 1, 
                            SCHEME_SENSOR = 2, SCHEME_CALIBRATION = 3, SCHEME_DIRECT = 4, SCHEME_DIRECT_MANUAL = 5};

  std::vector<std::string> SCHEME_NAMES{"INTEGRATOR", "PID", "SENSOR", "CALIBRATION", "DIRECT", "MANUAL"};
      
  AimingClass();
  ~AimingClass();
  
             std::string TAG_NAME = QString("[%1] ").arg("AIMING",15).toStdString();
  std::pair<int,int> RANGE_COORDS = SettingsRegister::GetPair("CAMERA_SIZE_ACTIVE");

  bool JumpBlocked = false;

         int NumberChannel = 0;
  static int ModuleCounter;
  QTimer timerProcessAiming;

  TypeEnumBlock  TypeBlock   = TypeEnumBlock::AimingBlock;
   StateEnumBlock StateBlock  = StateEnumBlock::StateBlockDisabled;
  StateEnumAiming AimingState = AimingHalt;

  float sizeWindowApprox = 60;
  float sizeRollbackApprox = 10;
  float sizeFutureStep = sizeRollbackApprox/sizeWindowApprox;
  PolynomApproximation<3> trackApproximation1{(int)sizeWindowApprox,(int)sizeRollbackApprox,0.0001};
  PolynomApproximation<3> trackApproximation2{(int)sizeWindowApprox,(int)sizeRollbackApprox,0.0001};


  NodeValueApprox<float> RangerImageApprox{0,1,0,0};
         RangerProcessor RangerImageProc;

  NodeCoordTransform<float> CorrectorRange{[](PairType p1 ,const PairType& p2) -> PairType 
    {
      PairType p3{0,0}; p3.first  = 0.15*(1.0f/125 - 1.0f/p2.first); 
                        p3.second = 0.00*(1.0f/125 - 1.0f/p2.first); 
                       return p3;
    }};

  NodeCoordGain<float> GainPixelAngle{0.01322};
  NodeCoordGain<float> GainRemote{0.001322};

  std::pair<int,int> CoordOffset = SettingsRegister::GetPair("AIMING_OFFSET");
  std::vector<float> GainList {0.5,
                               0.2,
                               1.0,
                               2.0,
                               1.0,
                               1.0};

  std::vector<float> GainList2
  {
  SettingsRegister::GetValue("GAIN0"),
  SettingsRegister::GetValue("GAIN1"),
  SettingsRegister::GetValue("GAIN2")
  };

  std::vector<float> PeriodList
  {
  SettingsRegister::GetValue("PERIOD0"),
  SettingsRegister::GetValue("PERIOD1"),
  SettingsRegister::GetValue("PERIOD2")
  };

         int periodProcessInput = PeriodList[0];
         int periodProcess      = PeriodList[1];
         int periodSensorInput  = PeriodList[2];

         int freqProcessInput = 1000/periodProcessInput;
         int freqProcess      = 1000/periodProcess;
         int freqSensor       = 1000/periodSensorInput;

  void setPeriodProcess(int period1, int period2)
  { periodProcessInput = period1; freqProcessInput = 1000/periodProcessInput; 
         periodProcess = period2;      freqProcess = 1000/periodProcess; }

  KalmanPixelTracker<3> FilterKalman3{{1.0f/freqProcessInput, 100.0f*GainList2[2], 
                                                              100.0f - 100.0f*GainList2[2], 5.0f,100.0f,500.0f}};
  KalmanPixelTracker<2> FilterKalman2{{1.0f/freqProcessInput, 100.0f*GainList2[2], 
                                                           100.0f - 100.0f*GainList2[2]}};

  KalmanPixelTracker<2> FilterKalman2_2{{1.0f/freqSensor, 2.0f, 1.0f}};
  KalmanPixelTracker<3> FilterKalman3_2{{1.0f/freqSensor, 0.1f, 10.0f, 5.0f,100.0f,500.0f}};


  NodeCoordAvarageStep<float> AvarageStep{8};

  void setCommand(CommandDevice<0> Command);
  void setZoom(float Pos);
  void setGain(float Gain, int Number); 
  void setPID (float Gain, int Number); 
  void setOffset(int Offset, int Number); 

  void setHaltDelayed(int delay);
  void setResume();

  void clearQueue();
  float Ratio = 1;  

  MeasurePeriodNode FrameMeasureDeviceInput;
  MeasurePeriodNode FrameMeasureInput;
  MeasurePeriodNode FrameMeasureControl;
  
       RotateVectorClass<float> Rotation;
  NodeCoordAxisInversion<float> AxisInversion{0};
          StatisticValue<float> StatValue{100};

  NodeCoordDifference<float> Substract;
  NodeCoordDifference<float> Substract2;
         NodeCoordSum<float> Sum;
        NodeCoordGain<float> Gain {10};
        NodeCoordGain<float> Gain2{10};
  NodeCoordSaturation<float> Saturation{30000};
  NodeCoordPassFilter<float> PassFilter{30};
        NodeCoordFlip<float> FlipCoord;
   NodeCoordPassNorm<float> Norm; 
  
  float GetAbsError();
  const QPair<float, float>& getOutput() override;
  const QPair<float, float>& GetAimPosition();  //AIM POSITION IS SET MANUAL OR FROM CAMERA 
  const QPair<float, float>& GetBeamPosition(); //BEAM POSITION IS SET FROM CAMERA 
  const QPair<float, float>& GetAimingError(); 
  const QPair<float, float>& GetDevicePosition();  

  float GetAimingErrorAbs(); 
  
  std::mutex mutexInput;
  bool isInputAvailable=false;

  void setInput (const QPair<float,float>& Coord) override;
  public slots:

  void slotProcessLoop1(); //INTEGRATOR
  void slotProcessLoop2(); //PID_CONTROL LARGE_STEP
  void slotProcessLoop3(); //SENSOR CONTROL WITH KALMAN
  void slotProcessLoopTest(); //SENSOR CONTROL WITH KALMAN
  void slotProcessLoopTest2(); //SENSOR CONTROL WITH KALMAN
                           
  void slotProcessDirect1(); //DIRECT CONTROL PIXEL_ANGLE
  void slotProcessDirect2(); //DIRECT CONTROL PIXEL_ANGLE MANUAL
  void slotProcessCalibration();


  void slotStartProcessing();
  void slotStopProcessing();
  void slotReset();

  signals:
  void signalStateActive();
  void signalStateIdle();
  void signalReset();

  public:
  void setLink(PassCoordClass<float>* Device) override; 

  void SetStateActive(); 
  void SetStateIdle  (); 
  void SetReset();
  void setState(int state);

  void moveToThread(QThread* thread);
  //========================================================
  void SetAimingPosition   (const QPair<float, float>& Coord);
  void SetAimingPositionAbs(const QPair<float, float>& Coord);
  void SetDevicePos(const QPair<float, float>& Coord);

  void SetRangeCoords  (const QPair<float, float>& Range);

  void SetAimingCorrection(const QPair<float, float>& Coord);
  void MoveAimingCorrection (const QPair<float, float>& Velocity);
  void SetOutputCorrection(const QPair<float, float>& Coord);

  //========================================================
  void setProcessScheme(int Scheme);
  
  
  bool isAimingFault();
  void PrintpassCoords(QPair<float,float> Coord);

  void BlockOutput(bool channelx, bool channely);

  //======================================================
  //DeviceGenericHandleControl
	void setParam (uint16_t CommandID, float    CommandParam);
 	void setLevel ( uint32_t Level) {};
	void setEnable(bool OnOff, uint16_t Number = 0);

  NodeSignalAdapter NodeSignalEnable{this,0};
  NodeSignalAdapter NodeSignalFault {this,1};
  NodeSignalAdapter NodeSignalStep {this,5};

  //======================================================
  
  BlockCounterClass PassCounter = BlockCounterClass(200,true);
  
  std::shared_ptr<PortAdapter<AimingClass>> PortSetPosDevice  = nullptr;
  std::shared_ptr<PortAdapter<AimingClass>> PortSetAiming  = nullptr;
  std::shared_ptr<PortAdapter<AimingClass>> PortMoveAiming = nullptr;
  std::shared_ptr<PortAdapter<AimingClass>> PortCalibration= nullptr;
  std::shared_ptr<PortAdapter<AimingClass>> PortCorrection = nullptr;
  std::shared_ptr<PortAdapter<AimingClass>> PortCorrectionOutput = nullptr;

  
  SignalPortAdapter PortSignalSetAiming;
  
  PIDClass ModulePID1;
  PIDClass ModulePID2;
  PIDClass ModulePID3;
  
  StatisticNode<float> AimingStatistic;
  StatisticNode<float> FaultStatistic;
  
  
  //DESIERED COORDS THAT GET FROM CAMERA OR SET MANUAL
  float ErrorNorm = 0;
  float ErrorNorm2 = 0;
  QPair<float, float> CoordNullPosition {0.0,0.0}; 
  QPair<float, float> CoordAim          {0.0,0.0}; 
  QPair<float, float> CoordInput        {0.0,0.0}; 
  QPair<float, float> CoordProc         {0.0,0.0}; 

  QPair<float, float> CenterPoint       {0.0,0.0}; 

  QPair<float, float> CoordAimCorrection{0.0,0.0}; 
  QPair<float, float> CoordOutputCorrection{0.0,0.0}; 
  QPair<float, float> CoordCorrectCalib{0.0,0.0}; 

  QPair<float, float> CoordDevicePos    {0.0,0.0}; 
  QPair<float, float> ZeroCoord         {0.0,0.0}; 
  
  //PROCESSING COORDS DURING AIMING
  QPair<float, float> CoordAimingError    {640.0,640.0};
  QPair<float, float> CoordAimingErrorDisp{0.0,0.0};
  QPair<float, float> VectorVelocityOutput{0.0,0.0};
  QPair<float, float> VectorAccelOutput   {0.0,0.0};
  QPair<float, float> VectorOutput        {0.0,0.0};
  QPair<float, float> VectorOutput2       {0.0,0.0};
  QPair<float, float> VectorCorrection    {0.0,0.0};
  QPair<float, float> VectorPosJump       {0.0,0.0};
  QPair<float, float> VectorOutputProlong {0.0,0.0};
  QPair<float, float> VectorStep          {0.0,0.0};
  //==========================================
  std::queue<QPair<float,float>> CoordsInput;  

  TimeIntegratorClass<float> Integrator;
  TimeIntegratorClass<float> IntegratorInput;
  TimeIntegratorClass<float> IntegratorInput2;
      IntegratorClass<float> IntegratorInput3;
  bool TestFlag = false;
};


#endif //AIMINGCLASS_H

