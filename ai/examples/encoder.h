//===----------------------------------------------------------------------===//
//
// Copyright (C) 2022 Sophgo Technologies Inc.  All rights reserved.
//
// SOPHON-PIPELINE is licensed under the 2-Clause BSD License except for the
// third-party components.
//
//===----------------------------------------------------------------------===//

#ifndef _VIDEO_STITCH_ENCODER_H_
#define _VIDEO_STITCH_ENCODER_H_

#include <opencv2/core.hpp>
#include <opencv2/core/core_c.h>
#include <opencv2/imgproc.hpp>
extern "C" {
    #include <libswscale/swscale.h>  // 关键头文件
    #include <libavcodec/avcodec.h>
    #include <libavdevice/avdevice.h>
    #include <libavutil/opt.h>
    #include <libavutil/hwcontext.h>
    }
//#include <opencv2/imgproc/vpp.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/videoio.hpp>
#include "rtsp/Live555RtspServer.h"
#include "../modules/bmutility/bmutility.h"
#include "../common/configuration.h"
#include "../modules/bmutility/stream_pusher.h"
#include "inference3.h"
#include "../common/basetype.h"
#include "h264_to_mp4.h"

class CVEncoder: public bm::MediaDelegate<bm::FrameBaseInfo, bm::FrameInfo> {
public:
    //CVEncoder(int fps, int w, int h, int card, BTRTSPServer* p_rtsp, AppStatis* appStatis);
    CVEncoder(int fps, int w, int h, int card, bm::FfmpegOutputer* p_ffmpeg_rtsp, AppStatis* appStatis);
    virtual ~CVEncoder();
    //bool encode(cv::Mat& mat);
    //int encode(std::vector<bm::FrameBaseInfo> &frames);
    int encode(vector<AnalysisRules> *analysis_rules,std::vector<bm::FrameBaseInfo>& frames);
    int saveMP4(vector<AnalysisRules> *analysis_rules,uint8_t *data,int len);

private:
    int m_fps;
    int m_width;
    int m_height;
    int m_card;
    //AVPacket*  m_packet;
    AVFrame* m_frame = nullptr;
    AVCodecContext *m_codec_ctx;
    // 文件存储变量
    FILE* m_output_file = nullptr;
    //SwsContext* m_sws_ctx;
    std::shared_ptr<cv::VideoWriter> m_writer;
    std::unique_ptr<char[]>       m_buffer;
    //BTRTSPServer* m_rtsp;
    bm::FfmpegOutputer *m_ffmpeg_rtsp;
    AppStatis* m_appstatis;
    int save_mp4_index;
    int save_mp4_start;
    string task_id;
    FILE *ph264File = NULL;

     // 新增：缓存数据包的队列，按DTS排序
    std::queue<AVPacket> m_pkt_queue;
    // 用于临时排序的向量
    std::vector<AVPacket> m_pkt_cache;
    // 记录上一个发送的DTS，确保递增
    int64_t m_last_sent_dts = -1;

};


#endif // _VIDEO_STITCH_ENCODER_H_