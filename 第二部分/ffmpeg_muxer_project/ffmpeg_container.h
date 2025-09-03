#ifndef _FFMPEG_CONTAINER_H                                                
#define _FFMPEG_CONTAINER_H  

#include "ffmpeg_config.h"
#include <pthread.h>


int init_ffmpeg_config_params(FFMPEG_CONFIG *config);
void close_stream(AVFormatContext *oc, OutputStream *ost);

#endif