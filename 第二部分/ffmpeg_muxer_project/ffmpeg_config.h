#ifndef _FFMPEG_CONFIG_H 
#define _FFMPEG_CONFIG_H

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
#include "libavutil/time.h"
}

#define NETWORK_NUM (50)
#define NETWORK_ADDR_LENGTH (2000)

#define WIDTH 1920
#define HEIGHT 1080
#define GOPSIZE 5

#define FLV_FILE 0
#define TS_FILE 1


typedef struct
{
    AVStream *stream;
    AVCodecContext *enc;
    int64_t next_pts;
    int samples_count;
    AVPacket *packet;
} OutputStream;

typedef struct
{
    unsigned int config_id;//
    int network_type;  //保存流媒体文件类型
    char network_addr[NETWORK_ADDR_LENGTH]; //保存流媒体地址
    enum AVCodecID video_codec;  //
    enum AVCodecID audio_codec;  //
    OutputStream video_stream;//视频输出流
    OutputStream audio_stream;//音频输出流
    AVFormatContext *oc;//音视频格式上下文句柄
} FFMPEG_CONFIG;

#endif