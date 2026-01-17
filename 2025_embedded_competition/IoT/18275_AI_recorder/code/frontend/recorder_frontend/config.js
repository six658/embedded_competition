// API基础URL配置
const BASE_URL = 'http://10.151.21.52:9999';  // 替换为你的实际API域名

// API端点配置
const API_ENDPOINTS = {
  // 录音相关接口
  RECORDINGS: {
    LIST: `${BASE_URL}/api/recordings/`,
    DELETE: (id) => `${BASE_URL}/api/recordings/${id}/delete/`,
    RENAME: (id) => `${BASE_URL}/api/recordings/${id}/rename/`,
    CONVERT: (id) => `${BASE_URL}/api/recordings/${id}/convert/`,
    AI: (id) => `${BASE_URL}/api/recordings/${id}/ai/`
  }
};

module.exports = {
  BASE_URL,
  API_ENDPOINTS
}; 