#include "EventDevice.h"

DeviceEvent::DeviceEvent()
{
    m_trackCount = 0;
    m_lostCount = 0;
    m_scale = 1;
}

DeviceEvent::~DeviceEvent()
{

}

cv::Rect DeviceEvent::getRoiRect(AnalysisRules rule)
{
    float fscale = 1.0;
    cv::Rect roiRect;
    int xlt = 65585;
    int ylt = 65585;
    int xrb = 0;
    int yrb = 0;
    for(auto point:rule.detect_areas.back().points)
    {
        xlt = xlt > point.x ? point.x:xlt;
        ylt = ylt > point.y ? point.y:ylt;
        xrb = xrb < point.x ? point.x:xrb;
        yrb = yrb < point.y ? point.y:yrb;
    }

    roiRect.x = xlt*fscale;
    roiRect.y = ylt*fscale;
    roiRect.width = abs(xrb - xlt)*fscale;
    roiRect.height = abs(yrb -ylt)*fscale;
    if(roiRect.width == 0 || roiRect.height == 0) // 修复如果平台没有下发坐标区域框，或下发的坐标区域框全是0 则会报错问题  随便给一个区域
    {
        roiRect.width = 640;//1280;
        roiRect.height = 360;
    }
    // cout<<"roiRect:"<<std::dec<<roiRect.x<<","<<roiRect.y<<","<<roiRect.width<<","<<roiRect.height<<endl;
    return roiRect;
}

bool DeviceEvent::getRoiContour(AnalysisRules rule)
{
    float fscale = 1;
    // m_rectContour.clear();
    for(auto area:rule.detect_areas)
    {
        // for(auto point:rule.detect_areas.back().points)
        for(auto point:area.points)
        {
            cv::Point p;
            p.x = point.x*fscale;
            p.y = point.y*fscale;
            // std::cout << "p.x: " << p.x << ", p.y: " << p.y << std::endl;
            m_rectContour.push_back(p);
            
        }
    }
    
    return true;
}

int DeviceEvent::isInRect(cv::Rect2f box,cv::Point2f point)
{
    if(point.x >= box.x && point.x <= (box.x + box.width))
    {
        if(point.y >= box.y && point.y <= (box.y + box.height))
        {
            return 1;
        }
    }
    return 0;
}

void DeviceEvent::ch4Sensor(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    int ch4_num = 0;
    vector<BoundingBox> filter_boxes;
#if 0
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
        
    for (auto box : filter_boxes)
    {   
        if ((box.class_id == 0  || box.class_id == 1)&& box.conf > (float)(rule->threshold /100.0))
        { 
            ch4_num++;
            sprintf(box.label,"%s","传感器");
            res_boxes.push_back(box);
        }
    }
    // cout<<"PersonIntrude Num:"<<person_num<<endl;
#endif

    // 获取 ROI 区域内的图像
    cv::Rect judgeRect = getRoiRect(*rule);
    cv::Mat roiImage = frame(judgeRect).clone();

    // 定义 ROI 区域的掩码
    cv::Mat mask = cv::Mat::zeros(roiImage.size(), CV_8UC1);
    cv::rectangle(mask, cv::Rect(0, 0, roiImage.cols, roiImage.rows), cv::Scalar(255), -1);

    // 将 ROI 图像转换为 HSV 颜色空间
    cv::Mat hsvImage;
    cv::cvtColor(roiImage, hsvImage, cv::COLOR_BGR2HSV);
    
    // 定义颜色范围（白色、红色、黄色、橙色）
    // cv::Scalar lower_white(0, 0, 221);
    // cv::Scalar upper_white(180, 30, 255);
    cv::Scalar lower_red1(0, 43, 46);
    cv::Scalar upper_red1(10, 255, 255);
    cv::Scalar lower_red2(156, 43, 46);
    cv::Scalar upper_red2(180, 255, 255);
    // cv::Scalar lower_yellow(26, 43, 46);
    // cv::Scalar upper_yellow(34, 255, 255);
    // cv::Scalar lower_orange(11, 43, 46);
    // cv::Scalar upper_orange(25, 255, 255);

    // 提取多边形区域内的颜色
    cv::Mat region_hsv;
    cv::bitwise_and(hsvImage, hsvImage, region_hsv, mask);

    cv::Mat red_region1, red_region2, red_region;
    cv::inRange(region_hsv, lower_red1, upper_red1, red_region1);
    cv::inRange(region_hsv, lower_red2, upper_red2, red_region2);
    cv::bitwise_or(red_region1, red_region2, red_region);
    
    int non_zero_count = cv::countNonZero(red_region);
    if (non_zero_count > 0) {
        cv::Scalar mean_value = cv::mean(red_region);
        double mean_val = mean_value[0];
        // std::cout << mean_val << std::endl;
        if (mean_val > 0.001) {
            BoundingBox box;
            box.bbox.x = judgeRect.x + 10;
            box.bbox.y = judgeRect.y + 10;
            box.bbox.width = judgeRect.width - 20;
            box.bbox.height = judgeRect.height - 20;
            box.class_id = 0;
            box.conf = 1;
            sprintf(box.label,"%s","传感器");
            box.conf = 1;
            res_boxes.push_back(box);
            ch4_num++;
        }
    }

    if(ch4_num == 0) //连续给定的时间都检测不到 再上传报警信息
    {
        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            rule->iFilterTime = GetCurrTimePoint();
            rule->ieventNum = ch4_num;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"coverCH4",res_boxes,0);
        }     
    }else
    {
        rule->iFilterTime = GetCurrTimePoint();
        rule->ieventNum = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"coverCH4",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
    
    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}

void DeviceEvent::winchUp(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    int winchUp_status = 0;
    cv::Mat grayImage = frame.clone();
    cv::Rect judgeRect = getRoiRect(*rule);
    cv::cvtColor(grayImage, grayImage, cv::COLOR_BGR2GRAY);
    cv::Mat roiImage = grayImage(judgeRect);
    
    if(!roiImage.empty())
    {
        // iCount++;
        static cv::Mat preImage = roiImage; //静态变量 存储上一帧图像
        if(roiImage.rows == preImage.rows && roiImage.cols == preImage.cols)
        {
            cv::Mat diffImage;
            cv::absdiff(roiImage, preImage, diffImage);

            int ipiexlCount = 0;
            for (int row = 0; row < diffImage.rows; row++)
            {
                for (int col = 0; col < diffImage.cols; col++)
                {
                    int piexlvalue = diffImage.at<uchar>(row, col);
                    if(piexlvalue > rule->event_check_duration)
                    {
                        ipiexlCount++;
                    }
                }
            }

            int ithresh = (floor)(judgeRect.width * judgeRect.height * (float)(rule->event_check_duration /100.0));
            printf("ipiexlCount = %d  ithresh = %d  w = %d h = %d\n",ipiexlCount,ithresh,judgeRect.width,judgeRect.height);
            if(ipiexlCount > ithresh)
            {
                int time = GetCurrTimePoint();
                BoundingBox box;
                box.bbox.x = (judgeRect.x+judgeRect.width/2.0)<frame.cols?(judgeRect.x+judgeRect.width/2.0):(frame.cols-50);
                box.bbox.y = (judgeRect.y-50)>0?(judgeRect.y-50):50;
                box.bbox.width = 1;
                box.bbox.height = 1;
                box.class_id = 0;
                box.conf = 1;
                sprintf(box.label,"%s","绞车运行");
                box.conf = 1;
                res_boxes.push_back(box);

                if((time - rule->iFilterTime) >= rule->event_filter_interval)
                {
                
                    rule->ieventNum = 1;
                    rule->iFilterTime = time;
                    rule->mp4Activate = true;           
                    create_send_pthread(rule, frame,"winchUp",res_boxes,0);
                }
            }else
            {
                rule->ieventNum = 0;
            }
        }
        preImage = roiImage.clone();
    }

    grayImage.release();
    roiImage.release();

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"winchUp",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
    
}