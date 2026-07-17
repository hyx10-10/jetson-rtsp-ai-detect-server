#include "worker.h"

void OneCardInferApp::init(int thread_id)
{
    // LOGI("thread_id:",thread_id);
    // //初始化ffmpeg的对象，以便于后续推流调用
    // LOGI("thread_id:",thread_id);
    m_ffmpeg_outputer = new bm::FfmpegOutputer();   //无需变动；
    //LOGI("thread_id:",thread_id);
   
    AppStatis appStatis(1);  //查看管理任务运行状态的对象；
    int dev_id_ = 0;
   
    //一改其编码为ffmpeg方式，这个函数用于初始化解码器和解码推流；
  
    std::shared_ptr<CVEncoder> encoder = std::make_shared<CVEncoder>(20 /(1), 1280, 720, thread_id, m_ffmpeg_outputer, &appStatis);
    
    
    bm::MediaParam param;
    param.draw_thread_num = 1;
    param.draw_queue_size = 16;
    param.stitch_thread_num = 1;
    param.stitch_queue_size = 16;
    param.encode_thread_num = 1;//6
    param.encode_queue_size = 16;//12
    param.m_thread_id = thread_id;

    m_media_pipeline.init(
        param, encoder, m_analysis_rules,
        bm::FrameInfo::FrameInfoDestroyFn,
        bm::FrameInfo::FrameInfoDestroyFn,
        bm::FrameBaseInfo::FrameBaseInfoDestroyFn
    );
        
    int class_num = 7;
    std::vector<std::string> label =
    {
        "人",
        "车",
        "车",
        "车",
        "未戴安全帽",
        "安全帽",
        "安全帽",
    };

    //set Device
    int gpu_id = 0;
    int gpuCount = 0;
     
    cudaGetDeviceCount(&gpuCount);
 
    gpu_id = m_task_index%gpuCount;
    cout<<std::dec<<"*******************m_task_index:"<<m_task_index<<"*******************"<<endl;

    //char* model_path = "../model/xjtu.om"; //310p3模型；
    const char* model_path = "../model/yolov5s6_7class.engine";
    m_detector = std::make_shared<YoloV5>(model_path,class_num,thread_id);

    m_detector->InitResource(model_path);  //初始化资源，包括模型加载，上下文创建；
    float obj_threshold = 0.2;
    float nms_threshold = 0.4;
    float class_threshold = 0.3;
    m_detector->set_cls(class_threshold);  
    m_detector->set_obj(obj_threshold);     //设置检测置信度；
    m_detector->set_nms(nms_threshold);     //
    m_detector->set_next_inference_pipe(&m_media_pipeline); // 设置推理管道，即检测器的输出结果将传递到媒体管道。
    // set detector delegator
    setDetectorDelegate(m_detector);
}

void OneCardInferApp::algoParamInit()
{
    for(auto& rule:m_analysis_rules)
    {
        rule.m_personSort = new srt::CSort();
        rule.m_personCounter = new oc::CObjectCounter();
        // rule.vec_mean_val.resize(100, 0.0);
        // rule.waitForProcessFire.resize(10); //火焰检测
        rule.last_move_time = std::time(nullptr);
        //it->preframe 
    }
}

void OneCardInferApp::Work(void *)
{
    algoParamInit();
    int deviceCount = 2;
    m_dev_id = (m_task_index % deviceCount); // 设备ID从0开始
    init(m_dev_id); //将设备id传递给解码器；
   
    bool enable_outputer = false;
    //设置推理参数  图像预处理、推理和后处理的线程数以及控制追踪的参数
    bm::DetectorParam param;
    int cpu_num = std::thread::hardware_concurrency();
    
    int tpu_num = 1;
    param.preprocess_thread_num = 4;//cpu_num;
    param.preprocess_queue_size = 16;//16;//std::max(m_channel_num, 4);
    param.inference_thread_num = tpu_num;
    param.inference_queue_size = 16;//m_channel_num;
    param.postprocess_thread_num = 4;//cpu_num;
    param.postprocess_queue_size = 16;//m_channel_num;
    param.track_queue_size = 16;
    param.track_thread_num = 4;
    param.batch_num = m_max_batch;
    
  //  loadConfig(param, config);

    m_inferPipe.init(param, m_detectorDelegate,
                     bm::FrameBaseInfo::FrameBaseInfoDestroyFn,
                     bm::FrameInfo::FrameInfoDestroyFn,
                     bm::FrameInfo::FrameInfoDestroyFn,
                     bm::FrameInfo::FrameInfoDestroyFn);

    int ch = m_task_index;// m_channel_start;
    m_pchan = std::make_shared<TChannel>();
    m_pchan->decoder = new bm::StreamDecoder(ch);//初始化解码对象；
    m_pchan->outputer = m_ffmpeg_outputer;//new bm::FfmpegOutputer();   //设置将编码对象
    m_pchan->channel_id = ch;

    TChannelPtr pchan = m_pchan;//此时这pchan就是集所有解码编码对象的管理者通过这个pchan可以访问到对应的编解码实例
    std::string media_file;
    AVDictionary *opts = NULL;
    av_dict_set_int(&opts, "ascend_idx", m_dev_id, 0);
    // av_dict_set(&opts, "output_format", "101", 18);
    av_dict_set(&opts, "output_format", "101", 0);
    av_dict_set_int(&opts, "zero_copy", 0, 0);
    av_dict_set(&opts, "extra_frame_buffer_num", "2", 0);
    // av_dict_set(&opts, "extra_frame_buffer_num", "6", 0);
    //av_dict_set_int(&opts, "device_id", m_dev_id, 0);
    av_dict_set_int(&opts, "device_id", m_dev_id, 0);
    av_dict_set_int(&opts, "channel_id", ch, 0);

    // 解码器的回调函数，当打开流时会调用。它会检查是否已配置输出器，并根据条件设置 RTSP 流地址 并打开输出流。
    m_pchan->decoder->set_avformat_opend_callback([this, pchan](AVFormatContext *ifmt) {
    if (m_pchan->outputer) {
        cout<<"m_task_index:"<<m_task_index<<endl;
        if(m_task_index <= 12)
        { 
            m_analysis_status = 0;
            std::string resRtspUrl="rtsp://" + m_result_ip + ":8554/h264/stream/" + m_taskId;
            LOGI("resRtspUrl::  ",resRtspUrl);
            m_pchan->outputer->OpenOutputStream(resRtspUrl, ifmt);
        }
    }
    });
    // 当流关闭时，调用该函数关闭输出流。
    m_pchan->decoder->set_avformat_closed_callback([this, pchan]() {
        if (m_pchan->outputer ) 
            if(m_task_index <= 12)
            m_pchan->outputer->CloseOutputStream();
    });
    
    m_pchan->decoder->open_stream(m_stream_url, true, opts);  //打开流
    av_dict_free(&opts);

    //解码的对应回调函数，传回解码后的图像，发送给推理管道；
    m_pchan->decoder->set_decoded_frame_callback([this, pchan, ch](const AVPacket* pkt, const AVFrame *frame) {         
        if(!m_is_task_finish)
        {
            int frame_seq = m_pchan->seq++;
            if (m_skipN > 0) {
                if (frame_seq % (m_skipN + 1) != 0) {
                    return;
                }
            }
            if(m_pchan->seq > 100000)
                m_pchan->seq = 0;
           
            bm::FrameBaseInfo fbi;
            cv::Mat output_mat;
        
            if (frame->format == AV_PIX_FMT_YUV420P) {
                int width = frame->width;
                int height = frame->height;
                
                // 使用FFmpeg的sws_scale（跨平台）
                if (output_mat.empty()) {
                    // 检查是否需要重新创建转换上下文
                    if (!m_sws_ctx || 
                        m_sws_ctx_width != width || 
                        m_sws_ctx_height != height) {
                        
                        if (m_sws_ctx) {
                            sws_freeContext(m_sws_ctx);
                            m_sws_ctx = nullptr;
                        }
                        
                        m_sws_ctx = sws_getContext(
                            width, height, AV_PIX_FMT_YUV420P,
                            width, height, AV_PIX_FMT_BGR24,
                            SWS_BILINEAR | SWS_ACCURATE_RND,
                            nullptr, nullptr, nullptr
                        );
                        
                        m_sws_ctx_width = width;
                        m_sws_ctx_height = height;
                        
                        if (!m_sws_ctx) {
                            std::cerr << "Failed to create SwsContext" << std::endl;
                            return;
                        }
                    }
                    
                    // 创建输出Mat
                    output_mat.create(height, width, CV_8UC3);
                    
                    // 设置目标指针
                    uint8_t* dst_data[1] = { output_mat.data };
                    int dst_linesize[1] = { static_cast<int>(output_mat.step) };
                    
                    // 执行转换
                    int ret = sws_scale(
                        m_sws_ctx,
                        frame->data, frame->linesize,
                        0, height,
                        dst_data, dst_linesize
                    );
                    
                    if (ret != height) {
                        std::cerr << "sws_scale failed: " << ret << std::endl;
                        output_mat.release();
                    }
                }
                
                // 调试：保存第一帧
                static bool first_frame = true;
                if (first_frame) {
                    cv::imwrite("debug_frame.jpg", output_mat);
                    first_frame = false;
                    std::cout << "Debug frame saved as debug_frame.jpg" << std::endl;
                }
            }

            fbi.original = output_mat.clone();
            fbi.seq = std::stoi(m_taskId);
            fbi.chan_id = m_task_index;//ch;
            
#if 0        
            static int fff = 0;
            std::string filename = "/home/nvidia/ai/jpg1/jpg_" + std::to_string(fff) + ".jpg";
            cv::imwrite(filename.c_str(), output_mat);
            fff++;
#endif

            m_inferPipe.push_frame(&fbi);
            //m_inferPipe.push_frame(fbi);
            output_mat.release();

            stream_status = 0;              
        }
    });
           
    m_chans[ch] = m_pchan;
   
    try
    { 
        while (!m_is_task_finish)
        {
            m_status = 0;
            stream_status = 1;
            task_state_check_point();
            sleep(1);
        } 
    }catch(TaskStateCancel* e)
    {
        (void)e;
        LOGE("Be canceled task id :", get_task_id());
        m_status = 1;
    }

    LOGI("Be finished task id :", get_task_id());  

    m_status = 1;
    m_threadEvent_finish = true;  //等待所有的线程释放完 再销毁资源

}

void OneCardInferApp::destroyWork()
{
    
    std::cout <<"=====destroyWork======"<< std::endl;

    auto t_start = std::chrono::steady_clock::now();

    std::vector <AnalysisRules>::iterator ite;
    for(ite = m_analysis_rules.begin();ite != m_analysis_rules.end();ite++)
    {
        std::cout <<"=====destroyWork======1"<< std::endl;
        if(ite->m_personSort != nullptr)
        {
            std::cout <<"=====destroyWork======2"<< std::endl;
            delete ite->m_personSort;
            std::cout <<"=====destroyWork======3"<< std::endl;
            ite->m_personSort = nullptr;

        }
        if(ite->m_personCounter != nullptr)
        {
            std::cout <<"=====destroyWork======4"<< std::endl;
            delete ite->m_personCounter;
            std::cout <<"=====destroyWork======5"<< std::endl;
            ite->m_personCounter = nullptr;
        }
        std::cout <<"=====destroyWork======6"<< std::endl;
        ite->m_personTrack.clear();
    }
    
    auto t_end = std::chrono::steady_clock::now();
    std::cout << "Step1 duration: " << std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count() << " ms" << std::endl;

    m_inferPipe.workpool_stop();
    cout<<"destroy_Work step3!"<<endl;
    m_media_pipeline.workpool_stop();
    cout<<"destroy_Work step4!"<<endl;
    m_pchan->decoder->close_stream(0);
    cout<<"destroy_Work step5!"<<endl;
    m_pchan->outputer->CloseOutputStream();
    cout<<"destroy_Work step6!"<<endl;    
    delete m_pchan->decoder;
    delete m_pchan->outputer;
}
