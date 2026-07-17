#pragma once
#include <iostream>
#include <vector>
#include <map>
#include <opencv2/opencv.hpp>
#include "../../common/basetype.h"
#include "../../common/ylog.h"
using namespace bds;

namespace oc
{
	#define REGION_MIN_POINTS_NUM 6
	class CObjectCounter
	{
	public:
		CObjectCounter();
		~CObjectCounter();
		void AddRegion(unsigned int ridx,std::vector<cv::Point2i> pts);
		void AddLine(unsigned int ridx, std::vector<cv::Point2i> pts);
		void AddOrient(unsigned int ridx, cv::Point2i pt);
		int Count(std::vector<bds::TrackingBox> tkbox,bds::DirectionNum &output,unsigned int max_lost, unsigned int max_stay);
		int Count(std::vector<bds::TrackingBox> tkbox,bds::DirectionNum &output,int inORout_flag,unsigned int max_lost, unsigned int max_stay);
		void FiltrateRegion(std::vector<bds::BoundingBox> boxes,std::vector<bds::BoundingBox> &rtbbox);
		void Setp1(float x,float y)  
		{  
			p1.x = x;
			p1.y = y; 
		}  
		void Setp2(float x,float y)  
		{  
			p2.x = x;
			p2.y = y;  	
		}  
	protected:
		bool CheckRegion(unsigned int ridx);
		void RecordInfo(bds::TrackingBox box);
		void RecordInfo(bds::TrackingBox box,int inORout_flag);
		char get_object_inORout_status(cv::Point2f point,int flag);
		unsigned int CalcRegionId(cv::Rect2f rect);
		int CheckPass(unsigned int init, unsigned int curr);
		cv::Point2f CalcCenter(cv::Rect2f rect);
		cv::Point2f CalcBottomCenter(cv::Rect2f rect);
		int CalcSubRegions(std::vector<cv::Point2i> region, std::map<unsigned int, std::vector<cv::Point2i> > &dst);
		int LineCompare(cv::Point2i line_pt1, cv::Point2i line_pt2, cv::Point2i pt);
		int CalcCrossPts(std::vector<cv::Point2i>side_a, std::vector<cv::Point2i>side_b, 
			cv::Point2i lpt1, cv::Point2i lpt2, std::vector<cv::Point2i> &pts);
		void FitLine(cv::Point2i pt1, cv::Point2i pt2,float &a, float &b, float &c);
		int Calculate(bds::DirectionNum &output);
		void DebugPrint(long id,bds::CounterBox cbox);
	private:
		std::map<unsigned int, std::vector<cv::Point2i> > regions;
		std::map<long, bds::CounterBox> objects;
		cv::Point2f p1;
		cv::Point2f p2;
	};
}