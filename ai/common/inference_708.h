//===----------------------------------------------------------------------===//
//
// Copyright (C) 2022 Sophgo Technologies Inc.  All rights reserved.
//
// SOPHON-PIPELINE is licensed under the 2-Clause BSD License except for the
// third-party components.
//
//===----------------------------------------------------------------------===//

#ifndef SOPHON_PIPELINE_INFERENCE3_H
#define SOPHON_PIPELINE_INFERENCE3_H

#include "bmutility.h"
#include "thread_queue.h"
#include "../modules/thread_queue.h"
#include "basetype.h"
#include "process.h"

#include "bmutility_types.h"

// #include "../videostream/videostream.h"
namespace bm {
    template<typename T1, typename T2>
    class MediaDelegate {
    public:
        virtual ~MediaDelegate() {}

        virtual int draw(std::vector<T2>& frames, std::vector<T2>& output) = 0;
        virtual int stitch(std::vector<T2>& frames, std::vector<T1>& output) = 0;
        virtual int encode(std::vector<T1>& frames) = 0;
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
        
        
        std::vector<bm::NetOutputDatum> out_datums;
        
        bm_handle_t m_handle;
        
        cv::Ptr<cv::freetype::FreeType2> drawText;
       
        std::vector<T2> obj_boxes;
    public:

        BMMediaPipeline() {
            drawText = cv::freetype::createFreeType2();
            drawText->loadFontData("/data/xjtu/arialuni.ttf", 0);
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
        
    //     void flow_control(std::function<void(T1& obj)> fn3) {
        //    m_drawQue->set_drop_fn(fn1);
         //   m_stitchQue->set_drop_fn(fn2);
      //      m_encodeQue->set_drop_fn(fn3);
     //   }
        
        void setNetOutputDatum(std::vector<bm::NetOutputDatum> output)
        {
          static int lostIndex = 0;
          if(output.size() > 0 || lostIndex > 10)
          {
              out_datums = output;
              lostIndex = 0;
          }
          lostIndex++;
          
        //  std::cout <<" setNetOutputDatum out_datums.size() =" <<out_datums.size() << std::endl;
        }

        // void setObjBoxes(std::vector<bm::NetOutputDatum> out_datums)
        //     {
                
        //         if( out_datums.size() > 0)
        //         {
        //             int i = 0;
        //             bmcv_rect_t rects[out_datums[i].obj_rects.size()];
        //             for (int j = 0; j < out_datums[i].obj_rects.size(); ++j) {
        //                 for (const auto& obj_boxes_entry : obj_boxes) {

        //                     for (const auto& bbox_entry : obj_boxes_entry.personcar_objbox) {
        //                         bbox_entry.bbox(rects[j].start_x, rects[j].start_y, rects[j].crop_w, rects[j].crop_h);

        //                     }
        //                 }
                        
        //             }
                    
        //         }  
        //     //  std::cout <<" setNetOutputDatum out_datums.size() =" <<out_datums.size() << std::endl;
        //     }
        
        inline void setHandle(bm_handle_t handle) { m_handle = handle; }
        
        template<typename... T>
        int init(const MediaParam &param, std::vector<bds::AnalysisRules>& analysis_rules, std::shared_ptr<MediaDelegate<T1, T2>> delegate, T&&... args) {
            if(analysis_rules.empty())
            {
                cout << "vector is empty" << endl;
            }
            else
            {
                cout << "vector not is empty "<<endl;
            }
            auto &rule = analysis_rules.front();
            cout << endl;
            cout << endl;
            cout << endl;
            cout << rule.threshold << endl;
            
            m_media_delegate = delegate;

            std::cout <<" param.m_thread_id = " <<param.m_thread_id<< std::endl;
            
            const int underlying_type_std_queue = 0;
           
            m_drawQue = std::make_shared<BlockingQueue<T2>>(
                    "draw", underlying_type_std_queue,
                    param.draw_queue_size);

            m_stitchQue = std::make_shared<BlockingQueue<T2>>(
                    "stitch", underlying_type_std_queue,
                    param.stitch_queue_size);

            m_drawWorkerPool.init(m_drawQue.get(), 1, 1, 1);
            m_drawWorkerPool.startWork([this, &param](std::vector<T2> &items) {
                 std::cout << "Draw Lambda function called" << std::endl;
                std::vector<T2> frames;
              //  m_media_delegate->draw(items, frames);
              //  this->m_stitchQue->push(frames);
             out_datums = items[0].out_datums;
#if 1          
            std::cout <<"=============== m_drawQue   out_datums.size() = " <<out_datums.size() << std::endl;
            if( out_datums.size() > 0)
            {  
               int i = 0;
               bmcv_rect_t rects[out_datums[i].obj_rects.size()];
               for (int j = 0; j < out_datums[i].obj_rects.size(); ++j) {
                  rects[j].start_x = out_datums[i].obj_rects[j].x1;
                  rects[j].start_y = out_datums[i].obj_rects[j].y1;
                  rects[j].crop_w = out_datums[i].obj_rects[j].x2 - out_datums[i].obj_rects[j].x1;
                  rects[j].crop_h = out_datums[i].obj_rects[j].y2 - out_datums[i].obj_rects[j].y1;
                  if (out_datums[i].obj_rects[j].x1 < 0) { rects[j].start_x = 0; }
                  if (out_datums[i].obj_rects[j].y1 < 0) { rects[j].start_y = 0; } 
                            //  
               
            //    for (const auto& frame_info : obj_boxes) {
            //         for (const auto& bbox_entry : frame_info.obj_boxes.personcar_objbox) {
            //             bbox_entry.bbox = cv::Rect2f(rects[j].start_x, rects[j].start_y, rects[j].crop_w, rects[j].crop_h);   
            //         }
            //     }
              for (const auto& frame_info : obj_boxes) {
                 for (const auto& obj_boxes_entry : frame_info.obj_boxes) {
                    for (const auto& bbox_entry : obj_boxes_entry.personcar_objbox) {
                         bbox_entry.bbox = cv::Rect2f(rects[j].start_x, rects[j].start_y, rects[j].crop_w, rects[j].crop_h);   
                     }     
                 }
             }
 
               }
             //  bmcv_image_draw_rectangle(m_handle, items[0].frames[0].original, out_datums[i].obj_rects.size(), rects, 3, 255, 0, 0);
             }
#endif  
            cout << "before bm_image_destroy items[0].frames[0].chan_id "<< items[0].frames[0].chan_id <<endl;
            cv::Mat output_mat;
            cv::bmcv::toMAT(&items[0].frames[0].original, output_mat, true);
            bm_image_destroy(items[0].frames[0].original);

            cv::resize(output_mat, output_mat, cv::Size(1280, 720), 0, 0, cv::INTER_LINEAR);
            items[0].frames[0].cvimg = output_mat;
            cout << "after bm_image_destroy items[0].frames[0].chan_id "<< items[0].frames[0].chan_id <<endl;
            // FrameInfo obj_boxes;
            // vector<BoundingBox> event_boxes;
            // ProcessEvent(&m_analysis_rules, output_mat, obj_boxes, event_boxes);
            // PostEvent(&m_analysis_rules, AnalysisRules_task.m_private_data, output_mat, get_task_id());
            // try {
            //     items.at(0);
            // } catch (const std::out_of_range& e) {
            //     // items 是空的
            //     cout << "items is null" << endl;
            // }
                // std::vector<T1> frames;
                if (items.empty()) {
                std::cout << "items is empty" << std::endl;
                return;
                }
                // setObjBoxes(out_datums);
                vector<BoundingBox> event_boxes;
                // m_media_delegate->stitch(items, frames);
                //    this->m_encodeQue->push(frames);
                // process(&m_analysis_rules,items[0].frames[0].cvimg);
                cout << "Draw process working" << endl;
                // if(analysis_rules.empty())
                // {
                //     cout << "vector is empty" << endl;
                // }
                // else
                // {
                //     cout << "vector not is empty "<<endl;
                // }
                
                Process(&analysis_rules, items[0].frames[0].cvimg, obj_boxes, event_boxes);
            //  this->m_stitchQue->push(items); 
            cout << items[0].frames[0].chan_id <<endl;
           if(items[0].frames[0].chan_id < 12)
              m_media_delegate->encode(items[0].frames);  
            });

            cout << "stitch work" << endl;
            m_stitchWorkerPool.init(m_stitchQue.get(), 1, 1, 1);
            cout << "m_stitchWorkerPool work" << endl;
            m_stitchWorkerPool.startWork([this, &param](std::vector<T2> &items) {
                std::cout << "stitch Lambda function called" << std::endl;
                std::vector<T1> frames;
                  if (items.empty()) {
                    std::cout << "items is empty" << std::endl;
                    return;
                  }
                // setObjBoxes(out_datums);
                vector<BoundingBox> event_boxes;
                // m_media_delegate->stitch(items, frames);
                //    this->m_encodeQue->push(frames);
                // process(&m_analysis_rules,items[0].frames[0].cvimg);
                cout << endl;
                cout << endl;
                cout << endl;
                cout << "stitch process working" << endl;
                Process(&m_analysis_rules, items[0].frames[0].cvimg, obj_boxes, event_boxes);
                
            });
            cout << "m_stitchWorkerPool jieshu" << endl;
            m_encodeQue = std::make_shared<BlockingQueue<T1>>(
                    "encode", underlying_type_std_queue,
                    param.encode_queue_size);

            
            m_encodeWorkerPool.init(m_encodeQue.get(), 1, 1, 8);
            m_encodeWorkerPool.startWork([this, &param](std::vector<T1> &items) {
                 std::cout << "encode Lambda function called" << std::endl;
                m_media_delegate->encode(items);  
                // Process(&m_analysis_rules, items[0].frames[0].cvimg, obj_boxes, event_boxes);
                std::vector<T1> frames;
                
                // setObjBoxes(out_datums);
                vector<BoundingBox> event_boxes;
                // m_media_delegate->stitch(items, frames);
                //    this->m_encodeQue->push(frames);
                // process(&m_analysis_rules,items[0].frames[0].cvimg);
                cout << endl;
                cout << endl;
                cout << endl;
                cout << "encode process working" << endl;
                // Process(&m_analysis_rules, items[0].frames[0].cvimg, obj_boxes, event_boxes);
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

        //该队列用于传递数据和任务调度
        std::shared_ptr<BlockingQueue<T1>> m_preprocessQue;   
        std::shared_ptr<BlockingQueue<T2>> m_postprocessQue;
        std::shared_ptr<BlockingQueue<T2>> m_forwardQue;
        std::shared_ptr<BlockingQueue<T2>> m_trackQue;
        //该工作池用于执行不同的阶段
        WorkerPool<T1> m_preprocessWorkerPool;     //前处理工作池
        WorkerPool<T2> m_forwardWorkerPool;        //推理工作池
        WorkerPool<T2> m_postprocessWorkerPool;    //后处理工作池
        WorkerPool<T2> m_trackWorkerPool;          //跟踪处理工作池


    public:
        BMInferencePipe() {

        }

        virtual ~BMInferencePipe() {

        }

        //该函数用于设置各个阻塞队列的丢弃函数，当队列达到一定条件（比如满了）时，会调用相应的丢弃函数来处理队列中的元素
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

            m_preprocessWorkerPool.init(m_preprocessQue.get(), param.preprocess_thread_num, param.batch_num, param.batch_num);
            m_preprocessWorkerPool.startWork([this, &param](std::vector<T1> &items) {
                std::vector<T2> frames;
                m_detect_delegate->preprocess(items, frames);
                this->m_forwardQue->push(frames);
              
            });

            m_forwardWorkerPool.init(m_forwardQue.get(), param.inference_thread_num, 1, 8);
            m_forwardWorkerPool.startWork([this, &param](std::vector<T2> &items) {
                m_detect_delegate->forward(items);
                this->m_postprocessQue->push(items);
            });

            m_postprocessWorkerPool.init(m_postprocessQue.get(), param.postprocess_thread_num, 1, 8);
            m_postprocessWorkerPool.startWork([this, &param](std::vector<T2> &items) {
                m_detect_delegate->postprocess(items);
                this->m_trackQue->push(items);
            });

            m_trackWorkerPool.init(m_trackQue.get(), param.track_thread_num, 1, 8);
            m_trackWorkerPool.startWork([this, &param](std::vector<T2> &items) {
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
    };


} // end namespace bm


#endif 
