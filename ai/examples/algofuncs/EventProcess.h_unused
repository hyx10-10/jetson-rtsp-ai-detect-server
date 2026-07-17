//
//  About Person Event Code with C++.
//  Version: 1.01 (release candidate)
//

#ifndef EVENT_PROCESS
#define EVENT_PROCESS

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


using namespace std;
using namespace bds;
using namespace cv;

void ProcessEvent(vector<AnalysisRules> *analysis_rules,cv::Mat &frame,std::vector<FrameInfo> &frame_info,vector<BoundingBox>& res_boxes);
// void ProcessEvent(vector<AnalysisRules> *analysis_rules,cv::Mat &frame,vector<BoundingBox> yolo_boxes,vector<BoundingBox> &res_boxes);

void JudgePost(AnalysisRules *rule);
void CreatEventJson(json& event_info,cv::Mat image,string taskId,int event_sort,int event_num,int event_status,int event_inNum,int event_outNum);
void CreatEventJson(json& event_info,cv::Mat image,string taskId,AnalysisRules rule);

void ThreadPost(PostData postData);
void PostEvent(vector<AnalysisRules> *analysis_rules,string url,cv::Mat frame,string taskId);
void PostMessage(string url,json event_info);

#endif /* EVENT_PROCESS */