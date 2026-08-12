#include "tracker_template.h"
#include "module_image_processing.h"
#include <qnamespace.h>
#include <QThread>

void ImageTrackerTemplate::slotProcessImage()
{
  //==================================================================================
  //==================================================================================
   //if(SourceImage->empty()) qDebug() << "[STORAGE]" << SourceImage->getNumber() << "[EMPTY]";                            

                                                               std::lock_guard<std::mutex> locker1(MutexInput);
   if(SourceImage->empty()) return;                            FrameMeasureProcess++; FrameMeasureInput++;


                    BufferInput.push_copy(SourceImage->getImageToProcess()); 
  ImageProcessing = BufferInput.front(); if(ImageProcessing.empty())  return;   

  if(isTrackMiss()) { BufferOutput.push(ImageProcessing); isOutputAvailable = true; }

  //====================================================================
  if(isTrackHold()) PassCoordClass<float>::passCoord(); FrameMeasureProcess++;
  if(isIdle()     ) return;
  //==================================================================================
  //ProcessInput(); 
	try                                { if(isTrackHold()) ProcessInput(); else SlotResetProcessing(); }
	catch (const cv::Exception& cv_ec) { SlotResetProcessing(); std::cout << TAG_NAME.c_str() << cv_ec.what() << cv_ec.code;	}

  //CoordsObject[COORD_DIFF ] = CoordsObject[COORD_STABLE]-CoordsObject[COORD_AUXIL];                  
  //if(StatisticCoord<float>::Norm(CoordsObject[COORD_DIFF]) > 40) resetState();

  if( NodeTracker.isTrackHold()) PassCoordClass<float>::passCoord(); else SlotResetProcessing();
  //==================================================================================
                                                                FrameMeasureProcess++;
  //qDebug() << OutputFilter::Filter(20) 
  //         << TAG_NAME.c_str() 
  //         << "[ PERIOD INPUT   ]" << FrameMeasureInput.getMilliseconds()
  //         << "[ PERIOD PROCESS ]" << FrameMeasureProcess.getMilliseconds()
  //         << "[ TRACK MISS     ]" << isTrackMiss() << SourceImage->empty();
  
  BufferOutput.push(ImageProcessing); isOutputAvailable = true;
}


void ImageTrackerTemplate::ProcessInput()
{
                    NodeTracker.trackObject(ImageProcessing); 
  CoordsObject[COORD_PROCESS] = NodeTracker.GetObjectPos();
  CoordsObject[COORD_PROCESS] >> FilterKalman2 >> CoordsObject[COORD_STABLE];
   RectsObject[0] = NodeTracker.GetObjectRect(); 

}

void ImageTrackerTemplate::SlotSelectObject(std::pair<float,float> PointRelative)
{
  if(SourceImage == nullptr) return; std::lock_guard<std::mutex> guard(MutexInput);

                              auto Size = SourceImage->getSizeImage();
  CoordsObject[COORD_AUXIL] = std::make_pair(Size.first*PointRelative.first, Size.second*PointRelative.second);

  RectsObject[0] = cv::Rect(CoordsObject[COORD_AUXIL].first  - SizeROI/2, 
                            CoordsObject[COORD_AUXIL].second - SizeROI/2 , SizeROI, SizeROI);

                       CheckCorrectROI(RectsObject[0]);
  NodeTracker.setRectTrack(ImageProcessing,RectsObject[0]);

  StateProcessing = StatesModule::WorkTrack; SetBlockOutput(false);
  qDebug() << TAG_NAME << "[ SELECT OBJECT ]" << CoordsObject[0].first << CoordsObject[0].second;
}


void ImageTrackerTemplate::setInput(const QPair<float,float>& Coord) 
{
                                  

                                   if(SourceImage == nullptr) return; 
                                   if(BlockInput || isDisabled()) return;   
                                   if(isTrackHold() && isModuleMaster()) return;


  std::lock_guard<std::mutex> guard(MutexInput);

  CoordsObject[COORD_AUXIL]  = Coord;                  
  CoordsObject[COORD_STABLE] = CoordsObject[COORD_AUXIL];                  

  if(ImageProcessing.empty() ) 
     ImageProcessing = SourceImage->getImageToProcess().clone(); 
  RectsObject[0] = cv::Rect(Coord.first  - SizeROI/2, 
                            Coord.second - SizeROI/2 , SizeROI, SizeROI);

                      CheckCorrectROI(RectsObject[0]);
  NodeTracker.setRectTrack(ImageProcessing,RectsObject[0]);

  StateProcessing = StatesModule::WorkTrack; SetBlockOutput(false);

  qDebug() << TAG_NAME << "[ INPUT COORD ]" << Coord.first << Coord.second << "[ ACTIVATE TRACK ]" << SizeROI;

  this->SetBlockInput(true,1000); //PREVENT FREQUENT INPUT 
};

void ImageTrackerTemplate::resetState() 
{
  qDebug() << TAG_NAME.c_str() << "[RESET STATE]";
  NodeTracker.reset();
  StateProcessing = StatesModule::Idle; SetBlockOutput(true);
}


