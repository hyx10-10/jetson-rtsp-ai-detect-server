#ifndef EVENT_PERSON
#define EVENT_PERSON

#include <iostream>
#include <string>
#include <ctime>
#include <opencv2/opencv.hpp>
#include <vector>
#include <map>
#include <memory> // 包含智能指针头文件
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
//#include "resnet.hpp"

using namespace std;
using namespace bds;
using namespace cv;
using namespace srt;

class PersonEvent 
{
    
public:
    PersonEvent();
    ~PersonEvent();

    void PersonInOutCount(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox>& res_boxes,char *apiName);
    void PersonAreaCount(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox>& res_boxes);
    void uniform(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox>& res_boxes);
    void PersonIntrude(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox>& res_boxes,char *apiName);
    void PersonSmoking(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);
    void PersonFalldown(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);
    void PersonSleep(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox>& res_boxes);
    void PersonLeave(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox>& res_boxes);
    // void ControlRoomEmpty(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox>& res_boxes);
    void HelmetMonitor(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox> &res_boxes);
    void personOrTraffic(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox> &res_boxes);
    void personCoalTruck(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox> &res_boxes);
    void illegalCarry(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox> &res_boxes);
    void personGather(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox>& res_boxes);
    void selfHelp(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes, vector<BoundingBox>& res_boxes,char *apiName); 
    
private:
    cv::Rect getRoiRect(AnalysisRules rule);
    int isInRect(cv::Rect2f box, cv::Point2f point);

    std::vector<cv::Point> m_rectContour;
    bool getRoiContour(AnalysisRules rule);
    int sleepNum;
    int m_lostCount;
    int m_trackCount;
    float m_scale;

    // static srt::CSort *m_personSort;
    // oc::CObjectCounter *m_personCounter;
    
    vector<BoundingBox> m_preboxes;
    vector<TrackingBox> m_personTrackBox;
    vector<TrackingBox> m_perTrackBox;
    
    // std::map<unsigned long, struct bds::SleepBox> m_sleep;
    // std::map<unsigned long, struct bds::personTrack> m_personTrack;
};

#endif /* EVENT_PERSON */
