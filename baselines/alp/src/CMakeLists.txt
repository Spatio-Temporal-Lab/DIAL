add_library(alp STATIC
        falp.cpp
        fastlanes_generated_unffor.cpp
        fastlanes_generated_ffor.cpp
        fastlanes_ffor.cpp
        fastlanes_unffor.cpp)
target_compile_options(alp PRIVATE -mavx2)
# target_compile_options(alp PRIVATE -mavx512f -mavx512dq -mavx512bw
#      -mavx512vl)
#target_compile_options(alp PRIVATE)