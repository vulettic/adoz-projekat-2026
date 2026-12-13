cmake_minimum_required(VERSION 3.10)
project(IirFilter C)

# Require C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Add executable
add_executable(iir_filter
    main.c
    iir.c
    fir.c
    wav.c
)

# Link math library (for sin, pow, etc.)
target_link_libraries(iir_filter m)
