#include <stdio.h>
#include <time.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#include <fcntl.h>
#include <getopt.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <chrono>
#include <map>
#include <sstream>
#include <string>
#include <utility>

#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

#define MEMORY_SIZE 500

void *sharedMemory_Param;

using namespace std;

std::map<std::string, std::string> stringToMap(const std::string &str)
{
    std::map<std::string, std::string> result;
    std::istringstream iss(str);
    std::string kv_pair;
    while (std::getline(iss, kv_pair, ','))
    {
        auto pos = kv_pair.find(':');
        if (pos != std::string::npos)
        {
            std::string key = kv_pair.substr(0, pos);
            std::string value = kv_pair.substr(pos + 1);
            result[key] = value;
        }
    }
    return result;
}

int cgiMain() {

    const char *pathname_param = "/etc/video_share_param";
    int proj_param_id = 65;
    key_t key_param = ftok(pathname_param, proj_param_id);

    int shmid_param = shmget(key_param, MEMORY_SIZE, IPC_CREAT | 0644); // 创建共享内存段
    if (shmid_param == -1)
    {
        printf("Failed to create Shared_param_memory...\n");
    }
    else
    {
        printf("Success Create Shared_Param Memory...\n");
    }

    sharedMemory_Param = shmat(shmid_param, 0, 0);
    printf("Content-type: text/html\n\n");
    std::string str((char *)sharedMemory_Param);
    std::map<std::string, std::string> map = stringToMap(str);
    string width = map.at("width");
    string height = map.at("height");
    string url = map.at("url");

    printf(
    "<html><head><title>CGI Date</title></head>"  
    "<body><h2>Camera_Param</h2><h3>Width=%s</h3><h3>Height=%s</h3><h3>Url=%s</h3>",
    width.c_str(), height.c_str(), url.c_str());
    printf("</body></html>");
 
    return 0;
}


