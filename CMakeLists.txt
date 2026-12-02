cmake_minimum_required(VERSION 3.16)
project(PRIR_C09_FileIntegrityVerifier CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -Wall -Wextra")

# Wyszukanie biblioteki OpenMP
find_package(OpenMP REQUIRED)

# Wyszukanie biblioteki OpenSSL (rdzeń kryptograficzny SHA-256)
find_package(OpenSSL REQUIRED)

include_directories(include ${OPENSSL_INCLUDE_DIR})

set(SOURCES
    src/sha256_util.cpp
    src/manifest.cpp
    src/verifier.cpp
    src/main.cpp
)

add_executable(integrity_verifier ${SOURCES})

target_link_libraries(integrity_verifier PRIVATE
    OpenMP::OpenMP_CXX
    OpenSSL::Crypto
    stdc++fs
)
