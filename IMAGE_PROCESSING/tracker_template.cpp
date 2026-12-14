#include "tracker_template.h"
#include "debug_output_filter.h"

void ImageTrackerTemplate::slotProcessImage()
{
  //==================================================================================
  //==================================================================================
   //if(SourceImage->empty()) qDebug() << "[STORAGE]" << SourceImage->getNumber() << "[EMPTY]";                            

   if(SourceImage->empty()) return;                            FrameMeasureProcess++; FrameMeasureInput++;
                                                               std::lock_guard<std::mutex> locker1(MutexInput);

  //qDebug() << OutputFilter::Filter(20) 
  //         << TAG_NAME.c_str() 
  //         << "[PERIOD_INPUT]" << FrameMeasureInput.getMilliseconds()
  //         << "[PERIOD_PROC]"  << FrameMeasureProcess.getMilliseconds()
  //         << "[TRACK]" << isTrackHold() << ListProcess[0] << "[IDLE]" << isIdle();

                    BufferInput.push_copy(SourceImage->getImageToProcess()); 
  ImageProcessing = BufferInput.front(); if(ImageProcessing.empty())  return;   

  if(isTrackMiss() || isIdle()) { BufferOutput.push(ImageProcessing); isOutputAvailable = true; return; }

  //==================================================================================
  ProcessInput(); if( NodeTracker.isTrackHold()) PassCoordClass<float>::passCoord(); else SlotResetProcessing();

  //qDebug() << TAG_NAME.c_str() << "[COORD AUXIL ]" << ListCoord[COORD_AUXIL].first << ListCoord[COORD_AUXIL].second
  //                             << "[COORD STABLE]" << ListCoord[COORD_STABLE].first << ListCoord[COORD_STABLE].second;

//            ListCoord[COORD_AUXIL] >> DetectorLoss(0); 
//  QPair<float,float>{SizeROI,SizeROI} >> DetectorLoss(1);
          //ListCoord[COORD_STABLE ] >> DetectorLoss(2); DetectorLoss.getSignalLoss();
          //DetectorLoss.printSignals(2, TAG_NAME);

            //if(DetectorLoss.isDetected()) { qDebug() << TAG_NAME.c_str() << "[TEMPLATE LOSS DETECTED]"; } 
            //if(DetectorLoss.isDetected()) { SlotResetProcessing(); DetectorLoss.reset(); } 
  //==================================================================================
  
                                  BufferOutput.push(ImageProcessing); isOutputAvailable = true;
                                                                FrameMeasureProcess++;
}


void ImageTrackerTemplate::ProcessInput()
{
  ImageProcessing = ImageProcessing*1.0;
                    NodeTracker.trackObject(ImageProcessing); 
  ListCoord[COORD_STABLE] = NodeTracker.GetObjectPos();
   RectsObject[0] = NodeTracker.GetObjectRect(); 
}

void ImageTrackerTemplate::SlotSelectObject(std::pair<float,float> PointRelative)
{
  if(SourceImage == nullptr) return; std::lock_guard<std::mutex> guard(MutexInput);

                              auto Size = SourceImage->getSizeImage();
  ListCoord[COORD_AUXIL] = std::make_pair(Size.first*PointRelative.first, Size.second*PointRelative.second);

  RectsObject[0] = cv::Rect(ListCoord[COORD_AUXIL].first  - SizeROI/2, 
                            ListCoord[COORD_AUXIL].second - SizeROI/2 , SizeROI, SizeROI);

                       CheckCorrectROI(RectsObject[0]);
  NodeTracker.setRectTrack(ImageProcessing,RectsObject[0]);

  StateProcessing = StatesModule::WorkTrack; SetBlockOutput(false);
  qDebug() << TAG_NAME << "[ SELECT OBJECT ]" << ListCoord[0].first << ListCoord[0].second;
}


void ImageTrackerTemplate::setInput(const QPair<float,float>& Coord) 
{

                                   if(BlockInputDelayed || BlockInput || isDisabled()) return;   


  std::lock_guard<std::mutex> guard(MutexInput);
                ListCoord[COORD_AUXIL] = Coord;                  

                                   if(isTrackHold() && isModuleMaster()) return;
  if(SourceImage == nullptr) return; 
     ImageTemp3 = SourceImage->getImageToProcess().clone(); 

  setTracker(ListCoord[COORD_AUXIL] ); 

  StateProcessing = StatesModule::WorkTrack; SetBlockOutput(false);
  BlockInputDelayed = true;

  QTimer::singleShot(1000,[this](){ BlockInputDelayed = false; });

  qDebug() << TAG_NAME << "[ INPUT COORD ]" << Coord.first << Coord.second << "[ ACTIVATE TRACK ]" << SizeROI;
};

void ImageTrackerTemplate::correctRect()
{
  if(isIdle() || isDisabled()) return;
                             SizeROI = std::sqrt(ListProcess[0])*10; 
                          if(SizeROI > 120) SizeROI = 120; 
                          if(SizeROI < 50)  SizeROI = 50; 
  qDebug() << OutputFilter::Filter(5) << TAG_NAME.c_str() << "[CORRECT ROI]" << SizeROI << RectsObject[0].width;

  if(std::abs(RectsObject[0].width-SizeROI) < 20) return; 
  setTracker(ListCoord[COORD_AUXIL] ); 
}

void ImageTrackerTemplate::setTracker(std::pair<float,float> Coord) 
{
  RectsObject[0] = cv::Rect(Coord.first  - SizeROI/2, 
                            Coord.second - SizeROI/2 , SizeROI, SizeROI);
                      CheckCorrectROI(RectsObject[0]);
  NodeTracker.setRectTrack(ImageTemp3,RectsObject[0]);
}

void ImageTrackerTemplate::resetState() 
{
  NodeTracker.reset();
  StateProcessing = StatesModule::Idle; SetBlockOutput(true);
}

  //if(RectsObject[0].width - SizeROI > 10) resetRectTemplate(ListCoord[COORD_STABLE]); }

void ImageTrackerTemplate::setValue1(float Value) { ListProcess[0] = Value; correctRect(); };
void ImageTrackerTemplate::setValue2(float Value) { qDebug() << TAG_NAME.c_str() << "[SET VALUE2]" << Value; };
void ImageTrackerTemplate::setValue3(float Value) { qDebug() << TAG_NAME.c_str() << "[SET VALUE3]" << Value; };
