#include "EventBelt.h"

#include <algorithm>

BeltEvent::BeltEvent()
{
    m_ibeltChangeCount = 0;
    m_ibeltRunStatus = 0;
    m_icoalStatus = 0;
    m_inocoalStatus = 0;
}

BeltEvent::~BeltEvent()
{
}

cv::Rect BeltEvent::getBeltRoi(AnalysisRules rule)
{
    float fscale = 1.0;
    //  float fscale = 720.0/1080.0;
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

bool BeltEvent::getBeltLine(AnalysisRules rule)
{
    float fscale = 1;
    int xline[4] = {0};
    int iCount = 0;
    for(auto point:rule.detect_areas.back().points)
    {
        // cout<<std::dec<<"rule.detect_areas.point:"<<point.x<<","<<point.y<<endl;
        xline[iCount] = point.x;
        iCount++;
    }
    if(iCount != 4)
    {
        return false;
    }else
    {
        std::sort(xline, xline + 4);

        for(int i=0;i<4;i++)
        {
            // cout<<"xline:"<<std::dec<<xline[i]<<endl;
            for(auto point:rule.detect_areas.back().points)
            {   
                if(i == 0 && xline[i] == point.x)
                {
                    // cout<<std::dec<<"rule.detect_areas.point:"<<point.x<<","<<point.y<<endl;
                    m_leftline[0].x = point.x*fscale;
                    m_leftline[0].y = point.y*fscale;
                    break;
                }

                if(i == 1 && xline[i] == point.x)
                {
                    // cout<<std::dec<<"rule.detect_areas.point:"<<point.x<<","<<point.y<<endl;
                    m_leftline[1].x = point.x*fscale;
                    m_leftline[1].y = point.y*fscale;
                    break;
                }

                if(i == 2 && xline[i] == point.x)
                {
                    // cout<<std::dec<<"rule.detect_areas.point:"<<point.x<<","<<point.y<<endl;
                    m_rightline[0].x = point.x*fscale;
                    m_rightline[0].y = point.y*fscale;
                    break;
                }

                if(i == 3 && xline[i] == point.x)
                {
                    // cout<<std::dec<<"rule.detect_areas.point:"<<point.x<<","<<point.y<<endl;
                    m_rightline[1].x = point.x*fscale;
                    m_rightline[1].y = point.y*fscale;
                    break;
                }
            }
        }
        return true;
    }
}

vector<cv::Point> BeltEvent::rectExpend(AnalysisRules rule,float expend)
{
    int point_num = 0;
    vector<cv::Point> points;
    cv::Point center;
    for(auto& area:rule.detect_areas)
    {
        for(auto& point:area.points)
        {
            center.x += point.x;
            center.y += point.y;
            point_num++;
        }
    }
    center.x /= point_num*1.0;
    center.y /= point_num*1.0;

    for(auto& area:rule.detect_areas)
    {
        for(auto& point:area.points)
        {
            cv::Point tmppoint;
            float dist = sqrt(pow(center.x - point.x,2) + pow(center.y - point.y,2));
            tmppoint.x = center.x + (point.x - center.x)*(1+expend/dist);
            tmppoint.y = center.y + (point.y - center.y)*(1+expend/dist);
            if(tmppoint.x > 1280)
                tmppoint.x = 1280;
            if(tmppoint.x < 0)
                tmppoint.x = 0;
            
            if(tmppoint.y > 720)
                tmppoint.y = 720;
            if(tmppoint.y < 0)
                tmppoint.y = 0;
            
            points.push_back(tmppoint);
        }
    }
    return points;
}

bool isWhiteImage(cv::Mat srcImage)
{
    for(int i = 0; i < srcImage.rows; i++)
    {
        for(int j = 0; j < srcImage.cols; j++)
        {
            if(srcImage.at<uchar>(i,j) != 255)
            {
                return false;
            }
        }
    }
    return true;
}

bool isBlackImage(cv::Mat srcImage)
{
    for(int i = 0; i < srcImage.rows; i++)
    {
        for(int j = 0; j < srcImage.cols; j++)
        {
            if(srcImage.at<uchar>(i,j) != 0)
            {
                return false;
            }
        }
    }
    return true;
}

void BeltEvent::beltBias(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes) 
{
    int beltOffsetCount = 0;
    for (auto box : yolo_boxes)
    {   
        if (box.class_id == 10 && box.conf > (float)(rule->threshold /100.0)) //煤 只做标记
        { 
            Point2f center = {box.bbox.x + box.bbox.width / 2, box.bbox.y + box.bbox.height};
            double ret = pointPolygonTest(rule->detect_areas[0].points, center, false); //默认只有1个区域
            if (ret > 0)
            {
                sprintf(box.label,"%s","煤");
                res_boxes.push_back(box);
            }
        }
       
        if (box.class_id == 11 && box.conf > (float)(rule->threshold /100.0)) // 皮带 判断是否跑偏
        { 
            Point2f center = {box.bbox.x + box.bbox.width / 2, box.bbox.y + box.bbox.height};
            double ret = pointPolygonTest(rule->detect_areas[0].points, center, false);//默认只有1个区域
            double expendret = pointPolygonTest(rectExpend(*rule,100), center, false);//扩展区域
            if(expendret > 0 && ret <= 0) //在皮带扩展的区域内 则判定为跑偏
            {
                sprintf(box.label,"%s","皮带跑偏");
                box.class_id = 3; //设置不同的ID是为了区分 OSD画不同的颜色
                res_boxes.push_back(box);
                beltOffsetCount++;
            }
            if(ret > 0)
            {
                sprintf(box.label,"%s","皮带");
                res_boxes.push_back(box);
            }
        }
    }

    if(beltOffsetCount > 0)
    {
        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            rule->ieventNum = 1;
            rule->iFilterTime = time;
            create_send_pthread(rule, frame,"beltMove",res_boxes,0);  
            rule->mp4Activate = true;
        }
    }else
    {
        rule->ieventNum = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"beltMove",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
}

int BeltEvent::JudgeBeltStatus(cv::Mat frame,int pixelThresh,int rateTresh)
{
    static int iStatus = 0;
    static int iCount = 0;
    static int ibeltChangeCount = 0;  
    static int ibeltRunStatus = 0;
    iCount++;
    cv::Mat grayImage;
    cv::cvtColor(frame, grayImage, cv::COLOR_BGR2GRAY);  //转为灰度图
    static cv::Mat preImage = grayImage;                 //保存当前帧为上一帧
    if(grayImage.rows == preImage.rows && grayImage.cols == preImage.cols) //当前后帧的宽高一致；
    {
        static int ithresh = (floor)(frame.rows*frame.cols*0.4);           //置信度，此为判断依据

        cv::Mat diffImage;
        cv::absdiff(grayImage, preImage, diffImage);                    

        int ipiexlCount = 0;
        for (int row = 0; row < diffImage.rows; row++)
        {
            for (int col = 0; col < diffImage.cols; col++)
            {
                int piexlvalue = diffImage.at<uchar>(row, col);
                if(piexlvalue > pixelThresh)                           
                {
                    ipiexlCount++;
                }
            }
        }
        if(ibeltRunStatus == 0)                                     
        {
            //belt is running or not running
            if(iCount % 25 == 0)
            {
                if(ibeltChangeCount > 20)
                {
                    ibeltRunStatus = 1;
                }
                ibeltChangeCount = 0;
            }else
            {
                ibeltChangeCount += ipiexlCount;
            }
            m_icoalStatus = 0;
            m_inocoalStatus = 0;

            m_icoalCount = 0;
            m_inoCoalCount = 0;
            m_istopCount = 0;
        }

        if(ibeltRunStatus == 1)
        {
            //belt has coal or no coal
            if(iCount%50 == 0)                                          
            {
                if(ibeltChangeCount > ithresh)
                {
                    if(m_icoalStatus == 0)
                    {            
                        m_icoalCount++;
                       
                        //if(m_icoalCount > rateTresh)
                        {              
                            m_icoalStatus = 1;
                            m_inocoalStatus = 0;
                            iStatus = 1;
                        }
                    }
                    m_inoCoalCount = 0;
                    m_istopCount = 0;
                }else if(ibeltChangeCount > 20 && ibeltChangeCount < ithresh)
                {
                    if(m_inocoalStatus == 0)
                    {
                        m_inoCoalCount++;
                        if(m_inoCoalCount > rateTresh*2)
                        {
                            m_inocoalStatus = 1;
                            m_icoalStatus = 0;
                            iStatus = 2;
                        }
                    }
                    m_icoalCount = 0;
                    m_istopCount = 0;
                }

                if(ibeltChangeCount < 20)
                {
                    m_istopCount++;
                    if(m_istopCount > rateTresh)
                    {
                        if(m_icoalStatus == 1)
                        {
                            iStatus = 3;
                            cout<<"belt is not running and have coal!"<<endl;
                        }
                        if(m_inocoalStatus == 1)
                        {
                            cout<<"belt is not running and have no coal!"<<endl;
                        }
                        m_ibeltRunStatus = 0;
                        m_icoalStatus = 0;
                        m_inocoalStatus = 0;
                    }
                    m_icoalCount = 0;
                    m_inoCoalCount = 0;
                }
                ibeltChangeCount = 0;
            }else
            {
                ibeltChangeCount += ipiexlCount;
            }
        }
        diffImage.release();
    }
    preImage = grayImage.clone();
    grayImage.release();

    return iStatus;
}

void BeltEvent::beltRunStatus(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes)
{   
    cv::Rect judgeRect = getBeltRoi(*rule);
    // if(rule->iscalScale) //缩放
    // {
    //     judgeRect = getBeltRoi(*rule);
        // rule->iscalScale = false;
    // } 
    if(!frame.empty()) 
    {
        cv::Mat roiImage = frame(cv::Rect(judgeRect));
        static int pixelThresh = rule->threshold;
        static int rateTresh = rule->event_check_duration;
        static BeltEvent beltEventInstance;
        //rule->ieventStatus = beltEventInstance.JudgeBeltStatus(roiImage,pixelThresh,rateTresh);
        rule->ieventStatus = JudgeBeltStatus(roiImage,pixelThresh,rateTresh);
        // cout<<"ievnetStatus =========="<<rule->ieventStatus<<endl;
        if(rule->ieventStatus != 0)
        {
            BoundingBox box;
            box.bbox.x = (judgeRect.x+judgeRect.width/2.0)<frame.cols?(judgeRect.x+judgeRect.width/2.0-50):(frame.cols-100);
            box.bbox.x = box.bbox.x>0?box.bbox.x:100;
            box.bbox.y = (judgeRect.y-50)>0?(judgeRect.y-50):50;
            box.bbox.width = 1;
            box.bbox.height = 1;
            box.class_id = 10;
            box.conf = 1;
            if(rule->ieventStatus == 1)
            {
                strcpy(box.label,"开机/有煤");
                res_boxes.push_back(box);
            }else if(rule->ieventStatus == 2)
            {
                strcpy(box.label,"开机/无煤");
                res_boxes.push_back(box);
            }else if(rule->ieventStatus == 3)
            {
                strcpy(box.label,"停机/有煤");
                res_boxes.push_back(box);
            }
        }
        if(!res_boxes.empty())
        {
            int time = GetCurrTimePoint();
            if((time - rule->iFilterTime) >= rule->event_filter_interval)
            {
                rule->ieventNum = 1;
                rule->iFilterTime = time;
                create_send_pthread(rule, frame,"beltRunningStatus",res_boxes,0);  
                rule->mp4Activate = true;
            }
        }
        else{
            rule->ieventNum = 0;
        }
        roiImage.release();
    }
    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"beltRunningStatus",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
}

int BeltEvent::isInBeltLeft(cv::Rect roiRect,cv::Point2f point)
{
    // cout<<"BeltLeft:"<<std::dec<<roiRect.x<<","<<roiRect.y<<","<<(roiRect.x + roiRect.width/2)<<","<<(roiRect.y + roiRect.height)<<endl;
    if(point.x > roiRect.x && point.x < (roiRect.x + roiRect.width/2))
    {
        if(point.y > roiRect.y && point.y < (roiRect.y + roiRect.height))
        {
            return 1;
        }
    }
    return 0;
}

int BeltEvent::isInBeltRight(cv::Rect roiRect,cv::Point2f point)
{
    // cout<<"BeltRight:"<<std::dec<<(roiRect.x + roiRect.width/2)<<","<<roiRect.y<<","<<(roiRect.x + roiRect.width)<<","<<(roiRect.y + roiRect.height)<<endl;
    if(point.x > (roiRect.x + roiRect.width/2) && point.x < (roiRect.x + roiRect.width))
    {
        if(point.y > roiRect.y && point.y < (roiRect.y + roiRect.height))
        {
            return 1;
        }
    }
    return 0;
}

void BeltEvent::beltForeign(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);

    int iNum_beltForeign = 0;
    for (auto box : filter_boxes)
    {   
        if(box.class_id == 12 && box.conf > (float)(rule->threshold/100.0))
        {
            strcpy(box.label,"大块异物");
            iNum_beltForeign++;
            res_boxes.push_back(box);
        }
    }
    if(iNum_beltForeign != 0)
    {
         int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            rule->ieventNum = iNum_beltForeign;
            rule->iFilterTime = time;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"foreign",res_boxes,0);
        }
    }else
    {
        rule->ieventNum = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"foreign",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }

    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}

int BeltEvent::PileCoal(cv::Mat srcImage,int threshold)
{
	cv::Mat binImage;
	cv::threshold(srcImage,binImage,threshold,255,cv::THRESH_BINARY);

	int iCount_black = 0;
	for(int i = 0; i < binImage.rows; i++)
	{
		for(int j = 0; j < binImage.cols; j++)
		{
            // std::cout << "binImage.at<uchar>(i,j): " << (int)binImage.at<uchar>(i,j) << std::endl;
			if(binImage.at<uchar>(i,j) == 255)
			{
				iCount_black++;
			}
		}
	}
    int iJudgeSize = binImage.rows*binImage.cols*3/4;
    binImage.release();
    // std::cout << "iCount_black: " << iCount_black << std::endl;
    // std::cout << "iJudgeSize: " << iJudgeSize << std::endl;

    // std::cout << "binImage.rows: " << binImage.rows << std::endl;
    // std::cout << "binImage.cols: " << binImage.cols << std::endl;
    // std::cout << "binImage.rows*binImage.cols: " << binImage.rows*binImage.cols << std::endl;

    // if(iCount_black > iJudgeSize && iCount_black < binImage.rows*binImage.cols)
    if(iCount_black > iJudgeSize )
	{
		return 1;
	}else
	{
		return 0;
	}
}

void BeltEvent::beltPileCoal(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes)
{
    static cv::Rect judgeRect = getBeltRoi(*rule);
    // if(rule->iscalScale)
    // {
    //     judgeRect = getBeltRoi(*rule);
    //     rule->iscalScale = false;
    // } 

    if(!frame.empty())
    {
        cv::Mat roiImage = frame(cv::Rect(judgeRect));
        cv::Mat grayImage;
        cv::cvtColor(roiImage, grayImage, cv::COLOR_BGR2GRAY);
        
        if(!isWhiteImage(roiImage) && !isBlackImage(roiImage))
        {
            int ret = PileCoal(grayImage,rule->iCheckTime*255/100);
            // cout << "ret =========== " << ret << endl;
            int time = GetCurrTimePoint();
            if(ret > 0)
            {
                if((time - rule->iFilterTime) >= rule->event_filter_interval)
                {
                    rule->ieventStatus = ret;
                    rule->iFilterTime = time;

                    BoundingBox box;
                    box.bbox.x = (judgeRect.x+judgeRect.width/2.0)<frame.cols?(judgeRect.x+judgeRect.width/2.0):(frame.cols-50);
                    box.bbox.y = (judgeRect.y-50)>0?(judgeRect.y-50):50;
                    box.bbox.width = 1;
                    box.bbox.height = 1;
                    box.class_id = 10;
                    box.conf = 1;
                    strcpy(box.label,"皮带堆煤");
                    res_boxes.push_back(box);
                    create_send_pthread(rule, frame,"coalVideo",res_boxes,0); 
                    rule->mp4Activate = true; 
                }              
            }
            else
            {
                rule->ieventStatus = 0;
                rule->iCheckTime = GetCurrTimePoint();
            }
        }else
        {
            rule->ieventStatus = 0;
            rule->iCheckTime = GetCurrTimePoint();
        }

        grayImage.release();
        roiImage.release();
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"coalVideo",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }

}
void BeltEvent::moveCH4(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    
}
// void BeltEvent::beltRunStatus(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes)
// {   
//     static int iCount = 0;
//     static cv::Rect judgeRect = getBeltRoi(*rule);
//     if(rule->iscalScale)
//     {
//         judgeRect = getBeltRoi(*rule);
//         rule->iscalScale = false;
//     } 
//     // cout<<"***********************************************"<<endl;
//     // cout<<"belt param:"<<endl;
//     // cout<<"m_ibeltChangeCount:"<<std::dec<<m_ibeltChangeCount<<endl;
//     // cout<<"m_ibeltRunStatus:"<<std::dec<<m_ibeltRunStatus<<endl;
//     // cout<<"m_icoalStatus:"<<std::dec<<m_icoalStatus<<endl;
//     // cout<<"m_inocoalStatus:"<<std::dec<<m_inocoalStatus<<endl;
//     // cout<<"m_icoalCount:"<<std::dec<<m_icoalCount<<endl;
//     // cout<<"m_inocoalCount:"<<std::dec<<m_inocoalCount<<endl;
//     // cout<<"m_istopCount:"<<std::dec<<m_istopCount<<endl;
//     // cout<<"***********************************************"<<endl;
    

//     if(!frame.empty())
//     {
//         iCount++;
//         int time = GetCurrTimePoint();   
//         cv::Mat roiImage = frame(cv::Rect(judgeRect));
//         cv::Mat grayImage;
//         cv::cvtColor(roiImage, grayImage, cv::COLOR_BGR2GRAY);
//         static cv::Mat preImage = grayImage;
//         if(grayImage.rows == preImage.rows && grayImage.cols == preImage.cols)
//         {
//             static int ithresh = (floor)(judgeRect.width * judgeRect.height *0.4);
//             // cout<<"ithresh:"<<std::dec<<ithresh<<endl;
//             cv::Mat diffImage;
//             cv::absdiff(grayImage, preImage, diffImage);

//             int ipiexlCount = 0;
//             for (int row = 0; row < diffImage.rows; row++)
//             {
//                 for (int col = 0; col < diffImage.cols; col++)
//                 {
//                     int piexlvalue = diffImage.at<uchar>(row, col);
//                     if(piexlvalue > rule->threshold)
//                     {
//                         // cout<<"piexlvalue:"<<piexlvalue<<endl;
//                         ipiexlCount++;
//                     }
//                 }
//             }
//             // cout<<"ipiexlCount:"<<ipiexlCount<<endl;

//             if(m_ibeltRunStatus == 0)
//             {
//                 // cout<<"m_ibeltChangeCount:"<<std::dec<<m_ibeltChangeCount<<endl;
//                 //belt is running or not running
//                 // if((time - rule->iCheckTime) >= rule->event_check_duration)
//                 // {
//                 if(iCount%25 == 0)
//                 {
//                     // cout<<"ithresh:"<<std::dec<<ithresh<<endl;
//                     // cout<<"m_ibeltChangeCount:"<<std::dec<<m_ibeltChangeCount<<endl;
//                     if(m_ibeltChangeCount > 20)
//                     {
//                         m_ibeltRunStatus = 1;
//                         cout<<"belt run!"<<endl;
//                     }
//                     // rule->iCheckTime = time;
//                     m_ibeltChangeCount = 0;
//                 }else
//                 {
//                     m_ibeltChangeCount += ipiexlCount;
//                 }
//                 m_icoalStatus = 0;
//                 m_inocoalStatus = 0;

//                 m_icoalCount = 0;
//                 m_inoCoalCount = 0;
//                 m_istopCount = 0;
//             }

//             if(m_ibeltRunStatus == 1)
//             {
//                 // if(ipiexlCount != 0)
//                 //     cout<<"m_ibeltChangeCount:"<<std::dec<<m_ibeltChangeCount<<endl;
//                 //belt has coal or no coal
//                 // if((time - rule->iCheckTime) >= rule->event_check_duration)
//                 if(iCount%50 == 0)
//                 {
//                     // cout<<"ithresh:"<<std::dec<<ithresh<<endl;
//                     // cout<<"m_ibeltChangeCount:"<<std::dec<<m_ibeltChangeCount<<endl;
//                     if(m_ibeltChangeCount > ithresh)
//                     {
//                         if(m_icoalStatus == 0)
//                         {            
//                             m_icoalCount++;
//                             if(m_icoalCount > rule->event_check_duration)
//                             {              
//                                 m_icoalStatus = 1;
//                                 cout<<"belt has coal!"<<endl;
//                                 m_inocoalStatus = 0;
//                                 rule->ieventStatus = 1;

//                                 BoundingBox box;
//                                 box.bbox.x = (judgeRect.x+judgeRect.width/2.0)<frame.cols?(judgeRect.x+judgeRect.width/2.0):(frame.cols-50);
//                                 box.bbox.y = (judgeRect.y-20)>0?(judgeRect.y-20):20;
//                                 box.bbox.width = 1;
//                                 box.bbox.height = 1;
//                                 box.class_id = 0;
//                                 box.conf = 1;
//                                 strcpy(box.label,"开机/有煤");
//                                 res_boxes.push_back(box);

//                                 // DrawDetectObject(frame, rule->event_sort, res_boxes, rule->threshold);
//                                 // DrawDetectArea(frame,*rule,2);
//                             }
//                         }
//                         m_inoCoalCount = 0;
//                         m_istopCount = 0;
//                     }else if(m_ibeltChangeCount > 20 && m_ibeltChangeCount < ithresh)
//                     {
//                         if(m_inocoalStatus == 0)
//                         {
//                             m_inoCoalCount++;
//                             if(m_inoCoalCount > rule->event_check_duration*2)
//                             {
//                                 m_inocoalStatus = 1;
//                                 cout<<"belt doesn't has coal!"<<endl;
//                                 m_icoalStatus = 0;
//                                 rule->ieventStatus = 2;
            
//                                 BoundingBox box;
//                                 box.bbox.x = (judgeRect.x+judgeRect.width/2.0)<frame.cols?(judgeRect.x+judgeRect.width/2.0):(frame.cols-50);
//                                 box.bbox.y = (judgeRect.y-20)>0?(judgeRect.y-20):20;
//                                 box.bbox.width = 1;
//                                 box.bbox.height = 1;
//                                 box.class_id = 0;
//                                 box.conf = 1;
//                                 strcpy(box.label,"开机/无煤");
//                                 res_boxes.push_back(box);

//                                 // DrawDetectObject(frame, rule->event_sort, res_boxes, rule->threshold);
//                                 // DrawDetectArea(frame,*rule,2);
//                             }
//                         }
//                         m_icoalCount = 0;
//                         m_istopCount = 0;
//                     }

//                     if(m_ibeltChangeCount < 20)
//                     {
//                         m_istopCount++;
//                         if(m_istopCount > rule->event_check_duration)
//                         {
//                             // cout<<"belt is not running!"<<endl;
//                             if(m_icoalStatus == 1)
//                             {
//                                 rule->ieventStatus = 3;
//                                 cout<<"belt is not running and have coal!"<<endl;
                                                            
//                                 BoundingBox box;
//                                 box.bbox.x = (judgeRect.x+judgeRect.width/2.0)<frame.cols?(judgeRect.x+judgeRect.width/2.0):(frame.cols-50);
//                                 box.bbox.y = (judgeRect.y-20)>0?(judgeRect.y-20):20;
//                                 box.bbox.width = 1;
//                                 box.bbox.height = 1;
//                                 box.class_id = 0;
//                                 box.conf = 1;
//                                 strcpy(box.label,"停机/有煤");
//                                 res_boxes.push_back(box);

//                                 // DrawDetectObject(frame, rule->event_sort, res_boxes, rule->threshold);
//                                 // DrawDetectArea(frame,*rule,2);
//                             }
//                             if(m_inocoalStatus == 1)
//                             {
//                                 cout<<"belt is not running and have no coal!"<<endl;
//                             }
//                             m_ibeltRunStatus = 0;
//                             m_icoalStatus = 0;
//                             m_inocoalStatus = 0;
//                         }
//                         m_icoalCount = 0;
//                         m_inoCoalCount = 0;
//                     }
//                     // rule->iCheckTime = time;
//                     m_ibeltChangeCount = 0;
//                 }else
//                 {
//                     m_ibeltChangeCount += ipiexlCount;
//                 }
//             }
//             diffImage.release();
//         }else
//         {
//             rule->ieventStatus = 0;
//         }

//         if(!res_boxes.empty())
//         {
//             DrawDetectObject(frame, rule->event_sort, res_boxes, rule->threshold);
//             DrawDetectArea(frame,*rule,2);
//         }
//         preImage = grayImage.clone();
//         grayImage.release();
//         roiImage.release();
//     }
// }

// void BeltEvent::beltBias(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
// {
//     static cv::Rect judgeRect = getBeltRoi(*rule);
//     if(rule->iscalScale)
//     {
//         judgeRect = getBeltRoi(*rule);
//         rule->iscalScale = false;
//     } 
//     vector<BoundingBox> filter_boxes;
//     FilterBoundingBox(*rule, yolo_boxes, filter_boxes);

//     int iNum_Idler_left = 0;
//     int iNum_Idler_right = 0;
//     for (auto box : filter_boxes)
//     {   
//         if(box.class_id == 0 || box.class_id >= 4)
//         {
//             cv::Point2f center = {box.bbox.x + (int)(box.bbox.width/2), box.bbox.y + (int)(box.bbox.height/2)};
//             // cout<<"Point center:"<<std::dec<<center<<","<<box.bbox.x<<","<<box.bbox.y<<","<<box.bbox.width<<","<<box.bbox.height<<endl;
//             if(1 == isInBeltLeft(judgeRect,center))
//             {
//                 if(1 == isBiasLeft(m_leftline,center))
//                 {
//                     iNum_Idler_left++;
//                     printf("Idler_Roll_left num:%d\n", iNum_Idler_left);
//                 }
//             }
//             if(1 == isInBeltRight(judgeRect,center))
//             {
//                 if(1 == isBiasRight(m_rightline,center))
//                 {
//                     iNum_Idler_right++;
//                     printf("Idler_Roll_right num:%d\n", iNum_Idler_right);
//                 }
//             }
//             // res_boxes.push_back(box);
//         }
//     }

//     // cout<<"BeltBias Num:!"<<iNum_Idler_left<<","<<iNum_Idler_right<<endl;
//     if((iNum_Idler_left == 0 && iNum_Idler_right != 0) || (iNum_Idler_left != 0 && iNum_Idler_right == 0))
//     {
//         int time = GetCurrTimePoint();
//         // cout<<"BeltBias icheckTime!"<<std::dec<<rule->iCheckTime<<",time:"<<time<<endl;
//         if((time - rule->iCheckTime) >= rule->event_check_duration)
//         {
//             cout<<"BeltBias icheckTime:"<<std::dec<<rule->iCheckTime<<",time:"<<time<<endl;
//             rule->ieventStatus = 1;
//             rule->iCheckTime = time;
//             DrawDetectObject(frame, rule->event_sort, filter_boxes, rule->threshold);
//             DrawDetectArea(frame,*rule,2);
//         }
//     }else
//     {
//         rule->ieventStatus = 0;
//         rule->iCheckTime = GetCurrTimePoint();
//     }
//     // res_boxes = filter_boxes;
//     filter_boxes.clear();
//     filter_boxes.shrink_to_fit();
// }