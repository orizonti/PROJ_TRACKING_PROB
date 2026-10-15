#include "node_contour_processing.h"

#include <chrono>
#include <opencv2/opencv.hpp>
#include <qnamespace.h>
#include <debug_output_filter.h>


ContoursProcessorClass::ContoursProcessorClass() 
{
    ListContours.front().contRect = rectImage;
}


void ContoursProcessorClass::SetImage(const cv::Mat& Image)
{
   if(ContoursMask.empty()) 
   {
     ContoursMask     = cv::Mat::zeros(Image.size(), CV_8UC1);
     ContoursImage    = cv::Mat::zeros(Image.size(), CV_8UC1);
     ContoursImageInv = cv::Mat::zeros(Image.size(), CV_8UC1);
   }

     ContoursMask.setTo(0);
     ContoursImage.setTo(0);
     ContoursImageInv.setTo(0);

   rectImage.width  = Image.cols-rectImage.x*2;
   rectImage.height = Image.rows-rectImage.y*2; ContoursCount = 0;
   //qDebug() << TAG_NAME.c_str() << "[RECT]" << rectImage.x << rectImage.y << rectImage.width << rectImage.height;

   maxDistance = std::hypot(rectImage.width/2, rectImage.height/2);
   maxLimit = rectImage.width*rectImage.height;
   Contours.clear();

	cv::findContours(Image,Contours,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE); if(Contours.size() <= 0) return;


   auto ContourCurrent = ListContours.begin(); ListContoursEnd = ContourCurrent; 
   auto ContourLast    = ListContours.begin(); 
   for(auto& contour: Contours)
   {
      ContourCurrent->contArea = cv::contourArea(contour) ; 
      ContourCurrent->contRect = cv::boundingRect(contour); auto& Rect = ContourCurrent->contRect;

      ContourCurrent->contPos = { Rect.x + Rect.width /2 - Image.cols/2,
                                  Rect.y + Rect.height/2 - Image.rows/2 }; 
      ContourCurrent->contDistance = std::hypot(ContourCurrent->contPos.first, 
                                                ContourCurrent->contPos.second); 

      if(ContourCurrent->contRect.area() <= minLimit ||
         ContourCurrent->contRect.area() >= maxLimit || ContourCurrent->contDistance >= maxDistance) continue; 

      ContourCurrent->contIntersection = (rectImage & ContourCurrent->contRect).area() != ContourCurrent->contRect.area(); 
      ContourLast = ContourCurrent;
      ContourCurrent++; ContoursCount++; if(ContourCurrent == ListContours.end()) break; 

      if(ContoursCount >= ContoursLimit) { reset(); break; }; // if it has two many controus we assume that is bad image
   }                                           

      ListContoursEnd = ContourCurrent; if(ContoursCount == 0)  return;

   //if contours not found assume that best rect is all image
   //if(ContoursCount == 0) { ContourCurrent->contRect = rectImage; return; }

   sortDistance();

   cv::drawContours(ContoursMask, Contours, -1, cv::Scalar(255), cv::FILLED);
   //cv::rectangle(ContoursMask, ListContours[0].contRect , cv::Scalar(255), cv::FILLED);
   cv::bitwise_not(ContoursMask, ContoursMaskInv);
   

}

bool ContoursProcessorClass::isIntersection(cv::Rect& rect1, cv::Rect& rect2)
{
return (rect1 & rect2).area() != 0;
}

bool ContoursProcessorClass::isNear(std::pair<int,int>& pos1, std::pair<int,int>& pos2, int Limit)
{
      Vector.first  = pos1.first  - pos2.first; 
      Vector.second = pos1.second - pos2.second; 
      Distance = std::hypot(Vector.first,Vector.second);
      return Distance < Limit;
}

void ContoursProcessorClass::scaleRect(cv::Rect& rect, float scale)
{
   rect.x -= std::abs(rect.width  - rect.width *scale)/2;
   rect.y -= std::abs(rect.height - rect.height*scale)/2;
   rect.width  *= scale;
   rect.height *= scale;
}

void ContoursProcessorClass::scaleRects(float scale)
{
if(!isFound()) return;
for(auto Cont = ListContours.begin(); Cont != ListContoursEnd; Cont++) scaleRect(Cont->contRect,scale); 
}

void ContoursProcessorClass::joinContours()
{
      if(ContoursCount < 2) { return; }

      sortDistance();

      auto Iterator1 = ListContours.begin();
      auto Iterator2 = ListContours.begin()+1;
      auto Iterator3 = ListContoursJoined.begin();

      int ContRelativeSize = sqrt(Iterator1->contRect.area() + Iterator2->contRect.area())*5;

      while(Iterator2 != ListContoursEnd)
      {

         ContRelativeSize = sqrt(Iterator1->contRect.area() + Iterator2->contRect.area())*5;
        //if(isIntersection(Iterator1->contRect, Iterator2->contRect))
        if(isNear(Iterator1->contPos, Iterator2->contPos,ContRelativeSize) ||
           isIntersection(Iterator1->contRect, Iterator2->contRect))
        {
        Iterator1->contArea += Iterator2->contArea; 
        Iterator1->contRect  = Iterator1->contRect | Iterator2->contRect; 
        Iterator2++;
        }
        else
        {
                          auto& Rect = Iterator1->contRect; 
          Iterator1->contPos = {Rect.x + Rect.width/2, Rect.y + Rect.height/2};
         *Iterator3 = *Iterator1;             Iterator3++;
                       Iterator1 = Iterator2; Iterator2++; 
        }
      }

         Iterator1 = ListContours.begin();
      for(auto It = ListContoursJoined.begin(); It != Iterator3; It++ ) { *Iterator1 = *It; Iterator1++; }
                                                         ListContoursEnd = Iterator1;
      sortArea();
}

void ContoursProcessorClass::PrintContoursRect(cv::Mat& OutputImage)
{
   this->scaleRects(1.3);

if(!isFound()) return;
for(auto Cont = ListContours.begin(); Cont != ListContoursEnd; Cont++) { cv::rectangle(OutputImage,Cont->contRect,cv::Scalar(200,200,100),1); }

}

void ContoursProcessorClass::sortDistance()
{
   std::sort(ListContours.begin(), ListContoursEnd, [](ContourData& cont1, ContourData& cont2) -> bool
   {
     return cont1.contDistance < cont2.contDistance; 
   });
}
void ContoursProcessorClass::sortArea()
{
   std::sort(ListContours.begin(), ListContoursEnd, [](ContourData& cont1, ContourData& cont2) -> bool
   {
     return cont1.contArea > cont2.contArea; 
   });
}

 int ContoursProcessorClass::countContours() { return ContoursCount; }
void ContoursProcessorClass::reset()         
{ 
   ContoursCount = 0; 
   ListContoursEnd = ListContours.begin();
}

void ContoursProcessorClass::PrintContours()
{
   if(ContoursCount == 0) return;
   int counter = 0;
   for(auto Cont = ListContours.begin(); Cont != ListContoursEnd ; ++Cont) 
   {
   qDebug() << "[CONTOUR]" << Cont->contDistance << Cont->contIntersection << Cont->contRect.width << Cont->contRect.height;
   if(counter >= ContoursCount) break; counter++;
   }
   qDebug() << "============================"; 
}



void ContoursProcessorClass::CheckCorrectROI(cv::Rect& ROI)
{
const int ImageWidth  = rectImage.width;
const int ImageHeight = rectImage.height;
if(ROI.width  > ImageWidth) ROI.width = ImageWidth/2;
if(ROI.height > ImageHeight) ROI.height = ImageHeight/2;

auto OFFSET_X = (ROI.x + ROI.width ) - ImageWidth;  if(OFFSET_X < 0) OFFSET_X = 0;
auto OFFSET_Y = (ROI.y + ROI.height) - ImageHeight; if(OFFSET_Y < 0) OFFSET_Y = 0;

   ROI.x -= OFFSET_X;
   ROI.y -= OFFSET_Y;

if(ROI.x <= 0 ) ROI.x = 1;
if(ROI.y <= 0 ) ROI.y = 1;

}
