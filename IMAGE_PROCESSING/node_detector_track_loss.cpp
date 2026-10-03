#include "node_detector_track_loss.h"
#include "thread_operation_nodes.h"
#include <algorithm>
#include <cmath>
int DetectorInputAdapter::number_inputs = 0;

//ListInputs
// coord object abs stable [0]
// size roi                [1]
// center roi              [2]
// coord object abs        [3]
// coord object ROI        [4]
// size width image        [5]

void DetectorTrackLoss::init(std::vector<float> GainsInput, std::vector<float> ThreshInput)
{
   StatSignal.setModeSingle(false);

   ThreshInput.insert(ThreshInput.begin(),0);
   ThreshInput.insert(ThreshInput.begin(),0); 

   std::string info = "[FILTER INPUT] COORD_STA  [SIGNAL] NONE";
   appendFilter( [this](std::pair<float,float> input) mutable -> float { ListInputs[COORD_STABLE] = input; return 0; }, info); 

               info = "[FILTER INPUT] COORD_ROI  [SIGNAL] NONE";

   NodeCoordGain<float> NodeHalf{2,2};
   appendFilter( [this](std::pair<float,float> input) -> float 
   { 
       ListInputs[SIZE_ROI  ] = input; 
       ListInputs[CENTER_ROI].first  = input.first/2; 
       ListInputs[CENTER_ROI].second = input.second/2; 
      return 0; 
   },info); 

   //===================================================================================
               info = std::string("[FILTER INPUT] COORD_ABS  [SIGNAL] DIFF(STABLE-ABS)") + "[THRESH]" + std::to_string(ThreshInput[2]);
   appendFilter( [this](std::pair<float,float> input) mutable -> float                                                   
               {
                                                      ListInputs[COORD_ABS] = input;
               auto Diff = ListInputs[COORD_STABLE] - ListInputs[COORD_ABS];
               ListValues[OFFSET1] = std::hypot(Diff.first,Diff.second);

               return std::clamp<float>(ListValues[OFFSET1],0,Thresholds[2])/Thresholds[2]; },info,GainsInput[2], ThreshInput[2]);



   //===================================================================================
               info = "[FILTER INPUT] COORD_ABS  [SIGNAL] STEP(LENGTH(COORD_ROI))";
   NodeCoordDifference<float> DiffNode;
        StatisticCoord<float> StatNodeCoord; 

   float Threshold = 0; 
   appendFilter( [DiffNode, StatNodeCoord, Threshold,this](std::pair<float,float> Input) mutable-> float                     
                 {
                     Input >> DiffNode >> StatNodeCoord; auto& StepAvg = StatNodeCoord.CoordAvarage;
                                                           auto Offset = DiffNode.OutputCoord - StepAvg;
                     ListValues[OFFSET2] = StatNodeCoord.Norm(Offset);

                     Threshold = StatNodeCoord.Norm(StepAvg)*4; if(Threshold <= 0) return 0;
                     return std::clamp<float>(ListValues[OFFSET2],0,Threshold)/Threshold; 
                     },info, GainsInput[1]); 


   //===================================================================================
               info = "[FILTER INPUT] COORD_ROI  [SIGNAL] LENGTH(CENTER-COORD_ROI)";
   NodeCoordPassNorm<float> NodeNorm;
   StatisticValue<float> StatNodeValue{5}; 
                         StatNodeValue.setModeSingle(false);

   appendFilter( [this, StatNodeValue, DiffNode, NodeNorm](std::pair<float,float> Input) mutable-> float
                 {

                  ListInputs[COORD_ROI ] = Input;
                  ListInputs[COORD_ROI ] >> DiffNode; 
                  ListInputs[CENTER_ROI] >> DiffNode >> NodeNorm >> StatNodeValue; 

                  if(!StatNodeValue.isLoaded()) return 0;
                        auto Threshold = ListInputs[SIZE_ROI].first*0.4;

                  ListValues[OFFSET3] = StatNodeValue.ValueAvarage;

                  return ListValues[OFFSET3]/Threshold; },info, GainsInput[2]); 

   
   //===================================================================================
   StatisticValue<float> StatNode{5}; 
   float ThresholdInvert = 2*2;
               info = "[FILTER INPUT] SIZE_WIDTH [SIGNAL] SIZE_IMAGE/SIZE_ROI + WIDTH_IMAGE/WITH_ROI ";
   appendFilter( [this, StatNode, ThresholdInvert](std::pair<float,float> Input) mutable-> float  //INPUT CONTAINS SIZE_IMAGE AND WIDTH_IMAGE IN ROI
       {

           //std::clamp(Input.first,float(0.0),ThresholdInvert) >> StatNode;
           //qDebug()<< OutputFilter::Filter(2) << "[FILTER6]" << Input.first << 80*80 << Input.second << 80 
           //                                                  << StatNode.ValueAvarage << ThresholdInvert;

           Input.first >> StatNode; if(StatNode.ValueAvarage < ThresholdInvert) return 4;

           return 1.00*Input.first/(ListInputs[SIZE_ROI].first*ListInputs[SIZE_ROI].second) +
                  1.00*Input.second/ListInputs[SIZE_ROI].first;
       },info, GainsInput[3]
       );


   //===================================================================================
               info = "[FILTER INPUT] CROSS      [SIGNAL] CROSS";
   appendFilter( [](std::pair<float,float> Input) mutable-> float  //INPUT CONTAINS INDICATORS OBJECT CROSS BORDERS
                 { return (Input.first + Input.second)*0.5; }, info, GainsInput[4]);


   //===================================================================================
                  //qDebug() << OutputFilter::Filter(10) << "[FILTER5]" << NodeNorm.getValue() << StatNodeValue.ValueAvarage << Signals[4] << Threshold;

   FiltersPrint.push_back( [this]() { });
   FiltersPrint.push_back( [this]() { });
   FiltersPrint.push_back( [this]() {
               qDebug() << OutputFilter::Filter(10) 
                        << "[SIGNAL3]" << ListInputs[COORD_STABLE].first << ListInputs[COORD_STABLE].second
                                       << ListInputs[COORD_ABS].first << ListInputs[COORD_ABS].second 
                                       << ListValues[OFFSET1];});
   FiltersPrint.push_back( [this]() {
               qDebug() << "[SIGNAL4]" << ListValues[OFFSET2]; });

   FiltersPrint.push_back( [this]() {
               qDebug() << OutputFilter::Filter(10) 
                        << "[SIGNAL5]" << ListInputs[COORD_ROI].first << ListInputs[COORD_ROI].second
                                       << ListInputs[CENTER_ROI].first << ListInputs[CENTER_ROI].second 
                                       << ListValues[OFFSET3];});
   FiltersPrint.push_back( [this]() { });
   FiltersPrint.push_back( [this]() { });

}

DetectorTrackLoss::DetectorTrackLoss()
{ init(); }

DetectorTrackLoss::DetectorTrackLoss(const std::vector<float>& GainsInput,const std::vector<float>& ThresholdsInput)
{
   //for(auto Gain: GainsInput) qDebug() << TAG_NAME.c_str() << "[GAIN]" << Gain;
   init(GainsInput, ThresholdsInput);
}

void DetectorTrackLoss::appendFilter(std::function<float (std::pair<float,float> input)> Filter, std::string info,
                                                                                       float Gain, float Threshold )
{
   //qDebug() << TAG_NAME.c_str() << info << Gain << Threshold << Filters.size();
   InfoList.push_back(QString(TAG_NAME.c_str()) + QString::fromStdString(info) + QString::number(Gain) + QString::number(Threshold) 
                                                                               + QString::number(Filters.size()));

      Filters.push_back(Filter);
      Signals.push_back(0);
   ListInputs.push_back({0,0});
   ListValues.push_back(0);

        Gains.push_back(Gain);
   Thresholds.push_back(Threshold);
}
