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
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <fcntl.h>
#include <unistd.h>
#include <malloc.h>
#include <string.h>
#include "include/rkmedia/rkmedia_api.h"
#include "include/rkmedia/rkmedia_common.h"
#include "rkmedia_api.h"
#include "common/sample_common.h"

#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/opencv.hpp>
#include <mqueue.h>
#include <sys/msg.h>

#define CAMERA_PATH "rkispp_scale0"
#define PIPE_ID 0
#define CHN_ID 0
#define RGA_ID 0
#define WIDTH 1920
#define HEIGHT 1080

using namespace cv;
using namespace std;

#define FIFO_NAME "/etc/my_fifo"
#define MSG_NAME "/msg_file"

static bool quit = false;
char *shmaddr;
void *sharedMemory;

int flagsOld; // 获取标志
int flagsNew; // 加入O_NONBLOCK非阻塞标志
int fd;

int snap_flag = 0;
int start_record = 0;

int msgid;

typedef struct
{
    long mtype;
    int data;
} Message;

Message message;

void handle_quit_signal(int sig)
{
    printf("vi_program quit....\n");
    quit = true;
}

void nv12ToBgr(uint8_t *data, int width, int height, uint8_t *bgr)
{
    cv::Mat yuv(height + height / 2, width, CV_8UC1, (uchar *)data); // YUV的Mat矩阵
    cv::Mat bgrMat(height, width, CV_8UC3, bgr);                     // bgr的Mat矩阵
    cv::cvtColor(yuv, bgrMat, cv::COLOR_YUV2BGR_NV12);               // 调用cvtColor那YUV转换成BGR
}

void *read_msg_thread(void *args)
{
    size_t size;
    struct msgbuf pmsgbuf;
    char filename[60];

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
                Mat tmp_img = Mat(HEIGHT, WIDTH, CV_8UC3, sharedMemory); // 把RV1126的VI数据转换成Mat矩阵
                //nv12ToBgr(tmp_img.data, WIDTH, HEIGHT, bgr); // NV12转换成BGR
                //cv::Mat bgrMat(HEIGHT, WIDTH, CV_8UC3, bgr); //
                sprintf(filename, "/www/Image/file_%d.jpg", rand());// sprintf修改名称，名称前缀是file_xxx.jpg,xxx是随机生成的数字
                imwrite(filename, tmp_img);
            }
        }
    }
}

void *get_camera_vi_thread(void *args)
{
    MEDIA_BUFFER mb = NULL;

    while (!quit)
    {
        mb = RK_MPI_SYS_GetMediaBuffer(RK_ID_VI, CHN_ID, -1);
        if (!mb)
        {
            printf("get Vi mb break....\n");
            break;
        }

        RK_MPI_SYS_SendMediaBuffer(RK_ID_RGA, 0, mb);
        //memcpy(sharedMemory, RK_MPI_MB_GetPtr(mb), RK_MPI_MB_GetSize(mb));
        RK_MPI_MB_ReleaseBuffer(mb);
    }
    
    return NULL;
}

void *get_vi_rga_thread(void *args)
{
    MEDIA_BUFFER mb = NULL;
    while (!quit)
    {
        mb = RK_MPI_SYS_GetMediaBuffer(RK_ID_RGA, RGA_ID, -1);
        if (!mb)
        {
            printf("get Vi mb break....\n");
            break;
        }

        memcpy(sharedMemory, RK_MPI_MB_GetPtr(mb), RK_MPI_MB_GetSize(mb));
        RK_MPI_MB_ReleaseBuffer(mb);
    }
}

void *camera_venc_thread(void *args)
{
    MEDIA_BUFFER mb = NULL;
    FILE *h264_file = fopen("test_camera_venc.h264", "w+");

    while (1)
    {
        mb = RK_MPI_SYS_GetMediaBuffer(RK_ID_VENC, CHN_ID, -1);
        if (!mb)
        {
            printf("get Venc mb break....\n");
            break;
        }

        fwrite(RK_MPI_MB_GetPtr(mb), RK_MPI_MB_GetSize(mb), 1, h264_file);
        RK_MPI_MB_ReleaseBuffer(mb);
    }
}

int main(int argc, char *argv[])
{
    signal(SIGINT, handle_quit_signal);

    const char *pathname = "/etc/video_share_rgb";
    int proj_id = 65;
    key_t key = ftok(pathname, proj_id);

    key_t key_msg;
    key_msg = ftok(MSG_NAME, 'k');

    msgid = msgget(key_msg, 0655 | IPC_CREAT);
    printf("msgid = %d\n", msgid);

    int shmid = shmget(key, WIDTH * HEIGHT * 3 , IPC_CREAT | 0644); // 创建共享内存段
    if (shmid == -1)
    {
        printf("Failed to create shared memory...\n");
    }
    else
    {
        printf("Success Create Shared Memory...\n");
    }

    sharedMemory = shmat(shmid, 0, 0);

    int ret;
    VI_CHN_ATTR_S vi_chn_attr;
    vi_chn_attr.pcVideoNode = CAMERA_PATH;
    vi_chn_attr.u32Width = 1920;
    vi_chn_attr.u32Height = 1080;
    vi_chn_attr.enPixFmt = IMAGE_TYPE_NV12;
    vi_chn_attr.u32BufCnt = 3;
    vi_chn_attr.enBufType = VI_CHN_BUF_TYPE_MMAP;
    vi_chn_attr.enWorkMode = VI_WORK_MODE_NORMAL;
    ret = RK_MPI_VI_SetChnAttr(PIPE_ID, CHN_ID, &vi_chn_attr);
    if (ret)
    {
        printf("Create VI Failed...\n");
        return -1;
    }
    else
    {
        printf("Create VI Success...\n");
    }

    ret = RK_MPI_VI_EnableChn(PIPE_ID, CHN_ID);
    if (ret)
    {
        printf("Enable VI Failed...\n");
        return -1;
    }
    else
    {
        printf("Enable VI Success...\n");
    }

#if 1
    // 初始化rga属性
    RGA_ATTR_S stRgaAttr;
    stRgaAttr.bEnBufPool = RK_TRUE;
    stRgaAttr.u16BufPoolCnt = 3;
    stRgaAttr.u16Rotaion = 0;
    stRgaAttr.stImgIn.u32X = 0;
    stRgaAttr.stImgIn.u32Y = 0;
    stRgaAttr.stImgIn.imgType = IMAGE_TYPE_NV12;
    stRgaAttr.stImgIn.u32Width = WIDTH;
    stRgaAttr.stImgIn.u32Height = HEIGHT;
    stRgaAttr.stImgIn.u32HorStride = WIDTH;
    stRgaAttr.stImgIn.u32VirStride = HEIGHT;
    stRgaAttr.stImgOut.u32X = 0;
    stRgaAttr.stImgOut.u32Y = 0;
    stRgaAttr.stImgOut.imgType = IMAGE_TYPE_RGB888;
    stRgaAttr.stImgOut.u32Width = WIDTH;
    stRgaAttr.stImgOut.u32Height = HEIGHT;
    stRgaAttr.stImgOut.u32HorStride = WIDTH;
    stRgaAttr.stImgOut.u32VirStride = HEIGHT;
    ret = RK_MPI_RGA_CreateChn(0, &stRgaAttr); // rga通道
    if (ret)
    {
        printf("ERROR: Create rga[0] falied! ret=%d\n", ret);
        return -1;
    }
#endif


#if 0
    MPP_CHN_S vi_chns;
    vi_chns.enModId = RK_ID_VI;
    vi_chns.s32ChnId = 0;

    MPP_CHN_S rga_chns;
    vi_chns.enModId = RK_ID_RGA;
    vi_chns.s32ChnId = 0;

    ret = RK_MPI_SYS_Bind(&vi_chns, &rga_chns);
    printf("ret = %d\n", ret);
#endif

#if 0
    VENC_CHN_ATTR_S venc_chn_attr;
    memset(&venc_chn_attr, 0, sizeof(VENC_CHN_ATTR_S));
    venc_chn_attr.stVencAttr.u32PicWidth = WIDTH;
    venc_chn_attr.stVencAttr.u32PicHeight = HEIGHT;
    venc_chn_attr.stVencAttr.u32VirWidth = WIDTH;
    venc_chn_attr.stVencAttr.u32VirHeight = HEIGHT;
    venc_chn_attr.stVencAttr.imageType = IMAGE_TYPE_NV12;

    venc_chn_attr.stVencAttr.enType = RK_CODEC_TYPE_H264;
    venc_chn_attr.stVencAttr.u32Profile = 77;
    venc_chn_attr.stRcAttr.enRcMode = VENC_RC_MODE_H264CBR;
    venc_chn_attr.stRcAttr.stH264Cbr.u32Gop = 25;
    venc_chn_attr.stRcAttr.stH264Cbr.u32BitRate = 1920 * 1080;
    venc_chn_attr.stRcAttr.stH264Cbr.fr32DstFrameRateDen = 1;
    venc_chn_attr.stRcAttr.stH264Cbr.fr32DstFrameRateNum = 25;
    venc_chn_attr.stRcAttr.stH264Cbr.u32SrcFrameRateDen = 1;
    venc_chn_attr.stRcAttr.stH264Cbr.u32SrcFrameRateNum = 25;

    ret = RK_MPI_VENC_CreateChn(0, &venc_chn_attr);
    if (ret)
    {
        printf("ERROR: Create venc failed!\n");
        exit(0);
    }
#endif
    ret = RK_MPI_VI_StartStream(PIPE_ID, CHN_ID);
    if (ret)
    {
        printf("RK_MPI_VI_StartStream Failed...\n");
        return -1;
    }
    else
    {
        printf("RK_MPI_VI_StartStream Success...\n");
    }
#if 1

    pthread_t pid;
    pthread_create(&pid, NULL, read_msg_thread, NULL);
    pthread_create(&pid, NULL, get_camera_vi_thread, NULL);
    pthread_create(&pid, NULL, get_vi_rga_thread, NULL);
    
    while (!quit)
    {
        sleep(1);
    }

    RK_MPI_VI_DisableChn(0, 0);
    RK_MPI_RGA_DestroyChn(0);

    if (shmdt(shmaddr) == -1)
    {
        perror("shmdt failed");
        exit(EXIT_FAILURE);
    }

    // 删除共享内存段
    if (shmctl(shmid, IPC_RMID, 0) == -1)
    {
        perror("shmctl failed");
        exit(EXIT_FAILURE);
    }

#endif
    return 0;
}
