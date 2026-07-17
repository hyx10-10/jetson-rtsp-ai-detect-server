#include "CSort.h"
#include "CKalmanTracker.h"

srt::CSort::CSort()
{
	frame_count = 0;
	max_age = 1;
	min_hits = 3;
	iouThreshold = 0.3;
	trkNum = 0;
	detNum = 0;
	// tracking id relies on this, so we have to reset it in each seq.
	//kt::CKalmanTracker::kf_count = 0;
	kf_count = 0;
}
srt::CSort::~CSort()
{
}

vector<bds::TrackingBox> srt::CSort::Track(vector<bds::BoundingBox> bbox, long framecount)
{
	frame_count = framecount;//跟踪当前帧号
	vector<bds::TrackingBox> retval;
	//为每个边界框初始化一个卡尔曼跟踪器
	if (trackers.size() == 0) // the first frame met
	{
		// initialize kalman trackers using first detections.
		for (unsigned int i = 0; i < bbox.size(); i++)
		{	
			kf_count++;
			kt::CKalmanTracker trk = kt::CKalmanTracker(bbox[i],kf_count);
			if(kf_count > 10000)//ID 超过 10,000 时会重置
				kf_count = 0;
			trackers.push_back(trk);
		}
	}
	else
	{
		//对于每个后续帧，每个跟踪器根据其卡尔曼滤波器模型预测其下一个位置。
		// std::cout << "trackers.size() ::  "<< trackers.size()  << std::endl;
		// 3.1. get predicted locations from existing trackers.
		predictedBoxes.clear();
		for (auto it = trackers.begin(); it != trackers.end();)
		{
			cv::Rect_<float> pBox = (*it).predict(); //对于每个跟踪器，代码首先使用卡尔曼滤波器（predict()方法）生成预测边界框
			if (pBox.x >= 0 && pBox.y >= 0)
			{
				predictedBoxes.push_back(pBox);
				it++;
			}
			else
			{
				it = trackers.erase(it);
			}
		}

		// 3.2. associate detections to tracked object (both represented as bounding boxes)
		// dets : detFrameData[fi]
		trkNum = predictedBoxes.size();
		detNum = bbox.size();
		//std::cout << "trkNum: " << trkNum << "  detNum: " << detNum << std::endl;
		iouMatrix.clear();
		iouMatrix.resize(trkNum, vector<double>(detNum, 0));

		for (unsigned int i = 0; i < trkNum; i++) // compute iou matrix as a distance matrix
		{
			for (unsigned int j = 0; j < detNum; j++)
			{
				// use 1-iou because the hungarian algorithm computes a minimum-cost assignment.
				//将预测的边界框与当前帧中检测到的新边界框进行比较
				iouMatrix[i][j] = 1 - GetIOU(predictedBoxes[i], bbox[j].bbox);
			}
		}

		// solve the assignment problem using hungarian algorithm.
		// the resulting assignment is [track(prediction) : detection], with len=preNum
		HungarianAlgorithm HungAlgo;

		assignment.clear();
		HungAlgo.Solve(iouMatrix, assignment);//匈牙利算法用于解决分配问题，以将检测结果与现有的跟踪器进行匹配

		// find matches, unmatched_detections and unmatched_predictions
		unmatchedTrajectories.clear();
		unmatchedDetections.clear();
		allItems.clear();
		matchedItems.clear();

		if (detNum > trkNum) //	there are unmatched detections
		{
			for (unsigned int n = 0; n < detNum; n++)
				allItems.insert(n);

			for (unsigned int i = 0; i < trkNum; ++i)
				matchedItems.insert(assignment[i]);

			set_difference(allItems.begin(), allItems.end(),
				matchedItems.begin(), matchedItems.end(),
				insert_iterator<set<int>>(unmatchedDetections, unmatchedDetections.begin()));
		}else if (detNum < trkNum) // there are unmatched trajectory/predictions
		{
			for (unsigned int i = 0; i < trkNum; ++i)
				if (assignment[i] == -1) // unassigned label will be set as -1 in the assignment algorithm
					unmatchedTrajectories.insert(i);
		}else
		{
		}

		// filter out matched with low IOU  阈值过滤匹配
		matchedPairs.clear();
		for (unsigned int i = 0; i < trkNum; ++i)
		{
			if (assignment[i] == -1) // pass over invalid values
				continue;
			if (1 - iouMatrix[i][assignment[i]] < iouThreshold)
			{
				unmatchedTrajectories.insert(i);
				unmatchedDetections.insert(assignment[i]);
			}
			else
				matchedPairs.push_back(cv::Point(i, assignment[i]));
		}

		// 3.3. updating trackers

		// update matched trackers with assigned detections.
		// each prediction is corresponding to a tracker   更新追踪器
		int detIdx, trkIdx;
		for (unsigned int i = 0; i < matchedPairs.size(); i++)
		{
			trkIdx = matchedPairs[i].x;
			detIdx = matchedPairs[i].y;
			// 如果跟踪器与检测匹配，则使用新的边界框进行更新。
			trackers[trkIdx].update(bbox[detIdx].bbox); 
		}

		// create and initialise new trackers for unmatched detections
		// 对于每个不匹配的检测，创建一个新的卡尔曼跟踪器并将其添加到列表中。
		for (auto umd : unmatchedDetections)
		{
			// kt::CKalmanTracker tracker = kt::CKalmanTracker(bbox[umd]);
			kf_count++;
			kt::CKalmanTracker tracker = kt::CKalmanTracker(bbox[umd],kf_count);
			if(kf_count > 10000)
				kf_count = 0;
			trackers.push_back(tracker);
		}
	
		// get trackers' output
		frameTrackingResult.clear();
		for (auto it = trackers.begin(); it != trackers.end();)
		{
			if (((*it).m_time_since_update < 1) &&
				((*it).m_hit_streak >= min_hits || frame_count <= min_hits))
			{
				bds::TrackingBox res;
				res.id = it->m_id + 1;
				// cout << "res.id ----- " << res.id << endl;
				res.frame_count = frame_count;
				res.tbox = it->m_bbox;
				res.tbox.bbox = it->get_state();
				frameTrackingResult.push_back(res);
				it++;
			}
			else
			{
				it++;
			}
				
			// remove dead tracklet
			if (it != trackers.end() && (*it).m_time_since_update > max_age)
				it = trackers.erase(it);
		}

		for (auto tb : frameTrackingResult)
		{
			retval.push_back(tb);
		}
	}
	return retval;
}

double srt::CSort::GetIOU(cv::Rect_<float> bb_test, cv::Rect_<float> bb_gt)
{
	float in = (bb_test & bb_gt).area();
	float un = bb_test.area() + bb_gt.area() - in;

	if (un < DBL_EPSILON)
		return 0;

	return (double)(in / un);
}
