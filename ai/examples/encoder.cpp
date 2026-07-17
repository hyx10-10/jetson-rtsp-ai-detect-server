//===----------------------------------------------------------------------===//
//
// Copyright (C) 2022 Sophgo Technologies Inc.  All rights reserved.
//
// SOPHON-PIPELINE is licensed under the 2-Clause BSD License except for the
// third-party components.
//
//===----------------------------------------------------------------------===//

#include <iostream>
#include <queue>
#include "encoder.h"
#include "rtsp/Live555RtspServer.h"
#include "make_unique.hpp"
#include <atomic>  // 仅用于PTS计数器
#include <algorithm>  // 用于排序数据包

std::queue<PktData>   g_queEncodeNal;
pthread_mutex_t  g_lockQueEncodeNal;

// 全局PTS计数器：确保每帧PTS严格递增（仅修改此处）
static std::atomic<int64_t> global_pts(0);

CVEncoder::CVEncoder(int fps, int w, int h, int card, bm::FfmpegOutputer* p_ffmpeg_rtsp, AppStatis* appStatis)
        : m_fps{fps},
          m_width{w},
          m_height{h},
          m_card{card},
          m_ffmpeg_rtsp{p_ffmpeg_rtsp},
          m_appstatis{appStatis},
          m_last_sent_dts(-1) {  // 新增：记录上一个发送的DTS

    std::cout << "CVEncoder  construct" << std::endl;
    save_mp4_index = 0;
    save_mp4_start = 0;

    m_writer = std::make_shared<cv::VideoWriter>();
    if(card <= 12)
    { 
       const AVCodec* codec = avcodec_find_encoder_by_name("h264_nvmpi");
        if (!codec) {
            std::cerr << "Failed to find encoder: h264_nvmpi" << std::endl;
            return;
        }

        m_codec_ctx = avcodec_alloc_context3(codec);
        if (!m_codec_ctx) {
            std::cerr << "Failed to allocate codec context." << std::endl;
            return;
        }

        m_codec_ctx->codec_id = AV_CODEC_ID_H264;
        m_codec_ctx->width = m_width;
        m_codec_ctx->height = m_height;
        m_codec_ctx->time_base = AVRational{1, m_fps};
        m_codec_ctx->framerate = AVRational{m_fps, 1};
        m_codec_ctx->gop_size = 15; // 设置 GOP 大小
        m_codec_ctx->max_b_frames = 0;
        m_codec_ctx->pix_fmt = AV_PIX_FMT_YUV420P;

        AVDictionary* opts = NULL;
        // av_dict_set_int(&opts, "device_id", m_card, 0);
        // av_dict_set_int(&opts, "channel_id", m_card, 0);
        // av_dict_set(&opts, "reorder", "0", 0); // 部分编码器用这个参数
        // av_dict_set(&opts, "no_reorder", "1", 0); // 另一种可能的参数名

        //av_dict_set(&opts, "bitrate", "4000000", 0); // 设置合理码率

        // 指定输出 buffer 空间
        av_dict_set(&opts, "output_buf_size", "8388608", 0); // 8MB

        if (avcodec_open2(m_codec_ctx, codec, &opts) < 0) {
            std::cerr << "Failed to open codec: h264_nvmpi" << std::endl;
            av_dict_free(&opts);
            avcodec_free_context(&m_codec_ctx);
            return;
        }
        av_dict_free(&opts);

        // 分配帧
        m_frame = av_frame_alloc();
        if (!m_frame) {
            std::cerr << "Failed to allocate frame." << std::endl;
            avcodec_free_context(&m_codec_ctx);
            return;
        }

        m_frame->width = m_width;
        m_frame->height = m_height;
        m_frame->format = AV_PIX_FMT_YUV420P;
        //分配帧数内存
        if (av_frame_get_buffer(m_frame,128) < 0) {
            std::cerr << "Failed to allocate frame buffer." << std::endl;
            av_frame_free(&m_frame);
            avcodec_free_context(&m_codec_ctx);
            return;
        }

        std::cout << "[CVEncoder] H.264 encoder (h264_ascend) initialized. Size: "
                << m_width << "x" << m_height << " @ " << m_fps << "fps." << std::endl;
    }
}

CVEncoder::~CVEncoder() {
    if (m_frame != nullptr) {
        av_frame_free(&m_frame);
    }

    avcodec_free_context(&m_codec_ctx);
    std::cout <<"destroy ~CVEncoder"<< std::endl;
}


int CVEncoder::encode(vector<AnalysisRules>* analysis_rules, std::vector<bm::FrameBaseInfo>& frames) {
    if (!m_codec_ctx) {
        std::cerr << "Codec context is not initialized." << std::endl;
        return -1;
    }

    if (frames.empty() || frames[0].cvimg.empty()) {
        std::cerr << "Empty frame!" << std::endl;
        return -1;
    }

    int ret = 0;
    static int frame_count = 0;
    AVPacket pkt;
    av_init_packet(&pkt);

    
    cv::Mat rgbimg = frames[0].cvimg.clone();
    if (rgbimg.empty()) {
        std::cerr << "Cloned image is empty." << std::endl;
        return -1;
    }

    // BGR 转 YUV420p
    cv::Mat yuvImg;
    cv::cvtColor(rgbimg, yuvImg, cv::COLOR_BGR2YUV_I420);
    int y_size = m_width * m_height;
    int uv_size = y_size / 4;

    // 分离 Y、U、V 平面
    cv::Mat y(m_height, m_width, CV_8UC1, yuvImg.data);
    cv::Mat u(m_height / 2, m_width / 2, CV_8UC1, yuvImg.data + y_size);
    cv::Mat v(m_height / 2, m_width / 2, CV_8UC1, yuvImg.data + y_size + uv_size);

    memcpy(m_frame->data[0], y.data, y_size);
    memcpy(m_frame->data[1], yuvImg.data + y_size, uv_size);
    memcpy(m_frame->data[2], yuvImg.data + y_size + uv_size, uv_size);

    rgbimg.release();
    yuvImg.release();

     // 1. 设置严格递增的PTS（核心修复）
    m_frame->pts = global_pts++;  // 每帧PTS+1，确保绝对单调

    // 2. 标记I帧（与gop_size=15匹配，确保播放器能解码）
    if (frame_count % 15 == 0) {
        m_frame->key_frame = 1;
        m_frame->pict_type = AV_PICTURE_TYPE_I;
    } else {
        m_frame->key_frame = 0;
        m_frame->pict_type = AV_PICTURE_TYPE_P;
    }

    
    // 编码发送帧
    static int encode_fail_count = 0;
    ret = avcodec_send_frame(m_codec_ctx, m_frame);
    if (ret < 0) {
        std::cerr << "Error sending frame to encoder. ret=" << ret << std::endl;
        encode_fail_count++;

        if (encode_fail_count > 10) {
            std::cerr << "Encoder failed too many times, restarting encoder..." << std::endl;
            //first_frame_time = steady_clock::now(); 
            avcodec_free_context(&m_codec_ctx);
            const AVCodec* codec = avcodec_find_encoder_by_name("h264");
            if (!codec) {
                std::cerr << "Cannot find encoder: h264_nvmpi" << std::endl;
                return -1;
            }
            cout<<"==============encoder finded!============="<<endl;
            m_codec_ctx = avcodec_alloc_context3(codec);
            if (!m_codec_ctx) {
                std::cerr << "Failed to allocate codec context." << std::endl;
                return -1;
            }

            m_codec_ctx->codec_id = AV_CODEC_ID_H264;
            m_codec_ctx->width = m_width;
            m_codec_ctx->height = m_height;
            m_codec_ctx->time_base = AVRational{1, m_fps};
            m_codec_ctx->framerate = AVRational{m_fps, 1};
            m_codec_ctx->gop_size = 15;
            m_codec_ctx->max_b_frames = 0;   //启用/关闭 b-frames
            m_codec_ctx->pix_fmt = AV_PIX_FMT_YUV420P;

            AVDictionary* opts = NULL;
            av_dict_set(&opts, "output_buf_size", "8388608", 0);
            // av_dict_set_int(&opts, "device_id", m_card, 0);
            // av_dict_set_int(&opts, "channel_id", m_card, 0);

            ret = avcodec_open2(m_codec_ctx, codec, &opts);
            av_dict_free(&opts);

            if (ret < 0) {
                std::cerr << "Failed to reopen encoder: " << ret << std::endl;
                return -1;
            }

            encode_fail_count = 0;
        }

        return -1;
    } else {
        encode_fail_count = 0;
    }

    while (true) {
        ret = avcodec_receive_packet(m_codec_ctx, &pkt);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
            break;
        } else if (ret < 0) {
            std::cerr << "Error receiving packet: " << ret << std::endl;
            break;
        }

        // 转换PTS/DTS到RTSP时间基准（保持原逻辑）
        AVRational enc_time_base = m_codec_ctx->time_base;
        AVRational rtsp_time_base = {1, 90000};
        pkt.pts = av_rescale_q_rnd(pkt.pts, enc_time_base, rtsp_time_base, AV_ROUND_UP);
        pkt.dts = av_rescale_q_rnd(pkt.dts, enc_time_base, rtsp_time_base, AV_ROUND_UP);

        // 1. 将数据包存入临时缓存
        AVPacket cloned_pkt;
        av_packet_ref(&cloned_pkt, &pkt); // 复制数据包（避免引用失效）
        m_pkt_cache.push_back(cloned_pkt);
        av_packet_unref(&pkt); // 释放原包
    }

    // 2. 对缓存的数据包按DTS排序
    std::sort(m_pkt_cache.begin(), m_pkt_cache.end(), 
        [](const AVPacket& a, const AVPacket& b) {
            return a.dts < b.dts; // 按DTS升序排列
        });

    // 3. 将排序后的包存入发送队列
    for (auto& pkt : m_pkt_cache) {
        m_pkt_queue.push(pkt);
    }
    m_pkt_cache.clear(); // 清空临时缓存

    // 4. 按DTS递增顺序发送（确保每个包的DTS > 上一个）
    while (!m_pkt_queue.empty()) {
        AVPacket& send_pkt = m_pkt_queue.front();
        if (send_pkt.dts > m_last_sent_dts) {
            // 发送符合条件的包
            saveMP4(analysis_rules, (uint8_t*)send_pkt.data, send_pkt.size);
            send_pkt.stream_index = 0;
            m_ffmpeg_rtsp->InputPacket(&send_pkt);
            m_last_sent_dts = send_pkt.dts; // 更新最后发送的DTS
            av_packet_unref(&send_pkt);
            m_pkt_queue.pop();
        } else {
            // 不符合条件的包暂存，等待后续处理
            break;
        }
    }
    frame_count++;
    return 0;
}


int CVEncoder::saveMP4(vector<AnalysisRules> *analysis_rules,uint8_t *data,int len) 
{
    //save mp4  
    for(auto& rule:*analysis_rules)
    { 
        // std::cout << "=========task_id: "<<rule.task_id << std::endl;
        if(rule.mp4Activate && !save_mp4_start)
        {
            std::cout << "=========save_mp4_start: "<<save_mp4_start << std::endl;
            save_mp4_start = 1;
            task_id = rule.task_id;
            break;
        }
    }
    if(save_mp4_start)
    {
        if(save_mp4_index == 0)
        {
            char h264Name[128] = {0};
            sprintf(h264Name,"%s%s%s","../alarm/.",task_id.c_str(),".h264");
            std::cout << "=========save h264Name path: "<<h264Name << std::endl;
            ph264File = fopen(h264Name,"wb");
            if(ph264File == NULL)
            {
                LOGE1("can't open h264Name!\n");
            }else
            {
                LOGI1("===========start save video file!\n");
                save_mp4_index++;
            }
        }
        if(save_mp4_index > 0 && save_mp4_index < 100)
        {
            fwrite(data, 1, len, ph264File);
            fflush(ph264File);
            save_mp4_index++;
        }

        if(save_mp4_index >= 100)
        {
            fclose(ph264File);
            char h264Name[128] = {0};
            sprintf(h264Name,"%s%s%s","../alarm/.",task_id.c_str(),".h264");
            char mp4Name[128] = {0};
            sprintf(mp4Name,"%s%s%s","../alarm/.",task_id.c_str(),".MP4");
            // std::cout << "=========save h264Name path: "<<h264Name << std::endl;
            WriteH264File(h264Name,mp4Name);
            save_mp4_start = 0;
            save_mp4_index = 0;
            task_id = "";
            for(auto& rule:*analysis_rules)
            {
                if(rule.mp4Activate)
                {
                    rule.mp4Finshed = true;
                }
            }
        }
    }

}
/*
int CVEncoder::encode(vector<AnalysisRules> *analysis_rules,std::vector<bm::FrameBaseInfo>& frames) {
    if (!m_codec_ctx) {
        std::cerr << "Codec context is not initialized." << std::endl;
        return -1;
    }
    int ret = 0;
    AVPacket pkt;
    av_init_packet(&pkt);

    //判断cvimg是否为空
    if(frames[0].cvimg.empty())
    {
        cout<<"empty frame !"<<endl;
        return -1;  // 直接返回错误，避免后续崩溃
    }

    // 在编码前拷贝图像数据
    cv::Mat local_cvimg = frames[0].cvimg.clone();  // 深拷贝确保数据独立
    if (local_cvimg.empty()) {
        std::cerr << "Cloned image is empty." << std::endl;
        return -1;
    }

    cv::Mat yuvImg;
    cv::cvtColor(local_cvimg, yuvImg, cv::COLOR_BGR2YUV_I420);
    int len = m_width * m_height * 4;
    int y_size = m_width * m_height;
    int uv_size = y_size / 4;

    // 分离 Y、U、V 平面
    cv::Mat y(m_height, m_width, CV_8UC1, yuvImg.data);
    cv::Mat u(m_height / 2, m_width / 2, CV_8UC1, yuvImg.data + y_size);
    cv::Mat v(m_height / 2, m_width / 2, CV_8UC1, yuvImg.data + y_size + uv_size);

    // 复制 Y 分量
    memcpy(m_frame->data[0], y.data, y_size);

    // 合并 U 和 V 分量为 NV12 格式
    uchar* nv12_uv = m_frame->data[1];
    for (int y = 0; y < m_height / 2; ++y) {
        for (int x = 0; x < m_width / 2; ++x) {
            *nv12_uv++ = u.at<uchar>(y, x);
            *nv12_uv++ = v.at<uchar>(y, x);
        }
    }
    // 设置 linesize
    m_frame->linesize[0] = m_width;
    m_frame->linesize[1] = m_width;

    yuvImg.release();
    local_cvimg.release();
    y.release();
    u.release();   
    v.release();

    // 设置帧时间戳
    static int64_t frame_count = 0;
    static int64_t last_pts = 0;
    static int64_t last_dts = 0;
    
    // 使用帧率计算正确的时间戳增量
    AVRational time_base = m_codec_ctx->time_base;
    AVRational frame_rate = m_codec_ctx->framerate;
    int64_t time_base_num = time_base.num;
    int64_t time_base_den = time_base.den;
    //int64_t frame_duration = av_rescale_q(1, (AVRational){time_base_den, frame_rate.num * time_base_num}, time_base);
    m_frame->pts = av_rescale_q(frame_count, av_inv_q(frame_rate), time_base);

    //m_frame->pts = frame_count * frame_duration;
    // 发送帧到编码器
    // if (avcodec_send_frame(m_codec_ctx, m_frame) < 0) {
    //     std::cerr << "Error sending frame to encoder." << std::endl;
    //     return -1;
    // }

    static int encode_fail_count = 0;

    ret = avcodec_send_frame(m_codec_ctx, m_frame);
    if (ret < 0) {
        std::cerr << "Error sending frame to encoder. ret=" << ret << std::endl;
        encode_fail_count++;
        if (encode_fail_count > 10) {
            std::cerr << "Encoder failed too many times, restarting encoder..." << std::endl;
            avcodec_flush_buffers(m_codec_ctx);
            avcodec_close(m_codec_ctx);
            AVDictionary* opts = NULL;
            av_dict_set_int(&opts, "device_id", m_card, 0);
            av_dict_set_int(&opts, "channel_id", m_card, 0);
            ret = avcodec_open2(m_codec_ctx, avcodec_find_encoder_by_name("h264_ascend"), &opts);
            if (ret < 0) {
                std::cerr << "Failed to reopen encoder: " << ret << std::endl;
                return -1;
            }
            encode_fail_count = 0;
        }
        return -1;
    } else {
        encode_fail_count = 0;
    }


    // 接收编码后的数据包
    while (true) {
        ret = avcodec_receive_packet(m_codec_ctx, &pkt);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
            break;
        } else if (ret < 0) {
            std::cerr << "Error receiving packet: " << ret << std::endl;
            break;
        }

        // 保存为 MP4
        saveMP4(analysis_rules, (char*)pkt.data, pkt.size)
        // 设置流索引
        pkt.stream_index = 0;
        
        // 传递数据包到 RTSP 输出（移交所有权）
        m_ffmpeg_rtsp->InputPacket(&pkt);
        av_packet_unref(&pkt);  // 安全释放原始数据包  
    }
    
    frame_count++;
    return 0;
}
*/
