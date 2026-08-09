#ifndef NEURAL_TRACKER_H
#define NEURAL_TRACKER_H

#include "module_image_processing.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "interface_rockchip_neural.h"


class TrackerNeural : public ModuleImageProcessing
{
    Q_OBJECT
public:
    explicit TrackerNeural(std::string model, QObject* parent = 0): 
      ModuleImageProcessing("[TRACKER_NEURAL]", parent) 
      {
        BufferDetection = std::make_shared<RingBuffer<Detection>>(10);

         Detectors.push_back(std::make_shared<DetectorNeural>(model,0.55,0.2,0));
         Detectors.push_back(std::make_shared<DetectorNeural>(model,0.55,0.2,1));
         Detectors.push_back(std::make_shared<DetectorNeural>(model,0.55,0.2,2));

        *Detectors[0] | BufferDetection;
        *Detectors[1] | BufferDetection;
        *Detectors[2] | BufferDetection;
      };
    ~TrackerNeural() {this->PassBlocked = false; };

    std::vector<std::shared_ptr<DetectorNeural>> Detectors;

    std::pair<float,float> rectToCoord(cv::Rect2f rect);
    std::shared_ptr<RingBuffer<Detection>> BufferDetection;

    DetectorNeural& getDetectorIdle();

   void getImageToDisplay(QImage& ImageDst) override;
   
   int getNumberChannelsWait() override { return 3; };

   bool isSourceActive() override { return true; }

   const std::vector<QRect>& getRects() override;

public  slots:
   void slotProcessImage(const cv::Mat& Image) override ;
   void slotProcessImage() override ;
   void SlotResetProcessing() override {};
   void SlotStartProcessing() override;
private:
  
};


#endif 
