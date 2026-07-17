//
//  Utils Code with C++.
//  Version: 1.01 (release candidate)
//

#pragma once
#ifndef _UTILS_
#define _UTILS_

#include <iostream>
#include <string>
#include <ctime>
#include <opencv2/opencv.hpp>
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/imgcodecs/imgcodecs.hpp>
#include <opencv2/freetype.hpp>
#include <vector>
#include <map>
#include <set>
#include <sys/stat.h>
#include <sys/types.h>
#include <algorithm>
#include <numeric>
#include <iterator>
#include <iomanip>

#include <thread>
#include <mutex>
#include <functional>

#include <stdio.h>
#include <chrono>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include "./basetype.h"
#include "PostCom.h"
#include "./json.hpp"
#include "ylog.h"
// #include "base64.h"

#define INFO_LOG(fmt, args...) fprintf(stdout, "[INFO]  " fmt "\n", ##args)
#define WARN_LOG(fmt, args...) fprintf(stdout, "[WARN]  " fmt "\n", ##args)
#define ERROR_LOG(fmt, args...) fprintf(stdout, "[ERROR]  " fmt "\n", ##args)

using json = nlohmann::json;
using namespace std;
using namespace std::chrono;
using namespace cv;
using namespace bds;

typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
typedef unsigned long uint64;
typedef chrono::_V2::system_clock::time_point timepoint;
typedef chrono::time_point<chrono::system_clock, chrono::seconds> sectype;

// static  cv::Scalar colorArray[20] = {
//         cv::Scalar(139,   0,   0, 255),
//         cv::Scalar(139,   0, 139, 255),
//         cv::Scalar(  0,   0, 139, 255),
//         cv::Scalar(  0, 100,   0, 255),
//         cv::Scalar(139, 139,   0, 255),
//         cv::Scalar(209, 206,   0, 255),
//         cv::Scalar(  0, 127, 255, 255),
//         cv::Scalar(139,  61,  72, 255),
//         cv::Scalar(  0, 255,   0, 255),
//         cv::Scalar(255,   0,   0, 255),
//         cv::Scalar(139, 151, 231, 255),
//         cv::Scalar(231, 139, 151, 255),
//         cv::Scalar(151, 231, 139, 255),
//         cv::Scalar(209, 127,  54, 255),
//         cv::Scalar( 54, 209, 127, 255),
//         cv::Scalar(127,  54, 209, 255),
//         cv::Scalar(169, 127, 255, 255),
//         cv::Scalar(231, 122, 156, 255),
//         cv::Scalar(156, 231, 122, 255),
//         cv::Scalar(122, 159, 231, 255),
// };

static cv::Scalar colorArray[13] = {
        cv::Scalar(255,  17,  10, 255),
        cv::Scalar(255, 255,  10, 255),
        cv::Scalar( 13,   0, 255, 255),
        cv::Scalar(163,   0, 181, 255),
        cv::Scalar(255, 255,   0, 255),
        cv::Scalar(  0, 255, 255, 255),
        cv::Scalar(255,   0, 255, 255),
        cv::Scalar(255,   0,   0, 255),
        cv::Scalar(0,   0,   255, 255),
        cv::Scalar(255,   255,   0, 255),
        cv::Scalar(255,  17,  10, 255),
        cv::Scalar(255, 255,  10, 255),
        cv::Scalar( 13,   0, 255, 255)
};

time_t GetCurrTimePoint();
string DatetimeToString();

int find_analysis_rules(std::vector <AnalysisRules> analysis_rules,std::vector<int> event_sort);
int find_analysis_rules(std::vector <AnalysisRules> analysis_rules,int event_sort);

void FilterBoundingBox(int index,vector<AnalysisRules> analysis_rules, vector<BoundingBox> bbox, vector<BoundingBox> &out);
void FilterBoundingBox(AnalysisRules analysis_rules, vector<BoundingBox> bbox, vector<BoundingBox> &out);

int get_inORout_flag(AnalysisRules analysis_rules);
int getRoiFlag(AnalysisRules rule);

void DrawDetectObject(cv::Mat &image, int event_sort, vector<BoundingBox> boxes,int threshold);
// void DrawDetectArea(cv::Mat &image,int index,vector<AnalysisRules> analysis_rules,int iflag);
void DrawDetectArea(cv::Mat &image,AnalysisRules rule, int iflag);
void setRegionScale(vector<AnalysisRules> *analysis_rules,float scale_w,float scale_h);

double CalculateIOU(cv::Rect2f bb_test, cv::Rect2f bb_gt);
cv::Rect ensureRectInImage(const cv::Rect& rect, const cv::Mat& image);
#endif /* _UTILS_ */