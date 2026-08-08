#ifndef TRACK_KALMAN_CLASS_H
#define TRACK_KALMAN_CLASS_H

#include <opencv2/opencv.hpp>
#include <opencv2/video/tracking.hpp>
#include <iostream>
#include <vector>
#include "interface_pass_coord.h"
#include "nodes_track_approximation.h"
//#include "graph_display_interface.h"
#include <QString>
#include "module_period_measure.h"
#include "debug_output_filter.h"

struct ParamsKalman
{
    float dt = 1.0f / 50.0f; // Time step in seconds.
    float sigmaMeasurement = 2.0f; //standard deviation of pixel measurement error, px.
    float sigmaProcess = 30.0f;       // Process noise: standard deviation of jerk, px/s^3.
                                      // Increase this if acceleration changes quickly.
                                      // Decrease this for smoother motion.

    float initPosStd = 5.0f;       // px
    float initVelStd = 100.0f;     // px/s
    float initAccStd = 500.0f;     // px/s^2 // Initial uncertainty, expressed as standard deviations.
};

template<int NUM_DEGREE>
class KalmanPixelTracker: public PassCoordClass<float> 
{
public:
    explicit KalmanPixelTracker(const ParamsKalman& params = ParamsKalman()) : params_filter(params) { }
    std::string TAG_NAME{"[KALMAN FILTER]"};
    int counter = 0;
    bool isLoaded = false;

	const QPair<float, float>& getOutput() 
    { 
        if(!isLoaded) return InputPosition;
                      return StatePosition; 
    };
	void setInput(const QPair<float, float>& Coord) 
    { 
        InputPosition = Coord;
        counter++; if(counter > 100) isLoaded = true;

        if (!init_done) { initialize(Coord); return; }
        predict(); correct(Coord); passCoord(); 
    };
    void reset() { counter = 0; isLoaded = false; }

    void initialize( std::pair<float,float> pos, std::pair<float,float> vel = {0,0},
                                                 std::pair<float,float> accel = {0,0});

	const QPair<float, float>& getPosition() { return StatePosition; };
	const QPair<float, float>& getVelocity() { return StateVelocity; };
	const QPair<float, float>& getAcceleration() { return StateAcceleration; };

    void setTransitionMatrix(float dt);
    void setMeasurementMatrix(); 
    void setProcessNoise(float LevelNoize, float dt = 1.0f/50);
    void setMeasurementNoise(float LevelNoize);
    void setInitialCovariance();
    void setInitState(std::pair<float,float> Position, std::pair<float,float> Velocity, std::pair<float,float> Accel);

    void predict();
    void correct(std::pair<float,float> measure);


private:
    cv::KalmanFilter filter;
        ParamsKalman params_filter;

    cv::Mat input_vector{2,1,CV_32F,cv::Scalar(0)};
    cv::Mat prediction_vector; 

    std::pair<float,float> InputPosition;
    std::pair<float,float> PredictPosition;
    std::pair<float,float> StatePosition;
    std::pair<float,float> StateVelocity;
    std::pair<float,float> StateAcceleration;

    bool init_done = false;
};



class TestKalmanPixelTracker: public PassCoordClass<float>
{
    public:
    TestKalmanPixelTracker() 
    {
        qDebug() << TAG_NAME.c_str() << "[INIT]";
        CoordStorage1.setContinousMode(true);
        CoordStorage2.setContinousMode(true);
        CoordStorage1.setSize(100);
        CoordStorage2.setSize(100);

    }
    std::string TAG_NAME{"[TEST_KALMAN3]"};
    MeasurePeriodNode MeasurePeriod;

    KalmanPixelTracker<3> tracker{{1.0f/50.0f, 2.0f, 20.0f, 5.0f,100.0f,500.0f}};
    //KalmanPixelTracker<2> tracker{1.0f, 1e-3f, 5.0f};

    std::vector<std::pair<float,float>> truePoints;
    std::vector<std::pair<float,float>> noisyMeasurements;
    std::vector<std::pair<float,float>> filteredPoints;

    NodeCoordStorage<float> CoordStorage1;
    NodeCoordStorage<float> CoordStorage2;

    NodeCoordRandomizer<float> Randomize1{12,12};
    NodeCoordRandomizer<float> Randomize2{12,12};

    std::pair<float,float> LastCoord{0,0};

    int counter = 0;
    int counter2 = 0;
    bool isBlocked = false;

  void setInput(const QPair<float, float>& Coord) override;

  //void linkToGraph(std::shared_ptr<GraphDisplayInterface> graph) { if(displayGraph1 == nullptr) displayGraph1 = graph;
  //                                                                 else if(displayGraph2 == nullptr) displayGraph2 = graph;}
  //std::shared_ptr<GraphDisplayInterface> displayGraph1 = nullptr;
  //std::shared_ptr<GraphDisplayInterface> displayGraph2 = nullptr;

};


#endif
