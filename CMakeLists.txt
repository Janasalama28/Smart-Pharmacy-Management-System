
cmake_minimum_required(VERSION 3.20)

project(SmartPharmacy)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(
    C:/msys64/ucrt64/include/wx-3.2
    C:/msys64/ucrt64/lib/wx/include/msw-unicode-3.2
    C:/msys64/ucrt64/include
)

add_definitions(-DWXUSINGDLL -D__WXMSW__)

link_directories(C:/msys64/ucrt64/lib)

add_executable(SmartPharmacy main.cpp)

target_link_libraries(SmartPharmacy
    wx_mswu_core-3.2
    wx_baseu-3.2
    sqlite3
)

