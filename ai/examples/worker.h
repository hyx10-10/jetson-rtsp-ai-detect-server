//===----------------------------------------------------------------------===//
//
// Copyright (C) 2022 Sophgo Technologies Inc.  All rights reserved.
//
// SOPHON-PIPELINE is licensed under the 2-Clause BSD License except for the
// third-party components.
//
//===----------------------------------------------------------------------===//

#ifndef SOPHON_PIPELINE_WORKER_H
#define SOPHON_PIPELINE_WORKER_H
#include <sys/sem.h>
#include <sys/shm.h>
#include "../modules/bmutility/bmutility.h"
#include "inference3.h"
#include "configuration.h"
#include "yolov5s.h"
#include "encoder.h"
#include "basetask.h"
#include "rtsp/Live555RtspServer.h"
#include "stitch.h"
#include <opencv2/opencv.hpp>
#include "basetype.h"
#include "ylog.h"
#include "./tracker/CSort.h"
#include "./tracker/CObjectCounter.h"
// #include "../videostream/videostream.h"
#include <libswscale/swscale.h>

struct TChannel: public bm::NoCopyable {
    int channel_id;
    uint64_t seq;
    bm::StreamDecoder *decoder;
    bm::FfmpegOutputer *outputer;
    TChannel():channel_id(0), seq(1), decoder(nullptr) {
        outputer = nullptr;
        std::cout << "TChannel(chan_id=" << channel_id << ") dtor" <<std::endl;
    }

    ~TChannel() {
        std::cout << "~TChannel(chan_id=" << channel_id << ") dtor" <<std::endl;
    }
};
using TChannelPtr = std::shared_ptr<TChannel>;

class OneCardInferApp:public BaseTask
{

   // bm::VideoUIAppPtr m_guiReceiver;
    std::shared_ptr<bm::DetectorDelegate<bm::FrameBaseInfo, bm::FrameInfo>> m_detectorDelegate;
    TChannelPtr m_pchan;
    //bm::BMNNContextPtr m_bmctx;
    bm::TimerQueuePtr m_timeQueue;
    int m_channel_start;
    int m_channel_num;
    srt::CSort *m_personSort;/* = new srt::CSort();  */ //::Sort();
    int m_task_index;
    string m_device_id;
    string m_camera_id;
    int m_enable_osd;
    int m_status;
    int m_analysis_status;
    int m_dev_id;
    string m_taskId;
    string m_stream_url;
    string m_private_data;
    
    string m_result_ip;
    string m_result_port;
    string m_result_path;
    string m_licence_ip;
    string m_licence_port;
   
    int m_person_idx;
    int m_helmet_idx;
    int m_smoking_idx;
    int m_fire_idx;
    int m_mask_idx;
    int scale;
    bool m_is_task_finish;
   
   
    int m_iFlag_fire;
    int m_iFlag_belt;

    int m_skipN;
    std::string m_output_url;
    int m_max_batch;

    std::string m_keyname;
    bool m_threadEvent_finish;
    bool m_calScale;

    int m_sws_ctx_width;     // 当前转换上下文的宽度
    int m_sws_ctx_height;    // 当前转换上下文的高度

    bm::BMInferencePipe<bm::FrameBaseInfo, bm::FrameInfo> m_inferPipe;
    std::map<int, TChannelPtr> m_chans;
    std::vector<std::string> m_urls;
    //bm_handle_t m_handle;
    bm::BMMediaPipeline<bm::FrameBaseInfo, bm::FrameInfo> m_media_pipeline;
    std::shared_ptr<YoloV5> m_detector;
    int m_thread_id;

    bm::FfmpegOutputer *m_ffmpeg_outputer;
    
    //用于管理推理的对象指针；
    std::shared_ptr<YoloV5> m_bmctx;

    std::vector<Points> m_detectareas;
    std::mutex m_mutex_rules;

    // VideoStream* m_videostream;
protected:
    void startThreadEvent(); 
    void endThreadEvent();
    void ThreadEvent(void *value);
    void algoParamInit();
public:
    std::vector <AnalysisRules> m_analysis_rules;
    int stream_status; 
    SwsContext* m_sws_ctx = nullptr;
    OneCardInferApp()
    {
        m_task_index = 0;
        m_calScale = false;
        m_is_task_finish = false;
        m_threadEvent_finish = false;
       
        m_result_ip = "127.0.0.1";
        m_result_port = "9000";
        m_result_path = "/api/vias/v1/callback/result";
        
        m_person_idx = 0;
        
        m_helmet_idx = 1;
        m_smoking_idx = 4;
        m_fire_idx = 5;
        m_mask_idx = 6;

        stream_status = 1;
        m_status = 1;
        m_analysis_status = 1;


        scale = 1;
        //m_guiReceiver = gui;
      //  m_dev_id = m_bmctx->dev_id();
     //   m_timeQueue = tq;
        m_channel_start = 0;
        m_skipN = 2;
        //m_output_url = output_url;
        m_max_batch = 1;
        
    }

    ~OneCardInferApp()
    {
        std::cout << cv::format("OneCardInfoApp (devid=%d) dtor", m_dev_id) <<std::endl;
    }

    void setDetectorDelegate(std::shared_ptr<bm::DetectorDelegate<bm::FrameBaseInfo, bm::FrameInfo>> delegate){
        m_detectorDelegate = delegate;
    }

  //  void start(const std::vector<std::string>& vct_urls, Config& config);
    void destroyWork();
    void Work(void *) override;
    void init(int dev_id);
    void set_dev_id(int dev_id)
    {
        m_thread_id = dev_id;
    }
    void set_task_id(const std::string tid)
	{
		m_taskId = tid;
	}
    std::string get_task_id(void)
	{
		return m_taskId;
		// return std::to_string(m_task_index);
	}
    // void wait_for_task_finish(void)
    // {
    //     while(1)
    //     {
    //         std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    //         if(m_threadEvent_finish)
    //             break;
    //     }
    //     cout<<"CWorker stop!"<<endl;
    //     std::cout << "task：" << get_task_id() << " was finished!!!" << std::endl;
    // }
    bool wait_for_task_finish(int max_wait_ms = 5000)
    {
        int waited = 0;
        while (waited < max_wait_ms)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (m_threadEvent_finish)
                return true;
            waited += 100;
        }
        std::cerr << "[Warning] wait_for_task_finish timeout, task_id: " << get_task_id() << std::endl;
        return false;
    }


    void set_task_index(int index)
    {
        m_task_index = index;
    }
    void set_stream_url(string stream_url)
    {
        m_stream_url = stream_url;
    }


    void set_device_id(string device_id)
    {
        m_device_id = device_id;
    }
    void set_camera_id(string camera_id)
    {
        m_camera_id = camera_id;
    }
    void set_enable_osd(int enable_osd)
    {
        m_enable_osd = enable_osd;
    }
    void set_private_data(string private_data)
    {
        m_private_data = private_data;
    }
    
    void set_result_ip(string result_ip)
    {
        m_result_ip = result_ip;
    }
    void set_result_port(string result_port)
    {
        m_result_port = result_port;
    }
    void set_licence_ip(string licence_ip)
    {
        m_licence_ip = licence_ip;
    }
    void set_licence_port(string licence_port)
    {
        m_licence_port = licence_port;
    }
     void set_analysis_rules(AnalysisRules analysis_rules)
    {
        if(m_mutex_rules.try_lock())
        {
            m_analysis_rules.push_back(analysis_rules);
            m_mutex_rules.unlock();
        }    
    }
      void set_work_status(int status)
    {
        m_status = status;
    }
     void set_task_finish(bool task_finish)
    {
        m_is_task_finish = task_finish;
    }
    void set_calScale(bool flag)
    {
        m_calScale = flag;
    }
     int get_work_status(void)
    {
        return m_status;
    }
    int get_event_status(void)
    {
        return m_analysis_status;
    }
    int get_stream_status(void)
    {
        return stream_status;
    }
    std::string get_stream_url(void)
    {
        return m_stream_url;
    }
    std::string get_private_data(void)
    {
        return m_private_data;
    }
    std::string get_device_id(void)
    {
        return m_device_id;
    }
    std::string get_camera_id(void)
    {
        return m_camera_id;
    }
    int get_enable_osd(void)
    {
        return m_enable_osd;
    }
    void clear_analysis_rules()
    {
        if(m_mutex_rules.try_lock())
        {
            m_analysis_rules.clear();
            m_analysis_rules.shrink_to_fit();
            m_mutex_rules.unlock();
        }  
    }
    
    //根据对应的规则设置不同处理下的线程数量和队列大小
    inline void loadConfig(bm::DetectorParam& param, Config& config) {
        SConcurrencyConfig cfg;
        if (config.get_phrase_config("preprocess", cfg)){
            param.preprocess_thread_num    = cfg.thread_num;
            param.preprocess_queue_size    = cfg.queue_size;
        }
        if (config.get_phrase_config("inference", cfg)){
            param.inference_thread_num    = cfg.thread_num;
            param.inference_queue_size    = cfg.queue_size;
        }
        if (config.get_phrase_config("postprocess", cfg)){
            param.postprocess_thread_num    = cfg.thread_num;
            param.postprocess_queue_size    = cfg.queue_size;
        }
    }

    //将avframe转换为mat格式；并缩放图片   NewAddFunction
    cv::Mat avframe_to_mat(AVFrame* src_frame, int width, int height) 
    {
        cv::Mat rgbImage;
        // 1. 确定输入输出格式（示例：NV12 -> BGR24）
        enum AVPixelFormat src_pix_fmt = src_frame->format;
        enum AVPixelFormat dst_pix_fmt = AV_PIX_FMT_BGR24;
        // 2. 创建缩放上下文（首次调用时初始化，可缓存重复使用）
        static struct SwsContext* sws_ctx = nullptr;
        if (!sws_ctx) {
            sws_ctx = sws_getContext(
                src_frame->width, src_frame->height, src_pix_fmt,  // 输入尺寸和格式
                width, height, dst_pix_fmt,                        // 输出尺寸和格式
                SWS_BILINEAR, nullptr, nullptr, nullptr             // 缩放算法和参数
            );
            if (!sws_ctx) {
                fprintf(stderr, "Failed to create sws context\n");
                return rgbImage;
            }
        }
        // 3. 分配目标缓冲区（BGR24 格式：3 字节/像素，连续存储）
        int dst_buffer_size = av_image_get_buffer_size(dst_pix_fmt, width, height, 1);
        uint8_t* dst_buffer = (uint8_t*)av_malloc(dst_buffer_size);
        if (!dst_buffer) {
            fprintf(stderr, "Failed to allocate destination buffer\n");
            return rgbImage;
        }
    
        // 4. 准备目标数据指针和行距
        uint8_t* dst_data[4] = {dst_buffer, nullptr, nullptr, nullptr};
        int dst_linesize[4] = {width * 3, 0, 0, 0};  // BGR24 每行数据大小（3 字节/像素）
    
        // 5. 执行缩放和格式转换
        sws_scale(sws_ctx, 
                  src_frame->data, src_frame->linesize, 0, src_frame->height,
                  dst_data, dst_linesize);
    
        rgbImage = cv::Mat(height, width, CV_8UC3, dst_buffer);
        // cout<<"收到一张图片回调函数"<<endl;
        // // 保存图像到 /data/ai 目录下
        // std::string savePath = "/data/ai/rgbImage.jpg";
        // bool saved = cv::imwrite(savePath, rgbImage);
        // 7. 释放临时缓冲区（注意：sws_ctx 可重复使用，无需每次释放）

        av_free(dst_buffer);
        return rgbImage;
    }


};

using OneCardInferAppPtr = std::shared_ptr<OneCardInferApp>;


#endif


