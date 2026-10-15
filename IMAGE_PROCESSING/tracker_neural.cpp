#include "tracker_neural.h"
#include <opencv2/opencv.hpp>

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

void TrackerNeural::preprocessImage(cv::Mat& image)
{
  ImageProcessing = ImageProcessing*GainList[0];
  ImageProcessing.convertTo(ImageTemp2,-1, 1.5,0); ImageProcessing = ImageTemp2;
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
  preprocessImage(ImageProcessing);

  //==================================================================================
  //cv::cvtColor(ImageProcessing,ImageProcessing,cv::COLOR_RGBA2BGR); 
  if(ImageProcessing.channels() != 3) return;
  if(!isDetectorIdle()) return;
               auto& Detector = getDetectorIdle();
  ImageProcessing >> Detector;    

  BufferOutput.push(ImageProcessing); isOutputAvailable = true;

  if(isHalted) 
  {
    FilterKalman2.reset();
    FilterKalman3.reset();
    JumpShutter.reset();
    isHalted = false;
    qDebug() << TAG_NAME.c_str() << "[RESUME]";
  }

      isObjectMissing = BufferDetection->empty();
  if(!isObjectMissing) 
  {
    DetectionLast = BufferDetection->pop(); 
      isObjectMissing = !checkObject();
  }

  if(isObjectMissing) 
  {

    if(!FilterKalman3.isLoaded) return; FilterKalman3.predict(); 
                                        FilterKalman3 >> CoordsObject[0]; 
   
    PassCoordClass<float>::passCoord(); 
    return;
  }


  CoordsObject[1] = rectToCoord(DetectionLast.box);
  CoordsObject[1] >> FilterKalman3 >> CoordsObject[0];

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

bool TrackerNeural::checkCentroid(cv::Mat& Image)
{
		double sum_x = 0.0, sum_y = 0.0, sum = 0.0;

		for (int row = 0; row < Image.rows; row++)
		{
			uint8_t* RowData = Image.ptr<uint8_t>(row);
			for (int col = 0; col < Image.cols; col++)
			{
					sum += RowData[col];
					sum_x += RowData[col] * col;
					sum_y += RowData[col] * row;
			}
		}

    CoordsObject[COORD_AUXIL].first  = Image.cols/2; 
    CoordsObject[COORD_AUXIL].second = Image.rows/2;

    CoordsObject[COORD_ROI].first  = sum_x / sum; 
    CoordsObject[COORD_ROI].second = sum_y / sum;
    
    CoordsObject[COORD_DIFF] = CoordsObject[COORD_ROI] - CoordsObject[COORD_AUXIL]; 
    if(std::hypot(CoordsObject[COORD_DIFF].first, 
                  CoordsObject[COORD_DIFF].second) > sqrt(Image.cols*Image.rows)*0.3) return false; 
    return true;
}

bool TrackerNeural::checkObject()
{

     ImageProcessingROI = ImageProcessing(DetectionLast.box);
  if(ImageProcessingROI.empty()) return false;

  cv::cvtColor(ImageProcessingROI,ImageTemp1,cv::COLOR_RGB2GRAY);
                   cv::medianBlur(ImageTemp1,ImageTemp1,5);
                   cv::threshold (ImageTemp1,ImageTemp1,0,255,cv::THRESH_BINARY_INV | cv::THRESH_OTSU); 

  auto Sum = cv::sum(ImageTemp1)[0]/255;
  //qDebug() << TAG_NAME.c_str() << "[OBJECT VALUE]" << Sum;

  //cv::imshow("NEURAL_OBJ", ImageTemp1);

  //if(!checkCentroid(ImageTemp1)){ qDebug() << TAG_NAME.c_str() << "[CENTROID FAIL]";  return false; }
  //if (Sum < 9*9 || Sum > 20*20) { qDebug() << TAG_NAME.c_str() << "[SUMM FAIL]";  return false; }

  if(!checkCentroid(ImageTemp1)) return false;
  if (Sum < 9*9 || Sum > 20*20)  return false; 

  return true;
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

