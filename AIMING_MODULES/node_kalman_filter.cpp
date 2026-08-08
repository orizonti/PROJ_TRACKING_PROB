#include "node_kalman_filter.h"

template<>
void KalmanPixelTracker<2>::setTransitionMatrix(float dt)
{
        filter.transitionMatrix = (cv::Mat_<float>(4, 4) <<
                                            1, 0, dt, 0,
                                            0, 1, 0, dt,
                                            0, 0, 1,  0,
                                            0, 0, 0,  1); 
}

template<>
void KalmanPixelTracker<2>::setMeasurementMatrix()
{
        filter.measurementMatrix = (cv::Mat_<float>(2, 4) <<
            1, 0, 0, 0,
            0, 1, 0, 0); // Measurement matrix H (2x4): we observe only position
}

template<>
void KalmanPixelTracker<2>::setProcessNoise(float LevelNoize, float dt)
{
    // Give slightly more noise to velocity to allow changes
    filter.processNoiseCov = cv::Mat::eye(4, 4, CV_32F) * LevelNoize;    //1e-2f init level
    filter.processNoiseCov.at<float>(2, 2) = LevelNoize * 10.0f;
    filter.processNoiseCov.at<float>(3, 3) = LevelNoize * 10.0f;
}

template<>
void KalmanPixelTracker<2>::setMeasurementNoise(float LevelNoize)
{
    filter.measurementNoiseCov = cv::Mat::eye(2, 2, CV_32F) *LevelNoize; 
}

template<>
void KalmanPixelTracker<2>::setInitialCovariance()
{
        filter.errorCovPost = cv::Mat::eye(4, 4, CV_32F) * 1000.0f;
        filter.statePost = cv::Mat::zeros(4, 1, CV_32F);
}

template<>
void KalmanPixelTracker<2>::setInitState(std::pair<float,float> Position, std::pair<float,float> Velocity, std::pair<float,float> Accel)
{
    StatePosition = Position;
    StateVelocity = Velocity;
    filter.statePost.at<float>(0,0) = Position.first ; filter.statePost.at<float>(2,0) = Velocity.first ; 
    filter.statePost.at<float>(1,0) = Position.second; filter.statePost.at<float>(3,0) = Velocity.second; 
}



template<>
void KalmanPixelTracker<2>::initialize( std::pair<float,float> pos, std::pair<float,float> vel,
                                                                             std::pair<float,float> accel)
{ 
    filter.init(4, 2, 0, CV_32F);
    qDebug() << TAG_NAME.c_str() << "[INIT]" << 2; 

    setTransitionMatrix(params_filter.dt);
    setMeasurementMatrix();
    setProcessNoise(params_filter.dt, params_filter.sigmaProcess);
    setMeasurementNoise(params_filter.sigmaMeasurement);
    setInitialCovariance();

    filter.statePost = cv::Mat::zeros(4, 1, CV_32F);
    filter.statePost.at<float>(0) = pos.first;
    filter.statePost.at<float>(1) = pos.second;
    filter.statePost.at<float>(2) = vel.first;
    filter.statePost.at<float>(3) = vel.second;

    init_done = true;
}

template<>
void KalmanPixelTracker<2>::correct(std::pair<float,float> coord) 
{   
    input_vector.at<float>(0, 0) = coord.first;
    input_vector.at<float>(1, 0) = coord.second;
    filter.correct(input_vector);  

        StatePosition.first  = filter.statePost.at<float>(0,0);
        StatePosition.second = filter.statePost.at<float>(1,0);
        StateVelocity.first  = filter.statePost.at<float>(2,0);
        StateVelocity.second = filter.statePost.at<float>(3,0);
}

template<>
void KalmanPixelTracker<2>::predict() 
{
        if (!init_done) return;
                             prediction_vector = filter.predict();
    PredictPosition.first  = prediction_vector.at<float>(0);
    PredictPosition.second = prediction_vector.at<float>(1);
    StatePosition = PredictPosition;
}

//========================================================================================================
template<>
void KalmanPixelTracker<3>::setTransitionMatrix(float dt)
{
    const float dt2 = 0.5f * dt * dt;
    filter.transitionMatrix = (cv::Mat_<float>(6, 6) <<
                            1.0f, 0.0f, dt,    0.0f, dt2,   0.0f,
                            0.0f, 1.0f, 0.0f,  dt,   0.0f,  dt2,
                            0.0f, 0.0f, 1.0f,  0.0f, dt,    0.0f,
                            0.0f, 0.0f, 0.0f,  1.0f, 0.0f,  dt,
                            0.0f, 0.0f, 0.0f,  0.0f, 1.0f,  0.0f,
                            0.0f, 0.0f, 0.0f,  0.0f, 0.0f,  1.0f);
}

template<>
void KalmanPixelTracker<3>::setMeasurementMatrix()
{
filter.measurementMatrix = cv::Mat::zeros(2, 6, CV_32F);
filter.measurementMatrix.at<float>(0, 0) = 1.0f; // measure x
filter.measurementMatrix.at<float>(1, 1) = 1.0f; // measure y
}

template<>
void KalmanPixelTracker<3>::setProcessNoise(float dt, float sigmaJerk)
{
    // Process noise based on white jerk noise.
    // For each axis, state order is [position, velocity, acceleration].
    // This gives physically consistent noise scaling with dt.

    cv::Mat Q = cv::Mat::zeros(6, 6, CV_32F);

    const float s2  = sigmaJerk * sigmaJerk;
    const float dt2 = dt * dt;
    const float dt3 = dt2 * dt;
    const float dt4 = dt3 * dt;
    const float dt5 = dt4 * dt;

    const float qpp = dt5 / 20.0f * s2; // position-position
    const float qpv = dt4 / 8.0f  * s2; // position-velocity
    const float qpa = dt3 / 6.0f  * s2; // position-acceleration
    const float qvv = dt3 / 3.0f  * s2; // velocity-velocity
    const float qva = dt2 / 2.0f  * s2; // velocity-acceleration
    const float qaa = dt        * s2;   // acceleration-acceleration

    const int ix[3] = {0, 2, 4}; // x, vx, ax
    const int iy[3] = {1, 3, 5}; // y, vy, ay

    const float block[3][3] =
    {
        { qpp, qpv, qpa },
        { qpv, qvv, qva },
        { qpa, qva, qaa }
    };

    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            Q.at<float>(ix[i], ix[j]) = block[i][j];
            Q.at<float>(iy[i], iy[j]) = block[i][j];
        }
    }

    filter.processNoiseCov = Q;
}

template<>
void KalmanPixelTracker<3>::setMeasurementNoise(float sigmaMeasurement)
{
    const float r = sigmaMeasurement * sigmaMeasurement;
    filter.measurementNoiseCov = (cv::Mat_<float>(2, 2) << r,     0.0f,
                                                           0.0f,     r);
}

template<>
void KalmanPixelTracker<3>::setInitialCovariance()
{
    cv::Mat P = cv::Mat::eye(6, 6, CV_32F);

    P.at<float>(0, 0) = params_filter.initPosStd * params_filter.initPosStd;
    P.at<float>(1, 1) = params_filter.initPosStd * params_filter.initPosStd;

    P.at<float>(2, 2) = params_filter.initVelStd * params_filter.initVelStd;
    P.at<float>(3, 3) = params_filter.initVelStd * params_filter.initVelStd;

    P.at<float>(4, 4) = params_filter.initAccStd * params_filter.initAccStd;
    P.at<float>(5, 5) = params_filter.initAccStd * params_filter.initAccStd;

    filter.errorCovPost = P;
}

template<>
void KalmanPixelTracker<3>::initialize( std::pair<float,float> pos, std::pair<float,float> vel, std::pair<float,float> accel)
{
    qDebug() << TAG_NAME.c_str() << "[INIT]" << 3; 

    filter.init(6, 2, 0, CV_32F);

    setTransitionMatrix(params_filter.dt);
    setMeasurementMatrix();
    setProcessNoise(params_filter.dt, params_filter.sigmaProcess);
    setMeasurementNoise(params_filter.sigmaMeasurement);
    setInitialCovariance();

    filter.statePost = cv::Mat::zeros(6, 1, CV_32F);
    filter.statePost.at<float>(0) = pos.first;
    filter.statePost.at<float>(1) = pos.second;
    filter.statePost.at<float>(2) = vel.first;
    filter.statePost.at<float>(3) = vel.second;
    filter.statePost.at<float>(4) = accel.first;
    filter.statePost.at<float>(5) = accel.second;

    init_done = true;
}

template<>
void KalmanPixelTracker<3>::predict() 
{
        if (!init_done) return;
                             prediction_vector = filter.predict();
    PredictPosition.first  = prediction_vector.at<float>(0);
    PredictPosition.second = prediction_vector.at<float>(1);
    StatePosition = PredictPosition;
}

template<>
void KalmanPixelTracker<3>::correct(std::pair<float,float> coord) 
{   
    input_vector.at<float>(0, 0) = coord.first;
    input_vector.at<float>(1, 0) = coord.second;
    filter.correct(input_vector);  

        StatePosition.first  = filter.statePost.at<float>(0,0);
        StatePosition.second = filter.statePost.at<float>(1,0);
        StateVelocity.first  = filter.statePost.at<float>(2,0);
        StateVelocity.second = filter.statePost.at<float>(3,0);
    StateAcceleration.first  = filter.statePost.at<float>(4,0);
    StateAcceleration.second = filter.statePost.at<float>(5,0);
}


void TestKalmanPixelTracker::setInput(const QPair<float, float>& Coord) 
{ 
MeasurePeriod++;

if(counter%100 == 0) counter2 = 0; counter++;
if(counter2 < 20   ) isBlocked = true; else isBlocked = false; counter2++;

if(isBlocked) 
{
tracker.predict(); tracker >> CoordStorage1;
    LastCoord >> Randomize2 >> CoordStorage2; 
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


//===============================================================================================
