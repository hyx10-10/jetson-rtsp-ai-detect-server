
//调用ffmpeg将指定数据包推流到指定的输出地址上
#ifndef SOPHON_PIPELINE_STREAM_PUSHER_H
#define SOPHON_PIPELINE_STREAM_PUSHER_H
#include <iostream>
#include <thread>
#include <chrono>
#include <assert.h>
#include <list>
#include <mutex>

#ifdef __cplusplus
extern "C" {

#include "libavcodec/avcodec.h"
#include "libavformat/avformat.h"
#include "libavutil/avutil.h"
#include "libavutil/time.h"

}
#endif

#include "bmutility_types.h"


namespace bm {
    //FfmpegOutputer 这个类主要是用于将流推出到指定的地址上。
    class FfmpegOutputer: public NoCopyable {
        enum State {
            INIT = 0, SERVICE, DOWN
        };
        AVFormatContext *m_ofmt_ctx{nullptr};
        std::string m_url;

        std::thread *m_thread_output{nullptr};
        bool m_thread_output_is_running{false};

        State m_output_state;
        std::mutex m_list_packets_lock;
        std::list<AVPacket *> m_list_packets;
        bool m_repeat{true};

        AVStream *ostream;

        int64_t m_global_pts{0};
        int64_t m_last_pts{0};
        int64_t m_pts_base{0};

        bool string_start_with(const std::string &s, const std::string &prefix) {
            return (s.compare(0, prefix.size(), prefix) == 0);
        }

        int output_initialize() {
            // cout<<"into output_initialize function()----- "<<endl;
            int ret = 0;
            if (!(m_ofmt_ctx->oformat->flags & AVFMT_NOFILE)) {
                ret = avio_open(&m_ofmt_ctx->pb, m_url.c_str(), AVIO_FLAG_WRITE);
                if (ret < 0) {
                    printf("Could not open output URL '%s'", m_url.c_str());
                    return -1;
                }
            }
            std::cout << "============m_url.c_str() =" << m_url.c_str() << std::endl;
            AVDictionary *opts = NULL;
            if (string_start_with(m_url, "rtsp://")) {
                av_dict_set(&opts, "rtsp_transport", "tcp", 0);
                av_dict_set(&opts, "muxdelay", "0.1", 0);
            }

            //Write file header

            ret = avformat_write_header(m_ofmt_ctx, &opts);
            if (ret < 0) {
                char tmp[256];
                printf("avformat_write_header err=%s\n", av_make_error_string(tmp, sizeof(tmp), ret));
                return -1;
            }
            // cout<<"INIT is Done! Set m_output_state = SERVICE"<<endl;
            m_output_state = SERVICE;
            return 0;
        }

#if 0
        void output_service() {
            //std::lock_guard<std::mutex> lock(m_list_packets_lock);
            int ret = 0;
            //cout<<"m_list_packets.size()"<<m_list_packets.size()<<endl;
            while (m_list_packets.size() > 0) {
                //static int count = 0;
                //cout<<"into funtion output_service() times ----------------------"<<count<<endl;
                //count++;
                m_list_packets_lock.lock();
                AVPacket *pkt = m_list_packets.front();
                m_list_packets.pop_front();
                m_list_packets_lock.unlock();
                if (pkt == nullptr) {
                    std::cout << "Error: pkt is nullptr" << std::endl;
                    continue;
                }
                
                if (m_ofmt_ctx == nullptr) {
                    std::cout << "Error: m_ofmt_ctx is nullptr" << std::endl;
                    av_packet_free(&pkt);
                    m_output_state = DOWN;
                    break;
                }
                //std::cout << "============output_service=== pkt->size" << pkt->size << std::endl;
                ret = av_interleaved_write_frame(m_ofmt_ctx, pkt);
                if (ret != 0) {
                    std::cout << "============av_interleaved_write_frame err" << ret << std::endl;
                    av_packet_free(&pkt); // 失败时也需释放
                    m_output_state = DOWN;
                    break;
                }
                av_packet_free(&pkt);
                
            }
        }
#endif
        void output_service() {
            int ret = 0;
            while (m_list_packets.size() > 0) {
                m_list_packets_lock.lock();
                AVPacket *pkt = m_list_packets.front();
                m_list_packets.pop_front();
                m_list_packets_lock.unlock();
                if (pkt->dts != AV_NOPTS_VALUE && m_last_pts > pkt->dts)
                {
                    m_pts_base = pkt->pts;
                    av_packet_rescale_ts(pkt, ostream->codec->time_base, ostream->time_base);
                }
                // m_global_pts +=  pkt->pts - m_pts_base;
                // pkt->dts = pkt->pts = m_global_pts;
                // m_last_pts = pkt->pts;
                ret = av_interleaved_write_frame(m_ofmt_ctx, pkt);
                av_packet_free(&pkt);
                if (ret != 0) {
                     std::cout << "============av_interleaved_write_frame err" << ret << std::endl;
                    m_output_state = DOWN;
                     std::this_thread::sleep_for(std::chrono::seconds(3));
                    break;
                }
            }

        }


        // //推流正常，但是会鬼畜
        // void output_service() {
        //     int ret = 0;
        //     while (m_list_packets.size() > 0) {
        //         m_list_packets_lock.lock();
        //         AVPacket *pkt = m_list_packets.front();
        //         m_list_packets.pop_front();
        //         m_list_packets_lock.unlock();
                
        //         // 保存原始时间戳用于调试
        //         int64_t original_dts = pkt->dts;
        //         int64_t original_pts = pkt->pts;
                
        //         AVRational src_tb = pkt->stream_index >= 0 ? m_ofmt_ctx->streams[pkt->stream_index]->time_base : ostream->codec->time_base;
        //         AVRational dst_tb = ostream->time_base;

        //     // 正确转换时间戳（源time_base → 目标time_base）
        //         av_packet_rescale_ts(pkt, src_tb, dst_tb);
                
        //         // 计算基于帧率的合理时间戳增量
        //         int64_t frame_duration = 0;
        //         if (ostream->codec->framerate.num > 0 && ostream->codec->framerate.den > 0) {
        //             // 计算每帧的持续时间（以输出流的time_base为单位）
        //             frame_duration = av_rescale_q(1, 
        //                 (AVRational){ostream->codec->framerate.den, ostream->codec->framerate.num}, 
        //                 ostream->time_base);
        //         } else {
        //             // 默认使用1/25秒作为帧率
        //             frame_duration = av_rescale_q(1, (AVRational){1, 25}, ostream->time_base);
        //         }
                
        //         // 关键逻辑：平滑调整时间戳
        //         if (pkt->dts != AV_NOPTS_VALUE) {
        //             if (m_last_pts != AV_NOPTS_VALUE) {
        //                 // 计算当前帧与上一帧的时间差
        //                 int64_t dts_diff = pkt->dts - m_last_pts;
                        
        //                 // 如果时间差过小或为负，使用基于帧率的增量
        //                 if (dts_diff < frame_duration || dts_diff > frame_duration * 10) {
        //                     // 避免大幅度跳变，使用平滑增量
        //                     pkt->dts = m_last_pts + frame_duration;
                            
        //                     // 记录时间戳调整量，用于调试
        //                     std::cout << "Timestamp adjusted: original_dts=" << original_dts 
        //                             << ", new_dts=" << pkt->dts 
        //                             << ", adjustment=" << (pkt->dts - original_dts) << std::endl;
        //                 }
        //             }
                    
        //             // 确保PTS >= DTS
        //             if (pkt->pts != AV_NOPTS_VALUE && pkt->pts < pkt->dts) {
        //                 pkt->pts = pkt->dts;
        //             } else if (pkt->pts == AV_NOPTS_VALUE) {
        //                 pkt->pts = pkt->dts;
        //             }
                    
        //             // 更新全局时间戳和最后时间戳
        //             m_global_pts = pkt->dts;
        //             m_last_pts = pkt->dts;
        //         } else {
        //             // 如果没有有效的DTS，使用基于帧率的增量
        //             m_global_pts += frame_duration;
        //             pkt->dts = pkt->pts = m_global_pts;
        //             m_last_pts = m_global_pts;
        //         }
                
        //         // 打印最终时间戳
        //         std::cout << "Processed packet: pts=" << pkt->pts 
        //                 << ", dts=" << pkt->dts 
        //                 << ", size=" << pkt->size << std::endl;
                
        //         ret = av_interleaved_write_frame(m_ofmt_ctx, pkt);
        //         av_packet_free(&pkt);
        //         if (ret != 0) {
        //             std::cout << "============av_interleaved_write_frame err" << ret << std::endl;
        //             m_output_state = DOWN;
        //             std::this_thread::sleep_for(std::chrono::seconds(3));
        //             break;
        //         }
        //     }
        // }


        void output_down() {
             std::cout << "========output_down=====m_repeat: " <<m_repeat<<  std::endl;

            if (m_repeat) {
                
                m_output_state = INIT;
            } else {
                // av_write_trailer(m_ofmt_ctx);
                // if (!(m_ofmt_ctx->oformat->flags & AVFMT_NOFILE)) {
                //     avio_closep(&m_ofmt_ctx->pb);
                // }
                // Set exit flag
                m_thread_output_is_running = false;
            }

            av_write_trailer(m_ofmt_ctx);
            if (!(m_ofmt_ctx->oformat->flags & AVFMT_NOFILE)) {
                avio_closep(&m_ofmt_ctx->pb);
            }
        }

        void output_process_thread_proc() {
            m_thread_output_is_running = true;
            while (m_thread_output_is_running) {
                switch (m_output_state) {
                    case INIT:
                        if (output_initialize() < 0) 
                        {
                            m_output_state = DOWN;
                            std::this_thread::sleep_for(std::chrono::seconds(1));
                        }
                        break;
                    case SERVICE:
                        output_service();
                        break;
                    case DOWN:
                        output_down();
                        break;
                }
            }
        }

    public:
        FfmpegOutputer() : m_ofmt_ctx(NULL) {

        }

        virtual ~FfmpegOutputer() {
            CloseOutputStream();
        }

#if 1
        int OpenOutputStream(const std::string &url, AVFormatContext *ifmt_ctx) {
            int ret = 0;
            const char *format_name = NULL;
            m_url = url;
            if (string_start_with(m_url, "rtsp://")) {
                format_name = "rtsp";
            } else if (string_start_with(m_url, "udp://") || string_start_with(m_url, "tcp://")) {
                if (ifmt_ctx && ifmt_ctx->streams[0]->codecpar->codec_id == AV_CODEC_ID_H264)
                    format_name = "h264";
                else if(ifmt_ctx && ifmt_ctx->streams[0]->codecpar->codec_id == AV_CODEC_ID_HEVC)
                    format_name = "hevc";
                else
                    format_name = "rawvideo";
            } else if (string_start_with(m_url, "rtp://")) {
                format_name = "rtp";
            } else if (string_start_with(m_url, "rtmp://")) {
                format_name = "flv";
            } else {
                std::cout << "Not support this Url:" << m_url << std::endl;
                return -1;
            }
 
            std::cout << "open url=" << m_url << ",format_name=" << format_name << std::endl;

            if (nullptr == m_ofmt_ctx) {
                ret = avformat_alloc_output_context2(&m_ofmt_ctx, NULL, format_name, m_url.c_str());
                if (ret < 0 || m_ofmt_ctx == NULL) {
                    std::cout << "avformat_alloc_output_context2() err=" << ret << std::endl;
                    return -1;
                }
                std::cout << "avformat_alloc_output_context2 success" << std::endl;
                for (int i = 0; i < 1; ++i) {
                    ostream = avformat_new_stream(m_ofmt_ctx, NULL);
                    if (NULL == ostream) {
                        std::cout << "Can't create new stream!" << std::endl;
                        return -1;
                    }

                   
#if LIBAVCODEC_VERSION_MAJOR > 56
                    ostream->codecpar->codec_id = AV_CODEC_ID_H264;
                    ostream->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
                    ostream->codecpar->width = 1280;//1920;  // 分辨率宽度，可根据实际情况调整
                    ostream->codecpar->height = 720;//1080; // 分辨率高度，可根据实际情况调整
                    //ostream->codecpar->framerate = (AVRational){25, 1}; // 帧率，可根据实际情况调整
#else
                    ostream->codec->codec_id = AV_CODEC_ID_H264;
                    ostream->codec->codec_type = AVMEDIA_TYPE_VIDEO;
                    ostream->codec->width = 1280;//1920;  // 分辨率宽度，可根据实际情况调整
                    ostream->codec->height = 720;//1080; // 分辨率高度，可根据实际情况调整
                    //ostream->codec->framerate = (AVRational){25, 1}; // 帧率，可根据实际情况调整
#endif

                    // if (ifmt_ctx) {
                    // #if LIBAVCODEC_VERSION_MAJOR > 56
                    //     ret = avcodec_parameters_copy(ostream->codecpar, ifmt_ctx->streams[0]->codecpar);
                    //     if (ret < 0) {
                    //         std::cout << "avcodec_parameters_copy() err=" << ret << std::endl;
                    //         return -1;
                    //     }
                    // #else
                    //     ret = avcodec_copy_context(ostream->codec, ifmt_ctx->streams[0]->codec);
                    //     if (ret < 0){
                    //         printf("avcodec_copy_context() err=%d", ret);
                    //         return -1;
                    //     }
                    // #endif
                    // }
                }

                m_ofmt_ctx->oformat->flags |= AVFMT_TS_NONSTRICT;
            }

            if (!m_ofmt_ctx) {
                printf("Could not create output context\n");
                return -1;
            }

            av_dump_format(m_ofmt_ctx, 0, m_url.c_str(), 1);
            // ret = output_initialize();
            // if (ret != 0) {
            //     return -1;
            // }

            m_output_state = INIT;
            m_thread_output = new std::thread(&FfmpegOutputer::output_process_thread_proc, this);
            return 0;
        }
#endif

#if 1
        int InputPacket(AVPacket *pkt) {
            AVPacket* new_pkt = av_packet_clone(pkt);  // 深拷贝数据包
            //AVPacket *pkt1 = av_packet_alloc();
            //av_packet_ref(pkt1, pkt);
            m_list_packets_lock.lock();


            // 如果数据包数量超过 1000，丢弃最旧的数据包
            if (m_list_packets.size() >= 1000) {
                AVPacket* old_pkt = m_list_packets.front();
                av_packet_free(&old_pkt);
                m_list_packets.pop_front();
            }

            m_list_packets.push_back(new_pkt);
            m_list_packets_lock.unlock();
            return 0;
        }
#endif 
        int CloseOutputStream() {
            std::cout << "================================call CloseOutputStream()" << std::endl;
            m_repeat = false;
            m_output_state = DOWN;
            if (m_thread_output) {
                m_thread_output->join();
                delete m_thread_output;
                m_thread_output = nullptr;
            }

            if (m_ofmt_ctx) {
                avformat_free_context(m_ofmt_ctx);
                m_ofmt_ctx = NULL;
            }

            return 0;
        }
    };
}

#endif //SOPHON_PIPELINE_STREAM_PUSHER_H
