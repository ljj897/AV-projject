hide := @
ECHO := echo

G++ := /opt/rv1126_rv1109_linux_sdk_v1.8.0_20210224/prebuilts/gcc/linux-x86/arm/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabihf/bin/arm-linux-gnueabihf-g++
CFLAGS := -I./include/rkmedia \
			-I./include/rkaiq/common \
			-I./include/rkaiq/xcore \
			-I./include/rkaiq/uAPI \
			-I./include/rkaiq/algos \
			-I./include/rkaiq/iq_parser \
			-I./rknn_rockx_include \
			-I./im2d_api          \
			-I./arm_libx264/include \
			-I./arm32_ffmpeg_srt/include \
			-I./arm_opencv_source/include

LIB_FILES := -L./rv1126_lib  -L./arm_opencv_source/lib

LD_FLAGS := -lpthread -leasymedia -ldrm -lrockchip_mpp \
	        -lavformat -lavcodec -lswresample -lavutil \
			-lasound -lv4l2 -lv4lconvert -lrga \
			-lRKAP_ANR -lRKAP_Common -lRKAP_3A \
			-lmd_share -lrkaiq -lod_share  -lopencv_core -lopencv_dnn \
            -lopencv_features2d -lopencv_flann -lopencv_highgui \
            -lopencv_imgcodecs -lopencv_imgcodecs -lopencv_imgproc \
            -lopencv_ml -lopencv_objdetect -lopencv_photo -lopencv_shape \
            -lopencv_stitching -lopencv_superres -lopencv_videoio -lopencv_video \
            -lopencv_calib3d -lrockx -lrknn_api	
			
CFLAGS += -DRKAIQ

all:
	$(G++) rv1126_vdec_stream.cpp $(CFLAGS) $(LIB_FILES) $(LD_FLAGS) cJSON/cJSON.c -o rv1126_vdec_stream
	$(hide)$(ECHO) "Build Done ..."