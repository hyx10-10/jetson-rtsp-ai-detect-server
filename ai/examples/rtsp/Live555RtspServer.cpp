// Copyright (c) 1996-2018, Live Networks, Inc.  All rights reserved
// LIVE555 Media Server
// main program

#include <BasicUsageEnvironment.hh>
#include "version.hh"
#include <pthread.h>
#include <assert.h>
#include "Live555RtspServer.h"
#include "../common/ylog.h"


void *threadCreateRtspServer(void *arg)
{    
  
  rtspServer_s *rtsp = (rtspServer_s *)arg;
  
  int dev_id = rtsp->id;
  // Begin by setting up our usage environment:
  TaskScheduler* scheduler = BasicTaskScheduler::createNew();
  UsageEnvironment* env = BasicUsageEnvironment::createNew(*scheduler);

  UserAuthenticationDatabase* authDB = NULL;

  // Create the RTSP server.  Try first with the default port number (554),
  // and then with the alternative port number (8554):
  if (rtsp->rtspServer != nullptr) {
    // *env << "RTSP server already exit\n";
    LOGE1("RTSP server already exit\n");
    exit(1);
  }
  
  int i = 0;
  portNumBits rtspServerPortNum = 554;
  LOGI("rtspServerPortNum", rtspServerPortNum);
  rtsp->rtspServer = BTRTSPServer::createNew(*env, rtspServerPortNum, authDB);
  while((rtsp->rtspServer == NULL) && (i < 100))
  {
    rtspServerPortNum = 1554+i++*10;
    rtsp->rtspServer = BTRTSPServer::createNew(*env, rtspServerPortNum, authDB);
  }
  
  // portNumBits rtspServerPortNum = 1554 + dev_id;
  // cout <<"rtspServerPortNum"<< rtspServerPortNum << endl;
  // rtsp->rtspServer = BTRTSPServer::createNew(*env, rtspServerPortNum, authDB);


  if (rtsp->rtspServer == NULL) {
    // *env << "Failed to create RTSP server: " << env->getResultMsg() << "\n";
    LOGE("Failed to create RTSP server: ", env->getResultMsg());
    exit(1);
  }

  // *env << "LIVE555 Media Server\n";
  LOGI1("LIVE555 Media Server\n");
  *env << "\tversion " << MEDIA_SERVER_VERSION_STRING
       << " (LIVE555 Streaming Media library version "
       << LIVEMEDIA_LIBRARY_VERSION_STRING << ").\n";

  char* urlPrefix = rtsp->rtspServer->rtspURLPrefix();
  // *env << "Play streams from this server using the URL\n\t"
  //      << urlPrefix << "bitmain\n";
  LOGI("Play streams from this server using the URL bitmain\n",urlPrefix);


  env->taskScheduler().doEventLoop(); // does not return
  return NULL;
}


int CreateRtspServer(rtspServer_s *rtsp) {

    pthread_t threadid;
    if(pthread_create(&threadid,NULL,threadCreateRtspServer,(void *)rtsp) != 0)
    {
      //printf("%s错误出现在第%s�?,__FUNCTION__,__LINE__);
      return -1;;
    }
    else
    {
      sleep(1);    //挂起1秒等待线程运�?    
    }
    return 0;
}

BTRTSPServer* GetRTSPInstance() {
 // assert(rtspServer != nullptr);
 // return rtspServer;
}