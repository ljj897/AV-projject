#include <assert.h>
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

#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/highgui/highgui.hpp>
#include "cJSON/cJSON.h"

// #include "common/sample_common.h"
#include "include/rkmedia/rkmedia_common.h"
#include "include/rkmedia/rkmedia_vdec.h"
#include "rkmedia_api.h"
#include "rockx.h"

#define __STDC_CONSTANT_MACROS
extern "C"
{
#include <libavutil/avassert.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libavutil/mathematics.h>
#include <libavutil/timestamp.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#include <libavcodec/avcodec.h>
#include <libavfilter/buffersink.h>
#include <libavfilter/buffersrc.h>
#include "libavutil/time.h"
}

#include <mqueue.h>
#include <sys/msg.h>

#define CAMERA_PATH "rkispp_scale0"
#define CAMERA_ID 0
#define CAMERA_CHN 0
#define VENC_CHN 0
#define VDEC_CHN 1
#define MUXER_CHN 0

#define WIDTH 640
#define HEIGHT 480

#define MEMORY_SIZE 500

using namespace cv;

#define MSG_NAME "/msg_file_vdec"
#define OUTPUT_URL "/tmp/record.ts"
#define OUTPUT_MP4 "/tmp/output_record.mp4"

union semun
{
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

AVStream *video_st;
AVFormatContext *ofmt_ctx;
AVFormatContext *m_pInFmtCtx = NULL;
AVPacket *packet;

void *sharedMemory_Video;
void *sharedMemory_Param;

int semid;
struct sembuf sem_p;
struct sembuf sem_v;



int msgid;

int start_record = 0;
int start_remoting_monitor = 0;

rockx_handle_t face_det_handle;

typedef struct
{
    long mtype;
    int data;
} Message;

Message message;

pthread_mutex_t ffmpeg_lock = PTHREAD_MUTEX_INITIALIZER;

AVPacket filtered_packet;
const AVBitStreamFilter *bsfc;
AVBSFContext *bsf;
AVBitStreamFilterContext *h264bsfc;
AVRational framerate;

AVOutputFormat *ofmt = NULL;
// 创建输入AVFormatContext对象和输出AVFormatContext对象
AVFormatContext *ifmt_ctx = NULL;

AVFormatContext *output_format_context = NULL;
AVStream *video_stream = NULL;
AVDictionary *opts = NULL;

// AVPacket pkt;
int stream_index = 0;
int *stream_mapping = NULL;
int stream_mapping_size = 0;

static RK_U32 gu32FileIdx;

void handle_quit_signal(int sig)
{
    printf("vi_program quit....\n");
}

void nv12ToBgr(uint8_t *data, int width, int height, uint8_t *bgr)
{
    cv::Mat yuvMat(height + height / 2, width, CV_8UC1, (uchar *)data); // YUV的Mat矩阵
    cv::Mat bgrMat(height, width, CV_8UC3, bgr);                     // bgr的Mat矩阵
    cv::cvtColor(yuvMat, bgrMat, cv::COLOR_YUV2RGB_YV12);
}

void *read_msg_thread(void *args)
{
    size_t size;
    struct msgbuf pmsgbuf;
    char filename[60];

    unsigned char *bgr = (unsigned char *)malloc(WIDTH * HEIGHT * 3);

    while (1)
    {
        size = msgrcv(msgid, &message, sizeof(int), 1, 0);
        if (size > 0)
        {
            printf("id: %d receiced: %d\n", msgid, message.data);
            if (message.data == 1)
            {
                printf("Snap Start...\n");
                srand(time(NULL)); // 生成随机数
                int random_number = rand();
                Mat tmp_img = Mat(HEIGHT, WIDTH, CV_8UC1, sharedMemory_Video); // 把RV1126的VI数据转换成Mat矩阵
                nv12ToBgr(tmp_img.data, WIDTH, HEIGHT, bgr);                   // NV12转换成BGR
                cv::Mat bgrMat(HEIGHT, WIDTH, CV_8UC3, bgr);                   //
                sprintf(filename, "/www/Image/vdec_%d.jpg", rand());           // sprintf修改名称，名称前缀是vdec_xxx.jpg,xxx是随机生成的数字
                imwrite(filename, bgrMat);
            }

            if (message.data == 2)
            {
                start_record = 1;
            }

            if (message.data == 3)
            {
                start_record = 0;
            }

            if (message.data == 4)
            {
                if (execl("/userdata/rv1126_vdec_stream", "rv1126_vdec_stream", NULL, (char *)NULL) == -1)
                {
                    printf("execl success...\n");
                }
                else
                {
                    printf("execl failed...\n");
                }
            }
        }
    }
}

void *read_ffmpeg_thread(void *args)
{
    pthread_detach(pthread_self());
    MB_IMAGE_INFO_S stImageInfo = {WIDTH, HEIGHT, WIDTH, HEIGHT, IMAGE_TYPE_YUV420P};
    int ret;
    int frame_index = 0;

    while (1)
    {
        if (av_read_frame(m_pInFmtCtx, packet) >= 0)
        {
            MEDIA_BUFFER mb = RK_MPI_MB_CreateImageBuffer(&stImageInfo, RK_TRUE, MB_FLAG_NOCACHED);
            memcpy(RK_MPI_MB_GetPtr(mb), packet->data, packet->size);
            RK_MPI_MB_SetSize(mb, packet->size);           
#if 1
            if (start_record == 1)
            {
                packet->stream_index = 0;
                AVRational time_base1 = m_pInFmtCtx->streams[0]->time_base;
                int64_t calc_duration = (double)AV_TIME_BASE / av_q2d(m_pInFmtCtx->streams[0]->r_frame_rate);
                packet->pts = (double)(frame_index * calc_duration) / (double)(av_q2d(time_base1) * AV_TIME_BASE);
                packet->dts = packet->pts;
                packet->duration = (double)calc_duration / (double)(av_q2d(time_base1) * AV_TIME_BASE);
                frame_index++;

                av_packet_rescale_ts(packet, m_pInFmtCtx->streams[0]->time_base, output_format_context->streams[0]->time_base);
                ret = av_write_frame(output_format_context, packet);
                if (ret < 0)
                {
                    fprintf(stderr, "Error muxing packet\n");
                    break;
                }
                av_packet_unref(packet);
            }
#endif
            RK_MPI_SYS_SendMediaBuffer(RK_ID_VDEC, VDEC_CHN, mb);
            RK_MPI_MB_ReleaseBuffer(mb);
        }
    }

    return NULL;
}

void *rv1126_vdec_thread(void *args)
{
    pthread_detach(pthread_self());
    MEDIA_BUFFER mb;
    char buffer[50];

    while (1)
    {
        mb = RK_MPI_SYS_GetMediaBuffer(RK_ID_VDEC, VDEC_CHN, -1);
        if (!mb)
        {
            printf("Get vdec Mb Break.....\n");
            break;
        }

        Mat sharememory_mat = Mat(HEIGHT, WIDTH, CV_8UC1, RK_MPI_MB_GetPtr(mb));

        auto now = std::chrono::system_clock::now();
        std::time_t now_time = std::chrono::system_clock::to_time_t(now);
        std::tm *ptm = std::localtime(&now_time);

        // 使用std::put_time进行格式化
        std::ostringstream oss;
        oss << std::put_time(ptm, "%Y-%m-%d %H:%M:%S");
        std::string time_str = oss.str();

        cv::putText(sharememory_mat, time_str, cv::Point(10, 50), 
        cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 255, 255), 1);

        semop(semid, &sem_p, 1);
        memcpy(sharedMemory_Video, RK_MPI_MB_GetPtr(mb), RK_MPI_MB_GetSize(mb));
        semop(semid, &sem_v, 1);

        printf("Get VDEC One Frame.......\n");
        RK_MPI_MB_ReleaseBuffer(mb);
    }

    return NULL;
}

int main(int argc, char *argv[])
{

#if 1
    FILE *file = fopen("/www/cjson_dir/network_detail.json", "r");
    if (file == NULL)
    {
        perror("打开文件时出错");
        return EXIT_FAILURE;
    }
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *data = (char *)malloc(length + 1);
    fread(data, 1, length, file);
    data[length] = '\0';

    cJSON *json = cJSON_Parse(data);
    if (json == NULL)
    {
        printf("json parse error....\n");
    }
    
    cJSON *url_address_json = cJSON_GetObjectItem(json, "url_address");
    char *network_address = url_address_json->valuestring;

    cJSON *record_file_json = cJSON_GetObjectItem(json, "record_file");
    char *record_file = record_file_json->valuestring;
#endif

    key_t key_msg;
    key_msg = ftok(MSG_NAME, 'k');

    msgid = msgget(key_msg, 0655 | IPC_CREAT);
    printf("msgid = %d\n", msgid);

    int ret;
    VDEC_CHN_ATTR_S stVdecAttr;
    stVdecAttr.enCodecType = RK_CODEC_TYPE_H264;
    stVdecAttr.enMode = VIDEO_MODE_FRAME;
    stVdecAttr.enDecodecMode = VIDEO_DECODEC_SOFTWARE;
    ret = RK_MPI_VDEC_CreateChn(VDEC_CHN, &stVdecAttr);
    if (ret)
    {
        printf("Create Vdec[0] failed! ret=%d\n", ret);
        return -1;
    }
    else
    {
        printf("Create Vdec[0] Success!\n");
    }

#if 1
    key_t sem_key = ftok("/etc/semfile", 65);     // 生成IPC键值
    semid = semget(sem_key, 1, 0666 | IPC_CREAT); // 创建信号量集合，只有一个信号量
    union semun sem_union;
    sem_union.val = 1;                   // 初始化信号量为1
    semctl(semid, 0, SETVAL, sem_union); // 设置信号量的值

    sem_p = {0, -1, 0};
    sem_v = {0, 1, 0};
#endif

    const char *pathname = "/etc/video_share_vdec";
    int proj_id = 65;
    key_t key = ftok(pathname, proj_id);

    int shmid = shmget(key, WIDTH * HEIGHT * 3 / 2, IPC_CREAT | 0644); // 创建共享内存段
    if (shmid == -1)
    {
        printf("Failed to create shared memory...\n");
    }
    else
    {
        printf("Success Create Shared Memory...\n");
    }

    sharedMemory_Video = shmat(shmid, 0, 0);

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

    int nRet;
    // 该函数用于打开多媒体数据并且获得一些相关的信息
    avformat_network_init();
    //if (avformat_open_input(&m_pInFmtCtx, "udp://192.168.100.66:8080", 0, 0) < 0)
    if (avformat_open_input(&m_pInFmtCtx, network_address, 0, 0) < 0)
    {
        printf("failed to open input file\n");
    }
    printf("==> avformat_open_input!\n");

    // 可以使用avformat_find_stream_info()获取更多的码流信息。比如获取视频帧率、视频宽高，重新计算最大分析时长，打开解码器解码获取codec数据
    avformat_find_stream_info(m_pInFmtCtx, nullptr);
    printf("===========Input Information==========\n");

    // 通过av_find_best_stream()函数来获取流的索引
    int nVideo_indx = av_find_best_stream(m_pInFmtCtx, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    if (nVideo_indx < 0)
    {
        avformat_free_context(m_pInFmtCtx);
    }
    printf("==> av_find_best_stream!\n");
    packet = av_packet_alloc();

    framerate = m_pInFmtCtx->streams[0]->avg_frame_rate;

    char buffer[500];
    sprintf(buffer, "width:%d,height:%d,url:%s", m_pInFmtCtx->streams[0]->codecpar->width, m_pInFmtCtx->streams[0]->codecpar->height, network_address);
    memcpy(sharedMemory_Param, buffer, MEMORY_SIZE);

    char output_file[500];
    sprintf(output_file, "/tmp/%s", record_file);
    avformat_alloc_output_context2(&output_format_context, NULL, NULL, output_file);

    printf("hhhhhhhhhhhhhhhhhhhhhhhhh\n");

    video_stream = avformat_new_stream(output_format_context, NULL);
    if (video_stream == NULL)
    {
        fprintf(stderr, "Failed to create video stream\n");
    }

    printf("kkkkkkkkkkkkkkkkkkkkkkk\n");

    //avcodec_parameters_copy(video_stream->codecpar, m_pInFmtCtx->streams[0]->codecpar);
    avcodec_parameters_copy(video_stream->codecpar, m_pInFmtCtx->streams[nVideo_indx]->codecpar);
    av_dump_format(output_format_context, 0, OUTPUT_MP4, 1);

    printf("uuuuuuuuuuuuuuuuuuuuuuuuuu\n");

    avio_open(&output_format_context->pb, output_file, AVIO_FLAG_WRITE);

    av_dict_set(&opts, "movflags", "frag_keyframe+empty_moov+default_base_moof", 0);
    ret = avformat_write_header(output_format_context, &opts);
    if (ret < 0)
    {
    }

    pthread_t pid;
    pthread_create(&pid, NULL, read_ffmpeg_thread, NULL);
    pthread_create(&pid, NULL, rv1126_vdec_thread, NULL);
    pthread_create(&pid, NULL, read_msg_thread, NULL);

    while (1)
    {
    }

    RK_MPI_VDEC_DestroyChn(VDEC_CHN);

    return 0;
}
