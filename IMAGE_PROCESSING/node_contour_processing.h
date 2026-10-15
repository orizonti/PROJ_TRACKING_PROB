#ifndef CONTOUR_PROCESSING_H
#define CONTOUR_PROCESSING_H

#include <opencv2/opencv.hpp>
#include <opencv2/core.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/imgproc.hpp>
#include <QPair>
#include <thread>

struct ContourData
{
    cv::Rect contRect;
       float contArea = 0;
       float contDistance = 0;
        bool contIntersection = 0;
    std::pair<int,int> contPos;
};

class ContoursProcessorClass
{
    public:
     ContoursProcessorClass() ;
    ~ContoursProcessorClass() {};
    std::string TAG_NAME{"[CONT_PROC]"} ;

    int ContoursLimit = 15;
    int ContoursCount = 0;
    int minLimit = 3*3;
    int maxLimit = 50*50;
    int maxDistance = 100;
    ContoursProcessorClass& operator()(int bottomLimit) { minLimit = bottomLimit; return *this; } 

    cv::Mat ContoursMask;
    cv::Mat ContoursMaskInv;
    cv::Mat ContoursImage;
    cv::Mat ContoursImageInv;

    std::vector<ContourData> ListContours{20};
    std::vector<ContourData> ListContoursJoined{20};
    std::vector<ContourData> ListContoursScaled{20};


    std::vector<ContourData>::iterator ListContoursEnd;

    std::vector<ContourData>::iterator begin() { return ListContours.begin(); };
    std::vector<ContourData>::iterator end()   { return ListContoursEnd; };

    void SetImage(const cv::Mat& Image);
    void reset();
    bool isFound(int Limit = 5) { return ContoursCount > 0 && ContoursCount <= Limit; } 
     int countContours();
    void sortDistance();
    void sortArea();
    void CheckCorrectROI(cv::Rect& ROI);
    void PrintContoursRect(cv::Mat& OutputImage);
    void PrintContours();
    void joinContours();

    bool isIntersection(cv::Rect& rect1, cv::Rect& rect2);
    bool isNear(std::pair<int,int>& pos1, std::pair<int,int>& rect2, int Limit);
    void scaleRect(cv::Rect& rect, float scale);
    void scaleRects(float scale);


    cv::Rect& getRectObject() 
    { 
        CheckCorrectROI(ListContours.front().contRect);
        return ListContours.front().contRect; 
    };

    float isCrossBorder() { return (float)ListContours.front().contIntersection; }

    private:
    cv::Rect rectImage{5,5,80-10,80-10};
     cv::Mat InputImage;
    std::vector<std::vector<cv::Point>> Contours;
                std::vector<cv::Vec4i>  Hierarchy;

    std::pair<int,int> Vector{0,0};
    float Distance = 0;
};


#endif
