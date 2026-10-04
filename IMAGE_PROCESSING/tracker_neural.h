#ifndef NEURAL_TRACKER_H
#define NEURAL_TRACKER_H

#include "module_image_processing.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "interface_rockchip_neural.h"
#include "node_kalman_filter.h"


class TrackerNeural : public ModuleImageProcessing
{
    Q_OBJECT
public:
    explicit TrackerNeural(std::string model, QObject* parent = 0): 
      ModuleImageProcessing("[TRACKER_NEURAL]", parent) 
      {
        BufferDetection = std::make_shared<RingBuffer<Detection>>(10);
         qDebug() << TAG_NAME.c_str() << "[GAINS]" << GainList[0] << GainList[1] << GainList[2];

         std::string model2("/home/orangepi/MODELS/YOLO26_MODEL2.rknn");

         Detectors.push_back(std::make_shared<DetectorNeural>(model ,GainList[1],0.2,0));
         Detectors.push_back(std::make_shared<DetectorNeural>(model2,GainList[1],0.2,1));
         Detectors.push_back(std::make_shared<DetectorNeural>(model ,GainList[1],0.2,2));

        *Detectors[0] | BufferDetection;
        *Detectors[1] | BufferDetection;
        *Detectors[2] | BufferDetection;
      };
    ~TrackerNeural() {this->PassBlocked = false; };

    float bright_gain = 1.1;
    std::vector<std::shared_ptr<DetectorNeural>> Detectors;
    int counter = 0;

    NodeCoordJumpShutter<float> JumpShutter{60};

    std::pair<float,float> rectToCoord(cv::Rect2f rect);
    std::shared_ptr<RingBuffer<Detection>> BufferDetection;

    std::vector<float> GainList
    {
    SettingsRegister::GetValue("GAIN0"),
    SettingsRegister::GetValue("GAIN1"),
    SettingsRegister::GetValue("GAIN2")
    };

    int counter_prolong = 0;

    KalmanPixelTracker<3> FilterKalman3{{1.0f/50.0f, 100.0f*GainList[2], 100.f-100.0f*GainList[2], 5.0f,100.0f,500.0f}};
    KalmanPixelTracker<2> FilterKalman2{{1.0f/50.0f, 100.0f*GainList[2], 100.f-100.0f*GainList[2]}};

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
   void SlotStartProcessing() override;
private:
  
};


#endif 
