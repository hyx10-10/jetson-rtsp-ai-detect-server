#pragma once

#ifndef _YLOG_H_
#define _YLOG_H_

#include <stdio.h>
#include <string.h>
#include <string>
#include <stdlib.h>
#include <fstream>
#include <cassert>
#include <ctime>

using namespace std;

class YLog{
 private:
  std::ofstream of_;
  int minlevel_;
  const std::string logfile_;
  
 public:
  enum Type {
    ADD = 0,
    OVER
  };
  enum Level {
    DEBUG = 0,
    INFO,
    ERR
  };
  YLog(const int level, const std::string &logfile, const int type = YLog::OVER) : minlevel_(level),logfile_(logfile) {
    assert((this->ERR == level || this->INFO == level || this->DEBUG == level) && "Logfile create failed, please check the level(YLog::ERR or YLog::INFO or YLog::DEBUG.");
    if (type == this->ADD) {
	  this->of_.open(logfile.c_str(),std::ios_base::out|std::ios_base::app);
    } else if (type == this->OVER) {
      this->of_.open(logfile.c_str(),std::ios_base::out|std::ios_base::trunc);
    } else {
      assert(0 && "Logfile create failed, please check the type(YLog::OVER or YLog::ADD).");
    }
    assert(this->of_.is_open() && "Logfile create failed, please check the logfile's name and path.");
    return;
  }
  ~YLog(){
    if (this->of_.is_open()) {
      this->of_.close();
    }
    return;
  }
  //template<typename T> void W(const std::string &codefile, const int codeline, const int level, const std::string &info, const T &value) 
  template<typename T>  void W(const std::string &codefile, const int codeline, const int level, const std::string &info, const T &value) 
  {
    // assert(this->of_.is_open() && "Logfile write failed.");
    long fileSize = ObjDet_get_file_size(logfile_.c_str());
   

    if(fileSize > 52428800){
      //  if(fileSize > 1024){
      this->of_.close();
      // vector<string> tmp = split(logfile_, "/");
       std::string newLogFile;
      // for(int i = 0; i < tmp.size()-1; i++){
      //     newLogFile = newLogFile + tmp[i];
      //     newLogFile = newLogFile + "/";
      
    // }
	    newLogFile = logfile_ + "_1";
	  //std::cout << "newLogFile = " << newLogFile << std::endl;
        //unlink(logfile_.c_str());
    if (!rename(logfile_.c_str(), newLogFile.c_str()))
    {
        std::cout << "rename success "<< std::endl;
    }
    else
    {
        std::cout << "rename error "<< std::endl;
    }
	  this->of_.open(logfile_.c_str(),std::ios_base::out|std::ios_base::app);
	}
    if (this->minlevel_ <= level)
    {
      time_t sectime = time(NULL);
      tm tmtime;
#ifdef _WIN32
#if _MSC_VER<1600
      tmtime = *localtime(&sectime);
#else
      localtime_s(&tmtime, &sectime);
#endif
#else
      localtime_r(&sectime, &tmtime);
#endif
      char curTimeMon[20];
      char curTimeDay[20];
      char curTimeHour[20];
      char curTimeMin[20];
      char curTimeSec[20];
      sprintf(curTimeMon, "%02u",(tmtime.tm_mon + 1));
      sprintf(curTimeDay, "%02u",tmtime.tm_mday);
      sprintf(curTimeHour, "%02u",tmtime.tm_hour);
      sprintf(curTimeMin, "%02u",tmtime.tm_min);
      sprintf(curTimeSec, "%02u",tmtime.tm_sec);

      //this->of_ << tmtime.tm_year + 1900 << '-' << tmtime.tm_mon + 1 << '-' << tmtime.tm_mday <<
      //  ' ' << tmtime.tm_hour << ':' << tmtime.tm_min << ':' << tmtime.tm_sec << " [";
      
      // va_list arg;
      // va_start(arg, fmt);	
      // char buf[1 + vsnprintf(NULL, 0, fmt, arg)];     // 创建缓存字符数组，长度需+1（结束符）
      // vsnprintf(buf, sizeof(buf), fmt, arg);          // 赋值 fmt 格式的 arg 到 buf
      // va_end(arg);

      this->of_ << tmtime.tm_year + 1900 << '-' << curTimeMon << '-' << curTimeDay <<
        ' ' << curTimeHour << ':' << curTimeMin << ':' << curTimeSec << " [";

      if (this->ERR == level) {
        this->of_ << "ERROR";
      } else if (this->INFO == level) {
        this->of_ << "INFO";
      } else if (this->DEBUG == level) {
        this->of_ << "DEBUG";
      } else {
        assert(0 && "Log write failed, please check the level(YLog::ERR or YLog::INFO or YLog::DEBUG.");
      }
       this->of_ << "]:[" << codefile << ':' << codeline << "]: " << info << ' ' << value << std::endl;
      

      std::cout<< tmtime.tm_year + 1900 << '-' << curTimeMon << '-' << curTimeDay <<
        ' ' << curTimeHour << ':' << curTimeMin << ':' << curTimeSec << " [";

      if (this->ERR == level) {
        std::cout<< "ERROR";
      } else if (this->INFO == level) {
        std::cout<< "INFO";
      } else if (this->DEBUG == level) {
        std::cout<< "DEBUG";
      } else {
        assert(0 && "Log write failed, please check the level(YLog::ERR or YLog::INFO or YLog::DEBUG.");
      }
       std::cout<< "]:[" << codefile << ':' << codeline << "]: " << info << ' ' << value << std::endl;
    }
    return;
  }
  
    long ObjDet_get_file_size(const char* filename)
    {
        long length = 0;
        FILE *fp = NULL;
        fp = fopen(filename, "rb");
        if (fp != NULL)
        {
            fseek(fp, 0, SEEK_END);
            length = ftell(fp);
        }
        if (fp != NULL)
        {
            fclose(fp);
            fp = NULL;
        }
        return length;
    }

// vector<string> split(const string& str, const string& delim)
// {
// 	vector<string> res;
// 	if ("" == str) return res;

// 	// 先将要切割的字符串从string类型转换为char*类型
// 	char * strs = new char[str.length() + 1]; //不要忘了
// 	strcpy(strs, str.c_str());

// 	char * d = new char[delim.length() + 1];
// 	strcpy(d, delim.c_str());

// 	char *p = strtok(strs, d);
// 	while (p) {
// 		string s = p; //分割得到的字符串转换为string类型
// 		res.push_back(s); //存入结果数组
// 		p = strtok(NULL, d);
// 	}

// 	return res;
// }
  
};

extern YLog loger;

#define filename(x) {strrchr(x,'/')?strrchr(x,'/')+1:x};


#define LOGD1(value) {\
      string file = filename(__FILE__);\
      int line = __LINE__;\
      loger.W(file,line,YLog::DEBUG,"",value);}

#define LOGI1(value) {\
      string file = filename(__FILE__);\
      int line = __LINE__;\
      loger.W(file,line,YLog::INFO,"",value);}

#define LOGE1(value) {\
      string file = filename(__FILE__);\
      int line = __LINE__;\
      loger.W(file,line,YLog::ERR,"",value);}

#define LOGD(str,value) {\
      string file = filename(__FILE__);\
      int line = __LINE__;\
      loger.W(file,line,YLog::DEBUG,str,value);}

#define LOGI(str,value) {\
      string file = filename(__FILE__);\
      int line = __LINE__;\
      loger.W(file,line,YLog::INFO,str,value);}

#define LOGE(str,value) {\
      string file = filename(__FILE__);\
      int line = __LINE__;\
      loger.W(file,line,YLog::ERR,str,value);}

#endif // _YLOG_H_ 
