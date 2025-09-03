#include "ffmpeg_config.h"

int add_stream(OutputStream *ost, AVFormatContext *oc, AVCodec **codec, enum AVCodecID codec_id)
{
    //这个结构体可以是编码器 的上下文，也可以是解码器 的上下文，两者使用的是同一种数据结构。
    AVCodecContext *c = NULL;

    //查找编码器
    *codec = avcodec_find_encoder(codec_id);
    if (!(*codec))
    {
        printf("Can't not find any encoder");
    }
    else
    {
        printf("Success find encoder");
    }

    //创建输出码流的AVStream
    ost->stream = avformat_new_stream(oc, NULL);
    if (!ost->stream)
    {
        return -2;
    }
    //nb_streams 输入视频的AVStream 个数 就是当前有几种Stream，比如视频流、音频流、字幕，这样就算三种了,
    // s->nb_streams - 1其实对应的应是AVStream 中的 index
    ost->stream->id = oc->nb_streams - 1;
    //为编解码器上下文分配内存,也即是为AVCodecContext结构体分配内存，并将各字段设置为默认值
    c = avcodec_alloc_context3(*codec);
    if (!c)
    {
        return -3;
    }

    ost->enc = c;

   
    //匹配媒体类型
    switch ((*codec)->type)
    {
    case AVMEDIA_TYPE_AUDIO:

        c->sample_fmt = (*codec)->sample_fmts ? (*codec)->sample_fmts[0] : AV_SAMPLE_FMT_FLTP;
        c->bit_rate = 153600;
        c->sample_rate = 48000;
        c->channel_layout = AV_CH_LAYOUT_STEREO;
        c->channels = av_get_channel_layout_nb_channels(c->channel_layout);
        ost->stream->time_base = (AVRational){1, c->sample_rate};
        break;

    case AVMEDIA_TYPE_VIDEO:

        c->codec_id = codec_id;
        c->bit_rate = 40000; //SRT RTMP
        //分辨率必须是2的倍数
        c->width = WIDTH;
        c->height = HEIGHT;

        ost->stream->r_frame_rate.den = 1;
        ost->stream->r_frame_rate.num = 30;
        ost->stream->time_base = (AVRational){1, 30};

        c->time_base = ost->stream->time_base;
        c->gop_size = 30;
        c->pix_fmt = AV_PIX_FMT_YUV420P;
        c->max_b_frames = 0; //不要B帧

        break;

    default:
        break;
    }
    //头部添加sps pps
    if (oc->oformat->flags & AVFMT_GLOBALHEADER)
    {
        c->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    return 0;
}

int open_video(AVFormatContext *oc, AVCodec *codec, OutputStream *ost, AVDictionary *opt_arg)
{
    AVCodecContext *c = ost->enc;

    avcodec_open2(c, codec, NULL);
    ost->packet = av_packet_alloc();

    /* 将流参数复制到多路复用器 */
    avcodec_parameters_from_context(ost->stream->codecpar, c);
    return 0;
}

int open_audio(AVFormatContext *oc, AVCodec *codec, OutputStream *ost, AVDictionary *opt_arg)
{
    AVCodecContext *c = NULL;
    //int nb_samples = 1024;

    c = ost->enc;
    avcodec_open2(c, codec, NULL);
    ost->packet = av_packet_alloc();

    avcodec_parameters_from_context(ost->stream->codecpar, c);
    return 0;
}

void close_stream(AVFormatContext *oc, OutputStream *ost)
{
    avcodec_close(ost->enc);
    avcodec_free_context(&ost->enc);

    av_buffer_unref(&(ost->packet->buf));

    av_packet_unref(ost->packet);
    av_packet_free(&ost->packet);
}

int init_ffmpeg_config_params(FFMPEG_CONFIG *ffmpeg_config)
{
    AVOutputFormat *fmt = NULL;//音视频输出格式
    AVCodec *audio_codec = NULL;//音频编码器
    AVCodec *video_codec = NULL;//视频编码器
    int ret = 0;

    //av_register_all();
    //avformat_network_init();
    //流媒体类型判断
    if (ffmpeg_config->network_type == FLV_FILE)
    {
        //通过音视频格式上下文oc句柄为AVFormatContext分配内存，后期相关的函数就可以关联起来
        ret = avformat_alloc_output_context2(&ffmpeg_config->oc, NULL, "flv", ffmpeg_config->network_addr); //FLV
        if (ret < 0)
        {
            return -1;
        }
    }
    else if(ffmpeg_config->network_type == TS_FILE)
    {
        ret = avformat_alloc_output_context2(&ffmpeg_config->oc, NULL, "mpegts", ffmpeg_config->network_addr); //TS
        if (ret < 0)
        {
            return -1;
        }
    }
    //音视频输出格式上下文句柄fmt赋值关联 //AVFormatContext 
    fmt = ffmpeg_config->oc->oformat;
    /*指定编码器*/
    fmt->video_codec = ffmpeg_config->video_codec;
    fmt->audio_codec = ffmpeg_config->audio_codec;

    if (fmt->video_codec != AV_CODEC_ID_NONE)
    {
        //创建输出流
        ret = add_stream(&ffmpeg_config->video_stream, ffmpeg_config->oc, &video_codec, fmt->video_codec);
        if (ret < 0)
        {
            avcodec_free_context(&ffmpeg_config->video_stream.enc);
            close_stream(ffmpeg_config->oc, &ffmpeg_config->video_stream);
            avformat_free_context(ffmpeg_config->oc);
            return -1;
        }

        ret = open_video(ffmpeg_config->oc, video_codec, &ffmpeg_config->video_stream, NULL);
        if (ret < 0)
        {
            avformat_free_context(ffmpeg_config->oc);
        }
    }

    if (fmt->audio_codec != AV_CODEC_ID_NONE)
    {
        ret = add_stream(&ffmpeg_config->audio_stream, ffmpeg_config->oc, &audio_codec, fmt->audio_codec);
        if (ret < 0)
        {
            avcodec_free_context(&ffmpeg_config->audio_stream.enc);
            close_stream(ffmpeg_config->oc, &ffmpeg_config->audio_stream);
            avformat_free_context(ffmpeg_config->oc);
            return -1;
        }

        ret = open_audio(ffmpeg_config->oc, audio_codec, &ffmpeg_config->audio_stream, NULL);
        if (ret < 0)
        {
            avformat_free_context(ffmpeg_config->oc);
        }
    }

    av_dump_format(ffmpeg_config->oc, 0, ffmpeg_config->network_addr, 1);

    if (!(fmt->flags & AVFMT_NOFILE))
    {
        ret = avio_open(&ffmpeg_config->oc->pb, ffmpeg_config->network_addr, AVIO_FLAG_WRITE);
        if (ret < 0)
        {
            close_stream(ffmpeg_config->oc, &ffmpeg_config->video_stream);
            close_stream(ffmpeg_config->oc, &ffmpeg_config->audio_stream);
            avformat_free_context(ffmpeg_config->oc);
            return -1;
        }
    }

    avformat_write_header(ffmpeg_config->oc, NULL);
    return 0;
}


