/*** 
 * @Author: YourName
 * @Date: 2024-05-31 17:14:55
 * @LastEditTime: 2024-09-09 09:24:52
 * @LastEditors: YourName
 * @Description: 
 * @FilePath: \video_stitch\examples\process.cpp
 * @版权声明
 */
#include "process.h"
// #include "EventProcess.h"

#include "./algofuncs/EventPerson.h"
#include "./algofuncs/EventVehicle.h"
#include "./algofuncs/EventBelt.h"
#include "./algofuncs/EventEquipment.h"
#include "./algofuncs/EventDevice.h"
typedef struct Threshold_S
{
    int threshold;
    int eventsort;
}threshold_s;
    
void Process(vector<AnalysisRules> *analysis_rules,cv::Mat frame,std::vector<bds::BoundingBox> &obj_boxes,vector<BoundingBox> &res_boxes)
{
    PersonEvent pe;
    VehicleEvent ve;
    EquipmentEvent eqe;
    BeltEvent be;
    DeviceEvent de;

    for(auto& rule:*analysis_rules)
    {    
        switch (rule.event_sort)
        {   
            case 1:     // 摄像头在线、离线检测信息
                
                break;
            case 2:     // 摄像头移动遮挡检测
                eqe.cameraOcclusion(frame, &rule, res_boxes);  
                eqe.cameraMove(frame,&rule, res_boxes);       
                break;
            case 3:     // 未戴安全帽检测
                pe.HelmetMonitor(frame, &rule, obj_boxes, res_boxes); 
                break; 
            case 4:     // 未穿工服检测
                // pe.uniform(frame, &rule, obj_boxes, res_boxes);  
                break;
            case 5:     // 明火
                eqe.monitorFire(frame, &rule, obj_boxes, res_boxes);   
                break;
            case 6:     // 胶带机跑偏检测
                be.beltBias(frame, &rule, obj_boxes, res_boxes);       
                break;
            case 7:     // 胶带机堆煤检测
                be.beltPileCoal(frame, &rule, res_boxes);              
                break;
            case 8:     // 胶带机纵撕检测
                // be.beltTear(frame, &rule, obj_boxes, res_boxes); // ??? 
                break;
            case 9:     // 胶带机大块异物检测
                be.beltForeign(frame, &rule, obj_boxes, res_boxes);         
                break;

            case 10:    // 胶带机煤流量检测
                
                break;
            case 11:    // 胶带机运行状态检测
                be.beltRunStatus(frame, &rule, res_boxes);                 
                break;           
            case 12:    // 人员入侵检测
                pe.PersonIntrude(frame, &rule, obj_boxes, res_boxes,"personRegion"); 
                break;   
            case 13:    // 车辆入侵检测
                ve.VehicleIntrude(frame, &rule, obj_boxes, res_boxes);
                break; 
            case 14:    // 区域人员计数
                pe.PersonAreaCount(frame, &rule, obj_boxes, res_boxes);  //区域统计 目标框 头
                break; 
            case 15:    // 进出人数统计
                pe.PersonInOutCount(frame, &rule, obj_boxes, res_boxes,"inOutPersonCount"); 
                break; 
            case 16:    // 人员睡岗检测
                pe.PersonSleep(frame, &rule, obj_boxes, res_boxes);
                break; 
            case 17:    // 人员脱岗检测
                pe.PersonLeave(frame, &rule, obj_boxes, res_boxes);  
                break; 
            case 18:    // 人员跌倒检测
                pe.PersonFalldown(frame, &rule, obj_boxes, res_boxes); // 移植
                break;
            case 19:    // 人员吸烟检测
                //pe.PersonSmoking(frame, &rule, obj_boxes, res_boxes);
                break; 
            case 20:    // 翻越皮带
                pe.PersonIntrude(frame, &rule, obj_boxes, res_boxes,"crossBelt"); 
                break; 
            case 21:    // 进出水仓
                pe.PersonInOutCount(frame, &rule, obj_boxes, res_boxes,"personWater");  
                break; 
            case 22:    // 进出破碎机
                pe.PersonInOutCount(frame, &rule, obj_boxes, res_boxes,"personKibbler");  
                break; 
            case 23:    // 行人不行车
                pe.personOrTraffic(frame, &rule, obj_boxes, res_boxes);  
                break; 
            case 24:    // 人员违规搭乘运煤车
                pe.personCoalTruck(frame, &rule, obj_boxes, res_boxes);
                break; 
            case 25:    // 未携带自救器
                pe.selfHelp(frame, &rule, obj_boxes, res_boxes,"slefHelp"); 
                break; 
            case 26:    // 人员聚集
                 pe.personGather(frame, &rule, obj_boxes, res_boxes); 
                break;
            case 27:    //人员呼救

                break;
            case 28:    //进出车辆统计
                ve.VehicleCount(frame, &rule, obj_boxes, res_boxes); 
                break;

            case 29:    // 断电闭锁

                break;
            case 30:    // 甲烷传感器遮挡
            case 31:    // 甲烷传感器挪动
            case 32:    //甲烷传感器有无
                de.ch4Sensor(frame, &rule, obj_boxes, res_boxes);  
                break;
            case 33:    // 绞车提升
                de.winchUp(frame, &rule, obj_boxes, res_boxes);  
                break; 
            case 34:    // 打钻进杆识别计数
                break;
            case 35:    // 打钻退杆识别计数

                break;
            case 36:    // 猴车违规携带物品
                pe.illegalCarry(frame, &rule, obj_boxes, res_boxes); //暂时没有该算法，只是把人标记出来
                break; 
            case 37:    // 掘进面未临时支护、自落、倾倒
                pe.illegalCarry(frame, &rule, obj_boxes, res_boxes);  //暂时没有该算法，只是把人标记出来
                break;
            case 38:    // 登高作业
                pe.PersonIntrude(frame, &rule, obj_boxes, res_boxes,"climbWork");
                break;
            case 39:    // 刮板机断链识别、缺刮板
               
                break; 
            case 40:    // 护帮板状态
                break;
            case 41:    // 敲帮问顶动作识别

                break;
            case 42:    // 警告牌识别
               
                break;
            case 43:    // 掘进机护罩状态
                break;
            case 50://beltPileCoal   //露天堆煤
                de.opencastCoal(frame, &rule, res_boxes);
                break;
            case 51://flyingDust     //扬尘检测
                de.flyingDust(frame, &rule, res_boxes);
                break; 
            default:
                break;
        }
    }
}
