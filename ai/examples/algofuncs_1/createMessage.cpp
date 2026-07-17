#include "createMessage.h"
#include "./utils.h"
#ifndef APINAME
   #define APINAME "/api/ai/"
#endif

void sendMessageToServerThread(void *value)
{
    int iEventCount = 0;
    char algoClass[128] = {0};
    char ctime[128] = {0};
    // char imageName[128] = {0};
    char serverurl[128] = {0};

    pthread_t tid = pthread_self();

    postMsg_t *post_msg = (postMsg_t*)value;

    memset(ctime,0,sizeof(ctime));
    getDataTime(ctime,1);
   
    sprintf(serverurl,"%s%s%s",post_msg->rule->private_data.c_str(),APINAME,post_msg->filelabel);

    LOGI("thread ID is:",(unsigned long int)tid);
    LOGI("sendMessageToServer serverurl:",serverurl);
    LOGI("filelabel:",post_msg->filelabel);
    LOGI("sendMessageToServer filename:",post_msg->imageName);

    if(!post_msg->isVideo)
    {
        DrawDetectArea(post_msg->frame,*post_msg->rule,0);
        DrawDetectObject(post_msg->frame, post_msg->rule->event_sort, post_msg->ret_boxes, post_msg->rule->threshold);
        cv::imwrite(post_msg->imageName, post_msg->frame);
        send_file_Message(serverurl,post_msg->filelabel,post_msg->imageName,0);//jpg
    }else{

        char mp4Name[128] = {0};
        sprintf(mp4Name,"%s%s%s","/data/ai/alarm/.",post_msg->rule->task_id.c_str(),".MP4");
        fileCopy(mp4Name,post_msg->imageName);
        send_file_Message(serverurl,post_msg->filelabel,post_msg->imageName,1);//mp4
    }

    delete(post_msg);
    pthread_exit(NULL);

}
/*
void create_send_pthread(char* algo,char *filelabel,char *imageName,int iEventCount,int isVideo)
{
    postMsg_t *post_msg = (postMsg_t *)malloc(sizeof(postMsg_t));

    memset(post_msg,0,sizeof(postMsg_t));

    post_msg->isVideo = isVideo;
    post_msg->iEventCount = iEventCount;
    // sprintf(post_msg->algoClass,"%s",algo);
    sprintf(post_msg->filelabel,"%s",filelabel);
    
    // char imageName[128] = {0};
        // sprintf(imageName,"%s%04d%04d%s%04d%s.jpg","/data/video_stitch/jpgs/",
        //                         atoi(m_cfgbuf.nubmer)+1,
        //                         atoi(m_cfgbuf.cameraid)+1,post_msg->algoClass,post_msg->iEventCount,ctime);
        // cv::imwrite(imageName, frame);
    sprintf(post_msg->imageName,"%s",imageName);
    // cv::imwrite(imageName, output_mat);
#if 0
        cv::Mat output_mat;
        cv::bmcv::toMAT(&image, output_mat, true);

        static int fff = 0;
        std::string filename = "jpgs/jpg_" + std::to_string(fff) + ".jpg";
        cv::imwrite(filename.c_str(), output_mat);
        fff++;
#endif

    pthread_t thread;
    pthread_create(&thread,NULL,sendMessageToServerThread,(void *)post_msg);
    pthread_detach(thread);
}
void create_send_pthread(cv::Mat frame,char* algo,char *filelabel,char *imageName,int iEventCount,int isVideo)
{
    postMsg_t *post_msg = (postMsg_t *)malloc(sizeof(postMsg_t));

    memset(post_msg,0,sizeof(postMsg_t));

    post_msg->isVideo = isVideo;
    post_msg->iEventCount = iEventCount;
    // sprintf(post_msg->algoClass,"%s",algo);
    
    sprintf(post_msg->filelabel,"%s",filelabel);
    char ctime[128] = {0};
    memset(ctime,0,sizeof(ctime));
    getDataTime(ctime,1);
    // char imageName[128] = {0};
    // sprintf(imageName,"%s%04d%04d%s%04d%s.jpg","/data/video_stitch/jpgs/",
    //                         atoi(m_cfgbuf.nubmer),
    //                         atoi(m_cfgbuf.cameraid),post_msg->algoClass,post_msg->iEventCount,ctime);
    cv::imwrite(imageName, frame);

    sprintf(post_msg->imageName,"%s",imageName);

    pthread_t thread;
    pthread_create(&thread,NULL,sendMessageToServerThread,(void *)post_msg);
    pthread_detach(thread);
}
*/
void create_send_pthread(bds::AnalysisRules *rules,cv::Mat image,char *filelabel,vector<bds::BoundingBox> res_boxes,int isVideo)
{
    postMsg_t *post_msg = new postMsg_t;
    memset(post_msg,0,sizeof(postMsg_t));
    post_msg->isVideo = isVideo;
    post_msg->iEventCount = rules->ieventNum;


    sprintf(post_msg->filelabel,"%s",filelabel);
    post_msg->frame = image.clone();
    
    post_msg->ret_boxes = res_boxes;
    post_msg->rule = rules;

    char ctime[128] = {0};
    memset(ctime,0,sizeof(ctime));
    getDataTime(ctime,1);


    char imageName[128] = {0};
    if(isVideo)
    {
        sprintf(imageName,"%s%04d%04d%02d%04d%s.MP4","/data/ai/alarm/",
                            atoi(post_msg->rule->device_id.c_str()),
                            atoi(post_msg->rule->camera_id.c_str()),post_msg->rule->event_sort,post_msg->iEventCount,ctime);
    
    }else
    {
        sprintf(imageName,"%s%04d%04d%02d%04d%s.jpg","/data/ai/alarm/",
                            atoi(post_msg->rule->device_id.c_str()),
                            atoi(post_msg->rule->camera_id.c_str()),post_msg->rule->event_sort,post_msg->iEventCount,ctime);
    
    }
    
    sprintf(post_msg->imageName,"%s",imageName);

    pthread_t thread;
    pthread_create(&thread,NULL,sendMessageToServerThread,(void *)post_msg);
    pthread_detach(thread);
}


// void create_send_pthread_mp4(bds::AnalysisRules *rules,cv::Mat image,char *filelabel,vector<bds::BoundingBox> res_boxes,int isVideo)
// {

//     int width = image.cols;
//     int height = image.rows;
//     int fps = 6;  // 设置帧率
    
//     postMsg_t *post_msg = new postMsg_t;
//     memset(post_msg,0,sizeof(postMsg_t));
//     post_msg->isVideo = isVideo;
//     post_msg->iEventCount = rules->ieventNum;

//     sprintf(post_msg->filelabel,"%s",filelabel);
//     post_msg->frame = image.clone();
    
//     post_msg->ret_boxes = res_boxes;
//     post_msg->rule = rules;
    
//     DrawDetectArea(post_msg->frame,*post_msg->rule,0);
//     DrawDetectObject(post_msg->frame, post_msg->rule->event_sort, post_msg->ret_boxes, post_msg->rule->threshold);

//     if(rules->videoWriterCount == 0)
//     {
//          char ctime[128] = {0};
//         memset(ctime,0,sizeof(ctime));
//         getDataTime(ctime,1);
//         char imageName[128] = {0};
//         sprintf(imageName,"%s%04d%04d%02d%04d%s.MP4","/data/ai/alarm/",
//                                 atoi(post_msg->rule->device_id.c_str()),
//                                 atoi(post_msg->rule->camera_id.c_str()),post_msg->rule->event_sort,post_msg->iEventCount,ctime);
        
//         memset(rules->videoName,0,sizeof(rules->videoName));
//         sprintf(rules->videoName,"%s",imageName);
//         rules->videoWriter.open(imageName, VideoWriter::fourcc('m', 'p', '4', 'v'), fps, Size(width, height));
//         if (!rules->videoWriter.isOpened())
//         {
//             LOGE1("Could not open the video writer.");
//         }
//     }
//     rules->videoWriterCount++;
//     // std::cout << "rules->videoWriterCount: " << rules->videoWriterCount << std::endl;

//     if( rules->videoWriterCount > 0 &&  rules->videoWriterCount < 50)
//     {
//         if (rules->videoWriter.isOpened())
//         {
//             rules->videoWriter.write(post_msg->frame);
//         }
//     }

//     if(rules->videoWriterCount >= 50)
//     {
//         pthread_t thread;
//         sprintf(post_msg->imageName,"%s",rules->videoName);
//         rules->videoWriterCount = 0;
//         rules->videoWriter.release();
//         pthread_create(&thread,NULL,sendMessageToServerThread,(void *)post_msg);
//         pthread_detach(thread);
//     }    
// }

int getDataTime(char psDataTime[64], int flag)
{
    time_t nSeconds;
    struct tm *pTM;
    time(&nSeconds);
    pTM = localtime(&nSeconds);
    if(flag == 0)
    {
        sprintf(psDataTime,"%04d-%02d-%02d %02d:%02d:%02d",pTM->tm_year+1900,
            pTM->tm_mon+1,pTM->tm_mday,pTM->tm_hour,pTM->tm_min,pTM->tm_sec);
    }else if(flag == 1)
    {
        sprintf(psDataTime,"%04d%02d%02d%02d%02d%02d",pTM->tm_year+1900,
            pTM->tm_mon+1,pTM->tm_mday,pTM->tm_hour,pTM->tm_min,pTM->tm_sec);
    }
    // printf("time: %s\n",psDataTime);
    return 0;
}

int fileCopy(char *src,char *dst)
{
    FILE *sourceFile;
    FILE *destFile;

    int size = 1024;
    unsigned char buffer[size] = {0};

    sourceFile = fopen(src,"rb");
    if(!sourceFile)
    {
        // printf("can't open src event image!\n");
        LOGE1("can't open src event image!\n");
        return -1;
    }

    destFile = fopen(dst,"wb");
    if(!destFile)
    {
        // printf("can't open dest event image!\n");
        LOGE1("can't open dest event image!\n");
        fclose(sourceFile);
        return -1;
    }

    size_t bytes;

    while(bytes = fread(buffer,sizeof(unsigned char),size,sourceFile))
    {
        fwrite(buffer,sizeof(unsigned char),bytes,destFile);
    }

    fclose(sourceFile);
    fclose(destFile);

    return 0;

}
size_t push_string(void* buffer, size_t size, size_t nmemb, void* stream)
{
    string data((const char*)buffer, (size_t) size * nmemb);
    *((stringstream*) stream) << data << endl;
    return size*nmemb;
}
void send_file_Message(char *serverurl,char *filelabel,char *filename,int itypeflag)
{
    //  printf("sendMessageToServer serverurl====: %s\n",serverurl);
    std::stringstream res_str;
	CURL *curl_handle = NULL;
	CURLcode curl_res;
	
	curl_mime *form = NULL;
	curl_mimepart *file_field = NULL;

    curl_handle = curl_easy_init();
	if(curl_handle != NULL && strlen(serverurl) != 0)
	{
        curl_easy_setopt(curl_handle, CURLOPT_URL, serverurl);
        curl_easy_setopt(curl_handle, CURLOPT_POST, 1);
        //curl_easy_setopt(curl_handle, CURLOPT_VERBOSE, 1L); //logout
        curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYPEER, 0);
        curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYHOST, 0L);
        curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT, 500);
        curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT, 10L);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, push_string);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, &res_str);
        curl_easy_setopt(curl_handle, CURLOPT_HEADER, 0L);

        struct curl_slist *pList = NULL;
        pList = curl_slist_append(pList,"Content-Type: multipart/form-data");
        
        curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, pList);

        form = curl_mime_init(curl_handle);
        file_field = curl_mime_addpart(form);
        curl_mime_name(file_field,filelabel);
        curl_mime_filedata(file_field, filename);

        if(itypeflag == 0)
            curl_mime_type(file_field,"application/jpg");
        else
            curl_mime_type(file_field,"application/mp4");

        curl_easy_setopt(curl_handle, CURLOPT_MIMEPOST, form);

        curl_res = curl_easy_perform(curl_handle);
        if(curl_res != CURLE_OK)
        {
            printf("curl_easy_perform error, err_msg:[%d]\n", curl_res);
        }
        curl_easy_cleanup(curl_handle);
        curl_mime_free(form);
        curl_slist_free_all(pList);
	}
	// cout<<"res:"<<res_str.str()<<endl;
    LOGI("res :",res_str.str());

}




