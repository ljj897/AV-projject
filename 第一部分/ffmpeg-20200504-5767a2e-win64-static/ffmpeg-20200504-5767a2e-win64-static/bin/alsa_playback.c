#include <pthread.h>
#include "alsa_playback.h"
#include "alsa_queue.h"
#include "zlog_module.h"

extern FILE * pcm_file;


S_ALSA_PACK *dequeue_alsa_pack(unsigned int task_id)
{
    struct list_head *list = NULL;
    S_ALSA_PACK *pack = NULL;

    list = dequeue_alsa_queue_wait(task_id, list);
    if (list != NULL)
    {
        pack = list_entry(list, S_ALSA_PACK, list);
	zlog_info(get_category(), "[ALSA] dequeue alsa queue success");
        return pack;
    }
    else
    {
        zlog_info(get_category(), "[ALSA] dequeue alsa queue  == null error");
        return NULL;
    }
}

void *alsa_playback_proc(void *arg)
{
	pthread_detach(pthread_self());
	zlog_info(get_category(), "%s running......", __FUNCTION__);

	int rc;
	int err;

	snd_pcm_t *gp_handle;  //调用snd_pcm_open打开PCM设备返回的文件句柄，后续的操作都使用是、这个句柄操作这个PCM设备
	snd_pcm_hw_params_t *gp_params;  //设置流的硬件参数
	snd_pcm_uframes_t g_frames;    //snd_pcm_uframes_t其实是unsigned long类型

	rc = snd_pcm_open(&gp_handle, "default", SND_PCM_STREAM_PLAYBACK, 0);    
	if (rc < 0) 
	{    	
	  zlog_info(get_category(), "unable to open pcm device"); 
	  return -1;   
	}

	//配置硬件参数结构体
	snd_pcm_hw_params_t *params;

	//params申请内存
	snd_pcm_hw_params_malloc(&params);

	int dir;
	//使用pcm设备初始化hwparams
	err = snd_pcm_hw_params_any(gp_handle, params);
	if (err < 0)
	{
	  zlog_info(get_category(), "Can not configure this PCM device: %s\n", snd_strerror(err));
	  exit(1);
	}

	//设置多路数据在buffer中的存储方式
	//SND_PCM_ACCESS_RW_INTERLEAVED每个周期(period)左右声道的数据交叉存放
	err = snd_pcm_hw_params_set_access(gp_handle, params, SND_PCM_ACCESS_RW_INTERLEAVED);
	if (err < 0)
	{
          zlog_info(get_category(), "Failed to set PCM device to interleaved: %s\n", snd_strerror(err));
	  exit(1);
	}

	//设置16位采样格式，S16为有符号16位,LE是小端模式
	err = snd_pcm_hw_params_set_format(gp_handle, params, SND_PCM_FORMAT_S16_LE);
	if (err < 0)
	{
		//zlog_info(get_category(), "Failed to set PCM device to 16-bit signed PCM: %s\n", snd_strerror(err));
		//exit(1);
	}

	//设置声道数,双声道
	err = snd_pcm_hw_params_set_channels(gp_handle, params, 2);
	if (err < 0)
	{
	  zlog_info(get_category(), "Failed to set PCM device to mono: %s\n", snd_strerror(err));
          exit(1);
	}

	//采样率48000
	int val = 48000;
	//设置采样率,如果采样率不支持，会用硬件支持最接近的采样率
	err = snd_pcm_hw_params_set_rate_near(gp_handle, params, &val, &dir);
	if (err < 0)
	{
	  zlog_info(get_category(), "Failed to set PCM device to sample rate =%d: %s\n", val, snd_strerror(err));
		//exit(1);
	} 


	unsigned int buffer_time, period_time;
	//获取最大的缓冲时间,buffer_time单位为us,500000us=0.5s
	snd_pcm_hw_params_get_buffer_time_max(params, &buffer_time, 0);
	if (buffer_time > 500000)
	  buffer_time = 500000;

	//设置缓冲时间
	buffer_time = 1024 * 2;
	err = snd_pcm_hw_params_set_buffer_time_near(gp_handle, params, &buffer_time, 0);
	if (err < 0)
	{
		//zlog_info(get_category(), "Failed to set PCM device to buffer time =%d: %s\n", buffer_time, snd_strerror(err));
		//exit(1);
	}

	period_time = 1024;
	//设置周期时间
	err = snd_pcm_hw_params_set_period_time_near(gp_handle, params, &period_time, 0);
	if (err < 0)
	{
		//zlog_info(get_category(), "Failed to set PCM device to period time =%d: %s\n", period_time, snd_strerror(err));
		//exit(1);
	}

#if 0
	err = snd_pcm_sw_params_set_stop_threshold(gp_handle, params, 4096);
	if (err < 0)
	{
	   zlog_info(get_category(), "Failed to set stop threadhold");
	   //exit(1);
	}
#endif

	//让这些参数作用于PCM设备
	rc = snd_pcm_hw_params(gp_handle, params);
	if (rc < 0)
	{
		zlog_info(get_category(), "unable to set hw parameters: %s\n", snd_strerror(rc));
		exit(1);
	}

	int start_playback = 0;
	while(1)
	{
#if 0
		int tmp_size = alsa_queue_size(0);
		if (tmp_size > 10)
		{
			start_playback = 1;
		}

		if (start_playback != 1)
		{
			usleep(20 * 1000);
			continue;
		}
#endif
		S_ALSA_PACK *pack = dequeue_alsa_pack(1);
		fwrite(pack->buffer, 1, pack->frames, pcm_file);
#if 1
		//while(rc = snd_pcm_writei(gp_handle, pack->buffer, 1024) < 0)
		//{

		rc = snd_pcm_writei(gp_handle, pack->buffer, 1024);

			zlog_info(get_category(), "[ALSA TEST 111] rc : %u\n", rc);
			if (rc == -EPIPE) {
				zlog_info(get_category(), "[ALSA TEST 111] underrun occurred\n");
				err=snd_pcm_prepare(gp_handle);
				if( err <0){
					zlog_info(get_category(), "[ALSA TEST] can not recover from underrun: %s\n",snd_strerror(err));
				}
			}
			else if (rc < 0) {
				zlog_info(get_category(),"[ALSA TEST] error from writei: %s\n",snd_strerror(rc));
			}
			/*else if (rc != (int)pack->frames) {
				zlog_info(get_category(),"[ALSA TEST] short write, write %d frames\n", rc);
			}*/
		//}


#endif
		if(pack != NULL)
		{
                    if(pack->buffer !=NULL )
		    {
		       free(pack->buffer);
		       pack->buffer = NULL;
		    }
		   free(pack);
		   pack = NULL;
		}
	}

	return NULL;
}
