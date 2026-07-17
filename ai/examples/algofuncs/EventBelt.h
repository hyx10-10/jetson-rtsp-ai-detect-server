//
//  About Person Event Code with C++.
//  Version: 1.01 (release candidate)
//

#ifndef EVENT_BELT
#define EVENT_BELT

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
#include "./utils.h"
#include "../../common/basetype.h"
#include "../tracker/CSort.h"
#include "createMessage.h"
#include "../tracker/CObjectCounter.h"

using namespace std;
using namespace bds;
using namespace cv;

class BeltEvent 
{
public:
    BeltEvent();
    ~BeltEvent();

    void beltTear(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>&res_boxes); 
    void beltRunStatus(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes);
    void beltBias(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);
    void beltForeign(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);
    void beltPileCoal(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes); 
    // void BeltEvent::beltOffset(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
    
   
    void moveCH4(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes);
    cfg_buf_t m_cfgbuf;
    msg_t m_message;
private:
    cv::Rect getRoiRect(AnalysisRules rule);
    bool getBeltLine(AnalysisRules rule);
    bool getBiasRule(AnalysisRules rule);

    int JudgeBeltStatus(cv::Mat frame,int pixelThresh,int rateTresh);

    int isInBeltRight(cv::Rect roiRect,cv::Point2f point);
    int isInBeltLeft(cv::Rect roiRect,cv::Point2f point);
    
    int PileCoal(cv::Mat srcImage,int threshold);

    //int PileCoal_opencast(cv::Mat srcImage, int threshold);


    vector<cv::Point> rectExpend(AnalysisRules rule,float expend);

    int m_ibeltChangeCount;
    int m_ibeltRunStatus;
    int m_icoalStatus;
    int m_inocoalStatus;

    int m_icoalCount;
    int m_inoCoalCount;
    int m_istopCount;
    cv::Point2f m_leftline[2];
    cv::Point2f m_rightline[2];

    std::vector<cv::Point> m_biasContour;
    AnalysisRules m_biasRule;
};

#endif /* EVENT_BELT */