#ifndef CAMERA_INTERFACE_UNIVERSAL_H
#define CAMERA_INTERFACE_UNIVERSAL_H
#include <QObject>
#include <QImage>
#include <opencv2/opencv.hpp>
#include "interface_image_source.h"
#include <QDebug>
#include <QTimer>
#include <QMutex>
#include "camera_image_storage.h"
#include "module_period_measure.h"
#include "camera_control_interface.h"
#include "device_generic_interface.h"
#include "register_settings.h"
#include "module_generator_aim.h"

std::string getDepthString(const cv::Mat& mat);


class CameraInterfaceUniversal :public QObject, 
                                public SourceImageInterface, 
                                public SourceImageDisplayInterface, 
                                public CameraControlInterface,
                                public DeviceGenericHandleControl
 
{
  Q_OBJECT

  using CameraStorageType  = CameraImageStorage<CameraInterfaceUniversal,QImage::Format_Grayscale8>;
  using CameraStorageType3 = CameraImageStorage<CameraInterfaceUniversal,QImage::Format_RGB888>;

  public:
  explicit CameraInterfaceUniversal(std::string strVideoSource, uint32_t Number = 0, QString NAME = "CAMERA_RTSP");
          ~CameraInterfaceUniversal();

  public:

  VideoRecorder recorder;
  std::pair<int,int> SIZE_ROI = SettingsRegister::GetPair("CAMERA_SIZE_ACTIVE");
  std::pair<int,int> SIZE_CAMERA = SettingsRegister::GetPair("CAMERA_RESOLUTION");
  std::pair<int,int> OFFSET_ROI = (SIZE_CAMERA - SIZE_ROI)*0.5;
  std::string StringSourceLink;

  std::string TAG_NAME = QString("%1").arg("CAMERA_RTSP",16).toStdString();
  std::string CAMERA_INFO{"[ CAMERA NO DATA ]"};

  cv::Mat outputImage        {SIZE_ROI.first   ,SIZE_ROI.second   ,CV_8UC1};
  cv::Mat inputImage         {SIZE_CAMERA.first,SIZE_CAMERA.second,CV_8UC3};
  cv::Mat inputImageProcess;

  cv::Mat inputImageResized  {SIZE_ROI.first,SIZE_ROI.second,CV_8UC3};
  cv::Mat inputImageCropped  {SIZE_ROI.first,SIZE_ROI.second,CV_8UC3};
  cv::Mat inputImageRotated  {SIZE_ROI.first,SIZE_ROI.second,CV_8UC3};
  cv::Mat inputImageGray     {SIZE_ROI.first,SIZE_ROI.second,CV_8UC1};
  cv::Mat inputImageColor     {SIZE_ROI.first,SIZE_ROI.second,CV_8UC3};

  cv::Rect rectCrop{OFFSET_ROI.first,OFFSET_ROI.second,SIZE_ROI.first,SIZE_ROI.second};
  //cv::Rect rectCrop2{1,1,640,480};

  //=============================================
  std::pair<int,int> ImagePos {20 ,20 }; 

  std::vector<QPair<int,int>> CameraPoints{2};
  std::vector<QRect>          CameraRects {2};

  cv::VideoCapture capture;
  QTimer timerGetFrame{this};

  QMutex mutexStorage;
  QMutex mutexDirectImage;
  std::vector<std::shared_ptr<CameraImageStorage<CameraInterfaceUniversal,QImage::Format_Grayscale8>>> ImageStore1;
  std::vector<std::shared_ptr<CameraImageStorage<CameraInterfaceUniversal,QImage::Format_RGB888>>> ImageStore3;
  //=============================================

  QString getName() override { return QString::fromStdString(TAG_NAME); };

  void moveToThread(QThread* thread);


  std::shared_ptr<SourceImageInterface> getImageSourceChannel(int channels) override;

       int getAvailableFrames() override;

       std::pair<float,float> getTickPeriod() override { return std::pair<float,float>(0,0); };

      void getImageToDisplay(QImage& ImageDst) override ;

  cv::Mat& getImageToProcess()                 override ;
      void getImageToProcess(cv::Mat& ImageDst)override ;

    const std::vector<QPair<int,int>>& getPoints() override { return CameraPoints;};  
              const std::vector<QRect>& getRects() override { return CameraRects;};  
                      const std::string& getInfo() override { return CAMERA_INFO;};  

                 std::pair<int,int> getSizeImage() override;
  //=========================================

  void CameraSetRegion  (int XOffset, int YOfffset, int width, int height ) override;
  void CameraSetSize    (int Width  , int Height)  override;
  void CameraSetOffset  (int XOffset, int YOffset) override;
  void CameraSetHeight  (int Height) override;
  void CameraSetWidth   (int Width ) override;
  void CameraSetZoom    (int Zoom  ) override;

  void CameraSetExposure(float Exposure) override;
  void CameraSetGain    (float Gain)     override;
  void CameraStartStream(bool OnOff )    override { if(OnOff) emit signalStart(); else emit signalStop(); }

  void SetStateActive() { emit signalStart(); };
  void SetStateReset()   { emit signalStop(); }; 
  void SetReset()       { emit signalReset(); }; 

	void setParam (uint16_t CommandID, float    CommandParam) override 
  {
    qDebug() << TAG_NAME.c_str() << "[SET COMMAND]" << CommandID;
  };

	void setString(std::string str) override { StringSourceLink = str; emit signalResetSource(); };

	void setEnable(bool OnOff, uint16_t Number = 0) override
  {
    qDebug() << TAG_NAME.c_str() << "[SET ENABLE]" << OnOff;

    if(OnOff)
    emit signalRecord(true);
    else
    emit signalRecord(false);

  };

  MeasurePeriodNode FrameMeasureInput;
  MeasurePeriodNode FrameMeasureProcess;

  std::vector<float> ListParameters{0.5};
  std::vector<std::tuple<float,float,int>> ListRanges{{0.01,1.0,100}};
  void appendParameter(float Value, std::tuple<float,float,int> Range)
  { ListParameters.push_back(Value); ListRanges.push_back(Range); }

  std::vector<float> getListParameters() { return ListParameters ; }
  std::vector<std::tuple<float,float,int>> getListRanges() { return ListRanges; } 

  public slots:
  void slotGetFrame();
  void slotStartStream();
  void slotStopStream();
  void slotEndWork();
  void slotReset() {};
  void slotRecord(bool OnOff);
  void slotResetSource();

  signals:
  void signalStart(); 
  void signalStop();  
  void signalReset();  
  void signalRecord(bool);
  void signalResetSource();

  private:

  void enumerateCameras();
  void initCamera();
  void deinitCamera();
};


#endif 


