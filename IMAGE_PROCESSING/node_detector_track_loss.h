#ifndef node_detector_track_loss_H
#define node_detector_track_loss_H
#include "interface_pass_coord.h"
#include "thread_operation_nodes.h"
#include "engine_statistics.h"
#include <memory>

//ListInputs
// coord object abs stable [0]
// size roi                [1]
// center roi              [2]
// coord object abs        [3]
// coord object ROI        [4]
// size width image        [5]

class DetectorInputAdapter;
class DetectorTrackLoss : public PassCoordClass<float>
{
  enum ListParams { COORD_STABLE=0, SIZE_ROI=1, CENTER_ROI=2, COORD_ABS=3,COORD_ROI=4,SIZE_IMAGE=5};
  enum ListValues { OFFSET1=0, OFFSET2=1, OFFSET3=2, OFFSET4=3, OFFSET5 =4, OFFSET6=5};
public:
   DetectorTrackLoss();
   DetectorTrackLoss(const std::vector<float>& GainsInput,const std::vector<float>& ThresholdsInput);

   void init(std::vector<float> GainsInput = {1,1,1,1,1}, std::vector<float> ThreshInput = {10,10,10});
   std::string TAG_NAME{QString("[ %1 ] ").arg("DETECTOR_LOSS",16).toStdString()};
   StatisticValue<float> StatSignal{200};

   ~DetectorTrackLoss(){};
   bool isDetected() { return isDetectedLoss; }

   void getSignalLoss()
   {
                                SignalCummulative = 0;
      for(auto Signal: Signals) SignalCummulative += Signal; 
               SignalCummulative >> StatSignal;

               isDetectedLoss = StatSignal.ValueAvarage > SignalThreshold; 

               //qDebug() << "[DETECTOR LOSS]" << SignalCummulative << StatSignal.ValueAvarage << isDetectedLoss;
   }
   void reset() 
   {  qDebug() << TAG_NAME.c_str() << "[RESET]"; 
      for(auto& Signal: Signals) Signal = 0; StatSignal.reset(); isDetectedLoss = false; SignalCummulative = 0; }

       bool isDetectedLoss = false;
       float SignalCummulative = 0;
       float SignalThreshold = 0.6; 
       std::vector<std::function<float (std::pair<float,float> input)>> Filters; 

       std::vector<std::pair<float,float>> ListInputs; 
                        std::vector<float> ListValues; 

       std::vector<float> Signals; 
                                   int current_input = 0;
   std::vector<float> Thresholds;
   std::vector<float> Gains;

   void appendFilter(std::function<float (std::pair<float,float> input)> Filter, std::string info = "[APPEND FILTER]",
                                                                                  float Gain = 1, float Threshold = 0);

	const QPair<float, float>& getOutput() { return ListInputs[0]; };

	void setInput(const QPair<float, float>& Coord) 
   {
         Signals[current_input] = Filters[current_input](Coord)*Gains[current_input];
   //qDebug() << OutputFilter::Filter(10) << TAG_NAME.c_str() << "[INPUT]" << ListInputs[0] << ListInputs[1];
   };
   void printSignals(int filter)
   { qDebug() << OutputFilter::Filter(filter) << TAG_NAME.c_str() << "[SIGNALS]" 
                                                              << Signals[0] << Signals[1] 
                                                              << Signals[2] << Signals[3] 
                                                              << Signals[4] << Signals[5] << Signals[6]
                                                               << "[LOSS]" << isDetected(); 

    for(int n = 0; n < 7; n++) if(Signals[n] > SignalThreshold*0.8) printSignal(Signals[n], n); };

   void printSignal(float signal, int number) { if(number < FiltersPrint.size()) FiltersPrint[number](); }

   std::vector<std::function<void ()>> FiltersPrint; 


   std::vector<std::shared_ptr<DetectorInputAdapter>> Inputs;
   std::shared_ptr<DetectorInputAdapter> operator[](int num) 
   { 
      if(num >= Inputs.size()) Inputs.push_back(std::make_shared<DetectorInputAdapter>(this));

      return Inputs[num]; 
   }
   QStringList InfoList;

   DetectorTrackLoss& operator()(int num) 
   { 
     //qDebug() << "[INPUT]" << num;
     current_input = num; return *this; 
   }

   void printInputs() 
   { 
      for(auto& str: InfoList) qDebug() << str.toStdString().c_str();
      qDebug() << "GAINS" << Gains.size() << "SIGNALS" << Signals.size();
   }
};
class DetectorInputAdapter: public PassCoordClass<float>
{
   public:
   explicit DetectorInputAdapter(DetectorTrackLoss* Link)
   {
      Detector = Link;
      number = number_inputs; number_inputs++;
   }
   DetectorTrackLoss* Detector = nullptr;
   int number = 0;
   static int number_inputs;

	void setInput(const QPair<float, float>& Coord) override
   {
      Coord >> (*Detector)(number);
   };
};

#endif
