//===----------------------------------------------------------------------===//
//
// Copyright (C) 2022 Sophgo Technologies Inc.  All rights reserved.
//
// SOPHON-PIPELINE is licensed under the 2-Clause BSD License except for the
// third-party components.
//
//===----------------------------------------------------------------------===//

#include <iostream>
#include <ifaddrs.h>
#include <netinet/in.h>

#include <iomanip>
#include"worker.h"
#include "../common/httpparser.h"


#define MAXLINE (1024*1024)
std::vector<OneCardInferAppPtr> apps;
YLog loger(YLog::INFO,"../logs/log.txt",YLog::ADD);

static string result_ip = "127.0.0.1";
static string result_port = "9000";
static string licence_ip = "127.0.0.1";
static string licence_port = "9000";
static bool auth = true;


static int osd_enable_index = 0;
// std::map<std::string, int> AnalysisRules::m_personTrack;
// std::map<unsigned long, struct bds::personTrack> bds::AnalysisRules::m_personTrack;

string cfg_path = "../config/result.json";
string rule_path = "../config/ruleconfig.json";



std::string getInterfaceIP(const std::string& interfaceName) {
    struct ifaddrs *ifaddr, *ifa;
    int family, s;
    char host[NI_MAXHOST];

    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs");
        return "";
    }

    for (ifa = ifaddr; ifa!= nullptr; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == nullptr)
            continue;
         if (ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_INET && strcmp(ifa->ifa_name, "lo") != 0) {
            struct sockaddr_in *ipAddr = (struct sockaddr_in *)ifa->ifa_addr;
            char *ip = inet_ntoa(ipAddr->sin_addr);
            printf("Interface : %s\n", ifa->ifa_name);
            printf("IP : %s\n", ip);

            if(interfaceName == ifa->ifa_name)
                return std::string(ip);
        }
    }
    freeifaddrs(ifaddr);

    return "127.0.0.1";
}

int ParserUserConfig(string cfg)
{
    json m_user_cfg;

    ifstream s(cfg);
    if (s.is_open())
    {
        s >> m_user_cfg;
        s.close();
    }

    for (auto &it : m_user_cfg.items())
    {
        string root = it.key();
        json config = m_user_cfg[root];
        if (root == "result_ip")
        {
            result_ip = config;
            // result_ip = getInterfaceIP("bond0");//eth1
            // if (!result_ip.empty()) {
            //     std::cout << "IP address of eth0: " << result_ip << std::endl;
            // } else {
            //     result_ip = "172.16.30.19";//"127.0.0.1";
            //     std::cout << "Failed to get IP address for eth0." << std::endl;
            // }
            LOGI("result_ip:",result_ip);
        }
        else if (root == "result_port")
        {
            result_port = config;
            LOGI("result_port:",result_port);
        }
        else if (root == "licence_ip")
        {
            licence_ip = config;
            LOGI("licence_ip:",licence_ip);
        }
        else if (root == "licence_port")
        {
            licence_port = config;
            LOGI("licence_port:",licence_port);
        }
    }
 
    return 0;
}


string split(const string& str, const string& pattern)
{
    string ret;
    if(pattern.empty()) return ret;
    size_t start=0, index=str.find_first_of(pattern,0);
    while(index!=str.npos)
    {
        if(start!=index)
            ret +=str.substr(start,index-start);
        start=index+1;
        index=str.find_first_of(pattern,start);
    }
    if(!str.substr(start).empty())
       ret +=str.substr(start,index-start);
    return ret;
}

bool ReadAllFile(const std::string& strFileName, std::string& strFileData)
{
	std::ifstream in(strFileName, std::ios::in | std::ios::binary);
	if (!in.is_open())
	{
		return false;
	}
	std::istreambuf_iterator<char> beg(in), end;
	strFileData = std::string(beg, end);
	in.seekg(0, std::ios::end);//移动的文件尾部
	in.close();
	return true;
}
string from_path_get_taskid(const string& str)
{
    std::istringstream ss(str);
    std::string token;

    while(std::getline(ss, token, '/')) 
    {
    }
    return token;
}

void from_json_pointValue(const json& j, cv::Point& ps) 
{
    ps.x = j.at("x").get<int>();
    ps.y = j.at("y").get<int>();
}

void from_json_Point(const json& j, Points& ps) {
    
    for(auto &point_t:j["points"])
    {
        cv::Point p;
        from_json_pointValue(point_t,p);
        ps.points.push_back(p);
    }

    for(auto &point_t:j["line"])
    {
        cv::Point p;
        from_json_pointValue(point_t,p);
        ps.line.push_back(p);
    }

    for(auto &point_t:j["direction"])
    {
        cv::Point p;
        from_json_pointValue(point_t,p);
        ps.direction.push_back(p);
    }
}
void from_json2_AnalysisRules(const json& j, AnalysisRules& ps) 
{  
   
    std::string strEventSort = j["event_sort"];
    ps.event_sort = std::stoi(strEventSort);
    j.at("num").get_to(ps.ieventNum);
    j.at("status").get_to(ps.ieventStatus);
    j.at("in_num").get_to(ps.ieventInNum);
    j.at("out_num").get_to(ps.ieventOutNum);
    // j.at("reserve").get_to("");
}
void from_json_AnalysisRules(const json& j, AnalysisRules& ps) 
{  
    // j.at("event_sort").get_to(ps.event_sort);
    std::string strEventSort = j["event_sort"];
    ps.event_sort = std::stoi(strEventSort);
    j.at("threshold").get_to(ps.threshold);
    j.at("event_check_duration").get_to(ps.event_check_duration);
    j.at("event_filter_interval").get_to(ps.event_filter_interval);
    for(auto detect_area:j["detect_areas"])
    {
        Points p;
        from_json_Point(detect_area,p);
        ps.detect_areas.push_back(p);
    }
}
void from_json_Task(const json& j, AnalysisRules_task& ps) 
{  
    j.at("task_id").get_to(ps.task_id);
    j.at("stream_url").get_to(ps.stream_url);
    j.at("private_data").get_to(ps.private_data);
    j.at("device_id").get_to(ps.device_id);
    j.at("camera_id").get_to(ps.camera_id);
    j.at("enable_osd").get_to(ps.enable_osd);

    for(auto &rule:j["analysis_rules"])
    {
        AnalysisRules p;
        p.private_data = ps.private_data;
        p.device_id = ps.device_id;
        p.camera_id = ps.camera_id;
        p.task_id = ps.task_id;
        from_json_AnalysisRules(rule,p);
        ps.analysis_rules.push_back(p);
    }
}


int SaveUserConfig(string cfg,json body)
{
    ofstream s(cfg);
    if (s.is_open())
    {
        s << body.dump(2).c_str();
        s.close();
    }
    return 0;
}
void to_json_pointValue(json& j, const cv::Point& ps) 
{
    j = json{{"x", ps.x},{"y", ps.y}};
}

void to_json_point(json& j, const Points& ps) 
{
    for(auto &point_t:ps.points)
    {
        json j_point;
        to_json_pointValue(j_point,point_t);
        j["points"].push_back(j_point);
    }
    
    for(auto &point_t:ps.line)
    {
        json j_point;
        to_json_pointValue(j_point,point_t);
        j["line"].push_back(j_point);
    }
    
    for(auto &point_t:ps.direction)
    {
        json j_point;
        to_json_pointValue(j_point,point_t);
        j["direction"].push_back(j_point);
    }
}
void to_json_AnalysisRules(json& j, const AnalysisRules& ps) 
{  
    j = {{"event_sort", to_string(ps.event_sort)},{"threshold",ps.threshold},\
    {"event_check_duration",ps.event_check_duration},{"event_filter_interval",ps.event_filter_interval}};

    for(auto &a_t:ps.detect_areas)
    {
        json j_a;
        to_json_point(j_a,a_t);
        j["detect_areas"].push_back(j_a);
    }
}


int CreateNewTask(json jsbody)
{   
    string task_id = jsbody["task_id"];    
    string stream_url = jsbody["stream_url"]; 
    string private_data = jsbody["private_data"];
    string device_id = jsbody["device_id"];
    string camera_id = jsbody["camera_id"];
    int enable_osd = jsbody["enable_osd"];

    std::vector<AnalysisRules> analysis_rules;
    for(auto &j_t:jsbody["analysis_rules"])
    {
        AnalysisRules a_t;
        a_t.private_data = private_data;
        a_t.device_id = device_id;
        a_t.camera_id = camera_id;
        a_t.task_id = task_id;
        from_json_AnalysisRules(j_t,a_t);
        analysis_rules.push_back(a_t);
    }
    
    bool task_is_exit = false;
    for(auto &w:apps)
    {
         LOGI("------------task_id--------------",w->get_task_id().c_str());
        if(w->get_task_id().c_str() == task_id)
        {
            task_is_exit = true;
            // 如果任务已存在且未运行 (get_work_status() == 0)，
            // 则更新任务的所有配置，包括流 URL、私有数据、设备信息和规则。
            if(w->get_work_status() == 0) 
            {
                w->set_stream_url(jsbody["stream_url"]);
                w->set_private_data(jsbody["private_data"]);
                w->set_device_id(jsbody["device_id"]);
                w->set_camera_id(jsbody["camera_id"]);
                w->set_enable_osd(jsbody["enable_osd"]);
                w->clear_analysis_rules();
                std::vector <AnalysisRules>::iterator it;
                for(it = analysis_rules.begin(); it != analysis_rules.end(); it++)
                {
                    it->ieventNum = 0;
                    it->ieventStatus = 0;
                    it->ieventInNum = 0;
                    it->ieventOutNum = 0;
                    it->iscalScale = true;
                    cv::Point2f tmpdir;
                    tmpdir.x = float(it->detect_areas.back().direction.front().x + it->detect_areas.back().direction.back().x) /2.0;
                    tmpdir.y = float(it->detect_areas.back().direction.front().y + it->detect_areas.back().direction.back().y) /2.0;
                    it->direction = tmpdir;

                    cv::Point2f lineStart;
                    lineStart.x = float(it->detect_areas.back().line.front().x);
                    lineStart.y = float(it->detect_areas.back().line.front().y);
                    
                    cv::Point2f lineEnd;
                    lineEnd.x = float(it->detect_areas.back().line.back().x);
                    lineEnd.y = float(it->detect_areas.back().line.back().y);
                    it->line[0] = lineStart;
                    it->line[1] = lineEnd;
                    // cout<<"direction:"<<it->direction<<",lineStart:"<<it->line[0]<<",lineEnd:"<<it->line[1]<<endl;
                    
                    it->iCheckTime = GetCurrTimePoint();
                    it->iFilterTime = GetCurrTimePoint();
                    // it->m_personSort = new srt::CSort();
                    w->set_analysis_rules(*it);
                    w->set_calScale(true); // 重新计算ROI区域
                }
            }else
            {
                // w->set_work_sFtatus(0);
                // w->get_videostream()->resume();
                w->resume();

            }
        }else
        {
            // w->get_videostream()->pause();
            // w->pause();
        }
    }
    // 如果任务不存在，则创建新的任务实例
    if(!task_is_exit)
    {
        OneCardInferAppPtr worker = std::make_shared<OneCardInferApp>();
        if(enable_osd)
        {
            osd_enable_index++;
            worker->set_task_index(osd_enable_index);
        }else{
            worker->set_task_index(apps.size()+12);
        }
        
        worker->set_task_id(task_id);
        worker->set_stream_url(jsbody["stream_url"]);
        worker->set_private_data(jsbody["private_data"]);
        worker->set_device_id(jsbody["device_id"]);
        worker->set_camera_id(jsbody["camera_id"]);
        worker->set_enable_osd(jsbody["enable_osd"]);
        // 设置任务的所有属性
        std::vector <AnalysisRules>::iterator it;
        for(it = analysis_rules.begin();it != analysis_rules.end();it++)
        {
            it->ieventNum = 0;
            it->ieventStatus = 0;
            it->ieventInNum = 0;
            it->ieventOutNum = 0;
            cv::Point2f tmpdir;
            tmpdir.x = float(it->detect_areas.back().direction.front().x + it->detect_areas.back().direction.back().x) /2.0;
            tmpdir.y = float(it->detect_areas.back().direction.front().y + it->detect_areas.back().direction.back().y) /2.0;
            it->direction = tmpdir;

            cv::Point2f lineStart;
            lineStart.x = float(it->detect_areas.back().line.front().x);
            lineStart.y = float(it->detect_areas.back().line.front().y);
            
            cv::Point2f lineEnd;
            lineEnd.x = float(it->detect_areas.back().line.back().x);
            lineEnd.y = float(it->detect_areas.back().line.back().y);
            it->line[0] = lineStart;
            it->line[1] = lineEnd;
            // cout<<"lineStart:"<<lineStart.x<<","<<lineStart.y<<",lineEnd:"<<lineEnd.x<<","<<lineEnd.y<<endl;

            it->iCheckTime = GetCurrTimePoint();
            it->iFilterTime = GetCurrTimePoint();

            it->iscalScale = false;
            it->mp4Activate = false;
            it->mp4Finshed= false;
            worker->set_analysis_rules(*it);
        }
        // 调用 start 启动任务，并添加到任务列表 apps
        ParserUserConfig(cfg_path);
        worker->set_result_ip(result_ip);
        worker->set_result_port(result_port);
        worker->set_licence_ip(licence_ip);
        worker->set_licence_port(licence_port);
        worker->set_calScale(false);
        worker->start(true);
        apps.push_back(worker);
    }

    analysis_rules.clear();
    analysis_rules.shrink_to_fit();

    // 遍历任务列表，将每个任务及其规则转换为 JSON 格式。
    // 调用 SaveUserConfig 将规则保存到配置文件。
    json save_json;
    for(auto &w:apps)
    {
        // if(w->get_task_id() != task_id)
        // {
        //     w->get_videostream()->resume();
        //     w->resume();
        // }
        json tmp_save_json;
        std::vector <AnalysisRules>::iterator ite;
        for(ite = w->m_analysis_rules.begin();ite != w->m_analysis_rules.end();ite++)
        {
            json j_evet;
            to_json_AnalysisRules(j_evet,*ite);
            tmp_save_json["analysis_rules"].push_back(j_evet);
        }
        tmp_save_json["task_id"] = w->get_task_id();
        tmp_save_json["stream_url"] = w->get_stream_url();
        tmp_save_json["private_data"] = w->get_private_data();
        tmp_save_json["device_id"] = w->get_device_id();
        tmp_save_json["camera_id"] = w->get_camera_id();
        tmp_save_json["enable_osd"] = w->get_enable_osd();
        save_json["rules"].push_back(tmp_save_json);
    }
    SaveUserConfig(rule_path,save_json);
    return 0;
}



static void recvMessage(void *param)
{
    //初始化Socket
	int socket_fd, connect_fd;
	struct sockaddr_in servaddr;
    if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
	{
		LOGE("socket_fd create socket error:",strerror(errno));
    }
    int tmp = 1;
	if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &tmp, sizeof(tmp)) < 0) 
	{
        LOGE("socket_fd setsockopt error:",strerror(errno));
        close(socket_fd);
	}

    int port = 8090;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    //servaddr.sin_addr.s_addr = htonl(INADDR_ANY);//IP地址设置成INADDR_ANY,让系统自动获取本机的IP地址 
    servaddr.sin_port = htons(port);//设置的端口为DEFAULT_PORT

    // 将指定 IP 地址转换为网络字节序并赋值给 servaddr.sin_addr.s_addr
    // if(deviceCount == 6)
    // {
    //     if (inet_pton(AF_INET, getInterfaceIP("enp125s0f0").c_str(), &servaddr.sin_addr) <= 0) {
    //         LOGE("inet_pton error:",strerror(errno));
    //         close(socket_fd);
    //     }
    // }
    // else{
    //      if (inet_pton(AF_INET, getInterfaceIP("bond0").c_str(), &servaddr.sin_addr) <= 0) {
    //         LOGE("inet_pton error:",strerror(errno));
    //         close(socket_fd);
    //      }

    // }


     if (inet_pton(AF_INET, result_ip.c_str(), &servaddr.sin_addr) <= 0) {
        LOGE("inet_pton error:",strerror(errno));
        close(socket_fd);
     }
    //将本地地址绑定到所创建的套接字   
	if(bind(socket_fd, (struct sockaddr*)&servaddr, sizeof(servaddr)) == -1)
	{
		LOGE("socket_fd bind socket error:",strerror(errno));
        close(socket_fd);
    }
    //开始监听是否有客户端连
	if(listen(socket_fd, 10) == -1)
	{
		LOGE("socket_fd listen socket error:",strerror(errno));
        close(socket_fd);
    }

    struct timeval timeout;
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;

    while(1)
    {
        LOGI1("==========Receive Message=========Version:V3.2  Data:20250313==================");
        LOGI("Receive Message PORT :", port);
        if((connect_fd = accept(socket_fd, (struct sockaddr*)NULL, NULL)) == -1)
        {
            LOGE("accept socket error:",strerror(errno));
            // continue;
        }

        if (setsockopt(connect_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) 
        {
            LOGE("connect_fd setsockopt error:",strerror(errno));
            close(connect_fd);
        }
        
        //接受客户端传过来的数据
        char *recvbuff = NULL;
        recvbuff = (char*)malloc(MAXLINE*10);
        memset(recvbuff,0,MAXLINE*10);

        int recvLen = 0;
        while (true)
        {
            char tmp[MAXLINE] = {0};
            int RecvSize = recv(connect_fd, tmp, MAXLINE, 0);
            if(RecvSize <= 0)
            {
                break;
            }
            memcpy(recvbuff + recvLen, tmp, RecvSize);
            recvLen += RecvSize;
            cout<<std::dec<<"RecvSize:"<<RecvSize<<",recvLen:"<<recvLen<<endl;
        }
        // LOGI("recvbuff:", recvbuff);
        
        HttpParser http_package(recvbuff);
        LOGI("Method:", http_package["Method"]);
        LOGI("Path:", http_package["Path"]);
        LOGI("Body:", http_package["Body"]);
        LOGI("Body-Length:", strlen(recvbuff));
        
        json jsonbody;
        json retjson;
        char packbuff[MAXLINE] = {0};
        if(http_package["Method"] == "POST" && http_package["Path"] =="/api/ads/v1/tasks" && auth)
        {
            bool idExist = false;
            try{

                jsonbody = json::parse(string(http_package["Body"]));
                std::string resHttpUrl ="";
                std::string resRtspUrl= jsonbody["stream_url"]; //jsonbody.at("stream_url").get<std::string>();
                int enable_osd = jsonbody["enable_osd"];
                if(enable_osd)
                {   
                    resHttpUrl="http://" + result_ip + ":8889/h264/stream/" + jsonbody.at("task_id").get<std::string>();
                    resRtspUrl="rtsp://" + result_ip + ":8554/h264/stream/" + jsonbody.at("task_id").get<std::string>();
                }

                retjson["code"] = 0;
                retjson["error_msg"] = "success";
                retjson["task_id"] = jsonbody["task_id"];
                retjson["analysis_url"] = resRtspUrl;
                retjson["analysis_http"] = resHttpUrl;
                

                if(enable_osd)
                {
                    if(osd_enable_index < 12)
                    {
                        CreateNewTask(jsonbody);
                    }else{
                        retjson["code"] = -1;
                        retjson["error_msg"] = "Osd enable task(<=12) has reached its upper limit";
                        retjson["analysis_url"] = "";
                        retjson["analysis_http"] = "";
                    }
                }else{
                    if(apps.size() < 22)
                    {
                        CreateNewTask(jsonbody);
                    }else{
                        retjson["code"] = -1;
                        retjson["error_msg"] = "Total task(<=20) has reached its upper limit";
                        retjson["analysis_url"] = "";
                        retjson["analysis_http"] = "";
                    }
                }               
               
            }catch(std::exception &e)
            {
                std::cout<<e.what()<<std::endl;

                retjson["code"] = -1;
                retjson["error_msg"] = "json format err";
                retjson["task_id"] = jsonbody["task_id"];
                retjson["analysis_url"] = "";
                retjson["analysis_http"] = "";
            } 
            sprintf(packbuff,"%s\r\n\r\n%s","HTTP/1.1 201 CREATED\r\nContent-Type: application/json",retjson.dump().c_str());   
        }else if(http_package["Method"] == "GET" && http_package["Path"] == "/api/ads/v1/task-status" && auth)
        {
            // std::cout<<"path: "<< http_package["Path"]<<std::endl;
            std::cout<<"task_index: "<<apps.size()<<" osd_enable_index: "<< osd_enable_index <<std::endl;
            
            for(auto &w:apps)
            {
                json t;
                t["task_id"] = w->get_task_id().c_str();
                t["task_status"] = w->get_work_status();
                // if(w->stream_status != 0)
                // {
                //     t["stream_status"] = 1;
                // }else
                // {
                //     t["stream_status"] = 0;
                // }
                t["enable_osd"] = w->get_enable_osd();
                t["analysis_status"] = w->get_event_status();
                t["stream_status"] = w->get_stream_status();

                retjson["task_info"].push_back(t);
            }
            retjson["code"] = 0;
            retjson["task_sum"] = apps.size();
            retjson["error_msg"] = "success";
            sprintf(packbuff,"%s\r\n\r\n%s","HTTP/1.1 200 OK\r\nContent-Type: application/json",retjson.dump().c_str());
        }
        else if(http_package["Method"] == "DELETE" && auth)
        {
            // std::cout<<"path:"<< http_package["Path"]<<std::endl;
            string task_id = from_path_get_taskid(http_package["Path"]);
            // cout << task_id << endl;
            
            int find = 0;
            int del_pos = 0;
            for (auto it = apps.begin(); it != apps.end(); ++it) {
                auto& w = *it;
                if (w->get_task_id() == task_id) {
                    w->destroyWork();
                    w->set_task_finish(true);  
                    w->stop();
                    w->wait_for_task_finish();

                    if (w->get_enable_osd())
                        osd_enable_index--;
                    apps.erase(it);  // 安全删除元素
                    find = 1;
                    break;
                }
                del_pos++;
            }
            // std::vector<OneCardInferApp*>(apps).swap(apps); //回收内存
            // find = 1; //始终返回成功
            if(find)
            {
                retjson["code"] = 0;
                retjson["error_msg"] = "success";
            }else{
                retjson["code"] = -1;
                retjson["error_msg"] = "not find task id running";
            }
            retjson["task_id"] = task_id;
            sprintf(packbuff,"%s\r\n\r\n%s","HTTP/1.1 200 OK\r\nContent-Type: application/json",retjson.dump().c_str());

            json save_json;
            for(auto &w:apps)
            {
                // cout<<"save taskid:"<<w->get_task_id()<<endl;
                json tmp_save_json;
                std::vector <AnalysisRules>::iterator ite;
                for(ite = w->m_analysis_rules.begin();ite != w->m_analysis_rules.end();ite++)
                {
                    json j_evet;
                    to_json_AnalysisRules(j_evet,*ite);
                    tmp_save_json["analysis_rules"].push_back(j_evet);
                }
                tmp_save_json["task_id"] = w->get_task_id();
                tmp_save_json["stream_url"] = w->get_stream_url();
                tmp_save_json["private_data"] = w->get_private_data();
                tmp_save_json["device_id"] = w->get_device_id();
                tmp_save_json["camera_id"] = w->get_camera_id();
                tmp_save_json["enable_osd"] = w->get_enable_osd();

                save_json["rules"].push_back(tmp_save_json);
            }

            if(apps.size() == 0)
            {
                save_json = json::parse(string("{}"));
                // save_json = json{};
            }
            SaveUserConfig(rule_path,save_json);
        }else if(http_package["Method"] == "GET" && http_package["Path"] == "/api/ads/v1/analysis_rules" && auth)
        {
            // for(auto &w:apps)
            // {
            //     std::vector <AnalysisRules>::iterator ite;
            //     for(ite = w->m_analysis_rules.begin();ite != w->m_analysis_rules.end();ite++)
            //     {
            //         json j_evet;
            //         to_json(j_evet,*ite);
            //         retjson.push_back(j_evet);
            //     }
            // }
                json m_user_cfg;
                try
                {
                    std::string fileData;
                    if (!ReadAllFile(rule_path, fileData))
                    {
                        std::cout << "open cfg.json failed" << std::endl;
                    }
                    m_user_cfg = json::parse(fileData.c_str(), nullptr, false);
                    if (m_user_cfg.is_discarded())
                    {
                        m_user_cfg = json::parse("{}", nullptr, false);
                    }
                }catch (std::exception& e)
                {
                    std::cout << e.what() << std::endl;
                }
            sprintf(packbuff,"%s\r\n\r\n%s","HTTP/1.1 200 OK\r\nContent-Type: application/json",m_user_cfg.dump().c_str());
        }
        else
        {
            retjson["code"] = -1;
            retjson["error_msg"] = "http head path err or invalid auth";
            sprintf(packbuff,"%s\r\n\r\n%s","HTTP/1.1 400 Bad Request\r\nContent-Type: application/json",retjson.dump().c_str());
        }
        LOGI("retMessage:",packbuff);
        if(send(connect_fd, packbuff, strlen(packbuff), 0) == -1)
            LOGE1("send error");
        close(connect_fd);
    }
    close(socket_fd);
}
std::vector <AnalysisRules_task> ParserRelusConfig(string cfg)
{
    std::vector <AnalysisRules_task> analysis_rules_task;
    json m_user_cfg;
	
    try
    {
        std::string fileData;
        if (!ReadAllFile(cfg, fileData))
        {
            std::cout << "open cfg.json failed" << std::endl;
        }
        m_user_cfg = json::parse(fileData.c_str(), nullptr, false);
        if (m_user_cfg.is_discarded())
        {
            m_user_cfg = json::parse("{}", nullptr, false);
        }
    }catch (std::exception& e)
    {
        std::cout << e.what() << std::endl;
    }

    if(!m_user_cfg.is_discarded())
    {
        LOGI("",m_user_cfg.dump(2).c_str());
        for(auto &j_t:m_user_cfg["rules"])  
        {
            AnalysisRules_task a_t;
            from_json_Task(j_t,a_t);
            analysis_rules_task.push_back(a_t);
        }
    }
    return analysis_rules_task;
}
string GetMacAddress(string strLocalIp)
{
    string str = split(strLocalIp,"."); 
    std::cout<<"licenec_ip:"<<str<<std::endl;
    
    auto value = int(stoi(str)/202211.0);
    // std::cout<<"licenec_port:"<<value<<std::endl;
    return to_string(value);
}

bool file_exists(const std::string &name)
{
    if(FILE *file = fopen(name.c_str(),"r"))
    {
        fclose(file);
        return true;
    }else{
        return false;
    }
}

int main(int argc, char *argv[])
{
    // 解析主配置文件
    ParserUserConfig(cfg_path);
    // 加载规则配置文件
    if(file_exists(rule_path))
    {
        /*
        LOGI1("------------load rules-----------");
        // 从配置文件加载预定义任务规则
        std::vector <AnalysisRules_task> analysis_rules_task;
        analysis_rules_task = ParserRelusConfig(rule_path);
        // 遍历所有任务规则创建处理实例
        for(auto it_t = analysis_rules_task.begin(); it_t != analysis_rules_task.end(); it_t++) 
        {
            // 创建智能指针管理任务实例
            OneCardInferAppPtr appPtr = std::make_shared<OneCardInferApp>();
            
            // 配置任务参数
            appPtr->set_task_id(it_t->task_id);



            // 根据OSD状态分配不同的任务索引
            if(it_t->enable_osd) {
                osd_enable_index++;
                appPtr->set_task_index(osd_enable_index);


            } else {
                appPtr->set_task_index(apps.size()+12); // 非OSD任务偏移索引
            }


            // 设置流媒体参数
            appPtr->set_stream_url(it_t->stream_url);
            appPtr->set_private_data(it_t->private_data);
            appPtr->set_device_id(it_t->device_id);
            appPtr->set_camera_id(it_t->camera_id);
            appPtr->set_enable_osd(it_t->enable_osd);



            // 配置分析规则参数
            for(auto it = it_t->analysis_rules.begin(); it != it_t->analysis_rules.end(); it++)
            {

                // 初始化事件计数器
                it->ieventNum = 0;
                it->ieventStatus = 0;


                // 计算方向向量和检测线
                cv::Point2f tmpdir;
                tmpdir.x = float(it->detect_areas.back().direction.front().x + it->detect_areas.back().direction.back().x) /2.0;
                tmpdir.y = float(it->detect_areas.back().direction.front().y + it->detect_areas.back().direction.back().y) /2.0;
                it->direction = tmpdir;


                
                // 设置时间戳和状态标志
                it->iCheckTime = GetCurrTimePoint();
                it->iFilterTime = GetCurrTimePoint();

                it->mp4Activate = false;



                
                // 将规则添加到任务实例
                appPtr->set_analysis_rules(*it);
            }

            // 配置网络参数并启动任务
            appPtr->set_result_ip(result_ip);
            appPtr->set_result_port(result_port);





            appPtr->start(true);  // 启动任务处理线程
            apps.push_back(appPtr);  // 加入全局任务列表
            usleep(800*1000);  // 控制任务启动间隔
        }
    }
    */
    LOGI1("------------load rules-----------");
        std::vector <AnalysisRules_task> analysis_rules_task;
        analysis_rules_task = ParserRelusConfig(rule_path);
        std::vector <AnalysisRules_task>::iterator it_t;

        for(it_t = analysis_rules_task.begin();it_t != analysis_rules_task.end();it_t++) 
        {
            OneCardInferAppPtr appPtr = std::make_shared<OneCardInferApp>();
            appPtr->set_task_id(it_t->task_id);

            if(it_t->enable_osd)
            {
                osd_enable_index++;
                appPtr->set_task_index(osd_enable_index);
            }else{
                appPtr->set_task_index(apps.size()+12);
            }

            appPtr->set_task_index(apps.size());

            appPtr->set_stream_url(it_t->stream_url);
            appPtr->set_private_data(it_t->private_data);
            appPtr->set_device_id(it_t->device_id);
            appPtr->set_camera_id(it_t->camera_id);
            appPtr->set_enable_osd(it_t->enable_osd);

            std::vector <AnalysisRules>::iterator it;
            for(it = it_t->analysis_rules.begin();it != it_t->analysis_rules.end();it++)
            {
                // LOGI("------------task_id--------------",it->task_id.c_str());
                it->ieventNum = 0;
                it->ieventStatus = 0;
                it->ieventInNum = 0;
                it->ieventOutNum = 0;
                cv::Point2f tmpdir;
                tmpdir.x = float(it->detect_areas.back().direction.front().x + it->detect_areas.back().direction.back().x) /2.0;
                tmpdir.y = float(it->detect_areas.back().direction.front().y + it->detect_areas.back().direction.back().y) /2.0;
                it->direction = tmpdir;
                cv::Point2f lineStart;  
                lineStart.x = float(it->detect_areas.back().line.front().x);
                lineStart.y = float(it->detect_areas.back().line.front().y);
                cv::Point2f lineEnd;
                lineEnd.x = float(it->detect_areas.back().line.back().x);
                lineEnd.y = float(it->detect_areas.back().line.back().y);
                it->line[0] = lineStart;
                it->line[1] = lineEnd;
                it->iCheckTime = GetCurrTimePoint();
                it->iFilterTime = GetCurrTimePoint();
                it->m_personSort = new srt::CSort();
                it->m_personCounter = new oc::CObjectCounter();
                it->mp4Activate = false;
                it->iscalScale = false;
                it->mp4Finshed = false;
                // srt::CSort* m_personSort = static_cast<srt::CSort*>(m_personSort);
                appPtr->set_analysis_rules(*it);
            }
            appPtr->set_result_ip(result_ip);
            appPtr->set_result_port(result_port);
            appPtr->set_licence_ip(licence_ip);
            appPtr->set_licence_port(licence_port);
            appPtr->start(true);
            apps.push_back(appPtr);
            usleep(800*1000);
        }

    }

    int pos = 0;
    int a = 0;
     recvMessage((void*)&a);

     while (1)
    {
        sleep(1);
    }
    
    for(auto w:apps)
    {
        w->stop();
        w->wait_for_task_finish();
        apps.erase(apps.begin()+pos);
        pos++;
    }
    std::vector<OneCardInferAppPtr>(apps).swap(apps); //回收内存空洞

    return 0;
}
