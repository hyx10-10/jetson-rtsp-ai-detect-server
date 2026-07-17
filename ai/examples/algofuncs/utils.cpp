#include "utils.h"

int find_analysis_rules(std::vector <AnalysisRules> analysis_rules,std::vector<int> event_sort)
{
    int index = 0;
    std::vector <AnalysisRules>::iterator it;
    for(it = analysis_rules.begin();it != analysis_rules.end();it++,index++)
    {
        for(auto value:event_sort)
        {
            if(it->event_sort == value)
            {
                return value;
            }
        }
    }
    return -1;
}

int find_analysis_rules(std::vector <AnalysisRules> analysis_rules,int event_sort)
{
    int index = 0;
    std::vector <AnalysisRules>::iterator it;
    for(it = analysis_rules.begin();it != analysis_rules.end();it++,index++)
    {
        if(it->event_sort == event_sort)
        {
            return index;
        }
    }
    return -1;
}

time_t GetCurrTimePoint()
{
    sectype timepoint = time_point_cast<seconds>(system_clock::now());
    time_t cur_sec_pt = system_clock::to_time_t(timepoint);
    return cur_sec_pt;
}

string DatetimeToString()
{
    time_t nowtime;
    struct tm *tm_;

    time(&nowtime);
    tm_ = localtime(&nowtime);                

    int year, month, day, hour, minute, second; 
    year = tm_->tm_year + 1900;                
    month = tm_->tm_mon + 1;                    
    day = tm_->tm_mday;                     
    hour = tm_->tm_hour;                    
    minute = tm_->tm_min;                       
    second = tm_->tm_sec;      
    char datastr[32] = {0};
    sprintf(datastr, "%4d-%02d-%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
    string str(datastr);                           
    return str;                            
}

void FilterBoundingBox(int index, vector<AnalysisRules> analysis_rules, vector<BoundingBox> bbox, vector<BoundingBox> &out)
{
    float scale = 1;
    AnalysisRules rules = analysis_rules[index];
    for(auto& area:rules.detect_areas)
    {
        for(auto& point:area.points)
        {
            point.x = point.x * scale;
            point.y = point.y * scale;
        }
        for(auto& point:area.line)
        {
            point.x = point.x * scale;
            point.y = point.y * scale;
        }
        for(auto& point:area.direction)
        {
            point.x = point.x * scale;
            point.y = point.y * scale;
        }
    }

    for (auto box : bbox)
    {
        Point2f center = {box.bbox.x + box.bbox.width / 2, box.bbox.y + box.bbox.height};
        // Point2f center = {box.bbox.x + box.bbox.width / 2, box.bbox.y + box.bbox.height};
        std::vector<Points>::iterator ps_it;
        for(ps_it = rules.detect_areas.begin();ps_it != rules.detect_areas.end(); ps_it++)
        {
            if(ps_it->points.size() < 3)
            {
                continue;
            }
            double ret = pointPolygonTest(ps_it->points, center, false);
            if (ret > 0)
            {
                out.push_back(box);
                break;
            }
        }
    }
}

void FilterBoundingBox(AnalysisRules analysis_rules, vector<BoundingBox> bbox, vector<BoundingBox> &out)
{
    float scale = 1;
    AnalysisRules rules = analysis_rules;
    for(auto& area:rules.detect_areas)
    {
        for(auto& point:area.points)
        {
            point.x = point.x * scale;
            point.y = point.y * scale;
            // printf("FilterBoundingBox Point:%d,%d\n",point.x,point.y);
        }
        for(auto& point:area.line)
        {
            point.x = point.x * scale;
            point.y = point.y * scale;
            // printf("FilterBoundingBox line:%d,%d\n",point.x,point.y);
        }
        for(auto& point:area.direction)
        {
            point.x = point.x * scale;
            point.y = point.y * scale;
            // printf("FilterBoundingBox direction:%d,%d\n",point.x,point.y);
        }
    }

    for (auto box : bbox)
    {
        Point2f bottom_left = {box.bbox.x, box.bbox.y + box.bbox.height}; 
        Point2f bottom_center = {box.bbox.x + box.bbox.width / 2, box.bbox.y + box.bbox.height};
        Point2f bottom_right = {box.bbox.x + box.bbox.width, box.bbox.y + box.bbox.height};
        Point2f center = {box.bbox.x + box.bbox.width / 2, box.bbox.y + box.bbox.height/2};

        std::vector<Points>::iterator ps_it;
        for(ps_it = rules.detect_areas.begin();ps_it != rules.detect_areas.end(); ps_it++)
        {
            if(ps_it->points.size() < 3)
            {
                continue;
            }
            double ret_center = pointPolygonTest(ps_it->points, center, false);
            double ret_bottom_left = pointPolygonTest(ps_it->points, bottom_left, false);
            double ret_bottom_center = pointPolygonTest(ps_it->points, bottom_center, false);
            double ret_bottom_right = pointPolygonTest(ps_it->points, bottom_right, false);
            // std::cout<<"FilterBoundingBox pointPolygonTest ret:"<<ret<<endl;
            if (ret_center > 0 && ret_bottom_left > 0 && ret_bottom_center > 0 && ret_bottom_right > 0)
            {
                out.push_back(box);
                break;
            }
        }
    }
}

int get_inORout_flag(AnalysisRules analysis_rules)
{
	/*
	function:根据点和直线的关系返回进的方向对应的flag状态
	point:进的方向参考点坐标
	line[2]:直线段端点坐标
	return:1,进的方向在直线左侧,2,进的方向在直线的右侧,0,点在直线上，需要重新绘制参考点
	*/

	float A = analysis_rules.line[1].y-analysis_rules.line[0].y;
	float B = analysis_rules.line[0].x-analysis_rules.line[1].x;
	float C = analysis_rules.line[1].x*analysis_rules.line[0].y-analysis_rules.line[0].x*analysis_rules.line[1].y;
    float D = A*analysis_rules.direction.x+B*analysis_rules.direction.y+C;
	if(D<0)
	{
		return 1;//左侧
	}
	else if(D>0)
	{
		return 2;//右侧
	}
	else
	{
		return 0;//直线上
	}
}

int getRoiFlag(AnalysisRules rule)
{
    int flag = 0;
    for(auto area:rule.detect_areas)
    {
        for(auto point:area.points)
        {
            if(point.x != 0 || point.y != 0)
            {
                flag = 1;
            }
        }
    }
    return flag;
}

void DrawDetectObject(cv::Mat &image, int event_sort, vector<BoundingBox> boxes,int threshold)
{   
    cv::Ptr<cv::freetype::FreeType2> drawText = cv::freetype::createFreeType2();
    // drawText->loadFontData("/data/xjtu/SimHei.ttf", 0);
    drawText->loadFontData("../model/arialuni.ttf", 0);
    // float confThreshold = 0.6;
    // if(threshold > 60)
    // {
    //     confThreshold = (float)(threshold /100.0);
    // }
    for (auto box : boxes)
    {
        // if(box.conf > confThreshold)
        // {
            // string label = box.label;
            // putText(image, label+" "+to_string(box.conf),cv::Point(int(box.bbox.x), int(box.bbox.y - 15)),cv::FONT_HERSHEY_SIMPLEX, 0.75, colorArray[box.class_id%10], 2);
            // std::cout << "Label: " << box.label << std::endl;
            // std::cout << "Confidence: " << box.conf << std::endl;

            char label[64] = {0};
            sprintf(label,"%s %.2f",box.label,box.conf);
            if(box.bbox.y >= 32)
                drawText->putText(image, label, cv::Point(int(box.bbox.x), int(box.bbox.y - 32)), 32, colorArray[box.class_id%10], -1, 8, false);
            else
                drawText->putText(image, label, cv::Point(int(box.bbox.x), int(box.bbox.y + 32)), 32, colorArray[box.class_id%10], -1, 8, false);
            cv::rectangle(image, box.bbox, colorArray[box.class_id%10], 2);
        // }
    }
}

void setRegionScale(vector<AnalysisRules> *analysis_rules,float scale_w,float scale_h)
{
   //  std:cout<<"==================w "<<w <<" ========================h: "<<h<<std::endl;
    std::vector <AnalysisRules>::iterator it;
    for(it = analysis_rules->begin();it != analysis_rules->end() ;it++)
    { 
        if(!it->iscalScale)
        {
            it->iscalScale = true;
            std::vector<Points>::iterator ps_it;
            for(ps_it =it->detect_areas.begin();ps_it != it->detect_areas.end();ps_it++)
            {   
                std::vector<cv::Point>::iterator p_it;
                for(p_it = ps_it->points.begin();p_it != ps_it->points.end();p_it++)
                {
                    p_it->x = (int)(p_it->x*scale_w);
                    p_it->y = (int)(p_it->y*scale_h);
                }
                for(p_it = ps_it->line.begin();p_it != ps_it->line.end();p_it++)
                {
                    p_it->x = (int)(p_it->x*scale_w);
                    p_it->y = (int)(p_it->y*scale_h);
                }
                for(p_it = ps_it->direction.begin();p_it != ps_it->direction.end();p_it++)
                {
                    p_it->x = (int)(p_it->x*scale_w);
                    p_it->y = (int)(p_it->y*scale_h);
                }
            }
        }
    }

}
void DrawDetectArea(cv::Mat &image,AnalysisRules rule, int iflag)
{
#if 0
    //原尺寸不缩放
    float scale = 1;
    AnalysisRules analysis_rule = rule;
    for(auto& area:analysis_rule.detect_areas)
    {
        for(auto& point:area.points)
        {
            point.x = point.x * scale;
            point.y = point.y * scale;
        }
        for(auto& point:area.line)
        {
            point.x = point.x * scale;
            point.y = point.y * scale;
        }
        for(auto& point:area.direction)
        {
            point.x = point.x * scale;
            point.y = point.y * scale;
        }

    }

#else
    //设置缩放系数720p
    float x_scale = 1280.0f /  image.cols;
    float y_scale = 720.0f / image.rows;
    //cout<<"image.cols ====== "<<image.cols<<endl;
    //cout<<"image.rows ====== "<<image.rows<<endl;
    //cout<<"x_scale ====== "<<x_scale<<",y_scale ====== "<<y_scale<<endl;


    AnalysisRules analysis_rule = rule;

    for (auto& area : analysis_rule.detect_areas) {
        for (auto& point : area.points) {
            point.x *= x_scale;
            point.y *= y_scale;
        }
        for (auto& point : area.line) {
            point.x *= x_scale;
            point.y *= y_scale;
        }
        for (auto& point : area.direction) {
            point.x *= x_scale;
            point.y *= y_scale;
        }
    }
#endif

    //AnalysisRules analysis_rule = rule;

    if(iflag == 0)// ALL Area && Line && Direction
    {
        std::vector<Points>::iterator ps_it;
        for(ps_it = analysis_rule.detect_areas.begin();ps_it != analysis_rule.detect_areas.end();ps_it++)
        {   
            if(ps_it->points.size() != 0)
            {   
                std::vector<std::vector<cv::Point>> contours;
                contours.push_back(ps_it->points);
                cv::polylines(image, contours, true, cv::Scalar(0, 0, 255), 1,cv::LINE_AA);
                
                // Mat overlay;
                // image.copyTo(overlay);
                // cv::fillPoly(overlay,contours, cv::Scalar(0, 0,255));
                // cv::addWeighted(image, 1.0, overlay, 0.15, 0.0, image);//0.25
                // contours.clear();
            }
            
           
            if(analysis_rule.event_sort == 15 || analysis_rule.event_sort == 28)//进出统计需要画线，其余算法不需要
            {
                if(ps_it->line.size() != 0)
                    cv::polylines(image, ps_it->line, true, cv::Scalar(140, 255, 255),1,cv::LINE_AA);
                if(ps_it->direction.size() != 0)
                    cv::polylines(image, ps_it->direction, true, cv::Scalar(140, 255, 255),1,cv::LINE_AA);
            }
        }
    }

    if(iflag == 1)// ALL Area && Line
    {
        std::vector<Points>::iterator ps_it;
        for(ps_it =analysis_rule.detect_areas.begin();ps_it != analysis_rule.detect_areas.end();ps_it++)
        {   
            if(ps_it->points.size() != 0)
                cv::polylines(image, ps_it->points, true, cv::Scalar(0, 0, 255), 2);
            if(ps_it->line.size() != 0)
                cv::polylines(image, ps_it->line, true, cv::Scalar(0, 0, 255), 2);
        }
    }

    if(iflag == 2)// ALL Area 
    {
        std::vector<Points>::iterator ps_it;
        for(ps_it =analysis_rule.detect_areas.begin();ps_it != analysis_rule.detect_areas.end();ps_it++)
        {   
            cv::polylines(image, ps_it->points, true, cv::Scalar(0, 0, 255), 2);
        }
    }

    if(iflag == 3)// Line 
    {
        std::vector<Points>::iterator ps_it;
        for(ps_it =analysis_rule.detect_areas.begin();ps_it != analysis_rule.detect_areas.end();ps_it++)
        {   
            cv::polylines(image, ps_it->line, true, cv::Scalar(0, 0, 255), 2);
        }
    }
}

double CalculateIOU(cv::Rect2f bb_test, cv::Rect2f bb_gt)
{
	float in = (bb_test & bb_gt).area();
	float un = bb_test.area() + bb_gt.area() - in;

	if (un < DBL_EPSILON)
		return 0;

	return (double)(in / un);
}

// 确保矩形在图像边界内
cv::Rect ensureRectInImage(const cv::Rect& rect, const cv::Mat& image) {
    cv::Rect validRect = rect;
    validRect.x = std::max(0, validRect.x);
    validRect.y = std::max(0, validRect.y);
    validRect.width = std::min(validRect.width, image.cols - validRect.x);
    validRect.height = std::min(validRect.height, image.rows - validRect.y);
    validRect.width = std::max(0, validRect.width);
    validRect.height = std::max(0, validRect.height);
    return validRect;
}