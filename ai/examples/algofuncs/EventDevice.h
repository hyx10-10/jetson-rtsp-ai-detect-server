#ifndef EVENT_DEVICE
#define EVENT_DEVICE

#include <iostream>
#include <string>
#include <ctime>
#include <opencv2/opencv.hpp>
#include <vector>
#include <map>
#include <set>
#include <sys/stat.h>
#include <sys/types.h>
#include <algorithm>
#include <numeric>
#include <iterator>
#include <iomanip>
#include "../../common/basetype.h"
#include "./utils.h"
#include "../tracker/CSort.h"
#include "../tracker/CObjectCounter.h"
#include "createMessage.h"

using namespace std;
using namespace bds;
using namespace cv;
using namespace srt;

class DeviceEvent
{
public:
    DeviceEvent();
    ~DeviceEvent();

    void ch4Sensor(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);
    void winchUp(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);

    void flyingDust(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox>& res_boxes);    //扬尘检测
    void opencastCoal(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes);    //露天堆煤

    vector<double> vec_mean_val;
    
    
private:
    cv::Rect getRoiRect(AnalysisRules rule);
    int isInRect(cv::Rect2f box, cv::Point2f point);

    std::vector<cv::Point> m_rectContour;
    bool getRoiContour(AnalysisRules rule);
    int sleepNum;
    int m_lostCount;
    int m_trackCount;
    float m_scale;

};

#endif /* EVENT_DEVICE */
