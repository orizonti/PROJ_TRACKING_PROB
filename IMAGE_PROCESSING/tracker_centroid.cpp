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

#include "tracker_centroid.h"

#include "debug_output_filter.h"
#include "node_detector_track_loss.h"
#include "state_block_enum.h"
#include "register_settings.h"
#include "engine_statistics.h"

int ImageTrackerCentroid::CounterTrackers = 0 ;

void ImageTrackerCentroid::init()
{
  makeFilters();
  SizeROI = SettingsRegister::GetValue("PROCESSING_ROI2");
  backSubstractor = cv::createBackgroundSubtractorMOG2();
  NumberTracker = CounterTrackers; CounterTrackers++;

}

ImageTrackerCentroid::ImageTrackerCentroid(QObject* parent) : ModuleImageProcessing("TRACKER_CENTROID" ,parent)
{ init(); }

ImageTrackerCentroid::ImageTrackerCentroid(int width, int height, int size ,QObject* parent): 
                      ModuleImageProcessing(width, height, size, "TRACKER CENTROID") 
{ init(); };

ImageTrackerCentroid::~ImageTrackerCentroid() { qDebug() << TAG_NAME << "[ DELETE ]"; }



bool ImageTrackerCentroid::isIntersects(const QPair<float,float>& Coord)
{
               auto Diff = Coord - CoordsObject[0];
  return std::hypot(Diff.first,Diff.second) < SizeROI;
}

//bool ImageTrackerCentroid::isIntersects(std::shared_ptr<ImageTrackerCentroid> Tracker)
//{ return (this->RectsObject[0] | Tracker->RectsObject[0]).area() != 0; }

bool ImageTrackerCentroid::isIntersects(std::shared_ptr<ImageTrackerCentroid> Tracker)
{ return this->isIntersects(Tracker->getOutput()); }




void ImageTrackerCentroid::SlotSelectObject(std::pair<float,float> PointRelative)
{
  if(SourceImage == nullptr) return; 
  std::lock_guard<std::mutex> guard(MutexInput);

                                       auto Size = SourceImage->getSizeImage();
           CoordsObject[1] = std::make_pair(Size.first *PointRelative.first, 
                                            Size.second*PointRelative.second);

  RectsObject[0] = cv::Rect(CoordsObject[1].first  - SizeROI/2, 
                            CoordsObject[1].second - SizeROI/2 , SizeROI, SizeROI);

  StateProcessing = StatesModule::WorkTrack; SetBlockOutput(false);

  qDebug() << TAG_NAME << "[ SELECT OBJECT ]" << CoordsObject[1].first << CoordsObject[1].second;
}

void ImageTrackerCentroid::printInfo()
{
  ModuleImageProcessing::printInfo();
  DetectorLoss.printInputs();
}

void ImageTrackerCentroid::slotProcessImage()
{

  if(SourceImage->empty()) return;                      FrameMeasureInput++;   
  //====================================================================
                    BufferInput.push_copy(SourceImage->getImageToProcess()); 
  ImageProcessing = BufferInput.front(); if(ImageProcessing.empty())  return;   
  //====================================================================
                                                 std::lock_guard<std::mutex> locker1(MutexInput);

  if(isHalted) return; 

  if(isTrackHold())
  {
                                                        FrameMeasureProcess++; 
   processImage(ImageProcessing, RectsObject[0]); 
   //CoordsObject[COORD_PROCESS] >> FilterKalman3; 
   //CoordsObject[COORD_PROCESS] >> FilterKalman2 >> CoordsObject[COORD_STABLE];
   CoordsObject[COORD_STABLE ] = CoordsObject[COORD_PROCESS];
   correctOutput(); 

   checkTrack();  if(DetectorLoss.isDetected()) qDebug() << "[LOSS DETECTED] !!!!!" << DetectorLoss.StatSignal.ValueAvarage;
                  if(DetectorLoss.isDetected()) { resetState(); DetectorLoss.reset(); 
                     MeasurePeriod1++;
                    return; }

     ValuesImage[SUM] >> Stat1 >> ThinningValue(10) >> PortOutput[0];      
    CoordsObject[COORD_STABLE] >> ThinningCoord(2) >> *PortOutputCoord[0]; //REMOTE MONITOR
                                                                           //
                                                       FrameMeasureProcess++;

//   qDebug() << OutputFilter::Filter(10) << TAG_NAME.c_str() << "[PERIOD]" 
//            << FrameMeasureInput.getMilliseconds() 
//            << FrameMeasureProcess.getMilliseconds()
//            << timerProcessImage.interval();
  }

   CoordsObject[COORD_STABLE] >> CoordsTrack;


  if(isTrackHold()) passCoord(); 


  BufferOutput.push(ImageProcessing); isOutputAvailable = true; 


   //qDebug() << OutputFilter::Filter(500) << TAG_NAME.c_str() << "[PERIOD]" 
   //                                      << FrameMeasureInput.getMilliseconds() 
   //                                      << FrameMeasureProcess.getMilliseconds()
   //                                      << timerProcessImage.interval();
}


void ImageTrackerCentroid::checkTrack()
{
  auto isCross = ProcContours.isCrossBorder();
                                CoordsObject[COORD_AUXIL  ] >> DetectorLoss(0);
                        QPair<float,float>{SizeROI,SizeROI} >> DetectorLoss(1);
                                CoordsObject[COORD_STABLE ] >> DetectorLoss(2);
                                CoordsObject[COORD_PROCESS] >> DetectorLoss(3);
                                CoordsObject[COORD_ROI    ] >> DetectorLoss(4);
  QPair<float,float>{ValuesImage[SUM],ValuesImage[WIDTH_X]} >> DetectorLoss(5);
                        QPair<float,float>{isCross,isCross} >> DetectorLoss(6);

  DetectorLoss.getSignalLoss();
  //DetectorLoss.printSignals(10);
}

void ImageTrackerCentroid::correctOutput()
{

  auto Length = StatisticCoord<float>::Norm(CoordsObject[COORD_STABLE] - CoordsObject[COORD_AUXIL]);

  RectsObject[0] = cv::Rect(CoordsObject[COORD_STABLE].first  - SizeROI/2, 
                            CoordsObject[COORD_STABLE].second - SizeROI/2 ,SizeROI,SizeROI);

     Length >> Stat2 >> Length; if(Length < 100 || !Stat2.isLoaded()) return;
  RectsObject[0] = cv::Rect(CoordsObject[COORD_AUXIL].first  - SizeROI/2, 
                            CoordsObject[COORD_AUXIL].second - SizeROI/2 ,SizeROI,SizeROI);

}

//bool ImageTrackerCentroid::isTrackMiss()  { return !isTrackHold(); }
//bool ImageTrackerCentroid::isTrackHold() { return  DetectorLoss.isDetected(); }

bool ImageTrackerCentroid::isTrackMiss()  { return !isTrackHold(); }
bool ImageTrackerCentroid::isTrackHold() { return  ModuleImageProcessing::isTrackHold(); }

void ImageTrackerCentroid::slotProcessImage(const cv::Mat& Image) 
{
                                       if(Image.empty())  return;   
                    BufferInput.push_copy(Image); 
  ImageProcessing = BufferInput.front(); 

  processImage2(ImageProcessing, RectsObject[0]); 

}
//cv::imshow(TAG_NAME.c_str(),ImageProcessingROI); 

bool ImageTrackerCentroid::getCentroid(cv::Mat& Image)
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
    if(sum == 0) return false;

    CoordsObject[COORD_ROI].first  = sum_x / sum; 
    CoordsObject[COORD_ROI].second = sum_y / sum;
    return true;
}

void ImageTrackerCentroid::preprocessImage(cv::Mat& Image)
{

		for (int row = 0; row < Image.rows; row++)
		{
			uint8_t* RowData = Image.ptr<uint8_t>(row);
			for (int col = 0; col < Image.cols; col++)
			{
					if(RowData[col] > ThresholdInv) RowData[col] = 0; 
			}
		}

}

void ImageTrackerCentroid::processImage2(cv::Mat& Image, cv::Rect& ROI)
{
                           CheckCorrectROI(ROI);
                ImageProcessingROI = Image(ROI); if(ImageProcessingROI.empty()) return;
  bool isFound = getCentroid(ImageProcessingROI); 
   if(!isFound) return;

  CoordsObject[COORD_STABLE].first  = CoordsObject[COORD_ROI].first + ROI.x; 
  CoordsObject[COORD_STABLE].second = CoordsObject[COORD_ROI].second + ROI.y; 
  ROI = cv::Rect(CoordsObject[COORD_STABLE].first  - SizeROI/2, 
                 CoordsObject[COORD_STABLE].second - SizeROI/2 ,SizeROI,SizeROI);
}

bool ImageTrackerCentroid::processImage(cv::Mat& Image, cv::Rect& ROI)
{
                           CheckCorrectROI(ROI);
                 ImageProcessingROI = Image(ROI); if(ImageProcessingROI.empty()) return false;

  //preprocessImage(ImageProcessingROI);

  auto TypeThresh = cv::THRESH_BINARY;
  if(ModeProcessingState == ModesProcessing::ModeProcess1) 
  { ThresholdOpt = getThreshold2(ImageProcessingROI); TypeThresh = cv::THRESH_BINARY; }

  if(ModeProcessingState == ModesProcessing::ModeProcess2) 
  { ThresholdOpt = getThresholdInv2(ImageProcessingROI); TypeThresh = cv::THRESH_BINARY_INV; }


  cv::medianBlur(ImageProcessingROI, ImageProcessingROI,7);
  cv::threshold (ImageProcessingROI, ImageProcessingROI,ThresholdOpt,255,TypeThresh);

  ProcContours.SetImage(ImageProcessingROI); //ProcContours.PrintContours();
  return getFeatures(ImageProcessingROI); 
}
//auto Rect = ProcContours.getRectObject();


bool ImageTrackerCentroid::getFeatures(cv::Mat& Image)
{
    auto& RectObject = ProcContours.getRectObject();
    //auto& RectObject = rectObjectLast;

    auto& sum   = ValuesImage[SUM  ]; sum   = 0;
    auto& sum_x = ValuesImage[SUM_X]; sum_x = 0; 
    auto& sum_y = ValuesImage[SUM_Y]; sum_y = 0; uint8_t* RowData = nullptr;

    int sum_width  = 0; ValuesImage[3] = sum_width;
    int sum_height = 0; ValuesImage[4] = sum_height;
 
    cv::Point currentPoint{0,0};
		for (int row = 0; row < Image.rows; row++)
		{
          RowData = Image.ptr<uint8_t>(row);
          sum_width = 0;
			for (int col = 0; col < Image.cols; col++)
			{
          currentPoint.x = col; currentPoint.y = row; if(!RectObject.contains(currentPoint)) continue;
					sum   += RowData[col];
					sum_x += RowData[col] * col;
					sum_y += RowData[col] * row; sum_width++;
			}
      ValuesImage[WIDTH_X] = ValuesImage[WIDTH_X] < sum_width ? sum_width : ValuesImage[WIDTH_X];
		}

		if (sum == 0) return false;
    if (sum > ThresholdExposure) return false;

    CoordsObject[COORD_ROI].first  = sum_x / sum; 
    CoordsObject[COORD_ROI].second = sum_y / sum;

    CoordsObject[COORD_PROCESS].first  = CoordsObject[COORD_ROI].first  + RectsObject[0].x; 
    CoordsObject[COORD_PROCESS].second = CoordsObject[COORD_ROI].second + RectsObject[0].y; 

    ValuesImage[SUM] /= 255;
    return true;
}



void ImageTrackerCentroid::makeFilters()
{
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
    NodeThresholdFilter = [this](cv::Mat& Image) { cv::threshold (Image,Image,10,256,cv::THRESH_BINARY); };

    std::vector<std::function<void (cv::Mat&)>> NodesList;
    NodesList.push_back(NodeErosion);
    NodesList.push_back(NodeMedianFilter);
    NodesList.push_back(NodeMedianFilter);


    TrackingProcess1 = [this](cv::Mat& Image)
    { 
       Threshold = 20; FilterErosion(Image, Image); FilterErosion(Image, Image); 
                       cv::medianBlur(Image, Image,3); cv::medianBlur(Image, Image,3); getCentroid(Image); 
      //cv::threshold (ImageProcessingROI,ImageProcessingROI,10,256,cv::THRESH_BINARY);
    };

    TrackingProcess2 = [this,NodesList](cv::Mat& Image)
    { 
      Threshold = 20;
      for(auto& Node: NodesList) Node(Image);
      getCentroid(Image); 
    };
}
                                      
bool ImageTrackerCentroid::isIntersects(std::vector<std::shared_ptr<ImageTrackerCentroid>>& Trackers)
{
  if(!this->isTrackHold()) return false;

  for(auto& Tracker: Trackers) { if(*this == *Tracker           ) continue; 
                                 if( this->isIntersects(Tracker)) return true; }
  return false;
}

float ImageTrackerCentroid::getThreshold(cv::Mat& Image)
{

  cv::minMaxLoc(Image, &MinPixel, &MaxPixel);
  do 
  {
                                    ThresholdBase = MinPixel+(MaxPixel-MinPixel)*ThresholdBaseLevel;
   cv::threshold(Image, ImageTemp1, ThresholdBase,255,cv::THRESH_BINARY);
   ProcContours(20*20).SetImage(ImageTemp1);

      ThresholdBaseLevel += 0.1;
   if(ThresholdBaseLevel > 0.8) break;
  }
  while (!ProcContours.isFound(10) );
  //cv::imshow("test",ImageTemp1);

//  qDebug() << OutputFilter::Filter(200) << TAG_NAME.c_str() << "[CHECK LEVEL]" << ThresholdBaseLevel << ThresholdBase << ProcContours.ContoursCount;
//
  ThresholdBaseLevel -= 0.3; std::clamp(ThresholdBaseLevel,0.1f,0.8f); 
  if(!ProcContours.isFound()) return ThresholdMin;

    MaxPixel = cv::mean(ProcContours.ContoursImage)[0];
    MinPixel = cv::mean(ProcContours.ContoursImageInv)[0];

  ThresholdBase = MinPixel + (MaxPixel - MinPixel)*ListParameters[0];

  cv::threshold(Image, ImageTemp1, ThresholdBase,255,cv::THRESH_BINARY);

                          ProcContours.SetImage(ImageTemp1);

  Threshold = ThresholdBase + ThresholdBase*(ProcContours.ContoursCount-1)*ListParameters[0];

  //ThresholdOpt = 100*ListParameters[0];
//  qDebug() << OutputFilter::Filter(200) << TAG_NAME.c_str() << "[GET THRESH    ]" << ThresholdOpt 
//                                                                                  << Threshold 
//                                                                                  << ThresholdBase 
//                                                                                  << ProcContours.ContoursCount;
  return Threshold;
}

float ImageTrackerCentroid::getThreshold2(cv::Mat& Image)
{
       cv::minMaxLoc(ImageProcessingROI, &MinPixel, &MaxPixel);
   Threshold = MinPixel + (MaxPixel - MinPixel)*ListParameters[0];
   return Threshold;
}

float ImageTrackerCentroid::getThreshold3(cv::Mat& Image)
{

                             ImageProcessingROI2 = ImageProcessingROI;
  if(ProcContours.isFound()) ImageProcessingROI2 = ImageProcessingROI(ProcContours.getRectObject());
  //if(ProcContours.isFound()) qDebug() << TAG_NAME.c_str() << "[GET THRESHOLD FROM SUB ROI]";

  cv::minMaxLoc(ImageProcessingROI2, &MinPixel, &MaxPixel);

      Threshold = MaxPixel - (MaxPixel - MinPixel)*ListParameters[0];
  cv::threshold(ImageProcessingROI, ImageTemp1, Threshold,255,cv::THRESH_BINARY_INV);

  float Sum = cv::sum(ImageTemp1)[0]; if(Sum > 30*30*255) Threshold = Threshold*Gains[0];
                                      if(Sum < 10*10*255) Threshold = Threshold*Gains[1];
                                      if(Sum < 6*6*255)   Threshold = Threshold*Gains[2];
                                      if(Sum < 5*5*255)   Threshold = Threshold*Gains[3];
                                      if(Sum < 4*4*255)   Threshold = Threshold*Gains[4];
  //qDebug() << TAG_NAME.c_str() << "[GOT THRESHOLD]" << Threshold;
  return Threshold;
}




float ImageTrackerCentroid::getThresholdInv2(cv::Mat& Image)
{

  cv::minMaxLoc(Image, &MinPixel, &MaxPixel);
  float Sum = 0;

  cv::medianBlur(Image, Image, 7);
  do 
  {
                                    ThresholdBase = MaxPixel - (MaxPixel - MinPixel)*ThresholdBaseLevel;
   cv::threshold(Image, ImageTemp1, ThresholdBase,255,cv::THRESH_BINARY_INV);

   Sum = cv::sum(ImageTemp1)[0]/255;
   ProcContours(10*10).SetImage(ImageTemp1);

      ThresholdBaseLevel += 0.1;
   if(ThresholdBaseLevel > 0.9) break;
  }
  while (!ProcContours.isFound(10) || Sum > 60*60);

  //qDebug() << TAG_NAME.c_str() << "[FOUND LEVEL]" 
  //         << ThresholdBaseLevel << ThresholdBase << ProcContours.ContoursCount << Sum/60;

  ProcContours.PrintContoursRect(ImageTemp1);

  ThresholdBaseLevel -= 0.3; std::clamp(ThresholdBaseLevel,0.4f,0.8f); 

  if(!ProcContours.isFound(10)) return ThresholdMin;

   ImageTemp1.setTo(0);
   ImageTemp2.setTo(0);
   Image.copyTo(ImageTemp1,ProcContours.ContoursMask);
   Image.copyTo(ImageTemp2,ProcContours.ContoursMaskInv);

    MaxPixel = cv::mean(ImageTemp1)[0];
    MinPixel = cv::mean(ImageTemp2)[0];

  //cv::imshow("MASK" ,ProcContours.ContoursMask); 
  //cv::imshow("MASK_INV" ,ProcContours.ContoursMaskInv); 
  //cv::imshow("IMAGE",ImageTemp1); 

  ThresholdBase = MaxPixel - (MaxPixel - MinPixel)*ListParameters[0];

  cv::threshold(Image, ImageTemp1, ThresholdBase,255,cv::THRESH_BINARY_INV);

                          ProcContours.SetImage(ImageTemp1);

  //Threshold = ThresholdBase;
  Threshold = ThresholdBase - ThresholdBase*(ProcContours.ContoursCount-1)*ListParameters[0];
  Threshold >> Stat3 >> Threshold;

  //ThresholdOpt = 100*ListParameters[0];
  //qDebug() << TAG_NAME.c_str() << "[GET THRESH    ]" << Threshold << ListParameters[0] << ProcContours.ContoursCount;
  return Threshold;
}

float ImageTrackerCentroid::getThresholdInv(cv::Mat& Image)
{

                             ImageProcessingROI2 = ImageProcessingROI;
  if(ProcContours.isFound()) ImageProcessingROI2 = ImageProcessingROI(ProcContours.getRectObject());

  cv::minMaxLoc(ImageProcessingROI2, &MinPixel, &MaxPixel);

      Threshold = MaxPixel - (MaxPixel - MinPixel)*ListParameters[0];
  cv::threshold(ImageProcessingROI, ImageTemp1, Threshold,255,cv::THRESH_BINARY_INV);

  float Sum = cv::sum(ImageTemp1)[0]; if(Sum > 30*30*255) Threshold = Threshold*Gains[0];
                                      if(Sum < 10*10*255) Threshold = Threshold*Gains[1];
                                      if(Sum < 6*6*255)   Threshold = Threshold*Gains[2];
                                      if(Sum < 5*5*255)   Threshold = Threshold*Gains[3];
                                      if(Sum < 4*4*255)   Threshold = Threshold*Gains[4];
  //qDebug() << TAG_NAME.c_str() << "[GOT THRESHOLD]" << Threshold;
  return Threshold;
}

void ImageTrackerCentroid::setInput(const QPair<float,float>& Coord)
{
  if( BlockInput || isDisabled()) return;   std::lock_guard<std::mutex> guard(MutexInput); 

  CoordsObject[COORD_AUXIL ] = Coord;
  if(isHalted) 
  { 
                                   CoordsObject[COORD_DIFF] = CoordsObject[COORD_AUXIL]-CenterImage; 
    if(StatisticCoord<float>::Norm(CoordsObject[COORD_DIFF]) < 100) isHalted = false; 

    CoordsObject[COORD_STABLE ] = CoordsObject[COORD_AUXIL]; correctOutput();
                                                             passCoord();  return; }

                                            if(isTrackHold()) return;
  RectsObject[0] = cv::Rect(CoordsObject[COORD_AUXIL].first  - SizeROI/2, 
                            CoordsObject[COORD_AUXIL].second - SizeROI/2 , SizeROI, SizeROI);

  qDebug() << Qt::endl;
  qDebug() << TAG_NAME.c_str() << "[INIT]" << Coord.first << Coord.second;

  StateProcessing = StatesModule::WorkTrack; SetBlockOutput(false);
  if(DetectorLoss.isDetected()) DetectorLoss.reset();
};

void ImageTrackerCentroid::setToNull() 
{
   CoordsObject[COORD_STABLE ] = {SizeImage.first/2,SizeImage.first/2};
   RectsObject[0] = cv::Rect(CoordsObject[COORD_STABLE].first  - SizeROI/2, 
                             CoordsObject[COORD_STABLE].second - SizeROI/2 ,SizeROI,SizeROI);

   CoordsObject[COORD_STABLE] >> *PortOutputCoord[0]; 
}

void ImageTrackerCentroid::resetState() 
{ 
  FilterKalman.reset();
  FilterKalman2.reset();
  FilterKalman3.reset();
  StateProcessing = StatesModule::Idle; SetBlockOutput(true); 

  setToNull();
}

//				  if(ModeProcessingState == ModesProcessing::ModeProcess1) 
//          { if (RowData[col] < Threshold) { RowData[col] = 0; continue; } RowData[col] = 255;}
//
//				  if(ModeProcessingState == ModesProcessing::ModeProcess2) 
//          {if (RowData[col] < Threshold) RowData[col] = 255; else RowData[col] = 0;}
//
//				  if(ModeProcessingState == ModesProcessing::ModeProcess3) 
//          {
//            if (RowData[col] < Threshold || RowData[col] > Threshold + 100) 
//                RowData[col] = 255; else RowData[col] = 0;

  //qDebug() << TAG_NAME.c_str() << "[EDGE]" << Edge << Threshold;
  //FilterErosion(ImageProcessingROI, ImageProcessingROI); 
  //FilterSharpen(ImageProcessingROI, ImageProcessingROI); 
  //FilterErosion(ImageProcessingROI, ImageProcessingROI); 
  //cv::medianBlur(ImageProcessingROI, ImageProcessingROI,3);
  //cv::morphologyEx(ImageProcessingROI, ImageProcessingROI, cv::MORPH_OPEN, cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5))); 
  //==========================================================================
  //if(isTrackMiss()) { if(TrackApproximation.isLoaded()) 
  //                       TrackApproximation >> CoordsObject[COORD_STABLE]; PassCoordClass<float>::passCoord(); return; } 
  //
  //if(isTrackHold()) passCoord(); 
  //processImage(ImageProcessing, RectsObject[0]); checkTrack(); if(isTrackHold()) correctOutput(); 
  //                                                             if(isTrackMiss()) resetState();
  //if(SourceImage->empty()) 
  //qDebug() << TAG_NAME.c_str() << "[STORAGE]" << SourceImage->getNumber() << SourceImage->empty();                            
  //
//  qDebug() << OutputFilter::Filter(5) << TAG_NAME.c_str() << "[ PERIOD PROCESS ]" << FrameMeasureProcess.getMilliseconds()
//                                                          << "[ PERIOD INPUT ]" << FrameMeasureInput.getMilliseconds()
//                                                          << SourceImage->empty();
  //if(SourceImage->empty()) { if(!FilterKalman2.isLoaded) return;
  //                               FilterKalman2 >> CoordsTrack;
  //                          FilterKalman2 >> CoordsObject[COORD_STABLE]; correctOutput(); 
  //                          return; }
  //qDebug() << TAG_NAME.c_str() << "[SET INPUT]" << Coord.first << Coord.second << "[STATE]" << (int)StateProcessing 
  //                             << "DELAY: " << MeasurePeriod1.getMilliseconds();
    //qDebug() << TAG_NAME.c_str() << "[HALTED]" << Coord.first << Coord.second
    //                             << "[DIFF]" << CoordsObject[COORD_DIFF].first << CoordsObject[COORD_DIFF].second;
