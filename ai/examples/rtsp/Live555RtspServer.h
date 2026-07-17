#ifndef _LIVE555RTSPSERVER_H_
#define _LIVE555RTSPSERVER_H_

#include <pthread.h>
#include <queue>
#include "BTRTSPServer.h"


typedef struct rtspServer_s{
  int id ;
  BTRTSPServer* rtspServer;
};

int CreateRtspServer(rtspServer_s *rtsp);

BTRTSPServer* GetRTSPInstance();

#endif//_LIVE555RTSPSERVER_H_
