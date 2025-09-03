CFLAGS=-g -Wall
LIB_FILES := -L./arm_opencv_source/lib
INCLUDE_LIBS := -I./arm_opencv_source/include 

CC=/opt/rv1126_rv1109_linux_sdk_v1.8.0_20210224/prebuilts/gcc/linux-x86/arm/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabihf/bin/arm-linux-gnueabihf-gcc
CPP=/opt/rv1126_rv1109_linux_sdk_v1.8.0_20210224/prebuilts/gcc/linux-x86/arm/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabihf/bin/arm-linux-gnueabihf-g++

all: sharemeomory_rv1126_cgi.cgi snap_rv1126_picture.cgi receive_server_post.cgi receive_server_get.cgi

install: libcgic.a
	cp libcgic.a /usr/local/lib
	cp cgic.h /usr/local/include
	
libcgic.a: cgic.o cgic.h
	rm -f libcgic.a

receive_server_post.cgi: receive_server_post.o
	$(CPP) $(CFLAGS) receive_server_post.cpp cgic.c -o receive_server_post.cgi

receive_server_get.cgi: receive_server_get.o
	$(CPP) $(CFLAGS) receive_server_get.cpp cgic.c -o receive_server_get.cgi	 

scan_dir_cgi.cgi: scan_dir_cgi.o 
	$(CC) $(CFLAGS) scan_dir_cgi.o -o scan_dir_cgi.cgi cgic.c

sharemeomory_rv1126_cgi.cgi: sharemeomory_rv1126_cgi.o 
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) sharemeomory_rv1126_cgi.cpp -o sharemeomory_rv1126_cgi.cgi -lopencv_calib3d -lopencv_core -lopencv_dnn -lopencv_features2d -lopencv_flann -lopencv_highgui -lopencv_imgcodecs -lopencv_imgproc -lopencv_ml -lopencv_objdetect -lopencv_photo -lopencv_shape -lopencv_stitching -lopencv_superres -lopencv_videoio -lopencv_video -lopencv_videostab

snap_rv1126_picture.cgi: snap_rv1126_picture.o 
	$(CPP) $(CFLAGS) $(LIB_FILES) $(INCLUDE_LIBS) snap_rv1126_picture.cpp cgic.c -o snap_rv1126_picture.cgi -lrt 

clean:
	rm -f *.o *.a *.cgi 


