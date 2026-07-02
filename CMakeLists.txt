 cmake_minimum_required(VERSION 3.16)
project(PharmaManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql PrintSupport)

# Liste EXPLICITE (évite les fichiers parasites)
set(SOURCES
    src/main.cpp
    src/data/database.cpp
    src/data/userdao.cpp
    src/data/productdao.cpp
    src/data/patientdao.cpp
    src/data/prescriptiondao.cpp
    src/data/saledao.cpp
    src/data/supplierdao.cpp
    src/data/statdao.cpp
    src/core/session.cpp
    src/ui/mainwindow.cpp
    src/ui/loginwindow.cpp
    src/ui/dashboardview.cpp
    src/ui/stockmedicineview.cpp
    src/ui/stockmarketview.cpp
    src/ui/saleview.cpp
    src/ui/patientview.cpp
    src/ui/prescriptionview.cpp
    src/ui/supplierview.cpp
    src/ui/reportview.cpp
    src/ui/settingsview.cpp
    src/ui/productdialog.cpp
    src/ui/patientdialog.cpp
    src/ui/prescriptiondialog.cpp
    src/ui/supplierdialog.cpp
)

add_executable(PharmaManager ${SOURCES})

target_include_directories(PharmaManager PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(PharmaManager PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Qt6::PrintSupport
)

add_custom_command(TARGET PharmaManager POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/resources $<TARGET_FILE_DIR:PharmaManager>/resources
)