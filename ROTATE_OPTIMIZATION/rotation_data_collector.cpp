#include "debug_output_filter.h"
#include "rotation_data_collector.h"
#include <chrono>
#include <qnamespace.h>
#include <QFile>

using namespace std;
#define TAG "[ ROT_FIND ]" 
OutputFilter Filter(100);

RotationDataCollector::RotationDataCollector(std::shared_ptr<ConnectionInterface> Connection, QObject* parrent) : 
  QObject(parrent), 
  DeviceTypeDataCollector(Connection)
{
  qDebug() << "[ CREATE ROTATION EXECUTOR EMPTY]";

}

RotationDataCollector::RotationDataCollector(std::shared_ptr<PassCoordClass<float>> Base, 
                                             std::shared_ptr<PassCoordClass<float>> Rot,
                                             std::shared_ptr<ConnectionInterface> Connection, QObject* parrent) : 
 QObject(parrent),
 DeviceTypeDataCollector(Connection)
{
  BaseObject = Base;
	RotationObject = Rot;

  QObject::connect(this, SIGNAL(SignalStartProcess()), this, SLOT(StartProcess()),Qt::QueuedConnection);
  QObject::connect(this, SIGNAL(SignalStopProcess()) , this, SLOT(StopProcess()) ,Qt::QueuedConnection);
}

void RotationDataCollector::SetRotatedModules(std::shared_ptr<PassCoordClass<float>> Base, std::shared_ptr<PassCoordClass<float>> Rot)
{
  BaseObject = Base;
	RotationObject = Rot;
}
void RotationDataCollector::StopProcess()
{
    qDebug() << TAG << "[STOP PROCESS CALIBRATION]"; 
    timerStepper.stop();
    QObject::disconnect(&timerStepper, SIGNAL(timeout()), this, SLOT(SlotProcessStep()));
}
void RotationDataCollector::StartProcess()
{
    
    qDebug() << TAG << "[START PROCESS CALIBRATION]"; 
    //QObject::connect(&timerStepper, SIGNAL(timeout()), this, SLOT(SlotProcessStep()), Qt::QueuedConnection);
    QObject::connect(&timerStepper, SIGNAL(timeout()), this, SLOT(SlotProcessStep()));
    timerStepper.start(5);

      data_size = StorageInputPop.Coords.size();
    AimingCoord = StorageInputPop.PopCoord();
    AimingCoord >> *BaseObject;

}

void RotationDataCollector::SlotRotationFindProcess(bool StartStop)
{
    if(!BaseObject || !RotationObject) { qDebug() << TAG << "ROTATION OBJECTS IS NOT SET CANT START CALIBRATION"; return;};
    if(StartStop) StartProcess(); else StopProcess();
}


void RotationDataCollector::SlotProcessStep()
{
	auto CoordBase = BaseObject->getOutput();     
	auto CoordRot  = RotationObject->getOutput();
  qDebug() << OutputFilter::Filter(200) << TAG_NAME.c_str() 
                                       << "[WAIT]" << AimingCoord.first << AimingCoord.second 
                                       << "[INPUT]" << CoordBase.first << CoordBase.second
                                       << "[DIST]" << Detector.distance
                                       << "[ROT]" << CoordRot.first << CoordRot.second;

  CoordBase >> AvaragingInput(window_size) >> Detector(AimingCoord) 
                                           >> PassShutter(Detector) >> StorageInput;
                                              PassShutter(Detector) >> StorageInputPop >> AimingCoord >> *BaseObject;   

  CoordRot >> AvaragingOutput(window_size) >> PassShutter(Detector) >> StorageOutput; 
                                                                       //======================================
  if(!Detector.isCoordDetected) return;                                            
      Detector.reset();

  CoordBase = StorageInput.getLast();
  CoordRot  = StorageOutput.getLast();
  PrintData(CoordBase,CoordRot,StorageOutput.getAvailable());
  this->sendCommand(CoordBase,CoordRot);

  //qDebug() << Qt::endl << TAG_NAME.c_str() << "[INPUT]" << CoordBase.first << CoordBase.second
  //                             << "[ROT]" << CoordRot.first << CoordRot.second << "[APPEND]"
  //                             << "[COUNT]" << StorageInput.size();

  if(StorageOutput.isLoaded())
  {
    PrintInterface("[ ROTATION CALIBRATION DATA LOADED ]");
    StopProcess(); 
    this->SaveMeasureDataToFile("/home/orangepi/DATA/MEASURE_ROTATION1.txt");
  }
}


void RotationDataCollector::GenerateTestPoints(int Radius, std::pair<float,float> Offset, int number_points)
{
  data_size = number_points;

  std::vector<QPair<float,float>> DataPoints;
	DataPoints.resize(number_points + 1); std::fill(DataPoints.begin(), DataPoints.end(), QPair<float,float>(0,0)); 

	int CurrentPoint = 0;

  QPair<float,float> Point;
	auto GenerateCircle = [number_points,CurrentPoint,Radius, Point, Offset, this]() mutable -> QPair<float,float>
	{
    float current_angle = CurrentPoint*2*M_PI/number_points;
                              Point.first = Radius*std::cos(current_angle) + Offset.first; 
                              Point.second = Radius*std::sin(current_angle) + Offset.second;
		CurrentPoint++; 
		return Point;
	};

  std::generate(DataPoints.begin(), DataPoints.end(),GenerateCircle);
          StorageInputPop.SetCoords(DataPoints);

    qDebug() << "===============================================";
    qDebug() << TAG_NAME.c_str() << "[GENERATED POINT NULL]" << Offset.first << Offset.second;
  for(int n = 0; n < 10; n++) 
    qDebug() << TAG_NAME.c_str() << "[GENERATED POINT]" << StorageInputPop.Coords[n];
    qDebug() << "===============================================";
}

std::pair<float,float> RotationDataCollector::getAvarage(NodeCoordStorage<float>& Storage)
{
	std::pair<float,float> point_avarage{0,0};
	for(auto& point: Storage)
	{
	point_avarage.first += point.first; 
	point_avarage.second += point.second; 
	}
	point_avarage.first /= Storage.size();
	point_avarage.second /= Storage.size();
	return point_avarage;
}

void RotationDataCollector::SaveMeasureDataToFile(QString Filename)
{
    qDebug() << "[ SAVE DATA TO FILE ]" << Filename ;
    QFile data(Filename);
    data.open(QFile::WriteOnly); data.flush();

	QString outString;
	QTextStream out(&outString);
  auto AvarageInput  = getAvarage(StorageInput);
  auto AvarageOutput = getAvarage(StorageOutput);

	out <<"===========================================================" << Qt::endl;
	out <<"[ROTATION]";
	out <<"[ROTATION NOT FOUND YET]"<< Qt::endl;
	out <<"===========================================================" << Qt::endl;
	out <<"[SCALE___] " << 1 << Qt::endl;
	out <<"===========================================================" << Qt::endl;
	out <<"[CENTER__] " << AvarageInput.first  << " "  << AvarageInput.second << " "
	                    << AvarageOutput.first << " "  << AvarageOutput.second << " "<< Qt::endl;
	out <<"===========================================================" << Qt::endl;
	out <<"[MEASURES] " << StorageOutput.size() << Qt::endl;
	out <<"===========================================================" << Qt::endl;

	out << qSetFieldWidth(20) << Qt::right << "[BASE_POINT]" << "[ROTATE_POINT]" << "" << Qt::endl;
	out << qSetFieldWidth(10) << Qt::right << " X " << " Y " << " X " << " Y " << Qt::endl;

  auto OutputIterator = StorageOutput.begin();
	for(auto Coord: StorageInput)
	{
		out << Coord.first << Coord.second << (*OutputIterator).first << (*OutputIterator).second << Qt::endl;
    OutputIterator++;
	}

	data.write(outString.toUtf8());
	data.close();
}



void RotationDataCollector::moveToThread(QThread* thread)
{
  if(thread == nullptr)
  {

  timerStepper.moveToThread(&ThreadProcess);
      QObject::moveToThread(&ThreadProcess);
                             ThreadProcess.start();
  qDebug() << TAG_NAME.c_str() << "[ MOVE TO THREAD ]" << &ThreadProcess;
  }
  else
  {
  timerStepper.moveToThread(thread);
      QObject::moveToThread(thread);

  qDebug() << TAG_NAME.c_str() << "[ MOVE TO THREAD ]" << thread;
  }
}

