cmake_minimum_required(VERSION 3.20)

project(todo-app-server VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(boost_beast CONFIG REQUIRED)
find_package(boost_system CONFIG REQUIRED)
find_package(boost_thread CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

# Add your source files here
# set(SOURCES
#     main.cpp
#     # Add other .cpp files as needed
#     # server.cpp
#     # todo_handler.cpp
# )

set(SOURCES
    main.cpp
    TodoServer.cpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE 
    Boost::beast 
    Boost::system 
    Boost::thread 
    nlohmann_json::nlohmann_json
)

# Set target properties
set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Optional: Set compile definitions for Windows
if(WIN32)
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
endif()