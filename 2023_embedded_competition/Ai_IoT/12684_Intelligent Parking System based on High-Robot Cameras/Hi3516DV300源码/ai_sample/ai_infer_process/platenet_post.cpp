#include "common.h"
#include "platenet_post.h"
#include "hi_common.h"

const char plate_chr[][20]={"#", "京", "沪", "津", "渝", "冀", "晋", "蒙", "辽", "吉", "黑" , "苏",
                            "浙", "皖", "闽", "赣", "鲁", "豫", "鄂", "湘", "粤", "桂", "琼", "川",
                            "贵", "云", "藏", "陕", "甘", "青", "宁", "新", "学", "警", "港", "澳",
                            "挂", "使", "领", "民", "航", "危",
                            "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
                            "A", "B", "C", "D", "E", "F", "G", "H", "J", "K", "L", "M", "N", "P",
                            "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "险", "品"};

void platenet_get_result(Tensor feature, std::vector<int>& result)
{
    int k,l,i;
    int pre = 0;
    std::vector<int> pred;

    for (int k = 0; k < feature.width; ++k) {
        float row_max = 0;
        int row_max_index = 0;
        for (int l = 0; l < feature.height; ++l) {
            if (row_max < feature.data[(l * feature.width) + k])
            {
                row_max = feature.data[(l * feature.width) + k];
                row_max_index = l;
            }
        }
        pred.push_back(row_max_index);
    }

    for (i = 0; i < pred.size(); i++)
    {
        if (pred[i] != 0 && pred[i] != pre)
        {
            result.push_back(pred[i]);
        }
        pre = pred[i];
    }

}
