#ifndef DEVICE_GENERIC_SETTING_CLASS_H
#define DEVICE_GENERIC_SETTING_CLASS_H

#include <QDebug>

class LoggerNodeClass;
class SinkLoggerFTXUI;

class DeviceGenericSetting
{
  public:
    explicit DeviceGenericSetting(std::string NAME): TAG_NAME(NAME)
  {
    qDebug() << "[CRATE DEVICE GENERIC SETTING]" << NAME.c_str();
    ListCoord.fill(QPair<float,float>(0,0));
    ListParam.fill(0.5);
    ListProcess.fill(0.5);

    ListParamDisplay.resize(4,0);
    ListCoordDisplay.resize(4,{0,0});

    ListParamSorted.resize(4,0);
    ListCoordSorted.resize(4,{0,0});
  }

  std::string TAG_NAME;
  int NumberLogger = 0;

  std::shared_ptr<LoggerNodeClass> node_logger = nullptr;
  void linkSink(std::shared_ptr<SinkLoggerFTXUI> sink);

  std::array<QPair<float,float>,20> ListCoord  ;
               std::array<float,20> ListParam  ;
               std::array<float,20> ListProcess;

  std::vector<int> MapCoordOutput{0,1,2,3};
  std::vector<int> MapParamOutput{0,1,1,2};

  std::vector<QPair<float,float>> ListCoordDisplay;
               std::vector<float> ListParamDisplay;

  std::vector<QPair<float,float>> ListCoordSorted;
               std::vector<float> ListParamSorted;

  std::mutex mutexCoord;
  std::mutex mutexParam;

  void setMappingDisplay(std::vector<int> map_coord, std::vector<int> map_param) 
  {
     ListCoordDisplay.resize(map_coord.size());
     ListParamDisplay.resize(map_param.size());
  }

  void mapInputOutput()
  {
    mutexCoord.lock();
    auto Output = ListCoordSorted.begin(); 
    for(auto Pos: MapCoordOutput) { *Output = ListCoord[Pos]; Output++; if(Output == ListCoordSorted.end()) break; }
    mutexCoord.unlock();

    mutexParam.lock();
    auto Output2 = ListParamSorted.begin(); 
    for(auto Pos: MapParamOutput) { *Output2 = ListParam[Pos]; Output2++; if(Output2 == ListParamSorted.end()) break; }
    mutexParam.unlock();
  }
  
  std::vector<QPair<float,float>>& getCoordDisplay()
  { 
    mutexCoord.lock(); ListCoordDisplay = ListCoordSorted; mutexCoord.unlock();
    return ListCoordDisplay;
  };
               
  std::vector<float>& getParamDisplay()
  { 
    mutexParam.lock(); ListParamDisplay = ListParamSorted; mutexParam.unlock();
    return ListParamDisplay;
  };


};

#endif
