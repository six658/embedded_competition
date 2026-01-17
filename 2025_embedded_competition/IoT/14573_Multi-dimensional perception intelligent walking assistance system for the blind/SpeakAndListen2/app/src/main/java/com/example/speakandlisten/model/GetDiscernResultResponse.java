package com.example.speakandlisten.model;

import java.util.List;

/**
 * 获取识别结果响应实体
 */
public class GetDiscernResultResponse<T> {
    @Override
    public String toString() {
        return "GetDiscernResultResponse{" +
                "log_id=" + log_id +
                ", result=" + results +
                '}';
    }

    public long log_id;
    public List<ResultBean> results;
    public long getLog_id() {
        return log_id;
    }
    public void setLog_id(long log_id) {
        this.log_id = log_id;
    }
    public List<ResultBean> getResult() {
        return results;
    }

    public void setResult(List<ResultBean> results) {
        this.results = results;
    }
    public static class ResultBean {
        String name;//分类名称
        double score;//置信度

        public String getName() {
            return name;
        }

        public void setName(String name) {
            this.name = name;
        }

        public double getScore() {
            return score;
        }

        public void setScore(double score) {
            this.score = score;
        }
    }
}


 //   private int result_num;
//    private List<ResultBean> result;
//
//    public long getLog_id() {
//        return log_id;
//    }
//
//    public void setLog_id(long log_id) {
//        this.log_id = log_id;
//    }
//
//    public int getResult_num() {
//        return result_num;
//    }
//
//    public void setResult_num(int result_num) {
//        this.result_num = result_num;
//    }
//
//    public List<ResultBean> getResult() {
//        return result;
//    }
//
//    public void setResult(List<ResultBean> result) {
//        this.result = result;
//    }
//
//    public static class ResultBean {
//        private double score;
////        private String root;
////        private BaikeInfoBean baike_info;
//        private String keyword ;
//
//        public double getScore() {
//            return score;
//        }//匹配值的Get()\Set()方法
//
//        public void setScore(double score) {
//            this.score = score;
//        }
//
////        public String getRoot() {
////            return root;
////        }//识别分类的Get()\Set()方法
////
////        public void setRoot(String root) {
////            this.root = root;
////        }
////
////        public BaikeInfoBean getBaike_info() {
////            return baike_info;
////        }
////
////        public void setBaike_info(BaikeInfoBean baike_info) {
////            this.baike_info = baike_info;
////        }
//
//        public String getKeyword() {
//            return keyword;
//        }
//
//        public void setKeyword(String keyword) {
//            this.keyword = keyword;
//        }
//
////        public static class BaikeInfoBean {
////            private String baike_url;//识别结果对应百度百科页面链接
////            private String image_url;//对应识别结果百度百科图片链接
////            private String description;//对应识别结果的百科内容描述
////
////            public String getBaike_url() {
////                return baike_url;
////            }
////
////            public void setBaike_url(String baike_url) {
////                this.baike_url = baike_url;
////            }
////
////            public String getImage_url() {
////                return image_url;
////            }
////
////            public void setImage_url(String image_url) {
////                this.image_url = image_url;
////            }
////
////            public String getDescription() {
////                return description;
////            }
////
////            public void setDescription(String description) {
////                this.description = description;
////            }
////        }
//    }
//}
