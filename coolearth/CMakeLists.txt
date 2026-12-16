cmake_minimum_required(VERSION 2.6.4)
project(CFS_COOLEARTH C)

include_directories(fsw/src)
include_directories(fsw/platform_inc)
include_directories(${mipea_MISSION_DIR}/src)   # GPIO library, same one gpio_demo uses

aux_source_directory(fsw/src APP_SRC_FILES)

add_cfe_app(coolearth ${APP_SRC_FILES})
