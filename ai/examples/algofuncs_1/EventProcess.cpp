/*** 
 * @Author: YourName
 * @Date: 2024-05-21 16:53:34
 * @LastEditTime: 2024-08-21 17:09:20
 * @LastEditors: YourName
 * @Description: 
 * @FilePath: \video_stitch\examples\algofuncs\EventProcess.cpp
 * @版权声明
 */
#include "EventProcess.h"
#include "EventPerson.h"
#include "EventVehicle.h"
#include "EventBelt.h"
#include "EventEquipment.h"
#include "../utils/utils.h"
#include "../utils/ylog.h"

typedef struct Threshold_S
{
    int threshold;
    int eventsort;
}threshold_s;

void ProcessEvent(vector<AnalysisRules> *analysis_rules,cv::Mat &frame,std::vector<bm::FrameInfo> &frame_info,vector<BoundingBox>& res_boxes)
{
    static PersonEvent pe;
    static VehicleEvent ve;
    static EquipmentEvent eqe;
    static BeltEvent be;

    static time_t last_time = std::time(nullptr);
    
    static std::vector<threshold_s> default_thresh;
  
    
    for(auto& rule:*analysis_rules)
    {
        // cout<<std::dec<<"Algo:"<<rule.event_sort<<",hls_avg_value:"<<avg_HLS<<",Thresh_value:"<<rule.threshold<<endl;
        switch (rule.event_sort)
        {
            case 2:
                eqe.cameraOcclusion(frame, &rule, res_boxes);
                eqe.cameraMove(frame,&rule, res_boxes);
                break;
            case 3:
                pe.HelmetMonitor(frame, &rule, obj_boxes.personcar_objbox, res_boxes);
                break;
            case 4:
                break;
            case 5:
                eqe.monitorFire(frame, &rule, obj_boxes.fire_objbox, res_boxes);
                break; 
            case 6:
                be.beltBias(frame, &rule, obj_boxes.belt_objbox, res_boxes);
                break;
            case 7:
                be.beltPileCoal(frame, &rule, res_boxes);
                break;  
            case 8:
                break;
            case 9:
                be.beltForeign(frame, &rule, obj_boxes.belt_objbox, res_boxes);
                break; 
            case 10:
                break;
            case 11:
                be.beltRunStatus(frame, &rule, res_boxes);
                break;
            case 12:
                pe.PersonIntrude(frame, &rule, frame_info.obj_boxes.personcar_objbox, res_boxes);
                break;               
            case 13:
                ve.VehicleIntrude(frame, &rule, obj_boxes.personcar_objbox, res_boxes);
                break;
            case 14: 
                pe.PersonAreaCount(frame, &rule, obj_boxes.personcar_objbox, res_boxes);
                break; 
            case 15:
                pe.PersonInOutCount(frame, &rule, frame_info.obj_boxes.personcar_objbox, res_boxes);
                break;
            case 16:
                pe.PersonSleep(frame, &rule, obj_boxes.personcar_objbox, res_boxes);
                break;
            case 17:
                pe.ControlRoomEmpty(frame, &rule, frame_info.obj_boxes.personcar_objbox, res_boxes);
                break;
            case 18:
                break;
            case 19:
                break;
            case 20:

                break;
            case 21:
                break;
            case 22:
                break;

            case 20: 
                ve.VehicleCount(frame, &rule, frame_info.obj_boxes.personcar_objbox, res_boxes);
                break;
            case 3://beltRunStatus
                
            case 4://cameraOcclusion
                
                break;
            case 5://cameraMove
                
                break;
            case 6://ControlRoomEmpty
               
            case 7://SensorForeign
                
                break;
            case 8://PersonThrowOver
                
            
                break; 
            case 15://BeltForeign
                
            case 16://personSleep
                
            case 17://personDown
                
                break; 
            case 18://smoking
                eqe.monitorFire(frame, &rule, obj_boxes.fire_objbox, res_boxes);
                break; 
            case 19://workCoat

                break; 
            case 20://Helmet
                 
            case 21://CarThrowOver
                ve.VehicleIntrude(frame, &rule, obj_boxes.personcar_objbox, res_boxes);
                break; 
            
            case 30://IllegalPark
                ve.VehiclePark(frame, &rule, obj_boxes.personcar_objbox, res_boxes);
                break; 
            default:
                break;
        }
        // cout<<"rule->event_sort:"<<rule.event_sort<<",rule->ieventNum:"<<rule.ieventNum<<",:rule->ieventStatus"<<rule.ieventStatus<<endl;
    }
}

// void PostEvent(vector<AnalysisRules> *analysis_rules,string url,cv::Mat frame,string taskId)
// {
//     for(auto& rule:*analysis_rules)
//     {
//         int time = GetCurrTimePoint();
//         if(rule.event_sort == 3)
//         {
//             static int pre_eventStatus = 0;
//             if(pre_eventStatus != rule.ieventStatus && rule.ieventStatus <= 3)
//             {
//                 LOGI("PostEvent taskId:",taskId);
//                 LOGI("PostEvent event_sort:",rule.event_sort);
//                 LOGI("PostEvent pre_eventStatus:",pre_eventStatus);
//                 LOGI("PostEvent rule.ieventStatus:",rule.ieventStatus);
//                 // cout<<"taskid:"<<std::dec<<taskId<<",event_sort:"<<rule.event_sort<<endl;
//                 // cout<<"rule.ieventStatus:"<<rule.ieventStatus<<",pre_eventStatus:"<<pre_eventStatus<<endl;
//                 // cout<<"JudgePost iCheckTime!"<<std::dec<<rule.iCheckTime<<",iFilterTime:"<<rule.iFilterTime<<",time:"<<time<<endl;
//                 rule.iFilterTime = time;

//                 json event_info;
//                 CreatEventJson(event_info,frame,taskId,rule);
//                 PostMessage(url,event_info);
//                 rule.ieventNum = 0;
//                 pre_eventStatus = rule.ieventStatus;
//                 rule.ieventInNum = 0;
//                 rule.ieventOutNum = 0;
//             }
//         }
// 		else
//         {            
//             if(rule.ieventNum  > 0 || rule.ieventInNum > 0 || \
//                rule.ieventOutNum > 0 || rule.ieventStatus > 0)
//             {
//                 if((time - rule.iFilterTime) >= rule.event_filter_interval)
//                 {    
//                     LOGI("PostEvent taskId:",taskId);
//                     LOGI("PostEvent event_sort:",rule.event_sort);
//                     LOGI("PostEvent rule.ieventNum:",rule.ieventNum);
//                     LOGI("PostEvent rule.ieventInNum:",rule.ieventInNum);
//                     LOGI("PostEvent rule.ieventOutNum:",rule.ieventOutNum);
//                     LOGI("PostEvent rule.ieventStatus:",rule.ieventStatus);
//                     // cout<<"taskid:"<<std::dec<<taskId<<",event_sort:"<<rule.event_sort<<endl;
//                     // cout<<"JudgePost iCheckTime!"<<std::dec<<rule.iCheckTime<<",iFilterTime:"<<rule.iFilterTime<<",time:"<<time<<endl;
//                     rule.iFilterTime = time;
    
//                     json event_info;
//                     CreatEventJson(event_info,frame,taskId,rule);
//                     PostMessage(url,event_info);
//                 }
//                 rule.ieventNum = 0;
//                 rule.ieventStatus = 0;
//                 rule.ieventInNum = 0;
//                 rule.ieventOutNum = 0;
//             }
//         }
//     }
// }

// void CreatEventJson(json& event_info,cv::Mat image,string taskId,int event_sort,int event_num,int event_status,int event_inNum,int event_outNum)
// {
//     event_info["task_id"] = taskId;
//     std::vector<uchar> buf;
//     cv::imencode(".jpg", image, buf);
//     auto *enc_msg = reinterpret_cast<unsigned char *>(buf.data());
//     std::string encoded = base64_encode(enc_msg, buf.size());
//     event_info["img_data"] = encoded.c_str();
//     event_info["time"] = DatetimeToString();

//     json result;
//     std::ostringstream oss_Sort;
//     std::ostringstream oss_Status;
//     oss_Sort << std::setw(2) << std::setfill('0') << event_sort;
//     oss_Status << std::setw(4) << std::setfill('0') << event_status;
//     result = json{{"event_sort", oss_Sort.str()},\
//                   {"num", to_string(event_num)},\
//                   {"status",oss_Status.str()},\
//                   {"in_num",to_string(event_inNum)},\
//                   {"out_num",to_string(event_outNum)},\
//                   {"reserve", ""}};
//     event_info["result"].push_back(result);
// }

// void CreatEventJson(json& event_info,cv::Mat image,string taskId,Analysis4Rules rule)
// {
//     event_info["task_id"] = taskId;
//     std::vector<uchar> buf;
//     cv::imencode(".jpg", image, buf);
//     auto *enc_msg = reinterpret_cast<unsigned char *>(buf.data());
//     std::string encoded = base64_encode(enc_msg, buf.size());
//     event_info["img_data"] = encoded.c_str();
//     event_info["time"] = DatetimeToString();

//     json result;
//     std::ostringstream oss_Sort;
//     std::ostringstream oss_Status;
//     oss_Sort << std::setw(2) << std::setfill('0') << rule.event_sort;
//     oss_Status << std::setw(4) << std::setfill('0') << rule.ieventStatus;
//     result = json{{"event_sort", oss_Sort.str()},\
//                   {"num", to_string(rule.ieventNum)},\
//                   {"status",oss_Status.str()},\
//                   {"in_num",to_string(rule.ieventInNum)},\
//                   {"out_num",to_string(rule.ieventOutNum)},\
//                   {"reserve", ""}};
//     event_info["result"].push_back(result);
// }

// void ThreadPost(PostData postData)
// {
//     try {
//         // Code that may throw std::bad_alloc
//         // ...
//         LOGI("PostEvent ThreadPost Start!","");
//         // cout<<"ThreadPost start!"<<endl;
//         string post_url = postData.m_result_ip;
//         LOGI("PostEvent ThreadPost URL:",post_url);
//         // std::cout << "post_url: "<< postData.m_result_ip<< std::endl;
//         // std::cout << "sent_msg: " << postData.retJson << std::endl;

//         CPostData post;
//         post.SetPostMsgDataUrl(post_url.c_str(), 5000);
//         post.SetDebug(postData.is_debug);
//         post.PostMsgData(postData.retJson);
//     } catch (const std::bad_alloc& e) 
//     {
//         std::cerr << "Caught std::bad_alloc: " << e.what() << std::endl;
//         // Handle the exception gracefully, free resources, and possibly exit the program
//     }

//     return 0;
// }

// void PostMessage(string url,json event_info)
// {
//     PostData postdata;
//     postdata.is_debug = 1;
//     postdata.m_result_ip = url;
//     postdata.retJson = event_info.dump(2);

//     // cout<<"postData.is_debug:"<<postdata.is_debug<<endl;
//     // cout<<"postData.m_result_ip:"<<postdata.m_result_ip<<endl;
//     // cout<<"postData.m_result_port:"<<postdata.m_result_port<<endl;
//     // cout<<"postData.m_result_path:"<<postdata.m_result_path<<endl;
//     // cout<<"postData.retJson:"<<postdata.retJson<<endl;

//     std::thread thread(ThreadPost,postdata);
//     thread.detach();
// }
