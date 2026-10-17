#ifndef NEURAL_TRACKER_H
#define NEURAL_TRACKER_H

#include "engine_statistics.h"
#include "module_image_processing.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "interface_rockchip_neural.h"
#include "node_kalman_filter.h"
#include <opencv2/opencv.hpp>


class TrackerNeural : public ModuleImageProcessing
{
    Q_OBJECT
public:
    explicit TrackerNeural(std::string model, QObject* parent = 0): 
      ModuleImageProcessing("TRACKER_NEURAL", parent) 
      {
        BufferDetection = std::make_shared<RingBuffer<Detection>>(10);
         qDebug() << TAG_NAME.c_str() << "[GAINS]" << GainList[0] << GainList[1] << GainList[2];

         std::string model2("/home/orangepi/MODELS/YOLO26_MODEL2.rknn");

         Detectors.push_back(std::make_shared<DetectorNeural>(model ,GainList[1],0.12,0));
         Detectors.push_back(std::make_shared<DetectorNeural>(model ,GainList[1],0.12,1));
         Detectors.push_back(std::make_shared<DetectorNeural>(model ,GainList[1],0.12,2));

        *Detectors[0] | BufferDetection;
        *Detectors[1] | BufferDetection;

        *Detectors[2] | BufferDetection;

         StateProcessing = StatesModule::Idle;
      };
    ~TrackerNeural() {this->PassBlocked = false; };

    std::vector<std::shared_ptr<DetectorNeural>> Detectors;
    int counter = 0;

    bool checkObject();
    bool checkCentroid(cv::Mat& Image);
    std::pair<float,float> CoordCenter{320,320};

    StatisticCoord<float> Stat1{10};
    NodeCoordJumpShutter<float> JumpShutter{60};
    NodeCoordJumpShutter<float> JumpShutter2{60};
    NodeCoordPassChop<float> PassChop{2};
    NodeCoordPassWait<float> PassWait{CoordCenter,50};

    bool isObjectMissing = true;


    void preprocessImage(cv::Mat& image);
    std::pair<float,float> rectToCoord(cv::Rect2f rect);
    std::shared_ptr<RingBuffer<Detection>> BufferDetection;
    Detection DetectionLast;

    std::vector<float> GainList
    {
    SettingsRegister::GetValue("GAIN0"),
    SettingsRegister::GetValue("GAIN1"),
    SettingsRegister::GetValue("GAIN2")
    };

    int counter_prolong = 0;

    KalmanPixelTracker<2> FilterKalman2{{1.0f/50.0f, 100.0f*GainList[2], 100.f-100.0f*GainList[2], 20}};
    KalmanPixelTracker<3> FilterKalman3{{1.0f/50.0f, 100.0f*GainList[2], 100.f-100.0f*GainList[2], 40},
                                        { 5.0f,100.0f,500.0f}};


               bool isDetectorIdle();
    DetectorNeural& getDetectorIdle();

   void getImageToDisplay(QImage& ImageDst) override;
   
   int getNumberChannelsWait() override { return 3; };

   bool isSourceActive() override { return true; }

   const std::vector<QRect>& getRects() override;
   void resetState() override;

public  slots:
   void slotProcessImage(const cv::Mat& Image) override ;
   void slotProcessImage() override ;
private:
  
};


#endif 
