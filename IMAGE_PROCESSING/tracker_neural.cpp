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

void TrackerNeural::preprocessImage(cv::Mat& image)
{
                ImageProcessing = ImageProcessing*GainList[0];
  cv::threshold(ImageProcessing,ImageProcessing,50,255, cv::THRESH_TOZERO);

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


      isObjectMissing = BufferDetection->empty();
  if(!isObjectMissing) 
  {
    DetectionLast = BufferDetection->pop(); isObjectMissing = !checkObject();
    //ListCoord[1] = rectToCoord(DetectionLast.box);
  }

  if(isObjectMissing) 
  {
    if(!FilterKalman3.isPredictAllowed()) return; 
    FilterKalman3.predict(); FilterKalman3 >> ListCoord[1]; 
    //PassCoordClass<float>::passCoord(); 
    return;
  }


  ListCoord[0] = rectToCoord(DetectionLast.box);
  ListCoord[0] >> FilterKalman3 >> ListCoord[1];

  PassCoordClass<float>::passCoord(); 




                                                 FrameMeasureProcess++;
  } 
  catch (std::exception& ex) 
  { 
   qDebug() << TAG_NAME.c_str() << "[GOT EXCEPTION]" << ex.what();
  }
  
}
  //qDebug() << TAG_NAME.c_str() << "[INIT TRACK]" << ListCoord[0].first << ListCoord[0].second;
    //while(!BufferDetection->empty())
    //{ DetectionLast = BufferDetection->pop(); isObjectMissing = !checkObject(); if(!isObjectMissing) break;}

bool TrackerNeural::checkCentroid(cv::Mat& Image)
{
		float sum_x = 0.0, sum_y = 0.0, sum = 0.0;
    float size_image = Image.cols*Image.rows;
    float offset = 0;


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

    ListCoord[COORD_AUXIL].first  = Image.cols/2; 
    ListCoord[COORD_AUXIL].second = Image.rows/2;

    ListCoord[COORD_ROI].first  = sum_x / sum; 
    ListCoord[COORD_ROI].second = sum_y / sum;
    
    ListCoord[COORD_DIFF] = ListCoord[COORD_ROI] - ListCoord[COORD_AUXIL]; 

       offset = std::hypot(ListCoord[COORD_DIFF].first, ListCoord[COORD_DIFF].second);

    if(offset > std::sqrt(size_image)*0.90) 
    {

    qDebug() << TAG_NAME.c_str() << "[CENTOROID IMAGE FAIL]" << offset << std::sqrt(size_image)*0.50;

    //cv::imshow("FAIL_CENTROID", ImageTemp1); cv::resizeWindow("FAIL_CENTROID", 300,300);
    }

    if(offset > std::sqrt(size_image)*0.90) return false; 

       sum = sum/255;

    if(sum > size_image*0.9 || sum < size_image*0.02) 
    {
      qDebug() << TAG_NAME.c_str() << "[SIZE IMAGE FAIL]" << sum << size_image 
                                   << "[SIZE]" << Image.cols << Image.rows;
    //cv::imshow("FAIL_SIZE", ImageTemp1); cv::resizeWindow("FAIL_SIZE", 300,300);
    }
    if(sum > size_image*0.9 || sum < size_image*0.02) return false;


    return true;
}


bool TrackerNeural::checkObject()
{
  if(DetectionLast.box.area() > 140*140 || DetectionLast.box.area() < 3*3) 
    //qDebug() << TAG_NAME.c_str() << "[RECT AREA FAIL]" << DetectionLast.box.width << DetectionLast.box.height;

  if(DetectionLast.box.area() > 140*140 || DetectionLast.box.area() < 3*3) return false;

     ImageProcessingROI = ImageProcessing(DetectionLast.box);
  if(ImageProcessingROI.empty()) return false;

  cv::cvtColor(ImageProcessingROI,ImageTemp1,cv::COLOR_RGB2GRAY);
                   cv::medianBlur(ImageTemp1,ImageTemp1,5);
                   cv::threshold (ImageTemp1,ImageTemp1,0,255,cv::THRESH_BINARY_INV | cv::THRESH_OTSU); 


  return checkCentroid(ImageTemp1);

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
   RectsImage[0].setRect(ListCoord[0].first-40 , 
                         ListCoord[0].second-40, 80, 80);

   RectsImage[1].setRect(ListCoord[1].first-40 , 
                         ListCoord[1].second-40, 80, 80);
   return RectsImage;
}


void TrackerNeural::resetState() 
{
  qDebug() << TAG_NAME.c_str() << "[RESET STATE]";
  //if(SourceImage) SourceImage->skipFrames();
  FilterKalman2.reset();
  FilterKalman3.reset();
  Stat1.reset();
  PassChop.reset();
  StateProcessing = StatesModule::Idle;
}

    //qDebug() << TAG_NAME.c_str() << "[CHECK OBJ]" << sum << size_image << "[OFFSET]" << offset 
    //                             << "[SIZE]" << Image.cols << Image.rows <<"[LIMIT]" << Image.cols*0.2;
