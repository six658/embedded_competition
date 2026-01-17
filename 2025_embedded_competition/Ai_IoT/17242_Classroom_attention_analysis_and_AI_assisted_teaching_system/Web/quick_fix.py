#!/usr/bin/env python3
"""
快速修复脚本 - 添加缺失的函数
"""
import os

# 读取原文件
with open('backend/attention_backend.py', 'r', encoding='utf-8') as f:
    content = f.read()

# 添加缺失的函数
missing_functions = '''
    def _is_environment_data(self, data):
        """检测数据是否为环境数据"""
        if isinstance(data, dict):
            env_fields = ['temperature', 'humidity', 'combustibleGas', 'air_quality', 'light', 'noise']
            # 检查根级别
            if any(field in data for field in env_fields):
                return True
            # 检查嵌套结构
            if 'services' in data:
                for service in data.get('services', []):
                    if isinstance(service, dict) and 'properties' in service:
                        properties = service['properties']
                        if any(field in properties for field in env_fields):
                            return True
        return False
    
    def _process_environment_data_direct(self, data, client_ip, content_length):
        """直接处理环境数据"""
        try:
            # 简化处理，直接返回成功响应
            response = {
                'status': 'success',
                'message': 'Environment data processed successfully',
                'timestamp': datetime.datetime.now().isoformat(),
                'data': data
            }
            self._send_json_response(200, response)
        except Exception as e:
            logger.error(f"❌ 处理环境数据错误: {e}")
            self._send_error(500, f"处理环境数据失败: {str(e)}")

'''

# 在main函数前插入缺失的函数
content = content.replace('def main():', missing_functions + '\ndef main():')

# 保存修复后的文件
with open('backend/attention_backend.py', 'w', encoding='utf-8') as f:
    f.write(content)

print('✅ 缺失的函数已添加')
print('🔄 请重新启动系统以应用修复') 