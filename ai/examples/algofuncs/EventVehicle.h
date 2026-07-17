//
//  About Person Event Code with C++.
//  Version: 1.01 (release candidate)
//

#ifndef EVENT_VEHICLE
#define EVENT_VEHICLE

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
#include "createMessage.h"
#include "../tracker/CSort.h"
#include "../tracker/CObjectCounter.h"

using namespace std;
using namespace bds;
using namespace cv;

class VehicleEvent 
{
public:
    VehicleEvent();
    ~VehicleEvent();

    void VehicleCount(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);
    void VehicleIntrude(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);
    void VehiclePark(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);
private:
    float m_scale;
    int m_trackCount;
    int m_lostCount;

    cfg_buf_t m_cfgbuf;
    msg_t m_message;

    // srt::CSort *m_carSort;
    // oc::CObjectCounter *m_carCounter;
    
    vector<BoundingBox> m_preboxes;
    vector<TrackingBox> m_carTrackBox;
    vector<TrackingBox> m_preTrackBox;
};

#endif /* EVENT_VEHICLE */