#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "baselines/xz/xz_compressor.h"
#include "baselines/xz/xz_decompressor.h"

const static int BLOCK_SIZE = 1000;
const static std::string DATA_SET_DIR = "../data_set";

std::vector<std::string> ScanDataSet() {
    namespace fs = std::filesystem;
    std::vector<std::string> dataSetList;
    for (const auto &entry: fs::recursive_directory_iterator(DATA_SET_DIR)) {
        if (fs::is_regular_file(entry)) {
            std::string fileNameOfEntry = entry.path().filename();
            if (fileNameOfEntry.substr(fileNameOfEntry.find('.') + 1, 3) == "csv") {
                dataSetList.push_back(entry.path().string());
            }
        }
    }
    return dataSetList;
}

std::vector<double> ReadBlock(std::ifstream &file_input_stream_ref) {
    std::vector<double> returnData;
    int readDoubleCount = 0;
    double buffer;
    while (!file_input_stream_ref.eof() && readDoubleCount < BLOCK_SIZE) {
        file_input_stream_ref >> buffer;
        returnData.emplace_back(buffer);
        ++readDoubleCount;
    }
    return returnData;
}

TEST(TestXZ, CorrectnessTestDouble) {
    std::vector<std::string> dataSetList = ScanDataSet();
    for (const auto &dataSet: dataSetList) {
        std::ifstream dataSetInputStream(dataSet);
        if (!dataSetInputStream.is_open()) {
            fprintf(stderr, "[Error] Failed to open the file '%s'\n", dataSet.c_str());
            continue;
        }

        std::vector<double> originalData;
        while ((originalData = ReadBlock(dataSetInputStream)).size() == BLOCK_SIZE) {
            int input_bytes = BLOCK_SIZE * sizeof(double);
            int max_compressed_size = input_bytes;
            std::vector<uint8_t> compressed_buf(max_compressed_size);

            int compressed_size = xz_compress(
                reinterpret_cast<const void*>(originalData.data()),
                input_bytes,
                reinterpret_cast<void*>(compressed_buf.data()),
                max_compressed_size
            );
            ASSERT_GT(compressed_size, 0) << "XZ压缩失败";

            std::vector<double> decompressed(BLOCK_SIZE);

            int decompressed_size = xz_decompress(
                reinterpret_cast<const void*>(compressed_buf.data()),
                compressed_size,
                reinterpret_cast<void*>(decompressed.data()),
                input_bytes
            );
            ASSERT_EQ(decompressed_size, input_bytes) << "XZ解压缩输出大小不符";

            EXPECT_EQ(originalData.size(), decompressed.size());
            for (int i = 0; i < BLOCK_SIZE; ++i) {
                if (originalData[i] - decompressed[i] != 0) {
                    GTEST_LOG_(INFO) << "Mismatch at index " << i
                                    << ": original=" << originalData[i]
                                    << ", decompressed=" << decompressed[i];
                }
                EXPECT_DOUBLE_EQ(originalData[i], decompressed[i]);
            }
        }

        dataSetInputStream.close();
    }
}