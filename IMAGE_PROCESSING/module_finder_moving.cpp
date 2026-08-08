

#include "glib.h"
#include "gmodule.h"
#include "module_image_processing.h"
#include "interface_pass_coord.h"
#include <memory>
#include <opencv2/core.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/imgproc.hpp>
#include <qnamespace.h>

#include <chrono>
#include <debug_output_filter.h>
#include <QThread>

#include "module_finder_moving.h"

#include "debug_output_filter.h"
#include <algorithm>
#include "state_block_enum.h"

void FinderObjectMoving::init()
{
  SetBlockOutput(true);

  makeFilters();
  for(int n = 0; n < 5; n++) 
  { 
           Trackers.push_back(std::make_shared<ImageTrackerCentroid>()); 
           Trackers.back()->SetSlaveMode(ModuleImageProcessing::ModesModule::SlavePassive);
           Trackers.back()->SetStateIdle();
           Trackers.back()->setGains({0.5,1.002,1.02,1.04,1.05,1});
           Trackers.back()->TAG_NAME = QString("[TRACKER] %1").arg(n).toStdString();

    TrackEstimators.push_back(std::make_shared<EstimatorTrackHold<float>>());
  }
  TrackersIdle = Trackers; std::reverse(TrackersIdle.begin(), TrackersIdle.end());
  //for(auto& Tracker: TrackersIdle) qDebug() << "[IDLE]" << Tracker->TAG_NAME.c_str() << Tracker->isIdle();


  std::fill(TrackEstimations.begin(), TrackEstimations.end(),0);
}

FinderObjectMoving::FinderObjectMoving(QObject* parent) : ModuleImageProcessing("[FINDER MOVING   ]",parent)
{ init(); }

FinderObjectMoving::FinderObjectMoving(int width, int height, int size ,QObject* parent): 
                      ModuleImageProcessing(width, height, size, "[FINDER MOVING   ]") 
{ init(); };

FinderObjectMoving::~FinderObjectMoving() { qDebug() << TAG_NAME << "[ DELETE ]"; }


bool FinderObjectMoving::isLinksHoldTrack()
{
                      bool isLinksOnTrack = false;
  for(auto& link: Links) { isLinksOnTrack |= link->isTrackHold(); };                                     
                    return isLinksOnTrack;
}


bool FinderObjectMoving::isTrackerHasDublicate(std::shared_ptr<ImageTrackerCentroid> TrackerCheck)
{
  if(!TrackerCheck->isTrackHold()) return false;

  for(auto& Tracker: Trackers) { if(Tracker == TrackerCheck) continue; 
                                 if(Tracker->isIntersects(TrackerCheck)) return true; }
  return false;
}

//if(Tracker->isIdle())  continue;
//qDebug() << "TRACKER"      << Tracker->TAG_NAME.c_str() << "[INTERSECTS]" << TrackerCheck->TAG_NAME.c_str();

bool FinderObjectMoving::isRectOnTrack(cv::Rect rect)
{
  for(auto& Tracker: Trackers) 
  { if(Tracker->isIntersects(NodeRectToCoord::Convert(rect)) && Tracker->isTrackHold()) return true; }
  return false;
}

void FinderObjectMoving::initTrackers()
{
  for(auto Contour: FindContours)
  {
    if(TrackersIdle.empty()) break;; 
    if(isRectOnTrack(Contour.contRect) ) continue;

    auto Tracker = TrackersIdle.back(); TrackersIdle.pop_back();
    Contour.contRect >> RectToCoord >> *Tracker; 

    qDebug() << Tracker->TAG_NAME << "[INIT TRACKER]" << Contour.contRect.x     << Contour.contRect.y
                                                      << Contour.contRect.width << Contour.contRect.height;
  }
}

void FinderObjectMoving::ProcessImage(cv::Mat& Image)
{
    if(StateProcessing == StatesModule::Disabled) return;

    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));

    backSubstractor->apply(Image, ImageTemp1,0.7); 

                                ImageTemp1 = ImageTemp1*2.5;
                 cv::medianBlur(ImageTemp1, ImageTemp1, 7); 
                 cv::medianBlur(ImageTemp1, ImageTemp1, 7);
                  cv::threshold(ImageTemp1, ImageProcessing,0,255,cv::THRESH_BINARY | cv::THRESH_OTSU);
                 //cv::morphologyEx(ImageTemp1, ImageTemp2, cv::MORPH_OPEN, kernel); 
                                 FindContours.SetImage(ImageProcessing);
                                 FindContours.joinContours();
                                 FindContours.scaleRects(2);
                                 FindContours.PrintContoursRect(ImageProcessing);
                                 //FindContours.PrintContours();
                                 //if(!FindContours.isFound()) ImageProcessing = cv::Scalar(0);
                                 //return;

        if(FindContours.isFound()) initTrackers(); 

        Image >> *Trackers[0] >> *TrackEstimators[0] >> TrackEstimations[0];
        Image >> *Trackers[1] >> *TrackEstimators[1] >> TrackEstimations[1];
        Image >> *Trackers[2] >> *TrackEstimators[2] >> TrackEstimations[2];

        if(Trackers[2]->isIntersects(Trackers)) resetTracker(2);
        if(Trackers[1]->isIntersects(Trackers)) resetTracker(1);

        auto max = std::max_element(TrackEstimations.begin(), TrackEstimations.begin()+3);
        auto num = std::distance   (TrackEstimations.begin(), max);

        if(*max > 20) 
        {
         CoordsObject[0] = Trackers[num]->CoordsObject[0];
          RectsObject[0] = Trackers[num]->RectsObject[0];
        }

           isMoving = TrackEstimators[0]->EstimatorVelocity.isMoving() ||
                      TrackEstimators[1]->EstimatorVelocity.isMoving() ||
                      TrackEstimators[2]->EstimatorVelocity.isMoving();
        if(isMoving) StateProcessing = StatesModule::WorkTrack;


    qDebug() << OutputFilter::Filter(20) 
    << Trackers[1]->TAG_NAME.c_str() << Trackers[1]->isIdle() << int(TrackEstimations[1])
    << Trackers[2]->TAG_NAME.c_str() << Trackers[2]->isIdle() << int(TrackEstimations[2])
    << Trackers[3]->TAG_NAME.c_str() << Trackers[3]->isIdle() << int(TrackEstimations[3]);

}

bool FinderObjectMoving::isCoordValid()
{
  auto NullCoord = SourceImage->getSizeImage()*0.5;
  auto Diff = NullCoord - CoordsObject[0];
  return std::hypot(Diff.first, Diff.second) < NullCoord.second*0.7;
}

void FinderObjectMoving::resetTracker(int number)
{
   qDebug() << TAG_NAME.c_str() << "[RESET TRACKER]" << number;
   Trackers[number]->SlotResetProcessing(); 
   TrackEstimators[number]->reset(); 
   TrackEstimations[number] = 0; 
   TrackersIdle.push_back(Trackers[number]);
}

void FinderObjectMoving::slotProcessImage()
{
  if( isLinksHoldTrack() ) 
  { 
    for(auto& link: Links) { qDebug() << link->TAG_NAME.c_str() << "[ HOLD ]" << link->isTrackHold(); };                                     
    qDebug() << Qt::endl << TAG_NAME.c_str() << "[LINKED HOLD]";
    SlotStopProcessing(); return;
  } 
  if( SourceImage->empty() ) return;                            FrameMeasureInput++; 
                                                                FrameMeasureProcess++; 

                    BufferInput.push_copy(SourceImage->getImageToProcess()); 
  ImageProcessing = BufferInput.front(); if(ImageProcessing.empty())  return;   

  ProcessImage(ImageProcessing); 

  BufferOutput.push(ImageProcessing); isOutputAvailable = true; FrameMeasureProcess++;

  if(isTrackHold()) SetBlockOutput(false); PassCoordClass<float>::passCoord();
}
  //if(isTrackHold()) PassCoordClass<float>::passCoord();

void FinderObjectMoving::SlotStartProcessing() 
{ 
  qDebug() << Qt::endl;

  for(auto& Tracker: Links) Tracker->SetBlockInput(true);
  QTimer::singleShot(300,[this]() { for(auto& Tracker: Links) Tracker->SetBlockInput(false); });
  
  for(auto& Tracker: Links) Tracker->SetStateIdle();

    StateProcessing = StatesModule::Idle; SetBlockOutput(true);
  if(ModeProcessing == ModesModule::SlavePassive) return;
  
  if(!timerProcessImage.isActive()) timerProcessImage.start(); 
  qDebug() << TAG_NAME.c_str() << "[START PROCESSING]" << "[IDLE]"; 
}

void FinderObjectMoving::SlotResetProcessing() 
{ 
  qDebug() << TAG_NAME.c_str() << "[RESET PROCESSING]" << isIdle();
  resetState(); SlotStartProcessing();
  SourceImage->skipFrames();
}


void FinderObjectMoving::resetState()
{
  StateProcessing = StatesModule::Idle; SetBlockOutput(true);
  isMoving = false;
  FindContours.reset();

  for(int n = 0; n < TrackEstimations.size(); n++) TrackEstimations[n] = 0;

  for(auto& Estimator: TrackEstimators) Estimator->reset(); 
  for(auto& Tracker: Trackers) { Tracker->resetState(); Tracker->SetStateIdle(); }

  TrackersIdle = Trackers; std::reverse(TrackersIdle.begin(), TrackersIdle.end());

      auto isMoving = TrackEstimators[0]->EstimatorVelocity.isMoving() ||
                      TrackEstimators[1]->EstimatorVelocity.isMoving() ||
                      TrackEstimators[2]->EstimatorVelocity.isMoving();

  qDebug() << TAG_NAME.c_str() << "[RESET STATE]" << isMoving;
}

void FinderObjectMoving::makeFilters()
{
    backSubstractor = cv::createBackgroundSubtractorMOG2();
    //==================================================================
    cv::Mat kernel1 = (cv::Mat_<double>(3,3) << 0, 0, 0, 
                                                0, 1, 0, 
                                                0, 0, 0);

    FilterSharpen = [kernel1,this](cv::Mat& Image, cv::Mat& ImageOutput)
    { 
    filter2D(Image, ImageOutput, -1 , kernel1, cv::Point(-1, -1), 0, 4);
    };
    //==================================================================

    cv::Mat kernel2 = (cv::Mat_<double>(3,3) << -1, 0, 1, 
                                                -2, 0, -2, 
                                                -1, 0, 1);
    FilterSobel = [kernel2,this](cv::Mat& Image, cv::Mat& ImageOutput)
    { 
    filter2D(Image, ImageOutput, -1 , kernel2, cv::Point(-1, -1), 0, 4);
    };
    //==================================================================

    int erosion_size = 2;
    int dilation_size = 2;
    //int erosion_type = cv::MORPH_RECT;
    int erosion_type = cv::MORPH_CROSS;
    int dilation_type = cv::MORPH_RECT;

    cv::Mat element = getStructuringElement( erosion_type,
                        cv::Size( 2*erosion_size + 1, 2*erosion_size+1 ),
                        cv::Point( erosion_size, erosion_size ) );

    FilterErosion = [element,this](cv::Mat& Image, cv::Mat& ImageOutput)
    { 
    erode( Image, ImageOutput, element );
    };
    //==================================================================

            NodeErosion = [this](cv::Mat& Image) { FilterErosion(Image,Image); };
       NodeMedianFilter = [this](cv::Mat& Image) { cv::medianBlur(Image, Image,3);; };
    NodeThresholdFilter = [this](cv::Mat& Image) { cv::threshold (Image, Image,10,256,cv::THRESH_BINARY); };

    std::vector<std::function<void (cv::Mat&)>> NodesList;
    NodesList.push_back(NodeErosion);
    NodesList.push_back(NodeMedianFilter);
    NodesList.push_back(NodeMedianFilter);
}
//   auto Diff = Trackers[1]->CoordsObject[0] - Trackers[0]->CoordsObject[0];
//   auto dist = std::hypot(Diff.first,Diff.second);
//
//   auto Diff2 = Trackers[2]->CoordsObject[0] - Trackers[0]->CoordsObject[0];
//   auto dist2 = std::hypot(Diff.first,Diff.second);
//    qDebug() << OutputFilter::Filter(10) 
//    << "[TRACK1 ]" << Trackers[0]->isTrackHold() << Trackers[0]->CoordsObject[0].first << Trackers[0]->CoordsObject[0].second
//    << "[TRACK2 ]" << Trackers[1]->isTrackHold() << Trackers[1]->CoordsObject[0].first << Trackers[1]->CoordsObject[0].second
//    << "[TRACK3 ]" << Trackers[2]->isTrackHold() << Trackers[2]->CoordsObject[0].first << Trackers[2]->CoordsObject[0].second
//    << "[MOVING]" << IS_MOVING << dist << dist2;
                                      
  //FilterSharpen(ImageProc1, ImageProc2); 
  //cv::medianBlur(Image      ,ImageProc1 ,7);
  //cv::medianBlur(ImageProc1 ,ImageProc2 ,7);
  //cv::threshold(ImageProc2 ,ImageProc1,Threshold,256,cv::THRESH_BINARY);
