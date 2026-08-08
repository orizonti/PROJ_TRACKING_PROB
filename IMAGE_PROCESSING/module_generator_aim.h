#ifndef module_generator_aim_H
#define module_generator_aim_H

//#include <chrono>
#include <QObject>
#include <QDebug>

#include <QTimer>
#include <QImage>
#include <QString>
#include <memory>
#include <opencv2/opencv.hpp>
#include <QFile> 
#include <chrono>
#include <atomic>
#include <algorithm>
#include <chrono>
#include <tuple>
#include <mutex>


#include "interface_pass_coord.h"
#include "interface_image_source.h"

#include "module_period_measure.h"
#include "thread_operation_nodes.h"
#include "utilite.h"

#include "module_image_processing.h"
#include "sinus_generator_class.h"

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


class DataSetWriter 
{
private:
    
public:
    DataSetWriter(QString Dir, QString file_base_name) : Directory(Dir) 
    {
        setPaths(Dir, file_base_name);
    };
    void setPaths(QString Dir, QString file_base_name)
    {
        DirectoryImages = Dir + "/images/";
        DirectoryLabels = Dir + "/labels/";
        file_base = file_base_name;
        qDebug() << "[DATA SET IMAGES]" << DirectoryImages+file_base+".png";
        qDebug() << "[DATA SET LABELS]" << DirectoryLabels+file_base+".txt";
    }

    DataSetWriter() { };

    QString Directory;
    QString DirectoryImages;
    QString DirectoryLabels;
    QString string_label;
    QString file_base;
    QString file_name_label;
    QString file_name_image;

    float xCenter = 0;
    float yCenter = 0;
    float Width = 0;
    float Height = 0;
    int counter = 0;
    int counter2 = 0;
  
    bool writeFrame(const cv::Mat& frame, cv::Rect rect, int class_num) 
    {
        counter++; if(counter % 100 != 0) return false; 
        counter2++;

        file_name_image = file_base + "_" + QString::number(counter2) +  QString(".png");
        file_name_label = file_base + "_" + QString::number(counter2) +  QString(".txt");

        cv::cvtColor(frame, FrameBGR, cv::COLOR_BGRA2BGR);
        cv::imwrite((DirectoryImages+file_name_image).toStdString(), FrameBGR);

        xCenter = float(rect.x + rect.width/2 )/frame.cols;
        yCenter = float(rect.y + rect.height/2)/frame.rows;

        Width  = float(rect.width )/frame.cols;
        Height = float(rect.height)/frame.rows;

        string_label = QString("%1 %2 %3 %4 %5").arg(class_num).arg(xCenter).arg(yCenter).arg(Width).arg(Height);
        qDebug() << "SAVE LABEL: " << string_label;
        QFile file((DirectoryLabels + file_name_label));
              file.open(QIODevice::WriteOnly);
              file.write(string_label.toLocal8Bit());
              file.close();

        return true;
    }
    cv::Mat FrameBGR;
};

class VideoRecorder {
private:
    cv::VideoWriter writer;
    bool isRecording;
    std::string filename;
    int frameWidth;
    int frameHeight;
    double fps;
    
public:
    VideoRecorder() : isRecording(false) {}
    
    ~VideoRecorder() {
        stopRecording();
    }
    
    bool startRecording(const std::string& filename, int width, int height, 
                       double fps = 30.0, int codec = cv::VideoWriter::fourcc('M','J','P','G')) {
        this->filename = filename;
        this->frameWidth = width;
        this->frameHeight = height;
        this->fps = fps;
        
        writer.open(filename, codec, fps, cv::Size(width, height));
        
        if (!writer.isOpened()) {
            std::cerr << "Error: Could not open video writer" << std::endl;
            return false;
        }
        
        isRecording = true;
        std::cout << "Recording started: " << filename << std::endl;
        return true;
    }
    
    bool writeFrame(const cv::Mat& frame) {
        if (!isRecording) { return false; }
        
        if (frame.empty()) {
            std::cerr << "Error: Empty frame" << std::endl;
            return false;
        }
        
        FrameBGR = frame;
        //cv::cvtColor(frame, FrameBGR, cv::COLOR_BGRA2BGR);
        // Check if frame size matches
        if (frame.cols != frameWidth || frame.rows != frameHeight) 
        {
            cv::resize(FrameBGR, FrameResized, cv::Size(frameWidth, frameHeight));
            writer.write(FrameResized);
        } 
        else 
        {
            writer.write(FrameBGR);
        }
        
        return true;
    }
    cv::Mat FrameBGR;
    cv::Mat FrameResized;
    
    void stopRecording() 
    {
        if (isRecording) 
        {
            writer.release();
            isRecording = false;
            std::cout << "Recording stopped: " << filename << std::endl;
        }
    }
    
    bool isRecordingActive() const {
        return isRecording;
    }
};


class GeneratorMovingAim : public ModuleImageProcessing
{
    Q_OBJECT
public:
    explicit GeneratorMovingAim(QString Template,int width, int height, QObject* parent = 0); 
             GeneratorMovingAim(cv::Mat Template,int width, int height, QObject* parent = 0); 

   ~GeneratorMovingAim();
    VideoRecorder recorder;
    DataSetWriter DataWriter;
    MeasurePeriodNode MeasurePeriod;


    cv::Mat ImageTemplate;
    cv::Mat ImageTemplateScaled;
    cv::Mat ImageTemplateRotated;
    cv::Mat ImageTemplateRotatedScaled;
    cv::Mat ImageTemplateProcess;
    cv::Mat ImageTemplateProcess2;
    cv::Mat ImageStaticBackground;

    SinusGeneratorClass SinusGenerator1_1;
    SinusGeneratorClass SinusGenerator1_2;
    SinusGeneratorClass SinusGenerator1_3;
    SinusGeneratorClass SinusGenerator2;

    std::pair<float,float> PositionCurrent1;
    std::pair<float,float> PositionCurrent2;
    std::pair<float,float> PositionCurrent3;

    std::pair<float,float> ScaleCurrent;
    std::pair<float,float> PositionStep;

    cv::Rect RectTemplate;
    void converRect(const cv::Rect& rect, QRect& rect_out);

    const std::vector<QRect>& getRects() override { return this->RectsImage; }
    
    float AngleX = 0;
    float AngleY = 0;
    float AngleZ = 0;

    NodeCoordPassThinning<float> Thinning;
    NodeCoordDifference<float> Diff;
    NodeCoordGain<float> Gain1;
    NodeCoordGain<float> Gain2;
    NodeCoordGain<float> Gain3;

    void init(int width, int height);

    int getAvailableFrames() override {if(isOutputAvailable) return 1; else return 0; };

    void getImageToDisplay(QImage& ImageDst) override;
    void updateRectTemplate(cv::Mat& image);
    void ProcessImage (cv::Mat& Image);
    void ProcessImage2(cv::Mat& Image);

    void rotateImage(const cv::Mat& src, cv::Mat& dst, double angle);
    void rotateImage(const cv::Mat& src, cv::Mat& dst, float angleX, float angleY, float angleZ, float scale);
    void scaleImage(cv::Mat& image, cv::Mat& image_scaled, double scale);
    void overlayImage(const cv::Mat &background, const cv::Mat &foreground, cv::Mat &output, int x, int y); 


    cv::Mat& getImageToProcess() override;
        void getImageToProcess(cv::Mat& ImageDst) override;

    void makeFilters();
    int CounterImages = 0;

public slots:
   void SlotStartProcessing() override;
private slots:
   void slotProcessImage() override;
};



#endif 
