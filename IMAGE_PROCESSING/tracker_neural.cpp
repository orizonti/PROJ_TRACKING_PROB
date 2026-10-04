#include "tracker_neural.h"

void TrackerNeural::slotProcessImage(const cv::Mat& Image) 
{
}

std::pair<float,float> TrackerNeural::rectToCoord(cv::Rect2f rect)
{
  std::pair<float,float> coord(rect.x + rect.width/2, rect.y + rect.height/2);
  return coord;
}

DetectorNeural& TrackerNeural::getDetectorIdle()
{
   for(auto Detector: Detectors) if(Detector->isIdle()) return *Detector;
}

bool TrackerNeural::isDetectorIdle()
{
   for(auto Detector: Detectors) if(Detector->isIdle()) return true;
   return false;
}

void TrackerNeural::slotProcessImage() 
{
  //==================================================================================
   if(SourceImage == nullptr) return;
   if(SourceImage->empty()) return; 

                                                //FrameMeasureProcess++; 
                                                FrameMeasureInput++;
                                                FrameMeasureProcess++; 
  try 
  {
                    BufferInput.push_copy(SourceImage->getImageToProcess()); 
  ImageProcessing = BufferInput.front(); if(ImageProcessing.empty())  return;   
  //ImageProcessing.setTo(cv::Scalar(0,0,0),ImageProcessing < 50);
  
 
  ImageProcessing = ImageProcessing*SettingsRegister::GetValue("GAIN0");

  //==================================================================================
  //cv::cvtColor(ImageProcessing,ImageProcessing,cv::COLOR_RGBA2BGR); 
  if(ImageProcessing.channels() != 3) return;
  if(!isDetectorIdle()) return;
               auto& Detector = getDetectorIdle();
  ImageProcessing >> Detector;    

  BufferOutput.push(ImageProcessing); isOutputAvailable = true;

  //if(isHalted) FilterKalman2.reset();

  if(BufferDetection->empty()) 
  {
    if(!FilterKalman2.isLoaded) return; FilterKalman2.predict(); FilterKalman2 >> CoordsObject[0]; 
    //float tau = 1.0/50;
    //auto vel = FilterKalman3.getVelocity();
    //auto acc = FilterKalman3.getAcceleration();
    //           FilterKalman3--;
    //if(StatisticCoord<float>::Norm(FilterKalman3.getVelocity()) > 0.1) 
    //{ 
    //CoordsObject[0].first  = CoordsObject[0].first  + vel.first *tau + 0.5*acc.first*tau*tau;
    //CoordsObject[0].second = CoordsObject[0].second + vel.second*tau + 0.5*acc.second*tau*tau;
    //}
   
    PassCoordClass<float>::passCoord(); 
    return;
  }

  auto Detection = BufferDetection->pop();
  CoordsObject[0] = rectToCoord(Detection.box);
  //CoordsObject[1] >> JumpShutter(30) >> CoordsObject[0];
  //CoordsObject[1] >> JumpShutter(100) >> FilterKalman2 >> CoordsObject[0];
  //CoordsObject[1] >> FilterKalman3 >> CoordsObject[0];
  //CoordsObject[1] >> FilterKalman2 >> CoordsObject[0];

  PassCoordClass<float>::passCoord(); 

                                                 FrameMeasureProcess++;
  //qDebug() <<  TAG_NAME.c_str() << "[PERIOD INPUT]" << FrameMeasureInput.getMilliseconds()
  //                              << "[OUTPUT]" << CoordsObject[0].first << CoordsObject[0].second
  //                              << "[CONF]" << Detection.score << "[CLASS]" << Detection.class_id; 
  } 
  catch (std::exception& ex) 
  { 
   qDebug() << TAG_NAME.c_str() << "[GOT EXCEPTION]" << ex.what();
  }
	//catch (const cv::Exception& cv_ec) { SlotResetProcessing(); std::cout << TAG_NAME.c_str() << cv_ec.what() << cv_ec.code;	}
  //==================================================================================
  
}

void TrackerNeural::getImageToDisplay(QImage& ImageDst)
{
  if(!isOutputAvailable) return; isOutputAvailable = false; FrameMeasureProcess++;

     ImageToDisplay = BufferOutput.front();
  if(ImageToDisplay.channels() == 1)
  {            ImageToDisplayGray = QImage(ImageToDisplay.data,
                                           ImageToDisplay.cols,
                                           ImageToDisplay.rows,QImage::Format_Grayscale8); 

    //ImageDst = ImageToDisplayGray.convertToFormat(QImage::Format_RGB888); }
    ImageDst = ImageToDisplayGray.convertToFormat(QImage::Format_RGB888); }

  if(ImageToDisplay.channels() == 3){ ImageDst = QImage(ImageToDisplay.data,
                                                        ImageToDisplay.cols,
                                                        ImageToDisplay.rows,QImage::Format_RGB888); 
  }


}


const std::vector<QRect>& TrackerNeural::getRects()  
{
   RectsImage[0].setRect(CoordsObject[0].first-40 , 
                         CoordsObject[0].second-40, 80, 80);

   RectsImage[1].setRect(CoordsObject[1].first-40 , 
                         CoordsObject[1].second-40, 80, 80);
   return RectsImage;
}

void TrackerNeural::SlotStartProcessing() 
{
   qDebug() << TAG_NAME.c_str() << "[START PROCESSING]" << "[IDLE]";
  if(SourceImage) SourceImage->skipFrames();
  if(!timerProcessImage.isActive()) timerProcessImage.start();
}

void TrackerNeural::resetState() 
{
   qDebug() << TAG_NAME.c_str() << "[RESET STATE]";
  FilterKalman2.reset();
  FilterKalman3.reset();

  CoordsObject[0] = {320,320};
}

