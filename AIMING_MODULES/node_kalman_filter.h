#ifndef TRACK_KALMAN_CLASS_H
#define TRACK_KALMAN_CLASS_H

#include "interface_pass_coord.h"
#include "nodes_track_approximation.h"
//#include "graph_display_interface.h"
#include "debug_output_filter.h"
#include "thread_operation_nodes.h"

#include "module_period_measure.h"

struct ParamsKalman
{
    float dt = 1.0f / 50.0f; // Time step in seconds.
    float sigmaMeasurement = 2.0f; //standard deviation of pixel measurement error, px.
    float sigmaProcess = 30.0f;       // Process noise: standard deviation of jerk, px/s^3.
                                      // Increase this if acceleration changes quickly.
                                      // Decrease this for smoother motion.
    int32_t threshold_load = 20;
};

struct ParamsKalman2
{
    float initPosStd = 5.0f;       // px
    float initVelStd = 100.0f;     // px/s
    float initAccStd = 500.0f;     // px/s^2 // Initial uncertainty, expressed as standard deviations.
};

template<int NUM_DEGREE>
class KalmanPixelTracker: public PassCoordClass<float> 
{
public:
    explicit KalmanPixelTracker(const ParamsKalman& params = ParamsKalman(),
                                const ParamsKalman2& params2 = ParamsKalman2()) : 
                                params_filter(params), params_init(params2) { }

    std::string TAG_NAME{"[KALMAN FILTER]"};

    int   limit_predict = 16;
    int counter_predict = 0;
    int   counter_input = 0;
    int counter_reload = 500;

    bool isLoaded = false;

    NodeCoordPassNorm<float> Norm;
    NodeCoordDifference<float> Diff;

	  const QPair<float, float>& getOutput() { if(!isLoaded) StatePosition = CoordInput; return StatePosition; };

	  void setInput(const QPair<float, float>& Coord) 
    { 
           counter_input++; 
        if(counter_input > params_filter.threshold_load) isLoaded = true;

        CoordInput = Coord; if (!init_done)      { initialize(Coord); return; }
        counter_reload--;   if (!counter_reload) { initialize(Coord); counter_reload = 500; };

        predict(); correct(CoordInput); 
        //checkMissmatchInput();

        passCoord(); 
    };

    void reset() 
    { 
      //qDebug() << TAG_NAME.c_str() << "[RESET]" << StateMissmatch.first << StateMissmatch.second;
      counter_predict = 0; counter_input = 0; isLoaded = false; init_done = false; 
    }
    bool isPredictAllowed() { return counter_predict < limit_predict && isLoaded; }

    void checkMissmatchInput()
    {
           CoordInput >> Diff; 
        StatePosition >> Diff >> StateMissmatch; StateMissmatch >> Norm >> StateMissmatchNorm;
        if(StateMissmatchNorm > 80) reset(); 

    }

    bool isMissmatchPredict()
    {
        PredictPosition >> Diff; 
          StatePosition >> Diff >> StateMissmatch; StateMissmatch >> Norm >> StateMissmatchNorm;

       if(StateMissmatchNorm > 40) return true; 
                                   return false;
    }

    void initialize( std::pair<float,float> pos, std::pair<float,float> vel = {0,0},
                                                 std::pair<float,float> accel = {0,0});

	const QPair<float, float>& getPosition() { return StatePosition; };
	const QPair<float, float>& getVelocity() { return StateVelocity; };
	const QPair<float, float>& getAcceleration() { return StateAcceleration; };
	const QPair<float, float>& getExtrapolation(float tau) ;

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
        ParamsKalman  params_filter;
        ParamsKalman2 params_init;

    cv::Mat input_vector{2,1,CV_32F,cv::Scalar(0)};
    cv::Mat prediction_vector; 

    std::pair<float,float> CoordInput{0,0};
    std::pair<float,float> PredictPosition{0,0};
    std::pair<float,float> StatePosition{0,0};
    std::pair<float,float> StateVelocity{0,0};
    std::pair<float,float> StateAcceleration{0,0};

    std::pair<float,float> StateMissmatch{0,0};
                     float StateMissmatchNorm{0};

    bool init_done = false;
};

template<int NUM_DEGREE>
const QPair<float, float>& KalmanPixelTracker<NUM_DEGREE>::getExtrapolation(float tau) 
{
    qDebug() << "[EXTRAPOLATE]" << CoordInput.first << StateVelocity.first << StateAcceleration.first << tau;  

    CoordInput.first  = CoordInput.first  + StateVelocity.first *tau + 0.5*StateAcceleration.first*tau*tau;
    CoordInput.second = CoordInput.second + StateVelocity.second*tau + 0.5*StateAcceleration.second*tau*tau;
    return CoordInput; 
}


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

    KalmanPixelTracker<3> tracker{{1.0f/200.0f, 1.0f, 60.0f,20},{ 5.0f,100.0f,500.0f}};
    //KalmanPixelTracker<3> tracker{{1.0f/50.0f, 1.0f, 60.0f,10}, {5.0f,100.0f,500.0f}};
    //KalmanPixelTracker<2> tracker{{1.0f/50.0f, 1e-1f, 1e-2f,10}};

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

  void setInput(const QPair<float, float>& Coord) override
  { 
    MeasurePeriod++;

    if(counter%100 == 0) counter2 = 0; counter++;
    if(counter2 < 20   ) isBlocked = true; else isBlocked = false; counter2++;

    if(isBlocked) 
    {
    //tracker.predict(); tracker >> CoordStorage1;
    //   LastCoord >> Randomize2 >> CoordStorage2; 
    }
    else 
    {
    Coord >> Randomize1 >> tracker >> CoordStorage1;
    Coord >> Randomize2 >> CoordStorage2; LastCoord = Coord; }

    MeasurePeriod++;
    qDebug() << OutputFilter::Filter(20) << "[PROCESS PERIOD]" << MeasurePeriod.getMilliseconds();

    //if(displayGraph1) displayGraph1->setPoints(CoordStorage1); 
    //if(displayGraph2) displayGraph2->setPoints(CoordStorage2); 
  };

//  void linkToGraph(std::shared_ptr<GraphDisplayInterface> graph) { if(displayGraph1 == nullptr) displayGraph1 = graph;
//                                                                   else if(displayGraph2 == nullptr) displayGraph2 = graph;}
//
//  std::shared_ptr<GraphDisplayInterface> displayGraph1 = nullptr;
//  std::shared_ptr<GraphDisplayInterface> displayGraph2 = nullptr;

};



#endif

//    void test()
//    {
//
//    cv::RNG rng(12345);
//    float trueX = 0.0f, trueY = 0.0f;
//    float vx_true = 2.0f, vy_true = 3.0f;
//    for (int t = 0; t < 50; ++t) 
//    {
//        // Update true position with velocity and small process noise
//        trueX += vx_true + rng.gaussian(0.1f);
//        trueY += vy_true + rng.gaussian(0.1f);
//        truePoints.push_back(std::pair(trueX, trueY));
//
//        // Add measurement noise (std dev 5 pixels)
//        float noiseX = rng.gaussian(5.0f);
//        float noiseY = rng.gaussian(5.0f);
//        noisyMeasurements.push_back(std::pair(trueX + noiseX, trueY + noiseY));
//
//        // Filter: predict, then correct with measurement
//        cv::Point2f pred = tracker.predict();
//                           tracker.correct(noisyMeasurements.back());
//        cv::Mat state = tracker.getState();
//
//        filteredPoints.push_back(std::pair(state.at<float>(0), state.at<float>(1)));
//    }
//
//            // Print results (first 10 points)
//            //std::cout << "Frame\tTrue\t\tMeasured\tFiltered\n";
//            //for (int i = 0; i < 10; ++i) 
//            //{
//            //    std::cout << i << "\t(" << truePoints[i].x << ", " << truePoints[i].y << ")\t("
//            //            << noisyMeasurements[i].x << ", " << noisyMeasurements[i].y << ")\t("
//            //            << filteredPoints[i].x << ", " << filteredPoints[i].y << ")\n";
//            //}
//    }
