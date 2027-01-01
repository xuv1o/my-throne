add_subdirectory(3rdparty/simple-protobuf)

# spb-protoc runs on the build host, not on the target architecture.
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin"
   AND CMAKE_SYSTEM_NAME STREQUAL "Darwin"
   AND CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "x86_64"
   AND CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
    set_property(TARGET spb-protoc PROPERTY OSX_ARCHITECTURES x86_64)
endif()

spb_protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS core/gen/libcore.proto)

add_library(myproto STATIC ${PROTO_SRCS} ${PROTO_HDRS})
target_link_libraries(myproto
        PUBLIC
        spb-proto
        )
