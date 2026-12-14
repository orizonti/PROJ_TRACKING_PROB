
#include "module_generator_aim.h"
#include "interface_pass_coord.h"
#include <opencv2/core.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <qnamespace.h>

#include <debug_output_filter.h>
#include <QThread>

#include "module_generator_aim.h"

#include "debug_output_filter.h"
#include "register_settings.h"


void GeneratorMovingAim::init(int width, int height)
{
  ImageStaticBackground = cv::Mat(width,height,CV_8UC1);
  ImageStaticBackground = cv::Scalar(120);

  SinusGenerator1_1.slotSetAmplitude(width*0.02,height*0.02);
  SinusGenerator1_1.slotSetOffset(width/2,height/2);

  SinusGenerator1_1.slotSetFrequency(0.3,0.3);
  SinusGenerator1_1.slotSetPhaseOffset(0, 90);

  SinusGenerator1_2.slotSetAmplitude(10,10);
  SinusGenerator1_2.slotSetOffset(0,0);
  SinusGenerator1_2.slotSetFrequency(0.01,0.01);
  SinusGenerator1_2.slotSetPhaseOffset(0, 20);

  SinusGenerator1_3.slotSetAmplitude(10,10);
  SinusGenerator1_3.slotSetOffset(0,0);
  SinusGenerator1_3.slotSetFrequency(0.01,0.01);
  SinusGenerator1_3.slotSetPhaseOffset(0, 20);

  SinusGenerator2.slotSetAmplitude(0.3,0.3);
  SinusGenerator2.slotSetOffset(0.6,0.6);
  SinusGenerator2.slotSetFrequency(0.1);

  auto PathVideo = SettingsRegister::GetString("DATASET_PATH") + "/video/" + SettingsRegister::GetString("FILE_NAME_BASE") + ".avi";
  qDebug() << TAG_NAME.c_str() << "[VIDEO OUTPUT FILE]" << PathVideo;

  //recorder.startRecording(PathVideo.toStdString(), width, height, 30); 
  //DataWriter.setPaths(SettingsRegister::GetString("DATASET_PATH"),SettingsRegister::GetString("FILE_NAME_BASE"));
}

GeneratorMovingAim::GeneratorMovingAim(cv::Mat Template,int width, int height, QObject* parent): 
                      ModuleImageProcessing("[GENERATOR AIM]") 
{ 
  int Scale = 10;
  cv::bitwise_not(Template,ImageTemplate);
                cv::resize(ImageTemplate,ImageTemplate,cv::Size(width/Scale,width/Scale));

  ImageTemplateRotated = ImageTemplate.clone();
  ImageTemplateScaled = ImageTemplate.clone();

  RectTemplate = cv::Rect(width/2,height/2,Template.cols,Template.rows);


  init(width,height);

};

GeneratorMovingAim::GeneratorMovingAim(QString Template,int width, int height, QObject* parent): 
                      ModuleImageProcessing("[GENERATOR AIM]") 
{ 
  //ImageTemplate = cv::imread(Template.toStdString(),cv::IMREAD_UNCHANGED);
  ImageTemplate = cv::imread(Template.toStdString(),cv::IMREAD_GRAYSCALE);
  cv::bitwise_not(ImageTemplate,ImageTemplate);

  cv::Mat mask = (ImageTemplate > 100); //mask.convertTo(mask, CV_8UC1); 
                  ImageTemplate.setTo(cv::Scalar(120), mask);
  //cv::imshow("MASK", mask);

  int Scale = 18;
  cv::resize(ImageTemplate,ImageTemplate,cv::Size(width/Scale,width/Scale));

  ImageTemplateRotated       = ImageTemplate.clone();
  ImageTemplateScaled        = ImageTemplate.clone();
  ImageTemplateRotatedScaled = ImageTemplate.clone();

  RectTemplate = cv::Rect(width/2,height/2,ImageTemplate.cols,ImageTemplate.rows);

  init(width,height);

  //RotatorImage = std::make_shared<Smart3DRotator>(ImageTemplate);
};

void converRect(const cv::Rect& rect, QRect& rect_out)
{
     rect_out = QRect(rect.x, rect.y, rect.width, rect.height);
}

void GeneratorMovingAim::updateRectTemplate(cv::Mat& image)
{
  RectTemplate.width  = image.cols;
  RectTemplate.height = image.rows;
  RectTemplate.x = PositionCurrent1.first;
  RectTemplate.y = PositionCurrent1.second;

  this->RectsImage[0] = QRect(RectTemplate.x-RectTemplate.width/5, RectTemplate.y, 
                              RectTemplate.width*1.1, RectTemplate.height*1.1);
  //qDebug() << "[UPDTE RECT]" << RectsImage[0];
}

GeneratorMovingAim::~GeneratorMovingAim() 
{ 
    recorder.stopRecording();
    qDebug() << TAG_NAME << "[ DELETE ]"; 
}


void GeneratorMovingAim::scaleImage(cv::Mat& image, cv::Mat& image_scaled, double scale)
{
  cv::resize(image,image_scaled,cv::Size(),scale,scale);
}

void GeneratorMovingAim::slotProcessImage()
{
                                                FrameMeasureInput++;   
  qDebug() << OutputFilter::Filter(20) << TAG_NAME.c_str() << "[PERIOD PROCESS]" << FrameMeasureProcess.getMilliseconds()
                                                           << "[INPUT]" << FrameMeasureInput.getMilliseconds();
  //====================================================================
                                                FrameMeasureProcess++; 

    if(SourceImage) BufferInput.push_copy(SourceImage->getImageToProcess()); 
               else BufferInput.push_copy(ImageStaticBackground.clone());           

  //====================================================================
                   ImageProcessing = BufferInput.front(); if(ImageProcessing.empty())  return;   
     ProcessImage2(ImageProcessing);  
  //====================================================================

  BufferOutput.push(ImageProcessing); isOutputAvailable = true; 

                                                FrameMeasureProcess++;
}

void GeneratorMovingAim::getImageToProcess(cv::Mat& ImageDst)
{
  ImageDst = BufferOutput.pop(); 
}

cv::Mat& GeneratorMovingAim::getImageToProcess() 
{ 
  return BufferOutput.pop();
}

void GeneratorMovingAim::getImageToDisplay(QImage& ImageDst)
{
  //qDebug() << TAG_NAME.c_str() << "[GET IMAGE TO DISPLAY]" << MeasurePeriod.getMilliseconds();
  if(!isOutputAvailable) return; isOutputAvailable = false;
  ImageToDisplay = BufferOutput.front().clone();

  if(ImageToDisplay.empty())  return;  
  if(ImageToDisplay.channels() == 1){ ImageDst = QImage(ImageToDisplay.data,ImageToDisplay.cols,ImageToDisplay.rows,QImage::Format_Grayscale8); }
  if(ImageToDisplay.channels() == 3){ ImageDst = QImage(ImageToDisplay.data,ImageToDisplay.cols,ImageToDisplay.rows,QImage::Format_RGB888); }

  MeasurePeriod++;
}






void GeneratorMovingAim::ProcessImage2(cv::Mat& Image)
{
    SinusGenerator1_1.slotCalculateValue();  SinusGenerator1_1 >> PositionCurrent1;

    RectTemplate.x = PositionCurrent1.first;
    RectTemplate.y = PositionCurrent1.second;
    RectTemplate.width  = ImageTemplate.cols;
    RectTemplate.height = ImageTemplate.rows;

    //Image(RectTemplate) = ImageTemplate.clone();
    ImageTemplate.copyTo(Image(RectTemplate));
}


void GeneratorMovingAim::ProcessImage(cv::Mat& Image)
{
    SinusGenerator1_1.slotCalculateValue();  SinusGenerator1_1 >> PositionCurrent1;
    SinusGenerator1_2.slotCalculateValue();  SinusGenerator1_2 >> Gain1(4.0) >> PositionCurrent2;
    SinusGenerator1_3.slotCalculateValue();  SinusGenerator1_3 >> Gain1(0.7) >> PositionCurrent3;

    AngleX = PositionCurrent2.first;
    AngleY = PositionCurrent3.first;

    SinusGenerator2.slotCalculateValue(); SinusGenerator2 >> Gain1(0.8) >> ScaleCurrent;

    PositionCurrent1 >> Thinning(5) >> Diff >> PositionStep;

    float StepLength = std::hypot(PositionStep.first,PositionStep.second);

                                 AngleZ = std::acos(PositionStep.first/StepLength)*180/M_PI;
    if(PositionStep.second > 0 ) AngleZ = 360 - AngleZ;

                ImageTemplateProcess = ImageTemplate.clone();
    rotateImage(ImageTemplateProcess,ImageTemplateRotatedScaled,AngleX,AngleY,AngleZ, ScaleCurrent.first); 
    
    updateRectTemplate(ImageTemplateRotatedScaled);
    overlayImage(Image,ImageTemplateRotatedScaled,Image,PositionCurrent1.first,PositionCurrent1.second);

      recorder.writeFrame(Image);
    DataWriter.writeFrame(Image,RectTemplate,0);
}

void GeneratorMovingAim::rotateImage(const cv::Mat& src, cv::Mat& dst, double angle)
{
    cv::Point2f center(src.cols/2.0, 
                       src.rows/2.0);
                                                             double scale = 1.0; 
    cv::Mat rotationMatrix = cv::getRotationMatrix2D(center, angle, scale);
    cv::warpAffine(src, dst, rotationMatrix, src.size());
}
                                      
void GeneratorMovingAim::rotateImage(const cv::Mat& src, cv::Mat& dst, float angleX, float angleY, float angleZ, float Scale) 
{
    //qDebug() << OutputFilter::Filter(10) << TAG_NAME.c_str() << "[ROTATE IMAGE]" << angleX << angleY <<angleZ;
    rotateImage(src,dst,angleZ); 
    cv::resize(dst,dst,cv::Size(ImageTemplate.cols*Scale + 20*angleX/10, 
                                ImageTemplate.rows*Scale + 20*angleY/10));
}


void GeneratorMovingAim::overlayImage(const cv::Mat &background, const cv::Mat &foreground, cv::Mat &output, int x, int y) 
{
    //output = background.clone();
    output = background;
    
    cv::Mat foreground_rgba;
    cv::Mat foreground_rgb;
    cv::Mat foreground_alpha;
    
    // Check if foreground has alpha channel
    if (foreground.channels() == 4) 
    {
        // Split into RGB and Alpha
        std::vector<cv::Mat> channels;
        cv::split(foreground, channels);
        foreground_rgb = cv::Mat();
        cv::merge(std::vector<cv::Mat>{channels[0], channels[1], channels[2]}, foreground_rgb);
        foreground_alpha = channels[3];
    } 
    else 
    {
        foreground_rgb = foreground;
        foreground_alpha = cv::Mat(foreground.size(), CV_8UC1, cv::Scalar(255));
    }
    
    cv::Rect roi(x, y, foreground.cols, foreground.rows);
    cv::Mat background_roi = output(roi);
    
    for (int i = 0; i < foreground.rows; i++) 
    {
        for (int j = 0; j < foreground.cols; j++) {
            float alpha = foreground_alpha.at<uchar>(i, j) / 255.0;
            for (int c = 0; c < 3; c++) {
                background_roi.at<cv::Vec3b>(i, j)[c] = 
                    (1 - alpha) * background_roi.at<cv::Vec3b>(i, j)[c] + 
                    alpha * foreground_rgb.at<cv::Vec3b>(i, j)[c];
            }
        }
    }
}

void GeneratorMovingAim::SlotStartProcessing() 
{ 
     StateProcessing = StatesModule::WorkTrack; 
  if(!timerProcessImage.isActive()) timerProcessImage.start(); 
  qDebug() << TAG_NAME.c_str() << "[TIMER PERIOD]" << timerProcessImage.interval();
}


//void GeneratorMovingAim::getImageToDisplay(QImage& ImageDst)
//{
//
//  if(!isOutputAvailable) return;
//  MutexImageAccessDisplay.lock(); auto Image = *ImageOutput; 
//                                                ImageOutput++; if(ImageOutput == ImagesOutput.end()) 
//                                                                  ImageOutput = ImagesOutput.begin();
//                                                isOutputAvailable = false;
//  MutexImageAccessDisplay.unlock();
//
//  if(Image.empty())  return;  
//
//  if(ImageDst.width() != Image.cols || ImageDst.height() != Image.rows) 
//       ImageDst = QImage(Image.cols, Image.rows,QImage::Format_RGB888);
//        for (int y = 0; y < Image.rows; ++y) 
//        {
//            for (int x = 0; x < Image.cols; ++x) 
//            {
//                ImageDst.setPixel(x, y, qRgb(Image.at<uchar>(y, x), 
//                                             Image.at<uchar>(y, x), 
//                                             Image.at<uchar>(y, x)));
//            }
//        }
//
//}

void GeneratorMovingAim::makeFilters() { }

//int getCodec(const std::string& codecName) {
//    if (codecName == "MJPG") return cv::VideoWriter::fourcc('M','J','P','G');
//    if (codecName == "MP4V") return cv::VideoWriter::fourcc('M','P','4','V');
//    if (codecName == "XVID") return cv::VideoWriter::fourcc('X','V','I','D');
//    if (codecName == "H264") return cv::VideoWriter::fourcc('H','2','6','4');
//    if (codecName == "AVC1") return cv::VideoWriter::fourcc('a','v','c','1');
//    if (codecName == "VP90") return cv::VideoWriter::fourcc('V','P','9','0');
//    if (codecName == "FLV1") return cv::VideoWriter::fourcc('F','L','V','1');
//    
//    return cv::VideoWriter::fourcc('M','J','P','G'); // Default
//}
