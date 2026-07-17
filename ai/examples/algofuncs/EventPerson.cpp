#include "EventPerson.h"


  //类外初始化 
PersonEvent::PersonEvent()
{

    m_trackCount = 0;
    m_lostCount = 0;
    m_scale = 1;
}

PersonEvent::~PersonEvent()
{
    // delete m_personSort;
    // delete m_personCounter;
}

cv::Rect PersonEvent::getRoiRect(AnalysisRules rule)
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
    
    return roiRect;
}

bool PersonEvent::getRoiContour(AnalysisRules rule)
{
    float fscale = 1;
    // m_rectContour.clear();
    for(auto area:rule.detect_areas)
    {
        for(auto point:area.points)
        {
            cv::Point p;
            p.x = point.x*fscale;
            p.y = point.y*fscale;
            m_rectContour.push_back(p);
            
        }
    }

    return true;
}

int PersonEvent::isInRect(cv::Rect2f box,cv::Point2f point)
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
// 基于目标与预设的参考线（line）的相对位置来判断目标是进入区域（进）还是离开区域（出）。
void PersonEvent::PersonInOutCount(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes,char *apiName)
{
    srt::CSort* m_personSort = static_cast<srt::CSort*>(rule->m_personSort);
    oc::CObjectCounter* m_personCounter = static_cast<oc::CObjectCounter*>(rule->m_personCounter);
    // int time = GetCurrTimePoint();
    // if((time - rule->iCheckTime) <= rule->event_check_duration)
    // {
        // cout << "------------PersonInOutCount-------------------"<<endl;
        int personCount = 0;
        int inCount = 0;
        int outCount = 0;
        DirectionNum output;
        memset(&output,0,sizeof(DirectionNum));

        vector<BoundingBox> filter_boxes;
        FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
        vector<struct bds::TrackingBox> track_boxes;
        vector<BoundingBox> bbox;
        for (auto box : filter_boxes)
        {   
            if (box.class_id == 0 && box.conf > (float)(rule->threshold /100.0))
            {
                strcpy(box.label,"人");
                bbox.push_back(box);
                res_boxes.push_back(box);
                personCount++;
            }
        }
        if(personCount == 0)
        {
   
        }else
        {    
            // 用于确定目标点相对于参考线的位置，即确定目标点是直线的1左边、2右边，还是0正好在直线上。
            int inORout_flag = get_inORout_flag(*rule);
            if(rule->iscalScale)
            {
                inORout_flag = get_inORout_flag(*rule);
            }
            
            m_personCounter->Setp1(rule->line[0].x,rule->line[0].y);
            m_personCounter->Setp2(rule->line[1].x,rule->line[1].y);
            track_boxes = m_personSort->Track(bbox); // 通过目标跟踪器，跟踪经过的目标框bbox，并更新目标的位置信息
            // printf("track_boxes.size = %d\n",track_boxes.size());
            
            m_personCounter->Count(track_boxes,output,inORout_flag,20,100);
            inCount = output.in_num > 0 ? output.in_num:0;
            outCount = output.out_num > 0 ? output.out_num:0;
        }

        rule->ieventInNum = inCount;
        rule->ieventOutNum = outCount;

        if(rule->ieventInNum != 0 || rule->ieventOutNum != 0)
        {
            rule->ieventNum = outCount + inCount;
            printf("=======inPerson: %d, outPerson: %d\n", rule->ieventInNum,rule->ieventOutNum);
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,apiName,res_boxes,0);
        }else
        {
            rule->ieventNum = 0;
        }

        if(rule->mp4Finshed)
        {
            create_send_pthread(rule, frame,apiName,res_boxes,1);
            rule->mp4Activate = false;
            rule->mp4Finshed = false;
        } 
       
        bbox.clear();
        bbox.shrink_to_fit(); 
        track_boxes.clear();
        track_boxes.shrink_to_fit();
        filter_boxes.clear();
        filter_boxes.shrink_to_fit();
    // }
}

//人员跌倒检测
void PersonEvent::PersonFalldown(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{  
    srt::CSort* m_personSort = static_cast<srt::CSort*>(rule->m_personSort);
    int fallDownNum = 0;
    vector<BoundingBox> filter_boxes;
    vector<struct bds::TrackingBox> track_boxes;
    vector<bds::BoundingBox> bbox;   //将过滤的框符合人label的设置人标签且存储到bbox中；
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);  //过滤非检测区域的内容框 给filter_boxes;
    
    for (auto box : filter_boxes)
    {   
        if (box.class_id == 0 && box.conf > (float)(rule->threshold /100.0))
        {
            strcpy(box.label,"人");
            bbox.push_back(box);
            res_boxes.push_back(box);
        }
    }
    if(bbox.size())
    {
        track_boxes = m_personSort->Track(bbox);  //执行跟踪检测；
    }
    map<unsigned long, bds::personTrack>::iterator iter; 
    for (iter = rule->m_personTrack.begin(); iter != rule->m_personTrack.end(); iter++){
        rule->m_personTrack[iter->first].is_lost = true;
    }

    vector<unsigned long> ids;       
    for(auto box :track_boxes)
    {
        ids.push_back(box.id);
        bool is_in_obj_data = false;
        float ratio = box.tbox.bbox.height/box.tbox.bbox.width; //算出高度和宽度的比例；
        if (rule->m_personTrack.find(box.id) != rule->m_personTrack.end())   //找到box.id  
        {
            is_in_obj_data = true;
        }
        if (is_in_obj_data) //根据目标的id和计算出的高宽比更新m_personTrack
        {
            if (rule->m_personTrack[box.id].ratio.size() < 150)//连续记录10次 高宽比值
            {
                rule->m_personTrack[box.id].ratio.push_back(ratio); //存储目标的高宽比序列。
                rule->m_personTrack[box.id].is_lost = false; //该标识目标是否丢失。
                rule->m_personTrack[box.id].bbox = box.tbox; //当前的边界框。
            }
            else
            {
                rule->m_personTrack[box.id].ratio.insert(rule->m_personTrack[box.id].ratio.end(),ratio);
                rule->m_personTrack[box.id].ratio.erase(rule->m_personTrack[box.id].ratio.begin());
                rule->m_personTrack[box.id].is_lost = false;
                rule->m_personTrack[box.id].bbox = box.tbox;
            }
        }else    //如果不在则将该对象添加进m_fall_dwn,记录；
        {
            rule->m_personTrack[box.id].ratio.push_back(ratio);
            rule->m_personTrack[box.id].is_lost = true;
            rule->m_personTrack[box.id].bbox = box.tbox;
        }
    }
    //统计丢失次数
    for (iter = rule->m_personTrack.begin(); iter != rule->m_personTrack.end(); iter++)
    {
        // vector<unsigned long>::iterator it = find(ids.begin(), ids.end(), iter->first);
        // if (it == ids.end())
        {
            if (iter->second.is_lost)
            {
                rule->m_personTrack[iter->first].max_lost_count++;
            }
            else
            {
                rule->m_personTrack[iter->first].max_lost_count = 0;
            }
        }
        // cout << rule->m_personTrack.size()<<"  id  "<<  iter->first << endl;
    }
    //将大于丢失次数的删掉
    for (iter = rule->m_personTrack.begin(); iter != rule->m_personTrack.end();)
    {
        if (iter->second.max_lost_count > 100) // 丢失100次
        {
            rule->m_personTrack.erase(iter++);
        }
        else
        {
            iter++;
        }
    }

    
    for (iter = rule->m_personTrack.begin(); iter != rule->m_personTrack.end(); iter++)
    {
        int times = 0;
        int times1 = 0;
        vector<float>::iterator it;
        //当目标的高宽比开始接近1（接近平稳）时，持续一段时间，然后急剧下降至0.7或水平时，就可以认为该目标摔倒
        for (it = iter->second.ratio.begin(); it != iter->second.ratio.end(); it++)  //遍历map容器中的每一个value，也就是FallDown里面的宽高比；
        {
            // printf("ratio %f\n",*it);  //打印出来当前遍历的宽高比；
            if(*it >= 1.0) //先站立 1.2
                    times1++;
            // cout <<"times1  "<< times1 << endl;
            if(times1 > 20) //后躺下 20  表示连续观察达到目标的次数。
            {
                // printf("ratio:%f\n",*it);
                if(*it <= 0.7) //高比宽阈值 0.5
                    times++;
            }
        }
        if (times > 80 ) //10次中有8次都符合要求  表示在后续观察中，目标有 次符合摔倒条件，即高宽比小于阈值0.
        {
            BoundingBox box;
            box.bbox.x = (int)iter->second.bbox.bbox.x;
            box.bbox.y = (int)iter->second.bbox.bbox.y;
            box.bbox.width = (int)iter->second.bbox.bbox.width;
            box.bbox.height = (int)iter->second.bbox.bbox.height;
            box.class_id = 1;
            box.conf = 1;
            strcpy(box.label,"摔倒");
            res_boxes.push_back(box);
            iter->second.ratio.clear();
            rule->ieventNum = 1;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"PersonFalldown",res_boxes,0);
            
        }        

    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"PersonFalldown",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    } 


    bbox.clear();
    bbox.shrink_to_fit(); 
    track_boxes.clear();
    track_boxes.shrink_to_fit();
    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}

void PersonEvent::PersonSleep(cv::Mat &frame,AnalysisRules *rule,vector<bds::BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{  
    srt::CSort* m_personSort = static_cast<srt::CSort*>(rule->m_personSort);
    int sleepNum = 0;
    vector<bds::BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes); //筛选符合条件的box框，通过中心位置判断是否在预设的区域内
    
    vector<bds::BoundingBox> bbox;
    for (auto box : filter_boxes)
    {   
        if (box.class_id == 0 && box.conf > (float)(rule->threshold /100.0))
        {
            strcpy(box.label,"人");
            bbox.push_back(box);
            res_boxes.push_back(box);
            
        }
    }

    vector<struct bds::TrackingBox> track_boxes;
    if(bbox.size())
    {
        // 将符合条件的bbox传递给跟踪器，返回跟踪后的框
        track_boxes = m_personSort->Track(bbox);
    }

    map<unsigned long, personTrack>::iterator iter;
    // 假设所有跟踪目标暂时丢失
    for (iter = rule->m_personTrack.begin(); iter != rule->m_personTrack.end(); iter++){
        rule->m_personTrack[iter->first].is_lost = true;
    }

    vector<unsigned long> ids; 
    for(auto box:track_boxes)
    {
        ids.push_back(box.id);
        bool is_in_obj_data = false;
        // 计算其高宽比 ratio 和中心位置均值 mean
        float ratio = box.tbox.bbox.height/box.tbox.bbox.width;
        float mean = (float)(box.tbox.bbox.x + box.tbox.bbox.y);
        // cout << "ratio : " << ratio << "mean :" << mean << endl;
        if (rule->m_personTrack.find(box.id) != rule->m_personTrack.end())   //找到box.id  
        {
            is_in_obj_data = true;
        }
        if (is_in_obj_data) //根据目标的id和计算出的高宽比更新m_personTrack
        {
            if (rule->m_personTrack[box.id].ratio.size() < 150)//连续记录150次 高宽比值
            {
                rule->m_personTrack[box.id].ratio.push_back(ratio); //存储目标的高宽比序列。
                rule->m_personTrack[box.id].mean.push_back(mean);
                rule->m_personTrack[box.id].is_lost = false; //该标识目标是否丢失。
                rule->m_personTrack[box.id].bbox = box.tbox; //当前的边界框。
            }
            else
            {
                rule->m_personTrack[box.id].ratio.insert(rule->m_personTrack[box.id].ratio.end(),ratio);
                rule->m_personTrack[box.id].ratio.erase(rule->m_personTrack[box.id].ratio.begin());
                rule->m_personTrack[box.id].mean.insert(rule->m_personTrack[box.id].mean.end(),ratio);
                rule->m_personTrack[box.id].mean.erase(rule->m_personTrack[box.id].mean.begin());
                rule->m_personTrack[box.id].is_lost = false;
                rule->m_personTrack[box.id].bbox = box.tbox;
            }
        }else    //如果不在则将该对象添加进m_personTrack,记录；
        {
            rule->m_personTrack[box.id].ratio.push_back(ratio);
            rule->m_personTrack[box.id].mean.push_back(mean);
            rule->m_personTrack[box.id].is_lost = true;
            rule->m_personTrack[box.id].bbox = box.tbox;
        }
        // printf("is_in_obj_data: %d\n",is_in_obj_data);

    }
   
            //统计丢失次数
    for (iter = rule->m_personTrack.begin(); iter != rule->m_personTrack.end(); iter++)
    {
        // vector<unsigned long>::iterator it = find(ids.begin(), ids.end(), iter->first);
        // if (it == ids.end())
        {
            if (iter->second.is_lost)
            {
                rule->m_personTrack[iter->first].max_lost_count++;
            }
            else
            {
                rule->m_personTrack[iter->first].max_lost_count = 0;
            }
        }
        // cout << rule->m_personTrack.size()<<"  id  "<<  iter->first << endl;
    }
    //将大于丢失次数的删掉
    for (iter = rule->m_personTrack.begin(); iter != rule->m_personTrack.end();)
    {
        if (iter->second.max_lost_count > 100) // 丢失100次
        {
            rule->m_personTrack.erase(iter++);
        }
        else
        {
            iter++;
        }
    }
    // 计算目标的高宽比是否在一定数量的帧（times > 30）内符合条件。如果目标的高宽比连续 30 帧左右都低于阈值，则进一步判断该目标为“睡岗”。
    for (iter = rule->m_personTrack.begin(); iter != rule->m_personTrack.end(); iter++)
    {
        int times = 0;
        vector<float>::iterator it;
        // cout << "iter->second.rotio.size() " << iter->second.ratio.size() <<endl;
        for (it = iter->second.ratio.begin(); it != iter->second.ratio.end(); it++)
        {
            // cout<<"*it:   "<<*it<<endl;
            if(*it <= 1.8) //高比宽阈值 0.6
            {
                times++;
                // printf("times:%d\n",times);
            }	
        }
        // 进一步判断目标是否处于“睡岗”状态，计算目标在连续多帧中的位置变化的标准差。
        // 如果目标的标准差（stdev）小于一个特定的阈值（例如0.009），说明目标的位置变化较小，可能是平静的
        double sum = accumulate(iter->second.mean.begin(),iter->second.mean.end(), 0.0);
        double mean_av = sum / iter->second.mean.size();
        // cout << "mean_Av "  << mean_av << endl;
        double accum = 0.0;
        for_each(iter->second.mean.begin(), iter->second.mean.end(), [&](const double d) {
            accum += (d - mean_av) * (d - mean_av);
        });
        
        double stdev = sqrt(accum / (iter->second.mean.size() - 1))/mean_av;

        // std::cout<<"stdev"<<stdev<<std::endl;
        // printf("id: %d  stdev: %f\n",iter->first,stdev);

        // std::cout<<iter->second.event<<std::endl;
        // 当目标连续符合高宽比和标准差的条件时，会增加一个event计数。达到一定数量的event（例如超过10）后，认为目标已经进入“睡岗”状态
        if (times > 30 && stdev < 0.009) //times > 30 && stdev < 0.009
        {
            iter->second.event++;
        }
        // std::cout<<iter->second.event<<std::endl;

        if(iter->second.event > 54000)//54000
        {
            iter->second.event = 0;
            sleepNum++;

            //add label
            BoundingBox box;
            box.bbox.x = (int)iter->second.bbox.bbox.x;
            box.bbox.y = (int)iter->second.bbox.bbox.y;
            box.bbox.width = (int)iter->second.bbox.bbox.width;
            box.bbox.height = (int)iter->second.bbox.bbox.height;
            box.class_id = 1;
            box.conf = 1;
            rule->ieventNum = 1;
            strcpy(box.label,"睡岗");
            res_boxes.push_back(box);
            rule->ieventNum = 1;
            rule->mp4Activate = true;  
            create_send_pthread(rule, frame,"PersonSleep",res_boxes,0);
        }
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"PersonSleep",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    } 
    
    bbox.clear();
    bbox.shrink_to_fit(); 
    track_boxes.clear();
    track_boxes.shrink_to_fit();
    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}

void PersonEvent::PersonLeave(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    // cout << "-----------------PersonLeave------------------- " << endl; 
    int person_num = 0;
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
    
    for (auto box : filter_boxes)
    {   
        if (box.class_id == 0 && box.conf > (float)(rule->threshold /100.0))
        { 
            person_num++;
            sprintf(box.label,"%s","人");
            
            res_boxes.push_back(box);
        }
    }
    // cout<<"PersonLeave Num:"<<person_num<<endl;
    
    if(person_num == 0)
    {
        if(rule->event_check_duration <= 60) // 默认1分钟都没有人再上传
            rule->event_check_duration = 60;

        BoundingBox box;
        box.bbox.x = 610;
        box.bbox.y = 100;
        box.bbox.width = 1;
        box.bbox.height = 1;
        box.class_id = 0;
        box.conf = 1;
        sprintf(box.label,"%s","空岗/离岗");
        box.conf = 1;
        res_boxes.push_back(box);

        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval && (time - rule->iCheckTime) >= rule->event_check_duration)
        {   
            int time = GetCurrTimePoint();
            rule->ieventNum = person_num;
            rule->iCheckTime = time;
            rule->mp4Activate = true;           
            create_send_pthread(rule, frame,"personLeave",res_boxes,0);
        }
    }
    else
    {
        rule->iCheckTime = GetCurrTimePoint();
        rule->ieventNum = 0;
    }

    cout << "rule->mp4Finshed: " << rule->mp4Finshed << endl;
    if(rule->mp4Finshed)
    {
        // cout << "-----------------PersonLeave mp4Finshed------------------- " << endl;
        create_send_pthread(rule, frame,"personLeave",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    } 

    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}

void PersonEvent::PersonAreaCount(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    int person_num = 0;
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
        
    for (auto box : filter_boxes)
    {   
        if (box.class_id == 0 && box.conf > (float)(rule->threshold /100.0))
        { 
            person_num++;
            sprintf(box.label,"%s","人");
            res_boxes.push_back(box);
        }
    }
    // cout<<"PersonIntrude Num:"<<person_num<<endl;

    if(person_num != 0)
    {
        BoundingBox box;
        box.bbox.x = 610;
        box.bbox.y = 100;
        box.bbox.width = 1;
        box.bbox.height = 1;
        box.class_id = 0;
        box.conf = 1;
        sprintf(box.label,"%s","区域人员数量");
        box.conf = person_num;
        res_boxes.push_back(box);

        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            int time = GetCurrTimePoint();
            rule->ieventNum = person_num;
            rule->iFilterTime = time;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"regionPersonCount",res_boxes,0);
        }     
    }else
    {
        rule->ieventNum = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"regionPersonCount",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
        
    filter_boxes.clear();
    filter_boxes.shrink_to_fit();

}

void PersonEvent::PersonIntrude(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes,char *apiName)
{
    int person_num = 0;
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
    vector<BoundingBox> selfhelp_filter_boxes;
        
    for (auto box : filter_boxes)
    {   
        if (box.class_id == 0 && box.conf > (float)(rule->threshold /100.0))
        { 
            person_num++;
            sprintf(box.label,"%s","人");
            res_boxes.push_back(box);

            for(auto selfhelp_filter_boxes:filter_boxes)
            {
                if(selfhelp_filter_boxes.class_id == 13 && selfhelp_filter_boxes.conf > (float)(rule->threshold /100.0))
                {
                    cv::Point center = {selfhelp_filter_boxes.bbox.x + (int)(selfhelp_filter_boxes.bbox.width/2), 
                                        selfhelp_filter_boxes.bbox.y + (int)(selfhelp_filter_boxes.bbox.height/2)};
                    
                    if(isInRect(box.bbox,center))
                    {
                        strcpy(selfhelp_filter_boxes.label,"自救器");
                        res_boxes.push_back(selfhelp_filter_boxes);
                    }
                }
            }
        }
    }
    
    // cout<<"PersonIntrude Num:"<<person_num<<endl;
    

    if(person_num != 0)
    {
        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            int time = GetCurrTimePoint();
            rule->ieventNum = person_num;
            rule->iFilterTime = time;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,apiName,res_boxes,0);
        }     
    }else
    {
        rule->ieventNum = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,apiName,res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
        

    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}

void PersonEvent::HelmetMonitor(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox> &res_boxes)
{
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
    int iHelmet_Num = 0;
    int iNohelmet_Num = 0;
    for (auto perbox:filter_boxes)
    {   
        if (perbox.class_id == 0 && perbox.conf > (float)(rule->threshold /100.0))
        {
            for(auto helmetbox:filter_boxes)
            {
                if(helmetbox.class_id >= 4)
                {
                    cv::Point center = {helmetbox.bbox.x + (int)(helmetbox.bbox.width/2), 
                                        helmetbox.bbox.y + (int)(helmetbox.bbox.height/2)};
                    if(isInRect(perbox.bbox,center))
                    {
                        if(helmetbox.class_id == 4 && helmetbox.conf > (float)(rule->threshold /100.0))
                        {
                            strcpy(helmetbox.label,"未戴安全帽");
                            res_boxes.push_back(helmetbox);
                            iNohelmet_Num++;
                        }

                        if(helmetbox.class_id >= 5 && helmetbox.class_id <= 6 && helmetbox.conf > (float)(rule->threshold /100.0))
                        {
                            helmetbox.class_id = 5;
                            strcpy(helmetbox.label,"安全帽");
                            res_boxes.push_back(helmetbox);
                        }
                    }
                }
            }
        }
    }

    if(iNohelmet_Num != 0) //连续设定时间未佩戴安全帽再上传
    {
        int time = GetCurrTimePoint();
        if((time - rule->iCheckTime) >= rule->event_check_duration)
        {
            if((time - rule->iFilterTime) >= rule->event_filter_interval)
            {
                rule->ieventNum = iNohelmet_Num;
                rule->iFilterTime = time;
                rule->mp4Activate = true;
                create_send_pthread(rule, frame,"helmet",res_boxes,0);
            }
        }        
    }else
    {
        rule->ieventNum = 0; 
        rule->iCheckTime = GetCurrTimePoint();//连续设定时间未佩戴安全帽再上传
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"helmet",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }

    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}


void PersonEvent::PersonSmoking(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox> &res_boxes)
{
 
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
    vector<BoundingBox> filter_smoking_boxes;
    int smoking_Num = 0;
    for (auto perbox:filter_boxes)
    {   
        if (perbox.class_id == 0 && perbox.conf > (float)(rule->threshold /100.0))
        {
            BoundingBox box;
            box.bbox.x = perbox.bbox.x;
            box.bbox.y = perbox.bbox.y;
            box.bbox.width =(float)(perbox.bbox.width*0.8);
            box.bbox.height = (float)(perbox.bbox.height * 0.5);
            box.class_id = 1;
            box.conf = perbox.conf;

            filter_smoking_boxes.push_back(box);
            sprintf(perbox.label,"%s","人");
            res_boxes.push_back(perbox);
        }
    }
#if 0
    for (auto perbox:filter_smoking_boxes)
    {   

        vector<cv::Mat> batch_imgs;
        vector<pair<int, float>> results;
        cv::Mat cropMat =  frame(perbox.bbox);
        if (!cropMat.empty())
        {
            batch_imgs.push_back(cropMat);
            if (rule->resnetPtr)
            {
                // // 将 void* 指针转换回 RESNET* 类型
                RESNET* typedPtr = static_cast<RESNET*>(rule->resnetPtr);
                CV_Assert(0 == typedPtr->Classify(batch_imgs, results));
            }
        }            
        // print the results
        const float epsilon = 1e-6;
        // if(results.size())
        //     cout <<  " pred: " << results[0].first << ", score:" << results[0].second  << ", threshold:"<<(float)(rule->event_check_duration+1) /10.0 - epsilon<< endl;
        
        if(results.size() && results[0].first == 1 && (results[0].second >= ((float)(rule->event_check_duration+1) /10.0 - epsilon)))
        {
            cout <<  " pred: " << results[0].first << ", score:" << results[0].second  << ", threshold:"<<(float)(rule->event_check_duration+1) /10.0 - epsilon<< endl;
            BoundingBox box;
            box.bbox.x = perbox.bbox.x;
            box.bbox.y = perbox.bbox.y;
            box.bbox.width = perbox.bbox.width;
            box.bbox.height = perbox.bbox.height;
            box.class_id = 2;
            sprintf(box.label,"%s","吸烟");
            box.conf = results[0].second;
            res_boxes.push_back(box);
            smoking_Num = 1;
        }

        batch_imgs.clear();
        results.clear();
    }
#endif 
     if(smoking_Num != 0) 
    {
        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            rule->ieventNum = smoking_Num;
            rule->iFilterTime = time;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"personSmoking",res_boxes,0);
        }
               
    }else
    {
        rule->ieventNum = 0; 
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"personSmoking",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }

    filter_smoking_boxes.clear();
    filter_smoking_boxes.shrink_to_fit();
    filter_boxes.clear();
    filter_boxes.shrink_to_fit();

}

void PersonEvent::personOrTraffic(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox> &res_boxes)
{
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
    int person_Num = 0;
    int car_Num = 0;
    for (auto perbox:filter_boxes)
    {   
        if (perbox.class_id == 0 && perbox.conf > (float)(rule->threshold /100.0))
        {
            strcpy(perbox.label,"人");
            res_boxes.push_back(perbox);
            person_Num++;
        }
        if ((perbox.class_id == 1 || perbox.class_id == 2 || perbox.class_id == 3) && perbox.conf > (float)(rule->threshold /100.0))
        {
            strcpy(perbox.label,"车辆");
            res_boxes.push_back(perbox);
            car_Num++;
        }
    }
    if(person_Num != 0 && car_Num != 0)
    {
        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            rule->ieventNum = person_Num + car_Num;
            rule->iFilterTime = time;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"personOrTraffic",res_boxes,0);
        }
    }else
    {
        rule->ieventNum = 0; 
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"personOrTraffic",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }

    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}

void PersonEvent::personCoalTruck(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox> &res_boxes)
{
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
    int person_Num = 0;
    int car_Num = 0;
    int event_alarm= 0;
    for(auto perbox:filter_boxes)
    {   
        if(perbox.class_id == 0 && perbox.conf > (float)(rule->threshold /100.0))
        {
            strcpy(perbox.label,"人");
            res_boxes.push_back(perbox);
            person_Num++;
        }
        if((perbox.class_id == 1 || perbox.class_id == 2 || perbox.class_id == 3) && perbox.conf > (float)(rule->threshold /100.0))
        {
            strcpy(perbox.label,"车辆");
            res_boxes.push_back(perbox);
            car_Num++;
        }
    }

    for(auto perbox:res_boxes)//判断人的中心点是否在车的box框里，如果在就认定为是违规乘车
    {   
        if (perbox.class_id == 0)
        {
            cv::Point center = {perbox.bbox.x + (int)(perbox.bbox.width/2), perbox.bbox.y + (int)(perbox.bbox.height)};
            for (auto carbox:res_boxes)
            {   
                //将车体的box框缩小一下，过滤人站在车附近的情况，以便于更精确判断
                BoundingBox box;
                box.bbox.x = perbox.bbox.x+ perbox.bbox.width*0.1;
                box.bbox.y = perbox.bbox.y+perbox.bbox.height*0.1;
                box.bbox.width = perbox.bbox.width*0.7;
                box.bbox.height = perbox.bbox.height*0.7;
                box.class_id = carbox.class_id;

                if(box.class_id == 1 || box.class_id == 2 || box.class_id == 3) 
                {
                    if(isInRect(box.bbox,center))
                    {
                        event_alarm++;
                    }
                }
            }
        }
    }

    if(event_alarm != 0)
    {
        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            rule->ieventNum = person_Num;
            rule->iFilterTime = time;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"personCoalTruck",res_boxes,0);
        }
    }else
    {
        rule->ieventNum = 0; 
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"personCoalTruck",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }

    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}


void PersonEvent::illegalCarry(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    int person_num = 0;
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);

    for (auto box : filter_boxes)
    {   
        if (box.class_id == 0 && box.conf > (float)(rule->threshold /100.0))
        { 
            person_num++;
            sprintf(box.label,"%s","人");
            res_boxes.push_back(box);
        }
    }
    
    //暂时没有该算法，只是把人标记出来
    // if(person_num != 0)
    // {
    //     int time = GetCurrTimePoint();
    //     if((time - rule->iFilterTime) >= rule->event_filter_interval) 
    //     {
    //         int time = GetCurrTimePoint();
    //         rule->ieventNum = person_num;
    //         rule->iFilterTime = time;
    //         rule->mp4Activate = true;
    //         create_send_pthread(rule, frame,apiName,res_boxes,0);
    //     }     
    // }else
    // {
    //     rule->ieventNum = 0;
    // }

    // if(rule->mp4Finshed)
    // {
    //     create_send_pthread(rule, frame,apiName,res_boxes,1);
    //     rule->mp4Activate = false;
    //     rule->mp4Finshed = false;
    // }
        
    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}


void PersonEvent::personGather(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    int person_num = 0;
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
        
    for (auto box : filter_boxes)
    {   
        if (box.class_id == 0 && box.conf > (float)(rule->threshold /100.0))
        { 
            person_num++;
            sprintf(box.label,"%s","人");
            res_boxes.push_back(box);
        }
    }
    if(person_num >= rule->event_check_duration)
    {
        BoundingBox box;
        box.bbox.x = 610;
        box.bbox.y = 100;
        box.bbox.width = 1;
        box.bbox.height = 1;
        box.class_id = 0;
        box.conf = 1;
        sprintf(box.label,"%s","人员聚集(数量)");
        res_boxes.push_back(box);

        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            int time = GetCurrTimePoint();
            rule->ieventNum = person_num;
            rule->iFilterTime = time;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"personGather",res_boxes,0);
        }     
    }else
    {
        rule->ieventNum = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"personGather",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
        
    filter_boxes.clear();
    filter_boxes.shrink_to_fit();

}


void PersonEvent::selfHelp(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes,char *apiName)
{
    int person_num = 0;
    int selfhelp_num = 0;
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
    vector<BoundingBox> selfhelp_filter_boxes;
        
    for (auto box : filter_boxes)
    {   
        if (box.class_id == 0 && box.conf > (float)(rule->threshold /100.0))
        { 
            person_num++;
            sprintf(box.label,"%s","人");
            res_boxes.push_back(box);

            for(auto selfhelp_filter_boxes:filter_boxes)
            {
                if(selfhelp_filter_boxes.class_id == 13 && selfhelp_filter_boxes.conf > (float)(rule->threshold /100.0))
                {
                    cv::Point center = {selfhelp_filter_boxes.bbox.x + (int)(selfhelp_filter_boxes.bbox.width/2), 
                                        selfhelp_filter_boxes.bbox.y + (int)(selfhelp_filter_boxes.bbox.height/2)};
                    
                    if(isInRect(box.bbox,center))
                    {
                        strcpy(selfhelp_filter_boxes.label,"自救器");
                        res_boxes.push_back(selfhelp_filter_boxes);
                        selfhelp_num++;
                    }
                   
                }
            }
        }
    }
    
    // cout<<"PersonIntrude Num:"<<person_num<<endl;
    

    if(person_num != 0 && selfhelp_num == 0)
    {
         if(rule->event_check_duration <= 60) // 默认1分钟都没有人再上传
            rule->event_check_duration = 60;

        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval && (time - rule->iCheckTime) >= rule->event_check_duration)
        {
            int time = GetCurrTimePoint();
            rule->ieventNum = person_num;
            rule->iFilterTime = time;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,apiName,res_boxes,0);
        }     
    }else
    {   
        rule->iCheckTime = GetCurrTimePoint();
        rule->ieventNum = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,apiName,res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
        

    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}
