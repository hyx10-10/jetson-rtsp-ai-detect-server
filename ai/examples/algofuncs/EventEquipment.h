//
//  About Person Event Code with C++.
//  Version: 1.01 (release candidate)
//

#ifndef EVENT_EQUIPMENT
#define EVENT_EQUIPMENT

#include <iostream>
#include <string>
#include <ctime>
#include <opencv2/opencv.hpp>
#include <opencv2/video/tracking.hpp>
#include <vector>
#include <map>
#include <set>
#include <sys/stat.h>
#include <sys/types.h>
#include <algorithm>
#include <numeric>
#include <iterator>
#include <iomanip>
#include "./utils.h"
#include "../../common/basetype.h"
#include "../tracker/CSort.h"
#include "../tracker/CObjectCounter.h"
#include "createMessage.h"


using namespace std;
using namespace bds;
using namespace cv;

typedef enum  
{
    CAMERA_OCCLUSION = 1,
    CAMERA_NORMAL = 2,
    CAMERA_ERROR = 3,
    CAMERA_MOVE=4
}camera_status_t;

bool isFire(vector<Mat> inputImgs, Point point, int width, int height);
class EquipmentEvent 
{
public:
    EquipmentEvent();
    ~EquipmentEvent();
    void cameraOcclusion(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes);
    void cameraMove(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes);

    void monitorFire(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);

    cfg_buf_t m_cfgbuf;
    msg_t m_message;
    // int countOfFrames;
    // vector<Mat> waitForProcessFire;

    // time_t last_move_time;
    // cv::Mat preframe;
    
private:
    int judgeImageQuality_dark(cv::Mat inputFrame, double threshold);
    double getImgMove(cv::Mat prevImg, cv::Mat currImg);
    
};


#endif /* EVENT_EQUIPMENT */