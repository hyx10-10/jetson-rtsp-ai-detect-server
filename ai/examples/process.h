#ifndef _VIDEO_PROCESS_H
#define _VIDEO_PROCESS_H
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
#include "../common/basetype.h"
#include "../modules/bmutility/bmutility_types.h"

#include "./algofuncs/utils.h"
#include "./tracker/CSort.h"

#include "../common/ylog.h"
#include "../common/PostCom.h"


using namespace std;
// using namespace bds;
using namespace cv;


void Process(vector<AnalysisRules> *analysis_rules,cv::Mat frame,std::vector<bds::BoundingBox> &obj_boxes, vector<BoundingBox> &res_boxes);
// void Process(vector<AnalysisRules> *analysis_rules,cv::Mat frame,std::vector<bds::BoundingBox> &obj_boxes);

void CreatEventJson(json& event_info,cv::Mat image,string taskId,int event_sort,int event_num,int event_status,int event_inNum,int event_outNum);
void CreatEventJson(json& event_info,cv::Mat image,string taskId,AnalysisRules rule);
void DrawDetectArea(cv::Mat& image, bds::AnalysisRules* rules, int some_param);

void ThreadPost(PostData postData);
void PostEvent(vector<AnalysisRules> *analysis_rules,string url,cv::Mat frame,string taskId);
void PostMessage(string url,json event_info);







#endif