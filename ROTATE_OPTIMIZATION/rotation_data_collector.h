#ifndef ROTATION_FIND_EXECUTOR_H
#define ROTATION_FIND_EXECUTOR_H

#include "interface_pass_coord.h"
#include <QSettings>
#include <QTimer>
#include "thread_operation_nodes.h"
#include <functional>

#include <QThread>
#include <qnamespace.h>

#define TRANSFORM_SCALE 1

#include "device_generic_interface.h"
#include "connection_interface.h"
#include "message_command_structures.h"
#include "message_struct_generic_ext.h"
#include "message_header_generic_ext.h"

#define TRANSFORM_SCALE 1

using vector_points = const std::vector<QPair<float,float>>&;
using DeviceTypeDataCollector = DeviceGenericInterface<ConnectionInterface, 
                                MessageGenericExt<CommandSetTwoPair<0> ,MESSAGE_HEADER_EXT>, 
                                CommandSetTwoPair<0>>;
class RotationDataCollector :public QObject , public DeviceTypeDataCollector
{
    Q_OBJECT
public:
   RotationDataCollector(std::shared_ptr<ConnectionInterface> Connection = nullptr ,QObject* parrent = 0);
   RotationDataCollector(std::shared_ptr<PassCoordClass<float>> Base, std::shared_ptr<PassCoordClass<float>> Rot,
                         std::shared_ptr<ConnectionInterface> Connection = nullptr ,QObject* parrent = 0);
   
   std::string TAG_NAME{"[ROT FIND]"};
   QThread ThreadProcess;
   
   //==============================================================================================
   void SetTestPoints(std::vector<QPair<float,float>> points) { StorageInputPop.SetCoords(points); data_size = points.size(); };
   void GenerateTestPoints(int Radius, std::pair<float,float> Offset, int number_points); //TEST CIRCLE POINTS THAT WILL BE PUSH TO ROTATION DEVICE
   //==============================================================================================
   
   std::pair<float,float> getAvarage(NodeCoordStorage<float>& Storage);
   void SetAvaraging(int avarage_window) { window_size = avarage_window; };
   
   int window_size = 16;
   int data_size = 512*2;
   
   QTimer timerStepper;
   std::shared_ptr<PassCoordClass<float>> BaseObject = nullptr;
   std::shared_ptr<PassCoordClass<float>> RotationObject = nullptr;
   
   //=========================================================
   QPair<float,float> AimingCoord{0,0};
   QPair<float,float> NullCoord{0,0};
   
   NodeCoordAvargeGliding<float> AvaragingInput {window_size};
   NodeCoordAvargeGliding<float> AvaragingOutput{window_size};
   
   NodeCoordPopInput   <float> StorageInputPop;
   NodeCoordPassWait   <float> PassWait;
   NodeCoordPassShutter<float> PassShutter;
   NodeCoordDetector   <float> Detector{2};

   NodeCoordGain<float> Gain;
   
   NodeCoordStorage<float> StorageInput{data_size};
   NodeCoordStorage<float> StorageOutput{data_size};
   //=========================================================
   
   std::vector<QPair<float,float>> DataPointsRestored;
   
   void setTolerance(float Value) { Detector.tolerance = Value; qDebug() << TAG_NAME.c_str() << "[SET INPUT TOLERANCE]" << Value; }
   void moveToThread(QThread* thread = nullptr);
   void SetRotatedModules(std::shared_ptr<PassCoordClass<float>> Base, std::shared_ptr<PassCoordClass<float>> Rot);

	 void setEnable(bool OnOff, uint16_t Number = 0) override 
   {
     if(OnOff && Number == 1) emit SignalStartProcess(); else emit SignalStopProcess(); 
     if(OnOff && Number == 2) qDebug() << TAG_NAME.c_str() << "[RESET DONT WORK]";
   };

	std::function<void(QString)> PrintInterfaceDebug = [this](QString str){ qDebug() << str;};
	std::function<void(QString)> PrintInterface = [this](QString str){ emit SignalNewString(str);};

	void PrintData(QPair<float,float> PointInput, QPair<float,float> PointOutput, int counter) 
	{

		if(counter % 10 != 0) return;
        auto str = QString("%8 [WAIT] %6 %7 [INPUT]  %1 %2  [OUTPUT]  %3 %4  [COUNT] %5 [APPEND]")
	   .arg(PointInput.first,7,'f',2).arg(PointInput.second,7,'f',2)
	   .arg(PointOutput.first,7,'f',2).arg(PointOutput.second,7,'f',2)
	   .arg(StorageOutput.getAvailable())
	   .arg(AimingCoord.first,7,'f',2).arg(AimingCoord.second,7,'f',2).arg(TAG_NAME.c_str());

		PrintInterfaceDebug(str);
	};

	void PrintData(const std::vector<QPair<float,float>>& Points, int channel) 
  { 
    emit SignalPrintPoints(Points,channel);
  };

  void SaveMeasureDataToFile(QString Filename);

private:

public slots:
void SlotRotationFindProcess(bool StartStop);
void SlotProcessStep();

void StopProcess();
void StartProcess();

signals:
void SignalProcessEnd();
void SignalNewString(QString);
void SignalPrintPoints(float,float,float,float,int);
void SignalPrintPoints(vector_points, int);

void SignalStartProcess();
void SignalStopProcess();

};


#endif 
