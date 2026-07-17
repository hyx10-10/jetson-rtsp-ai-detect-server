#include "EventVehicle.h"


VehicleEvent::VehicleEvent()
{
    // m_carSort = new srt::CSort();
    // m_carCounter = new oc::CObjectCounter();
    m_trackCount = 0;
    m_lostCount = 0;

    m_scale = 1;
}

VehicleEvent::~VehicleEvent()
{
    // delete m_carSort;
    // delete m_carCounter;
}

void VehicleEvent::VehicleCount(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    srt::CSort* m_carSort = static_cast<srt::CSort*>(rule->m_personSort);
    oc::CObjectCounter* m_carCounter = static_cast<oc::CObjectCounter*>(rule->m_personCounter);
    vector<struct bds::TrackingBox> m_carTrackBox;
    // int time = GetCurrTimePoint();
    // if((time - rule->iCheckTime) <= rule->event_check_duration)
    // {
        int carCount = 0;
        int inCount = 0;
        int outCount = 0;
        DirectionNum output;
        memset(&output,0,sizeof(DirectionNum));

        vector<BoundingBox> filter_boxes;
        FilterBoundingBox(*rule, yolo_boxes, filter_boxes);

        vector<BoundingBox> bbox;
        for (auto box : filter_boxes)
        {   
            if((box.class_id == 1 || box.class_id == 2 || box.class_id ==3) && box.conf > (float)(rule->threshold /100.0))
            {
                strcpy(box.label,"车辆");
                bbox.push_back(box);
                res_boxes.push_back(box);
                carCount++;
            }
        }
        
        if(carCount == 0)
        {

        }else
        {
            int inORout_flag = get_inORout_flag(*rule);
            m_carCounter->Setp1(rule->line[0].x*m_scale,rule->line[0].y*m_scale);
            m_carCounter->Setp2(rule->line[1].x*m_scale,rule->line[1].y*m_scale);
            m_carTrackBox = m_carSort->Track(bbox);
            
            m_carCounter->Count(m_carTrackBox,output,inORout_flag,20,100);
            inCount = output.in_num > 0 ? output.in_num:0;
            outCount = output.out_num > 0 ? output.out_num:0;
        }

        rule->ieventInNum = inCount;
        rule->ieventOutNum = outCount;
        // std::cout << "ieventInNum: " << inCount << std::endl;
        // std::cout << "ieventOutNum: " << outCount << std::endl;
        if(rule->ieventInNum != 0 || rule->ieventOutNum != 0)
        {
            rule->ieventNum = outCount + inCount;
            create_send_pthread(rule, frame,"inOutCarCount",res_boxes,0);
            rule->mp4Activate = true;
        }else{
            rule->ieventNum = 0;
        }

        if(rule->mp4Finshed)
        {
            create_send_pthread(rule, frame,"inOutCarCount",res_boxes,1);
            rule->mp4Activate = false;
            rule->mp4Finshed = false;
        }

        bbox.clear();
        bbox.shrink_to_fit(); 
        m_carTrackBox.clear();
        m_carTrackBox.shrink_to_fit();
        m_trackCount++;
    // }
}

void VehicleEvent::VehicleIntrude(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    int vehicle_num = 0;
    
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);

    for (auto box : filter_boxes)
    {   
        if ((box.class_id == 1 || box.class_id == 2 || box.class_id == 3) && box.conf > (float)(rule->threshold /100.0))
        { 
            vehicle_num++;
            strcpy(box.label,"车辆");
            res_boxes.push_back(box);
        }
    }
    
    // cout<<"VehicleiIntrude Num:!"<<vehicle_num<<endl;
    if(vehicle_num != 0)
    {
        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            int time = GetCurrTimePoint();
            rule->ieventNum = vehicle_num;
            rule->iFilterTime = time;       
            create_send_pthread(rule, frame,"carRegion",res_boxes,0);
            rule->mp4Activate = true;
        }     
    }else
    {
        rule->ieventNum = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"carRegion",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
   

    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}

void VehicleEvent::VehiclePark(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
    srt::CSort* m_carSort = static_cast<srt::CSort*>(rule->m_personSort);

    vector<BoundingBox> bbox;
    for (auto box : filter_boxes)
    {   
        if((box.class_id == 1 || box.class_id == 2 || box.class_id ==3) && box.conf > (float)(rule->threshold /100.0))
        {
            bbox.push_back(box);
        }
    }

    int iCarCount = 0;
    m_carTrackBox = m_carSort->Track(bbox,m_trackCount);
    if(m_preTrackBox.size() != 0 && m_carTrackBox.size() != 0)
    {
        for(auto carbox:m_carTrackBox)
        {
            for(auto prebox:m_preTrackBox)
            {
                if(carbox.id == prebox.id)
                {
                    if(CalculateIOU(carbox.tbox.bbox,prebox.tbox.bbox) > 0.95)
                    {
                        m_trackCount++;
                        iCarCount++;                        
                    }
                }
            }
        }        
    }

    if(iCarCount == 0)
    {
        m_trackCount = 0;
    }

    for(auto box:m_carTrackBox)
    {
        res_boxes.push_back(box.tbox);
    }

    // int time = GetCurrTimePoint();
    // if((time - rule->iCheckTime) > rule->event_check_duration)
    // {
        if(m_trackCount != 0)
        {
            cout<<"VehiclePark icheckTime:"<<std::dec<<rule->iCheckTime<<",time:"<<time<<endl;
            rule->ieventNum = iCarCount;
            char imageName[128] = {0};
            DrawDetectObject(frame, rule->event_sort, res_boxes, rule->threshold);
            // create_send_pthread("13","carRegion",imageName,m_message.carIntrudeCount,0);
        }else
        {
            rule->ieventNum = 0;
        }
        rule->iCheckTime = time;
        m_trackCount = 0;
    // }



    bbox.clear();
    bbox.shrink_to_fit(); 

    filter_boxes.clear();
    filter_boxes.shrink_to_fit();

    m_preTrackBox.clear();
    m_preTrackBox.shrink_to_fit();
    m_carTrackBox.swap(m_preTrackBox);
}