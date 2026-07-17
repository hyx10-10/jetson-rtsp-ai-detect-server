#include "CKalmanTracker.h"

kt::CKalmanTracker::CKalmanTracker(long max_id_num)
{
	init_kf(StateType());
	m_time_since_update = 0;
	m_hits = 0;
	m_hit_streak = 0;
	m_age = 0;
	// kf_count = 0;
	// m_id = kf_count;
	m_id = 0;
	m_max_num_id = max_id_num;
}

kt::CKalmanTracker::CKalmanTracker(bds::BoundingBox box,int long kf_count,long max_id_num)
{
	init_kf(box.bbox);
	m_max_num_id = max_id_num;
	m_time_since_update = 0;
	m_hits = 0;
	m_hit_streak = 0;
	m_age = 0;
	m_id = kf_count;
	// kf_count++;
	// if (kf_count > m_max_num_id)
	// {
	// 	kf_count = 0;
	// }
	m_bbox = box;
}

kt::CKalmanTracker::~CKalmanTracker()
{
	m_history.clear();
}

void kt::CKalmanTracker::setMaxIDNum(long maxid)
{
	m_max_num_id = maxid;
}

StateType kt::CKalmanTracker::predict()
{
	cv::Mat p = kf.predict();
	m_age += 1;
	if (m_time_since_update > 0)
	{
		m_hit_streak = 0;
	}
	m_time_since_update += 1;
	StateType predictBox = get_rect_xysr(p.at<float>(0, 0), p.at<float>(1, 0), 
										p.at<float>(2, 0), p.at<float>(3, 0));
	m_history.push_back(predictBox);
	return m_history.back();
}

void kt::CKalmanTracker::update(StateType stateMat)
{
	m_time_since_update = 0;
	m_history.clear();
	m_hits += 1;
	m_hit_streak += 1;
	// measurement
	measurement.at<float>(0, 0) = stateMat.x + stateMat.width / 2;
	measurement.at<float>(1, 0) = stateMat.y + stateMat.height / 2;
	measurement.at<float>(2, 0) = stateMat.area();
	measurement.at<float>(3, 0) = stateMat.width / stateMat.height;

	// update
	kf.correct(measurement);
}

StateType kt::CKalmanTracker::get_state()
{
	cv::Mat s = kf.statePost;
	return get_rect_xysr(s.at<float>(0, 0), s.at<float>(1, 0), 
						s.at<float>(2, 0), s.at<float>(3, 0));
}

StateType kt::CKalmanTracker::get_rect_xysr(float cx, float cy, float s, float r)
{
	float w = sqrt(s * r);
	float h = s / w;
	float x = (cx - w / 2);
	float y = (cy - h / 2);

	if (x < 0 && cx > 0)
		x = 0;
	if (y < 0 && cy > 0)
		y = 0;
	return StateType(x, y, w, h);
}

StateType kt::CKalmanTracker::InitRect(cv::Rect box)
{
	return StateType();
}

void kt::CKalmanTracker::init_kf(StateType stateMat)
{
	int stateNum = 7;
	int measureNum = 4;
	kf = cv::KalmanFilter(stateNum, measureNum, 0);

	measurement = cv::Mat::zeros(measureNum, 1, CV_32F);

	kf.transitionMatrix = (cv::Mat_<float>(stateNum, stateNum) <<
		1, 0, 0, 0, 1, 0, 0,
		0, 1, 0, 0, 0, 1, 0,
		0, 0, 1, 0, 0, 0, 1,
		0, 0, 0, 1, 0, 0, 0,
		0, 0, 0, 0, 1, 0, 0,
		0, 0, 0, 0, 0, 1, 0,
		0, 0, 0, 0, 0, 0, 1);

	setIdentity(kf.measurementMatrix);
	setIdentity(kf.processNoiseCov, cv::Scalar::all(1e-2));
	setIdentity(kf.measurementNoiseCov, cv::Scalar::all(1e-1));
	setIdentity(kf.errorCovPost, cv::Scalar::all(1));

	// initialize state vector with bounding box in [cx,cy,s,r] style
	kf.statePost.at<float>(0, 0) = stateMat.x + stateMat.width / 2;
	kf.statePost.at<float>(1, 0) = stateMat.y + stateMat.height / 2;
	kf.statePost.at<float>(2, 0) = stateMat.area();
	kf.statePost.at<float>(3, 0) = stateMat.width / stateMat.height;
}
