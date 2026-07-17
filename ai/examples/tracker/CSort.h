#pragma once
#include "../../common/basetype.h"
#include "CKalmanTracker.h"
#include "Hungarian.h"
#include <iomanip>
#include <set>
using namespace std;
namespace srt
{
	class CSort
	{
	public:
		CSort();
		~CSort();
		vector<bds::TrackingBox> Track(vector<bds::BoundingBox> bbox, long framecount=0);
		vector<kt::CKalmanTracker> trackers;
	protected:
		double GetIOU(cv::Rect_<float> bb_test, cv::Rect_<float> bb_gt);
	private:
		int max_age;
		int min_hits;
		int frame_count;
		int long kf_count;
		double iouThreshold;
		
		// variables used in the for-loop
		unsigned int trkNum;
		unsigned int detNum;
		vector<cv::Rect_<float>> predictedBoxes;
		vector<vector<double>> iouMatrix;
		vector<int> assignment;
		set<int> unmatchedDetections;
		set<int> unmatchedTrajectories;
		set<int> allItems;
		set<int> matchedItems;
		vector<cv::Point> matchedPairs;
		vector<bds::TrackingBox> frameTrackingResult;

		CSort(const CSort&) = delete;
    	CSort &operator=(const CSort&) = delete;

	};
}


