#include "CObjectCounter.h"

oc::CObjectCounter::CObjectCounter()
{
}

oc::CObjectCounter::~CObjectCounter()
{
	std::map<long, bds::CounterBox >::iterator iter;
	for (iter = objects.begin(); iter != objects.end();iter++)
	{
		objects.erase(iter);
	}
	std::map<unsigned int, std::vector<cv::Point2i> >::iterator iter2;
	for (iter2 = regions.begin(); iter2 != regions.end();iter2++)
	{
		regions.erase(iter2);
	}
}

void oc::CObjectCounter::AddRegion(unsigned int ridx, std::vector<cv::Point2i> pts)
{
	regions[ridx] = pts;
	//regions.insert(std::map<unsigned int, std::vector<cv::Point2i>>::value_type (ridx,pts));
}

void oc::CObjectCounter::AddLine(unsigned int ridx, std::vector<cv::Point2i> pts)
{
	for (auto pt : pts)
	{
		regions[ridx].push_back(pt);
	}
}

void oc::CObjectCounter::AddOrient(unsigned int ridx, cv::Point2i pt)
{
	regions[ridx].push_back(pt);
}

void oc::CObjectCounter::FiltrateRegion(std::vector<bds::BoundingBox> boxes,std::vector<bds::BoundingBox> &rtbbox)
{
	for(auto box : boxes)
	{
		std::map<unsigned int, std::vector<cv::Point2i> >::iterator iter;
		for (iter = regions.begin(); iter != regions.end(); iter++)
		{
			if(iter->second.size() <= 3)
			{
				continue;
			}
			std::vector<cv::Point2i> temp;
			for(int i=0;i<iter->second.size()-3;i++)
			{
				temp.push_back(iter->second[i]);
			}
			cv::Point2f p = CalcCenter(box.bbox);
			double f = cv::pointPolygonTest(temp,p,false);
			if(f>0)
			{
				rtbbox.push_back(box);
			}
		}
	}
}


int oc::CObjectCounter::Count(std::vector<bds::TrackingBox> tkbox,
	bds::DirectionNum &output,unsigned int max_lost, unsigned int max_stay)
{
	std::map<long, bds::TrackingBox> temp;
	for (auto box : tkbox)
	{
		RecordInfo(box);
		temp[box.id] = box;
	}
	std::map<long, bds::CounterBox >::iterator iter;
	for (iter = objects.begin(); iter != objects.end(); iter++)
	{
		int id = iter->first;
		if (temp.count(id) <= 0)
		{
			objects[id].max_lost_count++;
			objects[id].pass_status = 0;
		}
	}
	for (iter = objects.begin(); iter != objects.end();)
	{
		if (iter->second.max_lost_count > max_lost)
		{
			objects.erase(iter++);
		}
		else
		{
			iter++;
		}
	}
	for (iter = objects.begin(); iter != objects.end();)
	{
		if (iter->second.max_stay_count > max_stay)
		{
			objects.erase(iter++);
		}
		else
		{
			iter++;
		}
	}
	int m = Calculate(output) > 0 ? Calculate(output):0;
	return m;
}
char oc::CObjectCounter::get_object_inORout_status(cv::Point2f point,int flag)
{
	/*
	function:根据人的中心点坐标与参考线以及进的参考标志判断人员进出状态
	point:人的中心点坐标
	line[2]:参考直线端点坐标
	flag:1,进的方向在直线左侧,2,进的方向在直线的右侧,0,点在直线上，需要重新绘制参考点
	return:char,'o'是出,'i'是进
	*/
	float A = p2.y-p1.y;
	float B = p1.x-p2.x;
	float C = p2.x*p1.y-p1.x*p2.y;
	float D = A*point.x+B*point.y+C;
	// cout << "D ====================== " << D << endl;
	if(1==flag)//进在左
	{
		if(D<0)
		{
			return 'i';
		}
		else if(D>0)
		{
			return 'o';
		}
		else
		{
			return 'i';//为了保险，宁愿多数进来的人，后面可根据具体逻辑调整
		}
	}
	else if(2==flag)//进在右
	{
		if(D<0)
		{
			return 'o';
		}
		else if(D>0)
		{
			return 'i';
		}
		else
		{
			return 'i';//为了保险，宁愿多数进来的人，后面可根据具体逻辑调整
		}
	}
	else if(0==flag)//参考点在直线上
	{
		//暂时放空，对于大场景，该情况基本不会出现
	}
}
void oc::CObjectCounter::RecordInfo(bds::TrackingBox box,int inORout_flag)
{
	cv::Point2f center = CalcBottomCenter(box.tbox.bbox);   // mediun of bottom 
	// cout << "objects.count(box.id) " << objects.count(box.id) << endl;
	if (objects.count(box.id) == 0)
	{
		char rid = get_object_inORout_status(center,inORout_flag); // in is entrance direcion
		objects[box.id].init_dir = rid;
		objects[box.id].curr_dir = rid;
		objects[box.id].max_lost_count = 0;
		objects[box.id].max_stay_count = 1;
		objects[box.id].pass_status = 0;
		objects[box.id].cbox = box;
		objects[box.id].repeat_count = 0;
	}
	else
	{
		char rid = get_object_inORout_status(center,inORout_flag);
		objects[box.id].curr_dir = rid;
		// cout<<"objects[box.id].init_dir:"<<objects[box.id].init_dir<<endl;
		// cout<<"objects[box.id].curr_dir:"<<objects[box.id].curr_dir<<endl;
		
		if(objects[box.id].init_dir == 'o')
		{
			// cout<<"objects[box.id].curr_dir:"<<objects[box.id].curr_dir<<endl;
			if(objects[box.id].curr_dir == 'i') //out
			{
				// cout << "------------objects.count(box.id) pass_status = -1-----------" << endl;
				objects[box.id].init_dir = rid;
				objects[box.id].max_stay_count = 1;
				objects[box.id].pass_status = -1;
			}else{
				objects[box.id].max_stay_count++;
			}
		}else{
			// cout<<"objects[box.id].curr_dir:"<<objects[box.id].curr_dir<<endl;
			if(objects[box.id].curr_dir == 'o') //in
			{
				// cout << "------------objects.count(box.id) pass_status = 1-----------" << endl;
				objects[box.id].init_dir = rid;
				objects[box.id].max_stay_count = 1;
				objects[box.id].pass_status = 1;
				objects[box.id].repeat_count = 1;
			}
			else{
				objects[box.id].max_stay_count++;
			}

		}
		
	}
}

// 处理和统计当前跟踪对象的状态，包括进入和离开的数量
// 更新输出结果结构体，将目标框信息以及统计数据写入 output
// 返回未处理的对象数量（超出限制的对象数量）
int oc::CObjectCounter::Calculate(bds::DirectionNum &output)
{
	int i = 0, n = 0, in_num = 0, out_num = 0;
	std::map<long, bds::CounterBox >::iterator iter;
	
	for (iter = objects.begin(); iter != objects.end(); iter++)
	{
		// DebugPrint(iter->first, iter->second);

		if (i <= MAX_ROI_NUM_OF_CLASS)
		{
			long id = iter->first;
			// cout << "iter->second.pass_status   " << iter->second.pass_status << endl;
			if (iter->second.pass_status == 1) // 目标进入状态
			{
				in_num++;
				output.retbox[i].outflags = 0; // flag为0表进入
				objects[id].pass_status = 0; // 重置离开状态
			}
			else if (iter->second.pass_status == -1) // 目标曾经进入但临时离开
			{	
				// cout << "objects[id].repeat_count  -----  " << objects[id].repeat_count <<endl;
				if(objects[id].repeat_count == 1) // 是同一目标
				{
					objects[id].repeat_count = 0; //if someones already entrance door but he exit for the moments later. 
					in_num--;
				}
				out_num++;
				output.retbox[i].outflags = 1;
				objects[id].pass_status = 0;
			}
			cv::Rect2f box = iter->second.cbox.tbox.bbox;
			output.retbox[i].bottom = box.y + box.height;
			output.retbox[i].left = box.x;
			output.retbox[i].right = box.x + box.width;
			output.retbox[i].score = iter->second.cbox.tbox.conf;
			output.retbox[i].top = box.y;
			output.in_num = in_num;
			// cout << "output.in_num   " << output.in_num << "==================================" << endl;
			output.out_num = out_num;
			// cout << "output.out_num   " << output.out_num<< "==================================" << endl;
			output.retbox[i].id = id;
			i++;
		}
		else
		{
			n++;
		}
	}
	return n;
}
// 统计并管理目标跟踪结果
int oc::CObjectCounter::Count(std::vector<bds::TrackingBox> tkbox,
	bds::DirectionNum &output,int inORout_flag,unsigned int max_lost, unsigned int max_stay)
{
	std::map<long, bds::TrackingBox> temp;
	// cout << "----------------------------------------------------" << endl;
	for (auto box : tkbox)
	{	
		// cout << "box.id   " << box.id << endl;
		RecordInfo(box,inORout_flag);
		temp[box.id] = box;

	}
	// 更新目标的状态（如丢失次数、停留次数等）。
	std::map<long, bds::CounterBox >::iterator iter;
	for (iter = objects.begin(); iter != objects.end(); iter++)
	{
		int id = iter->first;

		// if(1)
		// {
		// 	std::cout <<"-----------------"<<std::endl;
			// std::cout << "ID:             " <<id<< std::endl;
			// std::cout << "pass_status:    " <<objects[id].pass_status<< std::endl;
			// std::cout << "init_dir:       " <<objects[id].init_dir<< std::endl;
			// std::cout << "curr_dir:       " <<objects[id].curr_dir<< std::endl;
			// std::cout << "max_stay_count: " <<objects[id].max_stay_count<< std::endl;
			// std::cout << "max_lost_count: " <<objects[id].max_lost_count<< std::endl;
		// 	std::cout << "****************" << std::endl;
		// }
		// 若没有同一个id时则认为丢失
		if (temp.count(id) <= 0)
		{
			objects[id].max_lost_count++;
			objects[id].pass_status = 0;
		}
	}

	// 根据最大丢失次数和最大停留次数剔除目标。
	for (iter = objects.begin(); iter != objects.end();)
	{
		if (iter->second.max_lost_count > max_lost || iter->second.max_stay_count > max_stay)
		{
			objects.erase(iter++);
		}
		else
		{
			iter++;
		}
	}
	
	int m = Calculate(output);
	return m;
}

bool oc::CObjectCounter::CheckRegion(unsigned int ridx)
{
	if (regions[ridx].size() < REGION_MIN_POINTS_NUM)
	{
		return false;
	}
	else
	{
		return true;
	}
}




void oc::CObjectCounter::RecordInfo(bds::TrackingBox box)
{
	if (objects.count(box.id) == 0)
	{
		unsigned int rid = CalcRegionId(box.tbox.bbox);
		objects[box.id].init_pos = rid;
		objects[box.id].curr_pos = rid;
		objects[box.id].max_lost_count = 0;
		objects[box.id].max_stay_count = 1;
		objects[box.id].pass_status = 0;
		objects[box.id].cbox = box;
		
	}
	else
	{
		unsigned int rid = CalcRegionId(box.tbox.bbox);
		int passinfo = CheckPass(objects[box.id].init_pos, rid);
		if (passinfo ==0)
		{
			objects[box.id].max_stay_count++;
		}
		else if(passinfo ==1)//in
		{
			objects[box.id].init_pos = rid;
			objects[box.id].max_stay_count = 1;
			objects[box.id].pass_status = 1;
			
		}
		else//out
		{
			objects[box.id].init_pos = rid;
			objects[box.id].max_stay_count = 1;
			objects[box.id].pass_status = -1;
		}
	}
}

unsigned int oc::CObjectCounter::CalcRegionId(cv::Rect2f rect)
{
	unsigned int region_id = 0;
	cv::Point2f center = CalcCenter(rect);
	for (unsigned int i = 0; i < regions.size(); i++)
	{
		std::map<unsigned int, std::vector<cv::Point2i> > subreg;
		int n = CalcSubRegions(regions[i], subreg);
		if (n <= 0)
		{
			continue;
		}
		for (unsigned int j = 0; j < subreg.size(); j++)
		{
			double f = cv::pointPolygonTest(subreg[j], center, false);
			if (f > 0)
			{
				region_id = ((i/*+1*/) << 1) | j;
			}
		}
	}
	return region_id;
}

int oc::CObjectCounter::CheckPass(unsigned int init, unsigned int curr)
{
	unsigned int int_reg = init >> 1;
	unsigned int init_reg_in = init & 1;

	unsigned int curr_reg = curr >> 1;
	unsigned int curr_reg_in = curr & 1;
	if (int_reg == curr_reg)
	{
		if (curr_reg_in > init_reg_in)
		{
			return 1;
		}
		else if(curr_reg_in < init_reg_in)
		{
			return -1;
		}
		else
		{
			return 0;
		}
	}
	else 
	{
		return 0;
	}
}

cv::Point2f oc::CObjectCounter::CalcCenter(cv::Rect2f rect)
{
	return cv::Point2f(rect.x + rect.width / 2.0, rect.y + rect.height/2.0);
}

cv::Point2f oc::CObjectCounter::CalcBottomCenter(cv::Rect2f rect)
{
	return cv::Point2f(rect.x + rect.width / 2.0, rect.y + rect.height );
}

int oc::CObjectCounter::CalcSubRegions(std::vector<cv::Point2i> region, 
	std::map<unsigned int, std::vector<cv::Point2i>> &dst)
{
	size_t s = region.size();
	if(s==0)
	{
		return 0;
	}
	cv::Point2i orient = region.at(s-1);
	cv::Point2i line_pt1 = region.at(s - 3);
	cv::Point2i line_pt2 = region.at(s - 2);
	std::vector<cv::Point2i> side_a, side_b,cross_pts;
	for (int i = 0; i < s-3; i++)
	{
		int flag = LineCompare(line_pt1, line_pt2, region.at(i));
		if (flag > 0)
		{
			side_a.push_back(region.at(i));
		}
		else if (flag < 0)
		{
			side_b.push_back(region.at(i));
		}
		else
		{
			side_a.push_back(region.at(i));
			side_b.push_back(region.at(i));
		}
	}
	int n_pts = CalcCrossPts(side_a, side_b, line_pt1, line_pt2, cross_pts);
	if (n_pts = 0)
	{
		return 0;
	}
	for (int i=0;i< cross_pts.size();i++)
	{
		side_a.push_back(cross_pts[i]);
		side_b.push_back(cross_pts[i]);
	}
	std::vector<cv::Point2i> region_a, region_b;
	cv::convexHull(side_a, region_a);
	cv::convexHull(side_b, region_b);
	if (cv::pointPolygonTest(region_a, orient, false) > 0)
	{
		dst[1] = region_a;
		dst[0] = region_b;
	}
	else if (cv::pointPolygonTest(region_b, orient, false) > 0)
	{
		dst[0] = region_a;
		dst[1] = region_b;
	}
	else
	{
		return -1;
	}
	return 1;
}

int oc::CObjectCounter::LineCompare(cv::Point2i line_pt1, cv::Point2i line_pt2, cv::Point2i pt)
{
	if (line_pt1.x == line_pt2.x)// vert
	{
		if (pt.x > line_pt1.x)
		{
			return 1;
		}
		else if(pt.x == line_pt1.x)
		{
			return 0;
		}
		else
		{
			return -1;
		}
	}
	else if (line_pt1.y == line_pt2.y) //hori
	{
		if (pt.y > line_pt1.y)
		{
			return 1;
		}
		else if(pt.y == line_pt1.y)
		{
			return 0;
		}
		else
		{
			return -1;
		}
	}
	else
	{
		int delta_x = (line_pt2.x - line_pt1.x);
		int delta_y = (line_pt2.y - line_pt1.y);
		float k = delta_y / delta_x;
		float b = line_pt1.y - k * line_pt1.x;
		float s = pt.y - pt.x * k - b;
		if (s > 0)
		{
			return 1;
		}
		else if(s == 0)
		{
			return 0;
		}
		else
		{
			return -1;
		}
	}
}

int oc::CObjectCounter::CalcCrossPts(std::vector<cv::Point2i>side_a, std::vector<cv::Point2i>side_b, 
	cv::Point2i lpt1, cv::Point2i lpt2, std::vector<cv::Point2i> &pts)
{
	int num = 0;
	float A1, B1, C1;
	FitLine(lpt1, lpt2, A1, B1, C1);
	std::vector<cv::Point2i> cross_pts;
	std::vector<cv::Point2i>::iterator iter_a;
	for (iter_a = side_a.begin(); iter_a != side_a.end(); iter_a++)
	{
		std::vector<cv::Point2i>::iterator iter_b;
		for (iter_b = side_b.begin(); iter_b != side_b.end(); iter_b++)
		{
			float A2, B2, C2;
			FitLine(*iter_a, *iter_b, A2, B2, C2);
			if (A1*B2 - A2* B1 != 0)
			{
				int x = (B1*C2 - B2 * C1) / (A1*B2 - A2 * B1);
				int y = (C1*A2 - C2* A1) / (A1*B2 - A2 * B1);
				cv::Point2i cpt(x, y);
				cross_pts.push_back(cpt);
				num++;
			}
		}
	}
	if (num > 0)
	{
		if (B1 == 0)
		{
			int minx = cross_pts[0].x;
			int miny = cross_pts[0].y;

			int maxx = cross_pts[0].x;
			int maxy = cross_pts[0].y;
			for (int i = 0; i < cross_pts.size(); i++)
			{
				if (cross_pts[i].y <= miny)
				{
					minx = cross_pts[i].x;
					miny = cross_pts[i].y;
				}
				if (cross_pts[i].y >= maxy)
				{
					maxx = cross_pts[i].x;
					maxy = cross_pts[i].y;
				}
			}
			cv::Point2i minpt(minx, miny);
			cv::Point2i maxpt(maxx, maxy);
			pts.push_back(minpt);
			pts.push_back(maxpt);
		}
		else
		{
			int minx = cross_pts[0].x;
			int miny = cross_pts[0].y;

			int maxx = cross_pts[0].x;
			int maxy = cross_pts[0].y;
			for (int i = 0; i < cross_pts.size(); i++)
			{
				if (cross_pts[i].x <= minx)
				{
					minx = cross_pts[i].x;
					miny = cross_pts[i].y;
				}
				if (cross_pts[i].x >= maxx)
				{
					maxx = cross_pts[i].x;
					maxy = cross_pts[i].y;
				}
			}
			cv::Point2i minpt(minx, miny);
			cv::Point2i maxpt(maxx, maxy);
			pts.push_back(minpt);
			pts.push_back(maxpt);
		}
	}
	return num;
}

void oc::CObjectCounter::FitLine(cv::Point2i pt1, cv::Point2i pt2, float & a, float & b, float & c)
{
	int x1 = pt1.x;
	int y1 = pt1.y;
	int x2 = pt2.x;
	int y2 = pt2.y;
	if (x1 == x2)
	{
		a = 1;
		b = 0;
		c = -x1;
	}
	else if (y1 == y2)
	{
		a = 0;
		b = 1;
		c = -y1;
	}
	else
	{
		a = y2 - y1;
		b = -(x2 - x1);
		c = (x2 - x1)*y1 - (y2 - y1)*x1;
	}
}



void oc::CObjectCounter::DebugPrint(long id, bds::CounterBox cbox)
{
	int status = cbox.pass_status;
	// unsigned int current_pos = cbox.curr_pos>>1;
	char current_pos = cbox.curr_dir;
	if(status != 0)
	{
		std::cout<<"ID: [ "<<std::setw(5)<<id<<" ] from Region: [ "
			<<std::setw(5)<<current_pos<<" ] "<< (status > 0 ? "[ Came In... ]" : "[ Came Out... ]")<<std::endl;
	}
}
