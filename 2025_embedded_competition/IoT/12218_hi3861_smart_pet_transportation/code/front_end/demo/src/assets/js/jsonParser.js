// jsonParser.js
export function parseJsonData(jsonData) {
  if (jsonData && jsonData.success && jsonData.data && Array.isArray(jsonData.data)) {
    return jsonData.data.map(item => {
      return {
        informationId: item.informationid,
        cameraId: item.cameraid,
        createdAt: new Date(item.createdat),
        // imageUrl: item.imageurl,
        // 在 parseJsonData 函数中转换图片路径
        imageUrl: `motion_frames/${item.imageurl.split('\\').pop()}`,
        information: item.information
      };
    });
  } else {
    throw new Error('Invalid JSON data or data not found');
  }
}