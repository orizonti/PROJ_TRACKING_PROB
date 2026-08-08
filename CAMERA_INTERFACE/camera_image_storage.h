#ifndef CAMERA_IMAGE_STORAGE_H
#define CAMERA_IMAGE_STORAGE_H

#include <QObject>
#include <QImage>
#include <opencv2/opencv.hpp>
#include "interface_image_source.h"
#include <QDebug>
#include <QTimer>
#include <mutex>
#include "debug_output_filter.h"
#include "module_period_measure.h"
#include <QThread>
#include <QImage>

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>
  class CameraImageStorage: public SourceImageInterface
  {
    public:
    explicit CameraImageStorage(TYPE_CAMERA* CameraDevice, std::pair<int,int> Size, int channels = 1) 
                { SizeImage = Size; Camera = CameraDevice; initStorage(); NumberBuffer = CounterBuffers; CounterBuffers++; };

            ~CameraImageStorage() {deinitStorage(); };

    TYPE_CAMERA* Camera = nullptr;
    int NumberBuffer = 0;
    static int CounterBuffers;
    static MeasurePeriodNode MeasurePeriod;
    static MeasurePeriodNode MeasurePeriod1;
    static MeasurePeriodNode MeasurePeriod2;

    void initStorage();
    void deinitStorage(){};
    bool isInit()       { return !Buffers.empty(); };


    static void setFrameFilter(int counter = 1) { FrameFilterLimit = counter; }
    static int FrameFilterCounter;
    static int FrameFilterLimit;

    static std::vector<cv::Mat> Buffers;
    static std::vector<cv::Mat>::iterator BufferToWrite;
    static std::mutex lockBuffer;
    void reset() { lockBuffer.unlock(); } 

           std::vector<cv::Mat>::iterator BufferToRead;
           cv::Mat ImageToProcess;

    static  QImage ImageToDisplay;
    static std::pair<int,int> SizeImage; 

    static void putNewFrameToStorage(cv::Mat& Frame);
    bool isEmpty;

     int getAvailableFrames() override { return std::abs(BufferToWrite - BufferToRead); }
    bool isFrameAvailable()   override { return BufferToWrite != BufferToRead;};
    bool empty()              override;
    bool switchToNextFrame()  override;
    void skipFrames()         override;

    std::pair<int,int> getSizeImage() override { return SizeImage; };

  cv::Mat& getImageToProcess()                  override { switchToNextFrame(); return ImageToProcess; }
    void   getImageToProcess(cv::Mat& ImageDst) override 
    { switchToNextFrame(); ImageDst = ImageToProcess; };
  };

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>   
int CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::FrameFilterCounter = 0;
template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>   
int CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::FrameFilterLimit = 1;

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>   
std::pair<int,int> CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::SizeImage; 

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>             
QImage   CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::ImageToDisplay;

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE> 
std::vector<cv::Mat> CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::Buffers;

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE> 
std::vector<cv::Mat>::iterator CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::BufferToWrite;

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>
std::mutex CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::lockBuffer;

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>
void CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::initStorage()
{

  if(Buffers.empty()) 
  {
    ImageToDisplay = QImage(SizeImage.first,SizeImage.second,TYPE_IMAGE);
    for (int i = 0; i < 100; i++) Buffers.push_back(cv::Mat(SizeImage.second,SizeImage.first,CV_8UC3)); 
  }
                  BufferToWrite = Buffers.begin(); 
                   BufferToRead = Buffers.begin();
}


template<typename TYPE_CAMERA,QImage::Format TYPE_IMAGE>
void CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::skipFrames()
{
  //qDebug() << "[STORAGE_CAMERA]" << "[SKIP]" << BufferToWrite - BufferToRead << NumberBuffer;
  BufferToRead = BufferToWrite-1; if(BufferToWrite == Buffers.begin()) BufferToRead = Buffers.end()-1;
}

template<typename TYPE_CAMERA,QImage::Format TYPE_IMAGE>
bool CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::empty() 
{ 
  lockBuffer.lock(); isEmpty = (BufferToWrite == BufferToRead); lockBuffer.unlock();
  return isEmpty;
};

template<typename TYPE_CAMERA,QImage::Format TYPE_IMAGE>
bool CameraImageStorage<TYPE_CAMERA,TYPE_IMAGE>::switchToNextFrame() 
{
   std::lock_guard<std::mutex> locker(lockBuffer);
   if(BufferToWrite == BufferToRead) return false; 

   //if(NumberBuffer == 0) { MeasurePeriod1++; qDebug() << "[STORAGE_CAMERA]" << "[SWITCH]" << NumberBuffer << BufferToWrite - BufferToRead << MeasurePeriod1.getMilliseconds(); }
   //if(NumberBuffer == 1) { MeasurePeriod2++; qDebug() << "[STORAGE_CAMERA]" << "[SWITCH]" << NumberBuffer << BufferToWrite - BufferToRead << MeasurePeriod2.getMilliseconds(); }

   if(getAvailableFrames() > 3) skipFrames();

   ImageToProcess = *BufferToRead; 
                     BufferToRead++; 
                  if(BufferToRead == Buffers.end()) BufferToRead = Buffers.begin(); 
   return true;
}


template<typename TYPE_CAMERA,QImage::Format TYPE_IMAGE>
void CameraImageStorage<TYPE_CAMERA, TYPE_IMAGE>::putNewFrameToStorage(cv::Mat& Frame)
{
  //FrameFilterCounter++; if(FrameFilterCounter < FrameFilterLimit) return; else FrameFilterCounter = 0;
  MeasurePeriod++;
  //qDebug() << "[STORAGE_CAMERA]" << "[PUT]" << BufferToWrite-Buffers.begin() << MeasurePeriod.getMilliseconds();
  SizeImage.first  = Frame.cols; 
  SizeImage.second = Frame.rows;

                           std::lock_guard<std::mutex> locker(lockBuffer);
                          *BufferToWrite = Frame.clone(); 

   ImageToDisplay = QImage(BufferToWrite->data,Frame.cols,Frame.rows,TYPE_IMAGE);

                           BufferToWrite++; 
                        if(BufferToWrite == Buffers.end()) BufferToWrite = Buffers.begin();

}

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>
    int CameraImageStorage<TYPE_CAMERA, TYPE_IMAGE>::CounterBuffers = 0;

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>
    MeasurePeriodNode CameraImageStorage<TYPE_CAMERA, TYPE_IMAGE>::MeasurePeriod;

template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>
    MeasurePeriodNode CameraImageStorage<TYPE_CAMERA, TYPE_IMAGE>::MeasurePeriod1;
template<typename TYPE_CAMERA, QImage::Format TYPE_IMAGE>
    MeasurePeriodNode CameraImageStorage<TYPE_CAMERA, TYPE_IMAGE>::MeasurePeriod2;
//qDebug() << "[ SKIP FRAMES ]";
//qDebug() << "[ GET FRAME ]";
//qDebug() << "[ PUT NEW FRAME ]";

#endif 
