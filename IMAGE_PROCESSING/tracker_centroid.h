#ifndef TRACKER_CENTROID_H
#define TRACKER_CENTROID_H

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


#include "debug_output_filter.h"
#include "interface_pass_coord.h"
#include "interface_image_source.h"
#include "engine_statistics.h"

#include "module_period_measure.h"
#include "thread_operation_nodes.h"
#include "utilite.h"

#include "optimization_threshold.h"
#include "./TRACKER_ROBUST/Tracker.h"
#include "module_image_processing.h"
#include "node_contour_processing.h"
#include "module_image_processing.h"
#include "nodes_track_approximation.h"
#include "node_detector_track_loss.h"
#include "node_kalman_filter.h"

class ImageTrackerCentroid : public ModuleImageProcessing
{
    Q_OBJECT
public:


    ImageTrackerCentroid(QObject* parent = 0);
    ImageTrackerCentroid(int width, int height, int size ,QObject* parent = 0); 

    void printInfo() override ;
    void init();

   ~ImageTrackerCentroid();

   int counterCorrect = 0;

    //void SetThreshold(float Value) override 
    //{
    //  ThresholdInv = 255.0*Value/100;
    //  qDebug() << TAG_NAME.c_str() << "[THRESHOLD INV]" << Value;
    //};

    static int CounterTrackers;
           int NumberTracker = 0;
     bool operator==(ImageTrackerCentroid& Tracker) { return NumberTracker = Tracker.NumberTracker; };

    DetectorTrackLoss DetectorLoss{{0.7,0.7,0.6,0.5,0.5,0.8,0.8},{60,60,60,80,80}};
    ContoursProcessorClass ProcContours;

    StatisticValue<float> Stat1{50};
    StatisticValue<float> Stat2{10};
    StatisticValue<float> Stat3{10};
    StatisticValue<float> Stat4{20};
    StatisticValue<float> Stat5{20};
    StatisticValue<float> Stat6{5};
    NodeCoordPassNorm<float> Norm;
    NodeCoordDifference<float> Diff;

    KalmanPixelTracker<3> FilterKalman3{{1.0f/50.0f, 1.0f, 50.0f,20}, {5.0f,100.0f,500.0f}};
    KalmanPixelTracker<2> FilterKalman2{{1.0f/50.0f, 1.0f, 20.0f,20}};

    MeasurePeriodNode MeasurePeriod1; 

    float PeriodProcessMeasure = 0; 
    float PeriodInputMeasure = 0; 

    ApproximationTwoAxis<3> TrackApproximation{30,2,5};

    cv::Ptr<cv::BackgroundSubtractor> backSubstractor;
    bool FLAG_SUBSTRACT_BACKGROUND = false;

    void preprocessImage(cv::Mat& Image);
    bool processImage (cv::Mat& Image, cv::Rect& ROI);
    void processImage2(cv::Mat& Image, cv::Rect& ROI);

    void correctTrack();
    void checkTrack();
    void resetState() override;

    float getThresholdInv (cv::Mat& Image);
    float getThresholdInv2(cv::Mat& Image);
    float getThreshold(cv::Mat& Image);
    float getThreshold2(cv::Mat& Image);
    float getThreshold3(cv::Mat& Image);

    bool getFeatures(cv::Mat& Image);
    bool getCentroid(cv::Mat& Image);
    
    bool isIntersects(std::vector<std::shared_ptr<ImageTrackerCentroid>>& Trackers);

    bool isIntersects(std::shared_ptr<ImageTrackerCentroid> Tracker);
    bool isIntersects(const QPair<float,float>& Coord);

    void SlotSelectObject(std::pair<float,float> PointRelative);

    void setGains(std::vector<float> List){ Gains = List; };
    std::vector<float> Gains{0.7, 1.3, 1.4 ,1.6 ,1.9,2,2};
    //====================================================
    std::function<void (cv::Mat&, cv::Mat&)> FilterSharpen;
    std::function<void (cv::Mat&, cv::Mat&)> FilterSobel;
    std::function<void (cv::Mat&, cv::Mat&)> FilterErosion;

    std::function<void (cv::Mat&)> TrackingProcess1;
    std::function<void (cv::Mat&)> TrackingProcess2;

    std::function<void (cv::Mat&)> NodeMedianFilter;
    std::function<void (cv::Mat&)> NodeThresholdFilter;
    std::function<void (cv::Mat&)> NodeErosion;
    void makeFilters();
    //====================================================
    double MinPixel;
    double MaxPixel;
     float ThresholdInv = 10;
     float Threshold = 100;
     float ThresholdMin = 10;
     float ThresholdBase = 100;
     float ThresholdOpt = 100;
     float ThresholdBaseLevel = 0.4;
     float ThresholdExposure = 255*SizeROI*SizeROI*0.3;

     cv::Rect rectObjectLast{1,1,SizeROI-1,SizeROI-1};

    bool isObjectTracking = false;
    bool isTrackMiss() override; 
    bool isTrackHold() override;

    void setInput(const QPair<float,float>& Coord) override;

public  slots:
   void slotProcessImage(const cv::Mat& Image) override;
private slots:
   void slotProcessImage() override;
};


#endif 
