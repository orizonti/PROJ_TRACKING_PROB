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
  ImageProcessing = BufferInput.front()*1.0; if(ImageProcessing.empty())  return;   

  //==================================================================================
  //cv::cvtColor(ImageProcessing,ImageProcessing,cv::COLOR_RGBA2BGR); 
  if(ImageProcessing.channels() != 3) return;
               auto& Detector = getDetectorIdle();
  ImageProcessing >> Detector;    

  BufferOutput.push(ImageProcessing); isOutputAvailable = true;

  if(BufferDetection->empty()) return;

    //qDebug() << "[COORD AVAILABLE]" << BufferOutput->available();

  CoordsObject[0] = rectToCoord(BufferDetection->pop().box);
  PassCoordClass<float>::passCoord(); 
                                                 FrameMeasureProcess++;
//  qDebug() << OutputFilter::Filter(20) << TAG_NAME.c_str() << "[PERIOD INPUT]" << FrameMeasureInput.getMilliseconds()
//                                                           << "[OUTPUT]" << CoordsObject[0].first << CoordsObject[0].second; 
  } 
  catch (cv::Exception& cv_ex) 
  {
   qDebug() << TAG_NAME.c_str() << "[GOT EXCEPTION] [OPEN CV]" << cv_ex.what();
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

   RectsImage[1].setRect(CoordsObject[0].first-40 , 
                         CoordsObject[0].second-40, 80, 80);
   return RectsImage;
}

void TrackerNeural::SlotStartProcessing() 
{
   qDebug() << TAG_NAME.c_str() << "[START PROCESSING]" << "[IDLE]";
  if(SourceImage) SourceImage->skipFrames();
  if(!timerProcessImage.isActive()) timerProcessImage.start();
}

