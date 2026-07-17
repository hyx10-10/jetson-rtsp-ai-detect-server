#pragma once
#ifndef _CREATE_MESSAGE
#define _CREATE_MESSAGE
#include <pthread.h>
#include <iostream>
#include <cstring>
#include <opencv2/opencv.hpp>

#include <curl/curl.h>
#include <curl/easy.h>
#include <sstream>
#include "ylog.h"
#include "./utils.h"
#include "../../common/basetype.h"


using namespace std;

typedef struct post_Msg{
    bds::AnalysisRules *rule;
    cv::Mat frame;
    int iEventCount;
    char imageName[128];
    char filelabel[64];
    int isVideo;
    vector<bds::BoundingBox> ret_boxes;
    char ctime[128];  // 新增时间戳存储字段
    char save_imageName[128];
}postMsg_t;


typedef struct cfg_buf_s
{
    //coal mine info
    char nubmer[128];
	char type[128];
    int voChn;
    char cameraid[128];
    char codeformat[128];
	char rtsp[128];
	char algo[128];
    
    int algoMark_1;//标记算法是否启用
    int algoMark_2;
    int algoMark_3;
    int algoMark_4;
    int algoMark_5;
    int algoMark_6;

    int algo_isOcclusion;
    int algo_isMove;
    double threshold;
    float threshold1;
    float threshold2;
    int enable;
	int sendtime1;
    int sendtime2;
	int timemode;
	int eventmode;
}cfg_buf_t;

typedef struct urlbuf_s
{
	char serverurl[128];
    // char serverurl[128];

	char hearturl[128];
}urlbuf_t;

typedef struct msg_s
{
    char filename[128];
    int cameraMove;
    int cameraOcclusion;
    int personErr;
    int personCount;
    int personIntrudeCount;
    int carCount;//车辆数量
    int carIntrudeCount;//入侵车辆数量
    int helmetCount;//未带安全帽人数
    int uniformCount;//未穿工作服人数
    int personSleep;//
    int personLeave;
    int personFallDown;
    int personSmokingCount;
    // int personGather;
    int ch4; //甲烷传感器
    int winchUp; //绞车提升识别
    int drillPipeIn;//打钻计数 
    int drillPipeOut;//退钻计数  
    int personHelp;//人员呼救
    int inPerson;
    int outPerson;
    int inCar;
    int outCar;
    int inOutPersonCount;
    int beltMove;//
    int coalVideo;//
    int beltTear;
    int foreign;
    int coalFlowRate;
    int beltRunningStatus;
    int fire;
    int off;
    int isOcclusion;
    int isMoveangle;
    int pipeCount;
}msg_t;

typedef struct msg_Gbuf{
	int voChn;
    int written;
    msg_t msg;
}MSG_BUF;

// cfg_buf_t m_cfgbuf;
// urlbuf_t m_urlbuf;
// msg_t m_message;
// MSG_BUF *msg_shmbuf;

// static urlbuf_t m_urlbuf;
// static cfg_buf_t m_cfgbuf;
// static msg_t m_message;
// MSG_BUF *msg_shmbuf;

int getDataTime(char psDataTime[64],int flag);

int fileCopy(char *src,char *dst);

void create_send_pthread(char* algo,char *filelabel,char *imageName,int iEventCount,int isVideo);    
void create_send_pthread(cv::Mat frame,char* algo,char *filelabel,char *imageName,int iEventCount,int isVideo);

void create_send_pthread(bds::AnalysisRules *rules,cv::Mat frame,char *filelabel,vector<bds::BoundingBox> res_boxes,int isVideo);
void create_send_pthread_mp4(bds::AnalysisRules *rules,cv::Mat frame,char *filelabel,vector<bds::BoundingBox> res_boxes,int isVideo);
// void *sendMessageToServerThread(void *value);
// void *sendMessageToServerThread(void *value);
void send_file_Message(char *serverurl,char *filelabel,char *filename,int itypeflag);

void save_jpg_to_stream(cfg_buf_t cfgbuf,char *filename);

#endif