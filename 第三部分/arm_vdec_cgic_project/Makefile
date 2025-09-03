CFLAGS=-g -Wall
LIB_FILES := -L./arm_opencv_source/lib
INCLUDE_LIBS := -I./arm_opencv_source/include 

CC=/opt/rv1126_rv1109_linux_sdk_v1.8.0_20210224/prebuilts/gcc/linux-x86/arm/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabihf/bin/arm-linux-gnueabihf-gcc
CPP=/opt/rv1126_rv1109_linux_sdk_v1.8.0_20210224/prebuilts/gcc/linux-x86/arm/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabihf/bin/arm-linux-gnueabihf-g++

all: start_fifo_cgi.cgi scan_dir_cgi.cgi stop_fifo_cgi.cgi start_record_cgi.cgi start_monitor_cgi.cpp stop_record_cgi.cgi sharemeomory_rv1126_cgi.cgi snap_rv1126_vdec_picture.cgi sharemeomory_vdec_param.cgi sharemeomory_vdec_cgi.cgi save_ffmpeg_config.cgi scan_video_cgi.cgi save_mp4_config.cgi

install: libcgic.a
	cp libcgic.a /usr/local/lib
	cp cgic.h /usr/local/include
	
libcgic.a: cgic.o cgic.h
	rm -f libcgic.a

msgqueue_receive: 
	$(CC) msgqueue_receive.cpp -o msgqueue_receive

fifo_write_cgi.cgi: fifo_write_cgi.o libcgic.a
	$(CC) $(CFLAGS) fifo_write_cgi.o -o fifo_write_cgi.cgi
	
mkfifo_cgi.cgi: mkfifo_cgi.o 
	$(CC) $(CFLAGS) mkfifo_cgi.o -o mkfifo_cgi.cgi cgic.c

receive_server_post.cgi: receive_server_post.o
	$(CPP) $(CFLAGS) receive_server_post.cpp cgic.c -o receive_server_post.cgi

receive_server_get.cgi: receive_server_get.o
	$(CPP) $(CFLAGS) receive_server_get.cpp cgic.c -o receive_server_get.cgi	 

scan_dir_cgi.cgi: scan_dir_cgi.o 
	$(CC) $(CFLAGS) scan_dir_cgi.o -o scan_dir_cgi.cgi cgic.c

scan_video_cgi.cgi: scan_video_cgi.o 
	$(CC) $(CFLAGS) scan_video_cgi.o -o scan_video_cgi.cgi cgic.c

start_record_cgi.cgi: start_record_cgi.o 
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) start_record_cgi.cpp cgic.c -o start_record_cgi.cgi

stop_record_cgi.cgi: stop_record_cgi.o 
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) stop_record_cgi.cpp cgic.c -o stop_record_cgi.cgi  

start_fifo_cgi.cgi: start_fifo_cgi.o 
	$(CC) $(CFLAGS) start_fifo_cgi.o -o start_fifo_cgi.cgi cgic.c

stop_fifo_cgi.cgi: stop_fifo_cgi.o 
	$(CC) $(CFLAGS) stop_fifo_cgi.o -o stop_fifo_cgi.cgi cgic.c

sharemeomory_rv1126_cgi.cgi: sharemeomory_rv1126_cgi.o 
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) sharemeomory_rv1126_cgi.cpp -o sharemeomory_rv1126_cgi.cgi -lopencv_calib3d -lopencv_core -lopencv_dnn -lopencv_features2d -lopencv_flann -lopencv_highgui -lopencv_imgcodecs -lopencv_imgproc -lopencv_ml -lopencv_objdetect -lopencv_photo -lopencv_shape -lopencv_stitching -lopencv_superres -lopencv_videoio -lopencv_video -lopencv_videostab

sharemeomory_vdec_cgi.cgi: sharemeomory_vdec_cgi.o 
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) sharemeomory_vdec_cgi.cpp cgic.c -o sharemeomory_vdec_cgi.cgi -lopencv_calib3d -lopencv_core -lopencv_dnn -lopencv_features2d -lopencv_flann -lopencv_highgui -lopencv_imgcodecs -lopencv_imgproc -lopencv_ml -lopencv_objdetect -lopencv_photo -lopencv_shape -lopencv_stitching -lopencv_superres -lopencv_videoio -lopencv_video -lopencv_videostab

sharemeomory_vdec_param.cgi: sharemeomory_vdec_param.o
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) sharemeomory_vdec_param.cpp cgic.c -o sharemeomory_vdec_param.cgi -lrt

snap_rv1126_vdec_picture.cgi: snap_rv1126_vdec_picture.o 
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) snap_rv1126_vdec_picture.cpp cgic.c -o snap_rv1126_vdec_picture.cgi -lrt 

save_ffmpeg_config.cgi: save_ffmpeg_config.o 
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) save_ffmpeg_config.cpp cgic.c cJSON/cJSON.c -o save_ffmpeg_config.cgi -lrt 

save_mp4_config.cgi: save_mp4_config.o 
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) save_mp4_config.cpp cgic.c cJSON/cJSON.c -o save_mp4_config.cgi -lrt

clean:
	rm -f *.o *.a *.cgi capture cgicunittest arm_fifo_read


