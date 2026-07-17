#ifndef SOPHON_PIPELINE_INFERENCE3_H
#define SOPHON_PIPELINE_INFERENCE3_H

#include "../modules/bmutility/bmutility.h"
#include "thread_queue.h"
#include "../modules/thread_queue.h"
#include "basetype.h"
#include "../examples/process.h"
#include "../examples/tracker/CSort.h"
#include "../modules/bmutility/bmutility_types.h"

// #include "../videostream/videostream.h"
namespace bm {
    template<typename T1, typename T2>
    class MediaDelegate {
    public:
        virtual ~MediaDelegate() {}

        // virtual int draw(std::vector<T2>& frames, std::vector<T2>& output) = 0;
        // virtual int stitch(std::vector<T2>& frames, std::vector<T1>& output) = 0;
        virtual int encode(vector<AnalysisRules> *analysis_rules,std::vector<T1>& frames) = 0;
    };

    struct MediaParam {
        MediaParam() {}

        int draw_queue_size;
        int draw_thread_num;

        int stitch_queue_size;
        int stitch_thread_num;

        int encode_queue_size;
        int encode_thread_num;

        bool stitch_blocking_push;
        bool encode_blocking_push;
        
        int m_thread_id;
        srt::CSort *m_personSort;
    };

    // for one thread mode
    template<typename T1, typename T2>
    class BMMediaPipeline {
        std::vector <AnalysisRules> m_analysis_rules;
        std::shared_ptr<MediaDelegate<T1, T2>> m_media_delegate;
        std::shared_ptr<BlockingQueue<T2>> m_drawQue;
        WorkerPool<T2> m_drawWorkerPool;

        std::shared_ptr<BlockingQueue<T2>> m_stitchQue;
        WorkerPool<T2> m_stitchWorkerPool;

        std::shared_ptr<BlockingQueue<T1>> m_encodeQue;
        WorkerPool<T1> m_encodeWorkerPool;
        
        vector<BoundingBox> total_event_boxes;
        int lostIndex;
               
        //bm_handle_t m_handle;
        
        cv::Ptr<cv::freetype::FreeType2> drawText;
       
        std::vector<bds::BoundingBox> obj_boxes;
    public:

        BMMediaPipeline() {
            drawText = cv::freetype::createFreeType2();
            drawText->loadFontData("../model/arialuni.ttf", 0);
            lostIndex = 0;
        }

        virtual ~BMMediaPipeline() {
        }

        void flow_control(std::function<void(T2& obj)> fn1,
                          std::function<void(T2& obj)> fn2,
                          std::function<void(T1& obj)> fn3) {
            m_drawQue->set_drop_fn(fn1);
            m_stitchQue->set_drop_fn(fn2);
            m_encodeQue->set_drop_fn(fn3);
        }
        
        template<typename... T>
        int init(const MediaParam &param, std::shared_ptr<MediaDelegate<T1, T2>> delegate,  std::vector <AnalysisRules> analysis_rules , T&&... args) {
            m_media_delegate = delegate;

            // std::cout <<" param.m_thread_id = " <<param.m_thread_id<< std::endl;

            m_analysis_rules = analysis_rules;
             
            LOGI(" param.m_thread_id = ", param.m_thread_id);
            const int underlying_type_std_queue = 0;
           
            m_drawQue = std::make_shared<BlockingQueue<T2>>(
                    "draw", underlying_type_std_queue,
                    param.draw_queue_size);

            m_stitchQue = std::make_shared<BlockingQueue<T2>>(
                    "stitch", underlying_type_std_queue,
                    param.stitch_queue_size);
            
            m_encodeQue = std::make_shared<BlockingQueue<T1>>(
                    "encode", underlying_type_std_queue,
                    param.encode_queue_size);

            m_drawWorkerPool.init(m_drawQue.get(), 1, 1, 16);
            m_drawWorkerPool.startWork([this, &param](std::vector<T2> &items) {
                std::vector<T2> frames;
                obj_boxes = items[0].obj_boxes;
                 
                //此处需要将原图片进行缩放转换为cvmat；
                float scale_w = 1280.0/items[0].frames[0].original.cols;
                float scale_h = 720.0/items[0].frames[0].original.rows;
                
                //std:cout<<"==================w "<<items[0].frames[0].original.cols <<" ========================h: "<<items[0].frames[0].original.rows<<std::endl;

                //scale 
                if(items[0].frames[0].original.cols != 1280 || items[0].frames[0].original.rows != 720)
                    cv::resize(items[0].frames[0].original,items[0].frames[0].cvimg ,cv::Size(1280,720));
                else {
                    // 如果尺寸已经是1280x720，直接拷贝一份
                    items[0].frames[0].cvimg = items[0].frames[0].original.clone();
                }
                setRegionScale(&m_analysis_rules,scale_w,scale_h);

                //缩放后的图像放入Process进行后处理
                vector<BoundingBox> event_boxes;

                Process(&m_analysis_rules, items[0].frames[0].cvimg, obj_boxes, event_boxes);

                if(event_boxes.size() > 0 || lostIndex > 12)
                {
                    total_event_boxes = event_boxes;
                    lostIndex = 0;
                }
                // if(obj_boxes.size() > 0 || lostIndex > 12)
                // {
                //     total_event_boxes = obj_boxes;
                //     lostIndex = 0;
                // }
                lostIndex++;               
              this->m_stitchQue->push(items);  
            });

            m_stitchWorkerPool.init(m_stitchQue.get(), 1, 1, 16);
            m_stitchWorkerPool.startWork([this, &param](std::vector<T2> &items) {
            //cout<<"======= run into stitch WorkPool =========="<<endl;
            //判断cvimg是否为空
            if(items[0].frames[0].cvimg.empty())
            {
                cout<<"no_frame_send_to_stitch"<<endl;
            }
                //osd
                cv::Scalar colorArray[13] = {
                    cv::Scalar(255,  17,  10, 255),
                    cv::Scalar(255, 255,  10, 255),
                    cv::Scalar( 255,   0, 255, 255),
                    cv::Scalar(163,   0, 181, 255),
                    cv::Scalar(255, 255,   0, 255),
                    cv::Scalar(  0, 255, 255, 255),
                    cv::Scalar(255,   0, 255, 255),
                    cv::Scalar(255,   0,   0, 255),
                    cv::Scalar(0,   0,   255, 255),
                    cv::Scalar(255,   255,   0, 255),
                    cv::Scalar(255,  17,  10, 255),
                    cv::Scalar(255, 255,  10, 255),
                    cv::Scalar( 13,   0, 255, 255)
                };
                for (auto box : total_event_boxes)
                {
                    char label[64] = {0};
                    sprintf(label,"%s %.2f",box.label,box.conf);
                    if(box.bbox.y >= 32)
                        drawText->putText(items[0].frames[0].cvimg, label, cv::Point(int(box.bbox.x), int(box.bbox.y - 32)), 32, colorArray[box.class_id%10], -1, 8, false);
                    else
                        drawText->putText(items[0].frames[0].cvimg, label, cv::Point(int(box.bbox.x), int(box.bbox.y + 32)), 32, colorArray[box.class_id%10], -1, 8, false);
                    cv::rectangle(items[0].frames[0].cvimg, box.bbox, colorArray[box.class_id%10], 2);
                }

                if(items[0].frames[0].chan_id <= 12)
                {
                    this->m_encodeQue->push(items[0].frames[0]);
                }

            });

            m_encodeWorkerPool.init(m_encodeQue.get(), 1, 1, 16);
            m_encodeWorkerPool.startWork([this, &param](std::vector<T1> &items) {
                for(auto& rule:m_analysis_rules)  
                {
                    DrawDetectArea(items[0].cvimg,rule,0);//绘制检测区域  
                }
#if 0       
            static int fff = 0;
            if(fff%500 == 0) 
            {
                std::string filename = "/home/ibmc/ai/jpg/jpg_" + std::to_string(fff) + ".jpg";
                cv::imwrite(filename.c_str(),items[0].cvimg);
            }
            fff++;
#endif

            for(auto & rule:m_analysis_rules)  
            {
                //cout<<"rule->task_id:"<<rule.task_id<<endl;
            }
            
            //将处理后的图像信息传递到items中，执行编码；
            m_media_delegate->encode(&m_analysis_rules,items);
            });
           
            flow_control(std::forward<T>(args)...);
            return 0;
        }

        int flush_frame() {
            m_drawWorkerPool.flush();
            return 0;
        }

       
         int push_frame(T1 *frame) {
            m_encodeQue->push(*frame);
            return 0;
        }
        

        int push_frame(T2& frame) {
            m_drawQue->push(frame);
            return 0;
        }
        
        int workpool_stop()
        {
            m_drawWorkerPool.stopWork();
            m_stitchWorkerPool.stopWork();
            m_encodeWorkerPool.stopWork();
        }
/*
        int push_frame(T1 *frame) {
            m_drawQue->push(*frame);
            return 0;
        }
*/
    };

    template<typename T1, typename T2>
    class DetectorDelegate {
    protected:
        using DetectedFinishFunc = std::function<void(T2 &of)>;
        DetectedFinishFunc m_pfnDetectFinish;
        //BMMediaPipeline<T1, T2>* m_nextMediaPipe = nullptr;

    public:
        BMMediaPipeline<T1, T2>* m_nextMediaPipe = nullptr;
        virtual ~DetectorDelegate() {}
        void set_next_inference_pipe(BMMediaPipeline<T1, T2> *nextPipe) { m_nextMediaPipe = nextPipe; }

        virtual void decode_process(T1 &) {
            // do nothing by default
        }

        virtual int preprocess(std::vector<T1> &frames, std::vector<T2> &of) = 0;

        virtual int forward(std::vector<T2> &frames) = 0;

        virtual int postprocess(std::vector<T2> &frames) = 0;

        virtual int track(std::vector<T2> &frames) = 0;

        virtual int set_detected_callback(DetectedFinishFunc func) { m_pfnDetectFinish = func; return 0;};
    };

    struct DetectorParam {
        DetectorParam() {
            preprocess_queue_size = 5;
            preprocess_thread_num = 1;

            inference_queue_size = 5;
            inference_thread_num = 1;

            postprocess_queue_size = 5;
            postprocess_thread_num = 1;
            batch_num=1;
        }

        int preprocess_queue_size;
        int preprocess_thread_num;

        int inference_queue_size;
        int inference_thread_num;

        int postprocess_queue_size;
        int postprocess_thread_num;

        int track_queue_size;
        int track_thread_num;

        int batch_num;
        
    };

  template<typename T1, typename T2>
    class BMInferencePipe 
    {
        DetectorParam m_param;
        std::shared_ptr<DetectorDelegate<T1, T2>> m_detect_delegate;

        std::shared_ptr<BlockingQueue<T1>> m_preprocessQue;
        std::shared_ptr<BlockingQueue<T2>> m_postprocessQue;
        std::shared_ptr<BlockingQueue<T2>> m_forwardQue;
        std::shared_ptr<BlockingQueue<T2>> m_trackQue;

        WorkerPool<T1> m_preprocessWorkerPool;
        WorkerPool<T2> m_forwardWorkerPool;
        WorkerPool<T2> m_postprocessWorkerPool;
        WorkerPool<T2> m_trackWorkerPool;

    public:
        BMInferencePipe() {

        }

        virtual ~BMInferencePipe() {
        }

        void flow_control(std::function<void(T1& obj)> fn1,
                          std::function<void(T2& obj)> fn2,
                          std::function<void(T2& obj)> fn3,
                          std::function<void(T2& obj)> fn4) {
            m_preprocessQue->set_drop_fn(fn1);
            m_forwardQue->set_drop_fn(fn2);
            m_postprocessQue->set_drop_fn(fn3);
            m_trackQue->set_drop_fn(fn4);
        }

        template<typename... T>
        int init(const DetectorParam &param, std::shared_ptr<DetectorDelegate<T1, T2>> delegate, T&&... args) 
        {
            m_param = param;
            m_detect_delegate = delegate;

            const int underlying_type_std_queue = 0;
            m_preprocessQue = std::make_shared<BlockingQueue<T1>>(
                    "preprocess", underlying_type_std_queue,
                    param.preprocess_queue_size);
            m_postprocessQue = std::make_shared<BlockingQueue<T2>>(
                    "postprocess", underlying_type_std_queue,
                    param.postprocess_queue_size);
            m_trackQue = std::make_shared<BlockingQueue<T2>>(
                    "track", underlying_type_std_queue,
                    param.track_queue_size);
            m_forwardQue = std::make_shared<BlockingQueue<T2>>(
                    "inference", underlying_type_std_queue,
                    param.inference_queue_size);
           

            m_preprocessWorkerPool.init(m_preprocessQue.get(), param.preprocess_thread_num, 1, 16);
            m_preprocessWorkerPool.startWork([this, &param](std::vector<T1> &items) {
                std::vector<T2> frames;
                m_detect_delegate->preprocess(items, frames);

                // m_detect_delegate->forward(frames);
                //m_detect_delegate->postprocess(frames);

                //送到推理
                this->m_forwardQue->push(frames);

                //跳过推理部分；
                //this->m_trackQue->push(frames);
           
                //std::cout <<"=====m_preprocessWorkerPool=====task_id = "<< items[0].seq << std::endl;
            });

            m_forwardWorkerPool.init(m_forwardQue.get(), param.inference_thread_num, 1, 16);
            m_forwardWorkerPool.startWork([this, &param](std::vector<T2> &items) {

                //std::cout <<"=====m_forwardWorkerPool=====task_id = "<< items[0].frames[0].seq << std::endl;

                m_detect_delegate->forward(items);

                //模型所识别和后处理在同一个流处理，跳过m_postprocessWorkerPool
                this->m_trackQue->push(items);              

            });

            m_postprocessWorkerPool.init(m_postprocessQue.get(), param.postprocess_thread_num, 1, 16);
            m_postprocessWorkerPool.startWork([this, &param](std::vector<T2> &items) {

                m_detect_delegate->postprocess(items);

                //std::cout <<"=====m_postprocessWorkerPool=====task_id = "<< items[0].frames[0].seq  << std::endl;
                this->m_trackQue->push(items);
               
            });

            m_trackWorkerPool.init(m_trackQue.get(), param.track_thread_num, 1, 16);
            m_trackWorkerPool.startWork([this, &param](std::vector<T2> &items) {
                
            //std::cout <<"=====m_trackWorkerPool=====task_id = "<< items[0].frames[0].seq << std::endl;   
                m_detect_delegate->track(items);

            });

            flow_control(std::forward<T>(args)...);

            return 0;
        }

        int flush_frame() {
            m_preprocessWorkerPool.flush();
            return 0;
        }

        int push_frame(T1 *frame) {
            m_preprocessQue->push(*frame);
            return 0;
        }

        int workpool_stop()
        {
            m_preprocessWorkerPool.stopWork();
            m_forwardWorkerPool.stopWork();         
            m_postprocessWorkerPool.stopWork();
            m_trackWorkerPool.stopWork();
        }
    };


} // end namespace bm


#endif 
