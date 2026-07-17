#pragma once
#include <string>
#include <ctime>
#include <opencv2/opencv.hpp>
#include <vector>
// #include "acl/acl.h"
// #include "acl/acl_mdl.h"  // 包含 aclmdlDataset 的完整定义
#ifndef __BASETYPE__
#define __BASETYPE__

#include "../modules/bmutility/ffmpeg_global.h"
extern "C" {
    #include <libswscale/swscale.h>  // 关键头文件
    #include <libavutil/imgutils.h>
    }


#include "json.hpp"

#define MAX_ROI_NUM_OF_CLASS 100
using namespace std;
using json = nlohmann::json;

#define DATABUFSIZE (1920*1080*3)

namespace bds
{
	typedef struct BoundingBox
	{
		float conf;
		int class_id;
		char label[64];
		cv::Rect2f bbox;
	} BoundingBox;

	typedef struct TrackingBox
	{
		unsigned id;
		unsigned frame_count;
		BoundingBox tbox;
	} TrackingBox;
	
	typedef struct CounterBox
	{
		unsigned int max_stay_count;
		unsigned int max_lost_count;
		unsigned int init_pos;
		unsigned int curr_pos;
		unsigned int repeat_count;
		char init_dir;
		char curr_dir;
		int pass_status;
		TrackingBox cbox;
	}CounterBox;

	typedef struct BoxPoint_S
	{
		long id;
		float left;
		float top;
		float right;
		float bottom;
		float score;
		int outflags;
		int line_num;
	}BoxPoint;

	typedef struct Direction_s 
	{
		int in_num;
		int out_num;
		BoxPoint retbox[MAX_ROI_NUM_OF_CLASS];
	}DirectionNum;

	typedef struct personTrack
	{
		std::vector<float> ratio;
		std::vector<float> mean;
		unsigned long max_lost_count;
		bool is_lost;
		unsigned long event;
		BoundingBox bbox;
	}personTrack;


	typedef struct PicDesc {
		std::string picName;
		int width;
		int height;
	} PicDesc;


	struct ImageDesc {
		uint32_t img_width = 0;
		uint32_t img_height = 0;
		int32_t size = 0;
		std::string input_path = "";
		std::shared_ptr<u_int8_t> data;
	  };


	  struct Rect {
		uint32_t ltX = 0;
		uint32_t ltY = 0;
		uint32_t rbX = 0;
		uint32_t rbY = 0;
	};
	
	struct BBox {
		Rect rect;
		float score;
		uint32_t cls;
	};
	
	
	typedef enum Result {
		SUCCESS = 0,
		FAILED = 1
	} Result;


	//code by ZhGX 2024.01.02
	typedef struct Points
	{
		vector<cv::Point> points;
		vector<cv::Point> line;
		vector<cv::Point> direction;
	}Points;

	// typedef struct ObjectBoxes
	// {
	// 	vector<BoundingBox> personcar_objbox;
	// 	vector<BoundingBox> belt_objbox;
	// 	vector<BoundingBox> fire_objbox;
	// }Object_Boxes;

	typedef struct AnalysisRules
	{
		int iNohelmet_Num;
		int iCheckTime;
		int iFilterTime;
		int ieventNum;
		int ieventStatus;
		int ieventInNum;
		int ieventOutNum;
		cv::Point2f line[2];
		cv::Point2f direction;
		bool iscalScale;
		string reserve;
		int event_sort;
		int threshold;
		int event_check_duration;
		int event_filter_interval;
		vector<Points> detect_areas;
		string private_data;
		string device_id;
		string camera_id;

		bool mp4Activate;
		bool mp4Finshed;
		string task_id;

		//char imageName[128] = {0}; //报警图片的名称
		char imageName[128];

		void* resnetPtr; //分类网络初始化

		//algo param  为了保证每一路配置都相对独立 所以下发任务中的特殊参数需要用全局变量来存储
		void *m_personSort;  //跟踪所需的算法结构，暂不考虑一个分析规则中有多种需要跟踪的算法，比如同时配跌倒、睡岗
		void *m_personCounter;
        map<unsigned long, struct bds::personTrack> m_personTrack;	
	    
		vector<float> vec_mean_val; //甲烷传感器
        vector<cv::Mat> waitForProcessFire; //火焰检测

		time_t last_move_time; //摄像头移动 1h报一次
    	cv::Mat preframe;

	}AnalysisRules;

	typedef struct AnalysisRules_task
	{
		vector<AnalysisRules> analysis_rules; //very important
		string task_id;
		string stream_url;
		string private_data;
		string device_id;
		string camera_id;
		int enable_osd;
	}AnalysisRules_task;

	typedef struct video_stream_pic_s 
	{
		unsigned char data[DATABUFSIZE];
		int size;
		int written;
	}video_stream_pic;

	// typedef struct event_message
	// {
	// 	int iCameraOcclusion;
	// 	int iCameraMove;

	// 	int iPersonIntrude;
	// 	int iPersonSum;
	// 	int iPersonSleep;
	// 	int iPersonDown;

	// 	int iCarIntrude;
	// 	int iCarSum;
	// 	int iCarStop;

	// 	int iRoomEmpty;

	// 	int iFire;
	// 	int iSmoke;

	// 	int iWorkerHelmet;
	// 	int iWoekerClothes;

	// 	int iBeltRunStatus;
	// 	int iBeltBias;
	// 	int iBeltTear;
	// 	int iBeltPile;
	// 	int iBeltForeign;
	// }EventMesg;
	//code by ZhGX 2024.01.02
	typedef struct AttrData
	{	
		string behaviorBeginTime;
		string behaviorEndTime;
		int event_sort;
	}AttrData;

	typedef struct ImgPart
	{
		int left_x;
		int left_y;
		int width;
		int high;
	}ImgPart;

	typedef struct EventResult
	{
		AttrData attr_data;
		vector<ImgPart> img_part_list;
	}EventResult;

	typedef struct PostData
	{
		string m_result_ip;
    	string m_result_port;
		string m_result_path;
		bool is_debug;
		string retJson;
	}PostData;

	typedef struct SysConfig
	{
		int frame_skip;
		int person_idx;
		int max_frame_error;
		unsigned int max_track_num;
		int is_debug;
		int is_parking;
		int is_pedestrain;
		int is_retrograde;
		int is_jam;
		int is_fog;
		int algo_type;
		int area_enable;
		double class1_thresh;
		double class2_thresh;
		int print_infertime;
		string save_folder;
		double park_similar_value;
		double park_prob_thresh;
		double park_var_thresh;
		unsigned int park_delay_update;
		int park_congst_delay;
		unsigned int pedest_delay;
		int pedest_lost_value;
		double pedest_similar_value;
		unsigned int pedest_post_delay;
		unsigned int post_delay;
		cv::Size2i min_box_size;
	}SysConfig;
	
	typedef struct FallDown
	{
		vector<float> ratio;// h/w
		unsigned long max_lost_count;
		bool is_lost;
		BoundingBox bbox;
	}FallDown;

	typedef struct FogData
	{
		int density;
		int visMin;
		int visMax;
	}FogData;
} // namespace bds


#endif // !__BASETYPE__
