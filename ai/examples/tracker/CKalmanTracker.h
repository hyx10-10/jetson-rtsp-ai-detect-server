#pragma once
#include <opencv2/opencv.hpp>

#include "../../common/basetype.h"
using namespace bds;
namespace kt
{
	#define StateType cv::Rect_<float>
	class CKalmanTracker
	{
	public:
		CKalmanTracker(long max_id_num = 10000);
		CKalmanTracker(bds::BoundingBox bbox,int long kf_count,long max_id_num = 10000);
		~CKalmanTracker();
		void setMaxIDNum(long maxid=50000);
		StateType predict();
		void update(StateType stateMat);
		StateType get_state();
		StateType get_rect_xysr(float cx, float cy, float s, float r);
		bds::BoundingBox m_bbox;
		int m_age, m_hits,m_id, m_hit_streak, m_time_since_update;
		//static int long kf_count;
		StateType InitRect(cv::Rect box);
	private:
		long m_max_num_id;
		void init_kf(StateType stateMat);
		cv::KalmanFilter kf;
		cv::Mat measurement;
		std::vector<StateType> m_history;
	};
	
	
}


