#!/usr/bin/env python3
"""
课堂注意力分析后端服务
专门处理学生注意力数据的接收、存储和实时分析
"""

import json
import datetime
import os
import sys
from http.server import HTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs
import logging
import time
from typing import Optional, Dict, Any, List

# 导入自定义模块
from attention_database import AttentionDatabaseManager
from config import config
from user_manager import user_manager
from dashboard_assistant import dashboard_assistant
from intelligent_analysis import intelligent_analyzer

# 固定的学生设备ID映射 - 用于IoT平台测试
FIXED_DEVICE_MAPPING = {
    "20224001": "684a39fd32771f177b413c3e_20224001",  # 张三
    "20224002": "684a39fd32771f177b413c3e_20224002",  # 李四
}

# 反向映射：设备ID到学生ID
DEVICE_TO_STUDENT = {v: k for k, v in FIXED_DEVICE_MAPPING.items()}

# 尝试导入华为云IoT模块
try:
    from huawei_iot_commander import get_iot_commander, send_attention_score_to_device
    HUAWEI_IOT_AVAILABLE = True
    logger = logging.getLogger(__name__)
    logger.info("✅ 华为云IoT模块加载成功")
except ImportError as e:
    HUAWEI_IOT_AVAILABLE = False
    get_iot_commander = None
    send_attention_score_to_device = None
    logger = logging.getLogger(__name__)
    logger.warning(f"⚠️ 华为云IoT模块不可用: {e}")

# 配置日志 - 添加更详细的时间戳
logging.basicConfig(
    level=getattr(logging, config.LOG_LEVEL),
    format='%(asctime)s [%(levelname)s] %(name)s: %(message)s',
    datefmt='%Y-%m-%d %H:%M:%S'
)
logger = logging.getLogger(__name__)

class AttentionBackendHandler(BaseHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        # 不在初始化时建立持久连接，改为每次请求时获取连接
        self.db_config = config.get_db_config()
        super().__init__(*args, **kwargs)
    
    def do_POST(self):
        """处理POST请求"""
        try:
            parsed_path = urlparse(self.path)
            path = parsed_path.path
            
            if path.startswith('/api/attention'):
                self._handle_attention_data()
            elif path.startswith('/api/iot'):
                self._handle_iot_data()
            elif path.startswith('/api/test'):
                self._handle_test_data()
            elif path == '/api/environment':
                self._handle_environment_data()
            elif path == '/api/auth/login':
                self._handle_login()
            elif path == '/api/analysis/suggestions':
                self._handle_suggestions()
            elif path == '/api/class/start':
                self._handle_start_class()
            elif path == '/api/class/end':
                self._handle_end_class()
            elif path == '/api/dashboard/teaching-strategy':
                self._handle_teaching_strategy_post()
            
            # 文档上传和AI分析API
            elif path == '/api/documents/upload':
                self._handle_document_upload()
            elif path == '/api/documents/analyze':
                self._handle_document_analysis()
            
            # 新的课堂管理API
            elif path == '/api/class/start-with-material':
                self._handle_start_class_with_material()
            elif path == '/api/class/end-with-analysis':
                self._handle_end_class_analysis()
            
            # 测试数据相关API
            elif path == '/api/test/generate-data':
                self._handle_generate_test_data()
            elif path == '/api/test/init-table':
                self._handle_init_test_table()
            
            else:
                self._send_error(404, "未找到的API端点")
                
        except Exception as e:
            logger.error(f"处理POST请求错误: {e}")
            self._send_error(500, f"服务器内部错误: {str(e)}")
    
    def do_GET(self):
        """处理GET请求"""
        try:
            parsed_path = urlparse(self.path)
            path = parsed_path.path
            query_params = parse_qs(parsed_path.query)
            
            # API端点处理
            if path == '/api/attention/records':
                self._get_attention_records(query_params)
            elif path == '/api/attention/stats':
                self._get_attention_stats(query_params)
            elif path == '/api/attention/summary':
                self._get_class_summary(query_params)
            elif path == '/api/attention/timeline':
                self._get_attention_timeline(query_params)
            elif path.startswith('/api/attention/student/'):
                student_id = path.split('/')[-1]
                self._get_student_details(student_id, query_params)
            elif path == '/api/analysis/heatmap':
                self._get_attention_heatmap(query_params)
            elif path == '/api/classroom/layout':
                self._get_classroom_layout(query_params)
            elif path == '/api/environment/latest':
                self._get_latest_environment()
            elif path == '/api/environment/history':
                self._get_environment_history(query_params)
            
            # 智能分析API端点
            elif path == '/api/dashboard/analysis':
                self._get_intelligent_analysis()
            elif path.startswith('/api/dashboard/student/'):
                student_id = path.split('/')[-1]
                self._get_student_analysis(student_id)
            elif path == '/api/dashboard/trends':
                self._get_class_trends(query_params)
            elif path == '/api/dashboard/teaching-strategy':
                self._get_teaching_strategy()
            elif path == '/api/dashboard/confusion-analysis':
                self._get_confusion_analysis()
            elif path == '/api/dashboard/heatmap-analysis':
                self._get_heatmap_analysis()
            
            elif path == '/api/class/current':
                self._get_current_session()
            elif path == '/api/class/sessions':
                self._get_class_sessions(query_params)
            elif path.startswith('/api/class/session/'):
                session_id = path.split('/')[-1]
                self._get_session_data(session_id)
            elif path == '/health':
                self._health_check()
            elif path == '/api/debug/records':
                self._debug_get_records()
            
            # 图表数据API
            elif path == '/api/attention/chart-data':
                self._get_attention_chart_data(query_params)
            
            # 测试数据相关API
            elif path == '/api/test/chart-data':
                self._get_test_chart_data(query_params)
            elif path == '/api/test/status':
                self._get_test_data_status()
            
            else:
                # 静态文件服务
                self._serve_static_file(path)
                
        except BrokenPipeError:
            # 客户端断开连接，不需要记录错误，这是正常情况
            pass
        except Exception as e:
            logger.error(f"处理GET请求错误: {e}")
            try:
                self._send_error(500, f"服务器内部错误: {str(e)}")
            except (BrokenPipeError, ConnectionResetError):
                # 客户端已断开，无法发送错误响应
                pass
    
    def _handle_attention_data(self):
        """处理注意力数据接收（增强兼容性版本）"""
        try:
            client_ip = self.headers.get('X-Real-IP', self.client_address[0])
            content_length = int(self.headers.get('Content-Length', 0))
            
            logger.info(f"📡 接收注意力数据: IP={client_ip}, Content-Length={content_length}")
            
            if content_length == 0:
                self._send_error(400, "缺少请求体")
                return
            
            # 一次性读取所有数据，避免重复读取问题
            post_data = self.rfile.read(content_length)
            raw_text = post_data.decode('utf-8', errors='ignore')
            logger.debug(f"📡 完整原始数据: {raw_text}")
            logger.info(f"📡 接收数据: {len(post_data)}字节")
            
            # 解析和处理数据...
            try:
                data = json.loads(raw_text)
                
                # 智能检测：如果这是环境数据，重定向到环境数据处理
                if self._is_environment_data(data):
                    logger.info("🔄 检测到环境数据，重定向到环境数据处理")
                    self._process_environment_data_direct(data, client_ip, content_length)
                    return
                    
            except json.JSONDecodeError:
                data = None
            
            # 处理注意力数据的逻辑...
            # [这里保留原有的数据解析逻辑，但在保存到数据库时使用新的连接管理]
            
            # 提取学生ID、分数和表情状态
            student_id = None
            score = None
            attention_state = None
            
            if isinstance(data, dict):
                # 多种方式提取学生ID
                for key in ['student_id', 'studentId', 'student', 'id']:
                    if key in data and data[key] is not None:
                        student_id = data[key]
                        break
                
                # 多种方式提取分数
                for key in ['score', 'attention', 'attention_score', 'value']:
                    if key in data and data[key] is not None:
                        score = data[key]
                        break
                
                # 提取表情状态（新字段）
                attention_state = data.get('attention_state')
                
                # 如果根级别没有找到，检查嵌套结构
                if not student_id or score is None:
                    # 检查services结构
                    if 'services' in data:
                        for service in data.get('services', []):
                            if isinstance(service, dict) and 'properties' in service:
                                properties = service['properties']
                                if not student_id:
                                    for key in ['student_id', 'studentId', 'student', 'id']:
                                        if key in properties and properties[key] is not None:
                                            student_id = properties[key]
                                            break
                                if score is None:
                                    for key in ['score', 'attention', 'attention_score', 'value']:
                                        if key in properties and properties[key] is not None:
                                            score = properties[key]
                                            break
                                if not attention_state:
                                    attention_state = properties.get('attention_state')
                                
                                if student_id and score is not None:
                                    break
            
            if student_id is None:
                logger.error("❌ 缺少student_id字段")
                self._send_error(400, "缺少student_id字段 (支持字段: student_id, studentId, student, id)")
                return
            
            if score is None:
                logger.error("❌ 缺少score字段")
                self._send_error(400, "缺少score字段 (支持字段: score, attention, attention_score, value)")
                return
            
            # 转换和验证评分
            try:
                score = float(score)
                score = int(score)
                if not (0 <= score <= 100):
                    self._send_error(400, f"score必须在0-100之间，当前值: {score}")
                    return
            except (ValueError, TypeError) as e:
                logger.error(f"❌ score格式错误: {score}, 错误: {e}")
                self._send_error(400, f"score必须是数字，当前值: {score}")
                return

            # 保存到数据库（使用新的连接管理）
            db = None
            try:
                db = self._get_db_connection()
                success = db.insert_attention_record(
                    student_id=str(student_id),
                    score=score,
                    source_ip=client_ip,
                    raw_data=data
                )
                
                if success:
                    # 构建日志信息，包含表情状态
                    log_msg = f"🎯 注意力数据已处理: 学生{student_id}, 评分{score}"
                    if attention_state:
                        log_msg += f", 状态: {attention_state}"
                    logger.info(log_msg)
                    
                    # 尝试向设备下发命令
                    iot_success = self._send_iot_command(student_id, score)
                    
                    response = {
                        'status': 'success',
                        'message': 'Attention data received successfully',
                        'timestamp': datetime.datetime.now().isoformat(),
                        'student_id': str(student_id),
                        'score': score,
                        'attention_state': attention_state,
                        'processed': True,
                        'iot_command_sent': iot_success
                    }
                    self._send_json_response(200, response)
                else:
                    logger.error("❌ 数据保存失败")
                    self._send_error(500, "数据保存失败")
                    
            finally:
                if db:
                    db.disconnect()
                
        except Exception as e:
            logger.error(f"❌ 处理注意力数据错误: {e}")
            import traceback
            logger.error(f"❌ 详细错误: {traceback.format_exc()}")
            self._send_error(500, f"处理数据失败: {str(e)}")
    
    def _handle_iot_data(self):
        """处理IoT数据（兼容原接口，专门识别注意力数据）"""
        try:
            client_ip = self.headers.get('X-Real-IP', self.client_address[0])
            content_length = int(self.headers.get('Content-Length', 0))
            
            if content_length == 0:
                self._send_error(400, "缺少请求体")
                return
            
            post_data = self.rfile.read(content_length)
            
            # 尝试解析数据
            try:
                data = json.loads(post_data.decode('utf-8'))
            except json.JSONDecodeError:
                data = {'raw_text': post_data.decode('utf-8')}
            
            # 智能识别学生注意力数据
            student_id = None
            score = None
            
            if isinstance(data, dict):
                # 方式1: 直接包含student_id和score
                student_id = data.get('student_id')
                score = data.get('score')
                
                # 方式2: 华为云IoT数据结构
                if not student_id and data.get('notify_data'):
                    notify_data = data['notify_data']
                    if notify_data.get('body', {}).get('services'):
                        service = notify_data['body']['services'][0]
                        properties = service.get('properties', {})
                        student_id = properties.get('student_id')
                        score = properties.get('score')
                
                # 方式3: 其他可能的嵌套结构
                if not student_id:
                    # 递归搜索student_id和score
                    def find_values(obj, keys):
                        if isinstance(obj, dict):
                            for k, v in obj.items():
                                if k in keys:
                                    return v
                                if isinstance(v, (dict, list)):
                                    result = find_values(v, keys)
                                    if result is not None:
                                        return result
                        elif isinstance(obj, list):
                            for item in obj:
                                result = find_values(item, keys)
                                if result is not None:
                                    return result
                        return None
                    
                    if not student_id:
                        student_id = find_values(data, ['student_id', 'studentId', 'student'])
                    if score is None:
                        score = find_values(data, ['score', 'attention', 'attention_score'])
            
            if student_id and score is not None:
                # 找到了注意力数据，进行处理
                try:
                    score = int(score)
                    if 0 <= score <= 100:
                        if self._ensure_db_connection():
                            success = self.attention_db.insert_attention_record(
                                student_id=str(student_id),
                                score=score,
                                source_ip=client_ip,
                                raw_data=data
                            )
                            self.attention_db.disconnect()
                            
                            if success:
                                logger.info(f"🎯 IoT注意力数据已处理: 学生{student_id}, 评分{score}")
                                response = {
                                    'status': 'success',
                                    'message': 'IoT attention data processed successfully',
                                    'timestamp': datetime.datetime.now().isoformat(),
                                    'student_id': str(student_id),
                                    'score': score,
                                    'data_type': 'attention'
                                }
                                self._send_json_response(200, response)
                                return
                except (ValueError, TypeError):
                    pass
            
            # 如果没有找到注意力数据，返回通用响应
            response = {
                'status': 'success',
                'message': 'IoT data received (no attention data found)',
                'timestamp': datetime.datetime.now().isoformat(),
                'data_type': 'other',
                'received_bytes': content_length
            }
            self._send_json_response(200, response)
            
        except Exception as e:
            logger.error(f"处理IoT数据错误: {e}")
            self._send_error(500, f"处理IoT数据失败: {str(e)}")
    
    def _handle_test_data(self):
        """处理测试数据"""
        try:
            import random
            
            # 生成随机测试数据
            student_ids = ['2020000001', '2020000002', '2020000003', '2020000004', '2020000005']
            student_id = random.choice(student_ids)
            score = random.randint(50, 95)
            
            client_ip = self.client_address[0]
            
            if self._ensure_db_connection():
                success = self.attention_db.insert_attention_record(
                    student_id=student_id,
                    score=score,
                    source_ip=client_ip,
                    raw_data={'test': True, 'generated': True}
                )
                self.attention_db.disconnect()
                
                response = {
                    'status': 'success',
                    'message': 'Test attention data generated',
                    'timestamp': datetime.datetime.now().isoformat(),
                    'student_id': student_id,
                    'score': score,
                    'test_data': True
                }
                self._send_json_response(200, response)
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"处理测试数据错误: {e}")
            self._send_error(500, f"生成测试数据失败: {str(e)}")
    
    def _get_attention_records(self, query_params):
        """获取注意力记录API"""
        try:
            student_id = query_params.get('student_id', [None])[0]
            limit = int(query_params.get('limit', [100])[0])
            
            logger.info(f"🔍 API调用: limit={limit}, student_id={student_id}")
            
            db = None
            try:
                db = self._get_db_connection()
                logger.info("✅ API: 数据库连接成功")
                records = db.get_recent_attention_records(student_id=student_id, limit=limit)
                
                response = {
                    'status': 'success',
                    'data': records,
                    'count': len(records) if records else 0,
                    'timestamp': datetime.datetime.now().isoformat()
                }
                
                self._send_json_response(200, response)
                logger.info(f"✅ API: 返回{len(records) if records else 0}条记录")
                
            finally:
                if db:
                    db.disconnect()
                    
        except Exception as e:
            logger.error(f"获取注意力记录错误: {e}")
            self._send_error(500, f"获取注意力记录失败: {str(e)}")

    def _get_attention_stats(self, query_params):
        """获取注意力统计API"""
        try:
            hours = int(query_params.get('hours', [24])[0])
            student_id = query_params.get('student_id', [None])[0]
            
            db = None
            try:
                db = self._get_db_connection()
                stats = db.get_student_attention_stats(student_id, hours)
                
                response = {
                    'status': 'success',
                    'data': stats,
                    'timestamp': datetime.datetime.now().isoformat()
                }
                
                self._send_json_response(200, response)
                
            finally:
                if db:
                    db.disconnect()
                    
        except Exception as e:
            logger.error(f"获取注意力统计错误: {e}")
            self._send_error(500, f"获取注意力统计失败: {str(e)}")

    def _get_class_summary(self, query_params):
        """获取课堂概览API"""
        try:
            hours = int(query_params.get('hours', [24])[0])
            
            db = None
            try:
                db = self._get_db_connection()
                summary = db.get_class_attention_summary(hours)
                
                response = {
                    'status': 'success',
                    'data': summary,
                    'timestamp': datetime.datetime.now().isoformat()
                }
                
                self._send_json_response(200, response)
                
            finally:
                if db:
                    db.disconnect()
                    
        except Exception as e:
            logger.error(f"获取课堂概览错误: {e}")
            self._send_error(500, f"获取课堂概览失败: {str(e)}")

    def _get_attention_timeline(self, query_params):
        """获取注意力时间线"""
        try:
            hours = int(query_params.get('hours', [2])[0])
            
            if self._ensure_db_connection():
                timeline = self.attention_db.get_attention_timeline(hours)
                self.attention_db.disconnect()
                
                response = {
                    'status': 'success',
                    'timeline': timeline,
                    'hours': hours,
                    'timestamp': datetime.datetime.now().isoformat()
                }
                self._send_json_response(200, response)
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"获取时间线错误: {e}")
            self._send_error(500, f"获取时间线失败: {str(e)}")
    
    def _get_student_details(self, student_id, query_params):
        """获取学生详情（为图表显示优化）"""
        try:
            hours = int(query_params.get('hours', [24])[0])
            
            if self._ensure_db_connection():
                # 获取学生统计信息
                stats = self.attention_db.get_student_attention_stats(student_id, hours)
                
                # 获取学生历史记录（用于图表显示）
                records = self.attention_db.get_recent_attention_records(student_id=student_id, limit=100)
                
                # 获取详细统计信息
                if records:
                    scores = [record['score'] for record in records]
                    detailed_stats = {
                        'avg_score': sum(scores) / len(scores),
                        'max_score': max(scores),
                        'min_score': min(scores),
                        'record_count': len(records),
                        'high_attention_count': len([s for s in scores if s >= 80]),
                        'low_attention_count': len([s for s in scores if s < 60])
                    }
                else:
                    detailed_stats = {
                        'avg_score': 0,
                        'max_score': 0,
                        'min_score': 0,
                        'record_count': 0,
                        'high_attention_count': 0,
                        'low_attention_count': 0
                    }
                
                self.attention_db.disconnect()
                
                response = {
                    'status': 'success',
                    'student_info': {
                        'student_id': student_id,
                        'name': f'学生{student_id}',
                        'last_active': records[0]['timestamp'] if records else None
                    },
                    'records': records,  # 用于图表显示的历史记录
                    'stats': detailed_stats,  # 详细统计信息
                    'timestamp': datetime.datetime.now().isoformat()
                }
                self._send_json_response(200, response)
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"获取学生详情错误: {e}")
            self._send_error(500, f"获取学生详情失败: {str(e)}")
    
    def _send_iot_command(self, student_id: str, score: int) -> bool:
        """向学生设备发送IoT命令（使用固定设备ID）"""
        try:
            if not HUAWEI_IOT_AVAILABLE:
                logger.debug("⚠️ 华为云IoT功能不可用，跳过命令下发")
                return False
            
            if not get_iot_commander or not send_attention_score_to_device:
                logger.warning("⚠️ 华为云IoT模块未正确加载，跳过命令下发")
                return False
            
            # 获取学生对应的固定设备ID - 确保使用字符串类型进行查找
            student_id_str = str(student_id)
            device_id = FIXED_DEVICE_MAPPING.get(student_id_str)
            if not device_id:
                logger.warning(f"⚠️ 学生{student_id}(类型:{type(student_id)})没有对应的固定设备ID，跳过IoT命令下发")
                logger.info(f"📋 可用的学生ID: {list(FIXED_DEVICE_MAPPING.keys())}")
                logger.info(f"📋 查找的学生ID字符串: '{student_id_str}'")
                return False
            
            logger.info(f"📡 准备向学生{student_id}的设备{device_id}下发得分: {score}")
            
            # 发送得分命令到设备（使用设备ID而非学生ID）
            result = send_attention_score_to_device(device_id, score)
            
            if isinstance(result, dict) and result.get("success"):
                logger.info(f"📡 成功向学生{student_id}设备{device_id}下发得分: {score}")
                logger.debug(f"📡 IoT命令详细结果: {result}")
                return True
            else:
                error_msg = result.get("error", "未知错误") if isinstance(result, dict) else str(result)
                logger.warning(f"⚠️ 向学生{student_id}设备{device_id}下发命令失败: {error_msg}")
                return False
            
        except Exception as e:
            logger.error(f"❌ IoT命令下发异常: {e}")
            return False
    
    def _health_check(self):
        """健康检查"""
        try:
            db_status = "disconnected"
            db = None
            try:
                db = self._get_db_connection()
                db_status = "connected"
            except:
                db_status = "disconnected"
            finally:
                if db:
                    db.disconnect()
            
            response = {
                'status': 'healthy',
                'timestamp': datetime.datetime.now().isoformat(),
                'database': db_status,
                'version': '2.0.0',
                'services': {
                    'attention_tracking': 'active',
                    'ai_analysis': 'active',
                    'iot_integration': 'active'
                }
            }
            
            self._send_json_response(200, response)
            
        except Exception as e:
            logger.error(f"健康检查错误: {e}")
            self._send_error(500, f"健康检查失败: {str(e)}")
    
    def _debug_get_records(self):
        """调试版本的获取记录API"""
        try:
            logger.info("🔍 调试API: 开始获取记录")
            
            # 简化的参数处理
            limit = 5
            
            logger.info(f"🔍 调试API: limit={limit}")
            
            if self._ensure_db_connection():
                logger.info("🔍 调试API: 数据库连接成功")
                
                # 直接调用数据库方法，不传student_id参数
                records = self.attention_db.get_recent_attention_records(student_id=None, limit=limit)
                logger.info(f"🔍 调试API: 查询到 {len(records)} 条记录")
                
                self.attention_db.disconnect()
                logger.info("🔍 调试API: 数据库断开成功")
                
                response = {
                    'status': 'success',
                    'debug': True,
                    'records': records,
                    'count': len(records),
                    'timestamp': datetime.datetime.now().isoformat()
                }
                self._send_json_response(200, response)
            else:
                logger.error("🔍 调试API: 数据库连接失败")
                self._send_error(500, "调试API: 数据库连接失败")
                
        except Exception as e:
            logger.error(f"🔍 调试API错误: {e}")
            import traceback
            traceback.print_exc()
            self._send_error(500, f"调试API失败: {str(e)}")
    
    def _serve_static_file(self, path):
        """提供静态文件服务"""
        try:
            import os
            import mimetypes
            
            # 获取项目根目录
            backend_dir = os.path.dirname(os.path.abspath(__file__))
            project_root = os.path.dirname(backend_dir)
            frontend_dir = os.path.join(project_root, 'frontend')
            
            # 根路径重定向到登录页面
            if path == '/' or path == '':
                file_path = os.path.join(frontend_dir, 'login.html')
            else:
                filename = path.lstrip('/')
                file_path = os.path.join(frontend_dir, filename)
            
            # 安全检查
            file_path = os.path.abspath(file_path)
            if not file_path.startswith(os.path.abspath(frontend_dir)):
                self._send_error(403, "访问被禁止")
                return
            
            # 检查文件是否存在
            if not os.path.exists(file_path):
                self._send_error(404, "文件未找到")
                return
            
            # 读取文件内容
            with open(file_path, 'rb') as f:
                content = f.read()
            
            # 确定Content-Type
            content_type, _ = mimetypes.guess_type(file_path)
            if content_type is None:
                content_type = 'application/octet-stream'
            
            # 发送响应
            self.send_response(200)
            self.send_header('Content-Type', content_type)
            self.send_header('Content-Length', str(len(content)))
            if config.ENABLE_CORS:
                self.send_header('Access-Control-Allow-Origin', '*')
            self.end_headers()
            self.wfile.write(content)
            
        except BrokenPipeError:
            # 客户端断开连接，不需要记录错误，这是正常情况
            pass
        except Exception as e:
            logger.error(f"提供静态文件错误: {e}")
            try:
                self._send_error(500, f"文件服务错误: {str(e)}")
            except (BrokenPipeError, ConnectionResetError):
                # 客户端已断开，无法发送错误响应
                pass
    
    def _send_json_response(self, status_code, data):
        """发送JSON响应"""
        try:
            self.send_response(status_code)
            self.send_header('Content-Type', 'application/json; charset=utf-8')
            if config.ENABLE_CORS:
                self.send_header('Access-Control-Allow-Origin', '*')
                self.send_header('Access-Control-Allow-Methods', 'GET, POST, OPTIONS')
                self.send_header('Access-Control-Allow-Headers', 'Content-Type')
            self.end_headers()
            
            response_json = json.dumps(data, ensure_ascii=False, indent=2)
            self.wfile.write(response_json.encode('utf-8'))
        except (BrokenPipeError, ConnectionResetError):
            # 客户端已断开连接，无法发送响应
            pass
    
    def _send_error(self, status_code, message):
        """发送错误响应"""
        error_response = {
            'status': 'error',
            'message': message,
            'timestamp': datetime.datetime.now().isoformat()
        }
        self._send_json_response(status_code, error_response)
    
    def do_OPTIONS(self):
        """处理CORS预检请求"""
        if config.ENABLE_CORS:
            self.send_response(200)
            self.send_header('Access-Control-Allow-Origin', '*')
            self.send_header('Access-Control-Allow-Methods', 'GET, POST, OPTIONS')
            self.send_header('Access-Control-Allow-Headers', 'Content-Type')
            self.end_headers()
        else:
            self.send_response(405)
            self.end_headers()
    
    def log_message(self, format, *args):
        """简化日志输出"""
        pass
    
    def _handle_login(self):
        """处理用户登录"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            if content_length == 0:
                self._send_error(400, "缺少请求体")
                return
            
            post_data = self.rfile.read(content_length)
            data = json.loads(post_data.decode('utf-8'))
            
            username = data.get('username')
            password = data.get('password')
            
            if not username or not password:
                self._send_error(400, "用户名和密码不能为空")
                return
            
            # 验证用户
            user = user_manager.authenticate(username, password)
            if not user:
                self._send_error(401, "用户名或密码错误")
                return
            
            # 创建会话
            session_id = user_manager.create_session(user['user_id'])
            
            response = {
                'status': 'success',
                'message': '登录成功',
                'session_id': session_id,
                'user': user,
                'timestamp': datetime.datetime.now().isoformat()
            }
            
            self._send_json_response(200, response)
            
        except Exception as e:
            logger.error(f"处理登录请求错误: {e}")
            self._send_error(500, f"登录失败: {str(e)}")
    
    def _get_attention_heatmap(self, query_params):
        """获取注意力热力图数据"""
        try:
            class_id = query_params.get('class_id', ['CS2022'])[0]
            time_minutes = int(query_params.get('time_minutes', ['30'])[0])
            
            heatmap_data = intelligent_analyzer.generate_attention_heatmap(class_id, time_minutes)
            
            response = {
                'status': 'success',
                'heatmap': heatmap_data,
                'timestamp': datetime.datetime.now().isoformat()
            }
            
            self._send_json_response(200, response)
            
        except Exception as e:
            logger.error(f"获取热力图数据错误: {e}")
            self._send_error(500, f"获取热力图失败: {str(e)}")
    
    def _get_classroom_layout(self, query_params):
        """获取教室布局"""
        try:
            class_id = query_params.get('class_id', ['CS2022'])[0]
            
            layout_data = user_manager.get_classroom_layout(class_id)
            
            response = {
                'status': 'success',
                'layout': layout_data,
                'timestamp': datetime.datetime.now().isoformat()
            }
            
            self._send_json_response(200, response)
            
        except Exception as e:
            logger.error(f"获取教室布局错误: {e}")
            self._send_error(500, f"获取教室布局失败: {str(e)}")
    
    def _handle_suggestions(self):
        """处理教学建议生成"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            if content_length == 0:
                self._send_error(400, "缺少请求体")
                return
            
            post_data = self.rfile.read(content_length)
            data = json.loads(post_data.decode('utf-8'))
            
            heatmap_data = data.get('heatmap_data', {})
            
            suggestions = intelligent_analyzer.generate_teaching_suggestions(heatmap_data)
            
            response = {
                'status': 'success',
                'suggestions': suggestions,
                'timestamp': datetime.datetime.now().isoformat()
            }
            
            self._send_json_response(200, response)
            
        except Exception as e:
            logger.error(f"生成教学建议错误: {e}")
            self._send_error(500, f"生成建议失败: {str(e)}")

    def _handle_environment_data(self):
        """处理环境数据（温度、湿度等）"""
        try:
            client_ip = self.headers.get('X-Real-IP', self.client_address[0])
            content_length = int(self.headers.get('Content-Length', 0))
            
            if content_length == 0:
                self._send_error(400, "缺少请求体")
                return
            
            post_data = self.rfile.read(content_length)
            logger.info(f"🌡️ [{datetime.datetime.now().strftime('%H:%M:%S')}] 接收环境数据: IP={client_ip}, 大小={content_length}字节")
            
            # 尝试解析数据
            try:
                data = json.loads(post_data.decode('utf-8'))
            except json.JSONDecodeError:
                data = {'raw_text': post_data.decode('utf-8', errors='ignore')}
            
            # **关键修复**: 首先检查是否为注意力数据（摄像头数据）
            if self._is_attention_data(data):
                logger.info(f"🎯 检测到注意力数据，转发到注意力处理器")
                # 提取注意力数据
                student_id, score, attention_state = self._extract_attention_data(data)
                if student_id and score is not None:
                    self._process_attention_data_direct(student_id, score, attention_state, client_ip, data)
                    return
                else:
                    logger.warning(f"⚠️ 注意力数据格式不完整: {data}")
                    self._send_error(400, "注意力数据格式不完整")
                    return
            
            # 如果不是注意力数据，再检查是否为环境数据
            if self._is_environment_data(data):
                self._process_environment_data_direct(data, client_ip, content_length)
            else:
                # 如果都不是，返回通用成功响应（避免错误）
                logger.info(f"📨 接收到未分类数据: {content_length}字节")
                response = {
                    'status': 'success',
                    'message': 'Data received successfully',
                    'timestamp': datetime.datetime.now().isoformat(),
                    'data_type': 'unclassified',
                    'received_bytes': content_length
                }
                self._send_json_response(200, response)
            
        except Exception as e:
            logger.error(f"❌ 处理环境数据错误: {e}")
            import traceback
            logger.error(f"❌ 详细错误: {traceback.format_exc()}")
            self._send_error(500, f"处理数据失败: {str(e)}")
    
    def _is_attention_data(self, data):
        """检测数据是否为注意力数据（摄像头数据）"""
        if not isinstance(data, dict):
            return False
        
        attention_fields = ['student_id', 'studentId', 'score', 'attention', 'attention_score', 'attention_state']
        
        # 直接检查根级别
        if any(field in data for field in attention_fields):
            return True
        
        # 检查嵌套结构中是否包含注意力数据
        if 'services' in data:
            for service in data.get('services', []):
                if isinstance(service, dict) and 'properties' in service:
                    properties = service['properties']
                    if any(field in properties for field in attention_fields):
                        return True
        
        # 检查华为云IoT数据结构中的注意力数据
        if 'notify_data' in data:
            notify_data = data['notify_data']
            if isinstance(notify_data, dict) and 'body' in notify_data:
                body = notify_data['body']
                if isinstance(body, dict) and 'services' in body:
                    for service in body.get('services', []):
                        if isinstance(service, dict) and 'properties' in service:
                            properties = service['properties']
                            if any(field in properties for field in attention_fields):
                                return True
        
        return False
    
    def _extract_attention_data(self, data):
        """提取注意力数据字段"""
        student_id = None
        score = None
        attention_state = None
        
        # 递归搜索函数
        def find_value(obj, keys):
            if isinstance(obj, dict):
                for k, v in obj.items():
                    if k in keys:
                        return v
                    if isinstance(v, (dict, list)):
                        result = find_value(v, keys)
                        if result is not None:
                            return result
            elif isinstance(obj, list):
                for item in obj:
                    result = find_value(item, keys)
                    if result is not None:
                        return result
            return None
        
        # 查找student_id
        student_id = find_value(data, ['student_id', 'studentId', 'student'])
        
        # 查找score
        score = find_value(data, ['score', 'attention', 'attention_score'])
        
        # 查找attention_state
        attention_state = find_value(data, ['attention_state', 'state', 'emotion', 'expression'])
        
        return student_id, score, attention_state
    
    def _process_attention_data_direct(self, student_id, score, attention_state, client_ip, raw_data):
        """直接处理注意力数据"""
        try:
            # 验证数据
            if not student_id:
                logger.error("❌ 缺少学生ID")
                self._send_error(400, "缺少学生ID")
                return
            
            # 转换并验证分数
            try:
                score = float(score)
                score = int(score)
                if not (0 <= score <= 100):
                    self._send_error(400, f"score必须在0-100之间，当前值: {score}")
                    return
            except (ValueError, TypeError) as e:
                logger.error(f"❌ score格式错误: {score}, 错误: {e}")
                self._send_error(400, f"score必须是数字，当前值: {score}")
                return

            # 保存到数据库
            db = None
            try:
                db = self._get_db_connection()
                success = db.insert_attention_record(
                    student_id=str(student_id),
                    score=score,
                    source_ip=client_ip,
                    raw_data=raw_data
                )
                
                if success:
                    # 构建日志信息，包含表情状态
                    log_msg = f"🎯 注意力数据已处理: 学生{student_id}, 评分{score}"
                    if attention_state:
                        log_msg += f", 状态: {attention_state}"
                    logger.info(log_msg)
                    
                    # 尝试向设备下发命令
                    iot_success = self._send_iot_command(student_id, score)
                    
                    response = {
                        'status': 'success',
                        'message': 'Attention data received successfully',
                        'timestamp': datetime.datetime.now().isoformat(),
                        'student_id': str(student_id),
                        'score': score,
                        'attention_state': attention_state,
                        'processed': True,
                        'iot_command_sent': iot_success
                    }
                    self._send_json_response(200, response)
                else:
                    logger.error("❌ 数据保存失败")
                    self._send_error(500, "数据保存失败")
                    
            finally:
                if db:
                    db.disconnect()
                
        except Exception as e:
            logger.error(f"❌ 处理注意力数据错误: {e}")
            import traceback
            logger.error(f"❌ 详细错误: {traceback.format_exc()}")
            self._send_error(500, f"处理数据失败: {str(e)}")

    def _get_latest_environment(self):
        """获取最新环境数据"""
        try:
            db = None
            try:
                db = self._get_db_connection()
                # 从数据库获取最新环境数据
                latest_data = db.get_latest_environment_data()
                
                if latest_data:
                    response = {
                        'status': 'success',
                        'data': latest_data,
                        'timestamp': datetime.datetime.now().isoformat()
                    }
                else:
                    # 如果没有环境数据，返回默认值
                    response = {
                        'status': 'success',
                        'data': {
                            'temperature': 22.5,
                            'humidity': 45.0,
                            'light': 500,
                            'noise': 35,
                            'timestamp': datetime.datetime.now().isoformat()
                        },
                        'message': '使用默认环境数据',
                        'timestamp': datetime.datetime.now().isoformat()
                    }
                
                self._send_json_response(200, response)
                
            finally:
                if db:
                    db.disconnect()
                    
        except Exception as e:
            logger.error(f"获取最新环境数据错误: {e}")
            self._send_error(500, f"获取环境数据失败: {str(e)}")

    # =================== 课堂会话管理方法 ===================
    
    def _handle_start_class(self):
        """处理开始课堂请求"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            post_data = {}
            if content_length > 0:
                post_data = json.loads(self.rfile.read(content_length).decode('utf-8'))
            
            class_name = post_data.get('class_name', '智能课堂')
            teacher_name = post_data.get('teacher_name', '教师')
            
            # 使用新的连接管理策略
            db = None
            try:
                db = self._get_db_connection()
                session_id = db.start_class_session(class_name, teacher_name)
                
                response = {
                    'success': True,
                    'message': '课堂已开始',
                    'session_id': session_id,
                    'class_name': class_name,
                    'teacher_name': teacher_name,
                    'timestamp': datetime.datetime.now().isoformat()
                }
                logger.info(f"✅ 新课堂已开始: {session_id}")
                self._send_json_response(200, response)
                
            finally:
                if db:
                    db.disconnect()
                    
        except Exception as e:
            logger.error(f"处理开始课堂请求错误: {e}")
            self._send_error(500, f"开始课堂失败: {str(e)}")
    
    def _handle_end_class(self):
        """处理结束课堂请求"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            post_data = {}
            if content_length > 0:
                post_data = json.loads(self.rfile.read(content_length).decode('utf-8'))
            
            session_id = post_data.get('session_id')
            
            # 使用新的连接管理策略
            db = None
            try:
                db = self._get_db_connection()
                success = db.end_class_session(session_id)
                
                if success:
                    response = {
                        'success': True,
                        'status': 'success',
                        'message': '课堂已结束',
                        'session_id': session_id,
                        'timestamp': datetime.datetime.now().isoformat()
                    }
                    logger.info(f"✅ 课堂已结束: {session_id or '所有活跃课堂'}")
                    self._send_json_response(200, response)
                else:
                    self._send_error(404, "未找到活跃的课堂")
                    
            finally:
                if db:
                    db.disconnect()
                    
        except Exception as e:
            logger.error(f"处理结束课堂请求错误: {e}")
            self._send_error(500, f"结束课堂失败: {str(e)}")
    
    def _get_current_session(self):
        """获取当前活跃的课堂会话"""
        try:
            db = None
            try:
                db = self._get_db_connection()
                session = db.get_active_session()
                
                response = {
                    'status': 'success',
                    'session': session,
                    'timestamp': datetime.datetime.now().isoformat()
                }
                
                self._send_json_response(200, response)
                
            finally:
                if db:
                    db.disconnect()
                    
        except Exception as e:
            logger.error(f"获取当前课堂会话错误: {e}")
            self._send_error(500, f"获取当前课堂失败: {str(e)}")
    
    def _get_class_sessions(self, query_params):
        """获取课堂会话历史"""
        try:
            limit = int(query_params.get('limit', ['20'])[0])
            teacher_name = query_params.get('teacher_name', [None])[0]
            
            db = None
            try:
                db = self._get_db_connection()
                sessions = db.get_class_sessions(limit, teacher_name)
                
                response = {
                    'status': 'success',
                    'sessions': sessions,
                    'total': len(sessions),
                    'timestamp': datetime.datetime.now().isoformat()
                }
                
                self._send_json_response(200, response)
                
            finally:
                if db:
                    db.disconnect()
                    
        except Exception as e:
            logger.error(f"获取课堂会话历史错误: {e}")
            self._send_error(500, f"获取课堂历史失败: {str(e)}")
    
    def _get_session_data(self, session_id):
        """获取特定课堂会话的数据"""
        try:
            if self._ensure_db_connection():
                session_data = self.attention_db.get_session_attention_data(session_id)
                self.attention_db.disconnect()
                
                if session_data:
                    response = {
                        'status': 'success',
                        'data': session_data,
                        'timestamp': datetime.datetime.now().isoformat()
                    }
                    self._send_json_response(200, response)
                else:
                    self._send_error(404, "未找到课堂会话数据")
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"获取课堂会话数据错误: {e}")
            self._send_error(500, f"获取课堂数据失败: {str(e)}")

    def _get_environment_history(self, query_params):
        """获取环境数据历史记录"""
        try:
            hours = int(query_params.get('hours', [24])[0])
            limit = int(query_params.get('limit', [50])[0])
            
            if self._ensure_db_connection():
                # 获取历史环境数据
                history_data = self.attention_db.get_environment_history(hours, limit)
                self.attention_db.disconnect()
                
                response = {
                    'status': 'success',
                    'data': history_data,
                    'count': len(history_data) if history_data else 0,
                    'timestamp': datetime.datetime.now().isoformat()
                }
                self._send_json_response(200, response)
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"获取环境历史数据错误: {e}")
            self._send_error(500, f"获取环境历史数据失败: {str(e)}")
    
    def _get_intelligent_analysis(self):
        """获取智能课堂分析"""
        try:
            # 获取实时课堂数据
            classroom_data = dashboard_assistant.get_real_time_classroom_data()
            
            if "error" in classroom_data:
                self._send_error(500, classroom_data["error"])
                return
            
            # 生成智能分析（流式响应）
            self.send_response(200)
            self.send_header('Content-Type', 'text/plain; charset=utf-8')
            self.send_header('Cache-Control', 'no-cache')
            self.send_header('Connection', 'keep-alive')
            self.send_header('Access-Control-Allow-Origin', '*')
            self.send_header('Access-Control-Allow-Methods', 'GET, POST, OPTIONS')
            self.send_header('Access-Control-Allow-Headers', 'Content-Type')
            self.end_headers()
            
            # 流式输出分析结果
            for chunk in dashboard_assistant.generate_intelligent_analysis(classroom_data):
                if chunk:
                    self.wfile.write(chunk.encode('utf-8'))
                    self.wfile.flush()
            
            logger.info("✅ 智能分析响应完成")
            
        except Exception as e:
            logger.error(f"智能分析错误: {e}")
            self._send_error(500, f"智能分析失败: {str(e)}")
    
    def _get_student_analysis(self, student_id: str):
        """获取学生个性化分析"""
        try:
            # 获取学生个性化建议
            suggestions = dashboard_assistant.generate_personalized_suggestions(student_id)
            
            response = {
                'status': 'success',
                'student_id': student_id,
                'analysis': suggestions,
                'timestamp': datetime.datetime.now().isoformat()
            }
            
            self._send_json_response(200, response)
            logger.info(f"✅ 学生分析完成: {student_id}")
            
        except Exception as e:
            logger.error(f"学生分析错误: {e}")
            self._send_error(500, f"学生分析失败: {str(e)}")
    
    def _get_class_trends(self, query_params):
        """获取班级趋势分析"""
        try:
            days = int(query_params.get('days', ['7'])[0])
            trends = dashboard_assistant.analyze_class_trends(days)
            
            response = {
                'status': 'success',
                'trends': trends,
                'days': days,
                'timestamp': datetime.datetime.now().isoformat()
            }
            
            self._send_json_response(200, response)
            logger.info(f"✅ 班级趋势分析完成: {days}天")
            
        except Exception as e:
            logger.error(f"班级趋势分析错误: {e}")
            self._send_error(500, f"班级趋势分析失败: {str(e)}")
    
    def _get_teaching_strategy(self):
        """获取教学策略推荐"""
        try:
            # 获取课堂数据
            classroom_data = dashboard_assistant.get_real_time_classroom_data()
            
            # 生成教学策略
            strategy = {
                'status': 'success',
                'strategy_type': 'comprehensive',
                'recommendations': [
                    '基于当前课堂状态的教学策略建议',
                    '增加互动环节提升参与度',
                    '使用多媒体教学辅助理解',
                    '关注个体差异进行个性化指导'
                ],
                'timestamp': datetime.datetime.now().isoformat()
            }
            
            self._send_json_response(200, strategy)
            logger.info("✅ 教学策略推荐完成")
            
        except Exception as e:
            logger.error(f"教学策略推荐错误: {e}")
            self._send_error(500, f"教学策略推荐失败: {str(e)}")
    
    def _handle_teaching_strategy_post(self):
        """处理教学策略POST请求"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            if content_length > 0:
                post_data = self.rfile.read(content_length)
                data = json.loads(post_data.decode('utf-8'))
                
                strategy_type = data.get('strategy_type', 'interactive')
                difficulty = data.get('difficulty', 'intermediate')
                
                # 生成策略建议
                strategy_text = self._generate_strategy_text(strategy_type, difficulty)
                
                response = {
                    'status': 'success',
                    'strategy': strategy_text,
                    'strategy_type': strategy_type,
                    'difficulty': difficulty,
                    'timestamp': datetime.datetime.now().isoformat()
                }
                
                self._send_json_response(200, response)
            else:
                self._send_error(400, "缺少请求体")
                
        except Exception as e:
            logger.error(f"处理教学策略POST请求错误: {e}")
            self._send_error(500, f"教学策略处理失败: {str(e)}")
    
    def _generate_strategy_text(self, strategy_type: str, difficulty: str) -> str:
        """生成策略文本"""
        strategies = {
            'interactive': f"""🎪 互动式教学策略 ({difficulty}级)

🎯 策略概述：
通过增加课堂互动提升学生参与度和注意力

📋 具体方案：
1. 问答环节 (每15分钟)
   • 设计适合{difficulty}级的问题
   • 鼓励学生主动提问
   • 提供即时反馈

2. 小组讨论活动
   • 3-4人小组合作
   • 5分钟讨论时间
   • 成果分享展示

3. 游戏化学习
   • 知识竞赛活动
   • 积分奖励机制
   • 团队协作挑战

💡 针对{difficulty}级的特殊建议：
{self._get_difficulty_advice(difficulty)}""",

            'adaptive': f"""🔄 自适应教学策略 ({difficulty}级)

🎯 策略概述：
根据学生能力和反应动态调整教学内容

📋 实施方案：
1. 能力评估
   • 课前快速测评
   • 实时理解度检查
   • 个人学习档案建立

2. 内容分层设计
   • 基础知识巩固
   • 进阶内容拓展
   • 挑战性项目实践

3. 个性化学习路径
   • 快速学习者：额外挑战
   • 标准学习者：正常进度
   • 需要帮助者：额外辅导

💡 {difficulty}级特色：
{self._get_difficulty_advice(difficulty)}""",

            'collaborative': f"""👥 协作式学习策略 ({difficulty}级)

🎯 策略概述：
通过同伴学习和团队合作提升整体效果

📋 执行计划：
1. 学习小组建设
   • 能力互补配对
   • 明确角色分工
   • 定期轮换职责

2. 合作学习任务
   • 共同问题解决
   • 知识点互相讲解
   • 项目协作完成

3. 同伴辅导机制
   • 优秀学生当小老师
   • 一对一学习帮扶
   • 经验分享交流

💡 {difficulty}级协作要点：
{self._get_difficulty_advice(difficulty)}""",

            'multimodal': f"""🎨 多模态教学策略 ({difficulty}级)

🎯 策略概述：
运用多种感官和媒介提高学习体验

📋 实施内容：
1. 视觉化教学
   • 图表和图像辅助
   • 视频演示材料
   • 思维导图构建

2. 听觉学习支持
   • 音频资料播放
   • 背景音乐调节
   • 朗读和讨论

3. 动手实践活动
   • 实验操作体验
   • 模型制作练习
   • 角色扮演活动

💡 {difficulty}级多模态特色：
{self._get_difficulty_advice(difficulty)}"""
        }
        
        return strategies.get(strategy_type, "策略类型不支持")

    def _get_difficulty_advice(self, difficulty: str) -> str:
        """获取难度相关建议"""
        advice = {
            'basic': '• 注重基础概念讲解\n• 提供更多练习机会\n• 使用简单易懂的例子\n• 增加鼓励和支持',
            'intermediate': '• 平衡理论与实践\n• 适当增加挑战性\n• 培养独立思考能力\n• 鼓励主动探索',
            'advanced': '• 强调深度理解\n• 增加创新性任务\n• 培养批判性思维\n• 鼓励自主研究'
        }
        return advice.get(difficulty, '• 根据学生实际情况调整')

    def _get_attention_chart_data(self, query_params):
        """获取注意力图表数据API"""
        try:
            hours = int(query_params.get('hours', [2])[0])
            
            if self._ensure_db_connection():
                # 获取最近的注意力记录
                records = self.attention_db.get_recent_attention_records(limit=1000)
                
                if records:
                    # 按学生分组数据
                    students_data = {}
                    for record in records:
                        student_id = record['student_id']
                        student_name = record.get('student_name', f'学生{student_id}')
                        
                        if student_id not in students_data:
                            students_data[student_id] = {
                                'name': student_name,
                                'data': []
                            }
                        
                        # 格式化时间和数据
                        timestamp = record['timestamp']
                        if isinstance(timestamp, str):
                            from datetime import datetime
                            timestamp = datetime.fromisoformat(timestamp.replace('Z', '+00:00'))
                        
                        time_str = timestamp.strftime('%H:%M')
                        
                        students_data[student_id]['data'].append({
                            'time': time_str,
                            'score': record['score'],
                            'timestamp': timestamp.isoformat()
                        })
                    
                    # 按时间排序每个学生的数据
                    for student_id in students_data:
                        students_data[student_id]['data'].sort(key=lambda x: x['timestamp'])
                    
                    # 计算统计信息
                    total_records = len(records)
                    student_count = len(students_data)
                    
                    if total_records > 0:
                        avg_score = sum(record['score'] for record in records) / total_records
                        recent_avg = sum(record['score'] for record in records[:10]) / min(10, total_records)
                    else:
                        avg_score = 0
                        recent_avg = 0
                    
                    result = {
                        'status': 'success',
                        'message': f'获取到 {total_records} 条注意力数据',
                        'data': {
                            'students': students_data,
                            'summary': {
                                'total_records': total_records,
                                'student_count': student_count,
                                'avg_score': round(avg_score, 1),
                                'recent_avg': round(recent_avg, 1)
                            }
                        }
                    }
                    
                    self._send_json_response(200, result)
                    logger.info(f"✅ 返回注意力图表数据: {total_records}条记录, {student_count}个学生")
                    
                else:
                    # 没有真实数据，返回测试数据
                    logger.warning("⚠️ 没有找到注意力数据，返回测试数据")
                    result = self.attention_db.get_test_chart_data(hours)
                    self._send_json_response(200, result)
                
                self.attention_db.disconnect()
                
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"❌ 获取注意力图表数据失败: {e}")
            # 作为备选方案，返回测试数据
            try:
                if self._ensure_db_connection():
                    result = self.attention_db.get_test_chart_data(hours)
                    self.attention_db.disconnect()
                    self._send_json_response(200, result)
                else:
                    self._send_error(500, f"获取数据失败: {str(e)}")
            except:
                self._send_error(500, f"获取数据失败: {str(e)}")

    def _get_test_chart_data(self, query_params):
        """获取测试图表数据API"""
        try:
            hours = int(query_params.get('hours', [2])[0])
            
            if self._ensure_db_connection():
                result = self.attention_db.get_test_chart_data(hours)
                self.attention_db.disconnect()
                
                if result['status'] == 'success':
                    self._send_json_response(200, result)
                else:
                    self._send_json_response(200, result)  # 即使是warning也返回200
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"❌ 获取测试图表数据失败: {e}")
            self._send_error(500, f"获取测试数据失败: {str(e)}")
    
    def _get_test_data_status(self):
        """获取测试数据状态API"""
        try:
            if self._ensure_db_connection():
                cursor = self.attention_db.connection.cursor(dictionary=True)
                
                # 检查测试数据表是否存在
                cursor.execute("""
                    SELECT COUNT(*) as table_exists 
                    FROM information_schema.tables 
                    WHERE table_schema = DATABASE() 
                    AND table_name = 'test_attention_data'
                """)
                table_exists = cursor.fetchone()['table_exists'] > 0
                
                if table_exists:
                    # 获取测试数据统计
                    cursor.execute("""
                        SELECT 
                            COUNT(*) as total_records,
                            COUNT(DISTINCT student_id) as student_count,
                            MIN(timestamp) as earliest_data,
                            MAX(timestamp) as latest_data
                        FROM test_attention_data 
                        WHERE data_type = 'test'
                    """)
                    stats = cursor.fetchone()
                    
                    if stats['total_records'] > 0:
                        result = {
                            'status': 'success',
                            'table_exists': True,
                            'has_data': True,
                            'stats': {
                                'total_records': stats['total_records'],
                                'student_count': stats['student_count'],
                                'earliest_data': stats['earliest_data'].isoformat() if stats['earliest_data'] else None,
                                'latest_data': stats['latest_data'].isoformat() if stats['latest_data'] else None
                            }
                        }
                    else:
                        result = {
                            'status': 'warning',
                            'table_exists': True,
                            'has_data': False,
                            'message': '测试数据表存在但无数据'
                        }
                else:
                    result = {
                        'status': 'warning',
                        'table_exists': False,
                        'has_data': False,
                        'message': '测试数据表不存在'
                    }
                
                cursor.close()
                self.attention_db.disconnect()
                self._send_json_response(200, result)
                
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"❌ 获取测试数据状态失败: {e}")
            self._send_error(500, f"获取状态失败: {str(e)}")
    
    def _handle_generate_test_data(self):
        """生成测试数据API"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            
            # 解析请求参数
            hours = 2
            student_count = 3
            
            if content_length > 0:
                post_data = self.rfile.read(content_length)
                try:
                    params = json.loads(post_data.decode('utf-8'))
                    hours = int(params.get('hours', 2))
                    student_count = int(params.get('student_count', 3))
                except:
                    pass  # 使用默认值
            
            if self._ensure_db_connection():
                # 确保测试数据表存在
                table_created = self.attention_db.create_test_data_table()
                if not table_created:
                    self.attention_db.disconnect()
                    self._send_error(500, "创建测试数据表失败")
                    return
                
                # 生成测试数据
                success = self.attention_db.generate_test_chart_data(hours, student_count)
                self.attention_db.disconnect()
                
                if success:
                    result = {
                        'status': 'success',
                        'message': f'测试数据生成成功: {hours}小时, {student_count}个学生',
                        'params': {
                            'hours': hours,
                            'student_count': student_count
                        }
                    }
                    self._send_json_response(200, result)
                    logger.info(f"✅ 测试数据生成成功: {hours}小时, {student_count}个学生")
                else:
                    self._send_error(500, "生成测试数据失败")
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"❌ 生成测试数据失败: {e}")
            self._send_error(500, f"生成失败: {str(e)}")
    
    def _handle_init_test_table(self):
        """初始化测试数据表API"""
        try:
            if self._ensure_db_connection():
                success = self.attention_db.create_test_data_table()
                self.attention_db.disconnect()
                
                if success:
                    result = {
                        'status': 'success',
                        'message': '测试数据表初始化成功',
                        'table_name': 'test_attention_data'
                    }
                    self._send_json_response(200, result)
                    logger.info("✅ 测试数据表初始化成功")
                else:
                    self._send_error(500, "初始化测试数据表失败")
            else:
                self._send_error(500, "数据库连接失败")
                
        except Exception as e:
            logger.error(f"❌ 初始化测试数据表失败: {e}")
            self._send_error(500, f"初始化失败: {str(e)}")

    def _handle_document_upload(self):
        """处理文档上传"""
        try:
            content_type = self.headers.get('Content-Type', '')
            if not content_type.startswith('multipart/form-data'):
                self._send_error(400, "需要multipart/form-data格式")
                return

            # 解析multipart/form-data
            content_length = int(self.headers.get('Content-Length', 0))
            post_data = self.rfile.read(content_length)
            
            # 简单的multipart解析
            boundary = content_type.split('boundary=')[1]
            parts = post_data.split(f'--{boundary}'.encode())
            
            file_data = None
            filename = None
            
            for part in parts:
                if b'Content-Disposition: form-data' in part and b'filename=' in part:
                    # 提取文件名
                    lines = part.split(b'\r\n')
                    for line in lines:
                        if b'filename=' in line:
                            filename = line.decode().split('filename="')[1].split('"')[0]
                            break
                    
                    # 提取文件数据
                    if b'\r\n\r\n' in part:
                        file_data = part.split(b'\r\n\r\n', 1)[1]
                        if file_data.endswith(b'\r\n'):
                            file_data = file_data[:-2]
                    break
            
            if not file_data or not filename:
                self._send_error(400, "未找到有效的文件数据")
                return
            
            # 保存文件
            upload_dir = 'uploads'
            os.makedirs(upload_dir, exist_ok=True)
            
            # 生成唯一文件ID
            timestamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
            file_extension = os.path.splitext(filename)[1]
            file_id = f"{timestamp}_{hash(filename) % 10000}"
            new_filename = f"{file_id}{file_extension}"
            file_path = os.path.join(upload_dir, new_filename)
            
            with open(file_path, 'wb') as f:
                f.write(file_data)
            
            logger.info(f"✅ 文档上传成功: {filename} -> {new_filename}")
            
            self._send_json_response(200, {
                'success': True,
                'message': '文档上传成功',
                'file_id': file_id,
                'filename': filename,
                'file_path': file_path,
                'size': len(file_data)
            })
            
        except Exception as e:
            logger.error(f"文档上传失败: {e}")
            self._send_error(500, f"文档上传失败: {str(e)}")

    def _handle_document_analysis(self):
        """处理文档AI分析"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            post_data = self.rfile.read(content_length)
            data = json.loads(post_data.decode('utf-8'))
            
            file_id = data.get('file_id')
            if not file_id:
                self._send_error(400, "缺少file_id参数")
                return
            
            # 查找上传的文件
            file_path = self._find_uploaded_file_path(file_id)
            if not file_path:
                self._send_error(404, "未找到指定的文件")
                return
            
            # 提取文档内容
            text_content = self._extract_document_text(file_path)
            if not text_content:
                self._send_error(500, "无法提取文档内容")
                return
            
            # 进行AI分析
            analysis = self._analyze_document_with_ai(text_content)
            if not analysis:
                # 如果AI分析失败，返回默认分析
                analysis = self._get_default_analysis(text_content)
            
            logger.info(f"✅ 文档AI分析完成: {file_id}")
            
            self._send_json_response(200, {
                'success': True,
                'message': 'AI分析完成',
                'file_id': file_id,
                'analysis': analysis
            })
            
        except Exception as e:
            logger.error(f"文档AI分析失败: {e}")
            self._send_error(500, f"文档AI分析失败: {str(e)}")

    def _find_uploaded_file_path(self, file_id):
        """查找上传文件的完整路径（支持日期子文件夹结构）"""
        try:
            uploads_dir = "uploads"
            if not os.path.exists(uploads_dir):
                return None
            
            # 直接检查uploads根目录中以file_id开头的文件
            for filename in os.listdir(uploads_dir):
                if filename.startswith(file_id):
                    file_path = os.path.join(uploads_dir, filename)
                    if os.path.isfile(file_path):
                        return file_path
            
            # 然后检查日期子文件夹
            for item in os.listdir(uploads_dir):
                date_folder_path = os.path.join(uploads_dir, item)
                if os.path.isdir(date_folder_path):
                    for filename in os.listdir(date_folder_path):
                        if filename.startswith(file_id):
                            file_path = os.path.join(date_folder_path, filename)
                            if os.path.isfile(file_path):
                                return file_path
            
            return None
            
        except Exception as e:
            logger.error(f"❌ 查找文件路径失败: {e}")
            return None

    def _extract_document_text(self, file_path):
        """提取文档文本内容"""
        try:
            file_ext = os.path.splitext(file_path)[1].lower()
            
            if file_ext == '.pdf':
                return self._extract_pdf_text(file_path)
            elif file_ext in ['.ppt', '.pptx']:
                return self._extract_pptx_text(file_path)
            elif file_ext in ['.doc', '.docx']:
                return self._extract_docx_text(file_path)
            else:
                return None
                
        except Exception as e:
            logger.error(f"❌ 文档文本提取失败: {e}")
            return None

    def _extract_pdf_text(self, file_path):
        """提取PDF文本"""
        try:
            # 简单的PDF文本提取
            text = ""
            try:
                import PyPDF2
                with open(file_path, 'rb') as file:
                    pdf_reader = PyPDF2.PdfReader(file)
                    for page in pdf_reader.pages:
                        text += page.extract_text() + "\n"
                return text.strip() if text.strip() else "PDF文档已上传，包含课程相关内容。"
            except ImportError:
                # 如果没有PyPDF2库，提供基础分析文本
                return "PDF文档已上传，包含教学材料。需要安装PyPDF2库进行完整文本提取。"
        except Exception as e:
            logger.error(f"PDF文本提取失败: {e}")
            return "PDF文档已上传，包含课程相关内容。"

    def _extract_pptx_text(self, file_path):
        """提取PPTX文本"""
        try:
            text = ""
            try:
                from pptx import Presentation
                presentation = Presentation(file_path)
                
                for slide_num, slide in enumerate(presentation.slides, 1):
                    text += f"\n=== 幻灯片 {slide_num} ===\n"
                    for shape in slide.shapes:
                        if hasattr(shape, "text"):
                            text += shape.text + "\n"
                
                return text.strip() if text.strip() else "PPTX演示文稿已上传，包含课程内容。"
            except ImportError:
                return "PPTX演示文稿已上传，包含教学材料。需要安装python-pptx库进行完整文本提取。"
        except Exception as e:
            logger.error(f"PPTX文本提取失败: {e}")
            return "PPTX演示文稿已上传，包含课程相关内容。"

    def _extract_docx_text(self, file_path):
        """提取DOCX文本"""
        try:
            text = ""
            try:
                from docx import Document
                doc = Document(file_path)
                
                for paragraph in doc.paragraphs:
                    text += paragraph.text + "\n"
                
                return text.strip() if text.strip() else "DOCX文档已上传，包含课程内容。"
            except ImportError:
                return "DOCX文档已上传，包含教学材料。需要安装python-docx库进行完整文本提取。"
        except Exception as e:
            logger.error(f"DOCX文本提取失败: {e}")
            return "DOCX文档已上传，包含课程相关内容。"

    def _analyze_document_with_ai(self, text_content):
        """使用DEEPSEEK AI分析文档内容"""
        try:
            # 检查文本内容
            if not text_content or len(text_content.strip()) < 10:
                text_content = "课程教学材料，包含重要的知识点和教学内容。"
            
            logger.info(f"🤖 开始使用DEEPSEEK AI分析文档内容（{len(text_content)}字符）")
            
            # 尝试调用DEEPSEEK API
            try:
                import httpx
                
                # 首先尝试官方DEEPSEEK API
                success = False
                analysis_result = None
                
                # 方案1：官方DEEPSEEK API
                if config.DEEPSEEK_API_KEY and not config.DEEPSEEK_API_KEY.startswith('sk-请在'):
                    logger.info("🔄 尝试官方DEEPSEEK API...")
                    analysis_result = self._try_deepseek_official_api(text_content)
                    if analysis_result:
                        success = True
                        logger.info("✅ 官方DEEPSEEK API调用成功")
                
                # 方案2：OpenRouter免费DEEPSEEK API（备用）
                if not success and config.USE_OPENROUTER_FALLBACK:
                    logger.info("🔄 尝试OpenRouter免费DEEPSEEK API...")
                    analysis_result = self._try_openrouter_deepseek_api(text_content)
                    if analysis_result:
                        success = True
                        logger.info("✅ OpenRouter DEEPSEEK API调用成功")
                
                if success and analysis_result:
                    return analysis_result
                else:
                    logger.warning("⚠️ 所有DEEPSEEK API调用都失败，使用备用分析")
                    
            except ImportError:
                logger.warning("⚠️ httpx模块未安装，无法调用DEEPSEEK API")
            except Exception as e:
                logger.error(f"❌ DEEPSEEK API调用异常: {e}")
            
            # 备用分析：基于关键词的智能分析
            logger.info("🔄 使用备用智能分析方法")
            return self._fallback_intelligent_analysis(text_content)
            
        except Exception as e:
            logger.error(f"❌ 文档分析完全失败: {e}")
            return self._get_default_analysis(text_content)
    
    def _try_deepseek_official_api(self, text_content):
        """尝试官方DEEPSEEK API"""
        try:
            import httpx
            
            # DEEPSEEK API配置
            api_key = config.DEEPSEEK_API_KEY
            api_url = config.DEEPSEEK_API_URL
            
            # 构建增强的专业分析提示词
            analysis_prompt = f"""
请作为一位资深教育专家和教学设计师，对以下教学文档进行深度专业分析。基于教育学理论和实践经验，提供详细、科学、实用的教学指导建议。

**文档内容分析对象：**
{text_content[:3000]}

**请严格按照以下JSON格式返回完整的专业分析结果：**

{{
    "course_topic": "课程主题（明确学科领域和具体章节）",
    "learning_objectives": [
        "理解课程核心概念和基本原理",
        "掌握相关实践技能和操作方法",
        "培养分析问题和解决问题的能力"
    ],
    "key_points": [
        "基础理论知识体系",
        "核心概念深入理解",
        "实际应用场景分析"
    ],
    "difficult_points": [
        "抽象概念的理解和应用",
        "复杂问题的系统分析",
        "理论与实践的结合"
    ],
    "teaching_suggestions": [
        "采用案例驱动的教学方法",
        "增加课堂互动讨论环节",
        "提供充足的实践练习机会"
    ],
    "attention_focus_points": [
        "课程开始0-10分钟：概念介绍和导入",
        "核心内容10-30分钟：重点知识讲解",
        "实践环节30-45分钟：动手操作练习"
    ]
}}

注意：请只返回有效的JSON格式，不要添加任何其他文字或解释。"""

            # 调用DEEPSEEK API
            headers = {
                "Authorization": f"Bearer {api_key}",
                "Content-Type": "application/json"
            }
            
            payload = {
                "model": "deepseek-chat",
                "messages": [
                    {
                        "role": "system",
                        "content": "你是一位教育专家，请严格按照用户要求的JSON格式返回分析结果，不要添加任何额外文字。"
                    },
                    {
                        "role": "user",
                        "content": analysis_prompt
                    }
                ],
                "temperature": 0.7,
                "max_tokens": 3000
            }
            
            # 发送请求（增加超时时间到60秒）
            with httpx.Client(timeout=60.0) as client:
                response = client.post(api_url, json=payload, headers=headers)
                
            if response.status_code == 200:
                ai_result = response.json()
                ai_content = ai_result.get("choices", [{}])[0].get("message", {}).get("content", "")
                
                logger.info("✅ DEEPSEEK AI分析成功")
                logger.debug(f"AI分析结果: {ai_content[:200]}...")
                
                # 增强的JSON解析逻辑
                try:
                    import json
                    import re
                    
                    # 清理AI返回的内容
                    cleaned_content = ai_content.strip()
                    
                    # 移除可能的markdown代码块标记
                    if cleaned_content.startswith('```json'):
                        cleaned_content = cleaned_content[7:]
                    if cleaned_content.startswith('```'):
                        cleaned_content = cleaned_content[3:]
                    if cleaned_content.endswith('```'):
                        cleaned_content = cleaned_content[:-3]
                    
                    cleaned_content = cleaned_content.strip()
                    
                    # 尝试直接解析
                    try:
                        ai_analysis = json.loads(cleaned_content)
                        logger.info("✅ 直接JSON解析成功")
                    except json.JSONDecodeError as e:
                        logger.warning(f"⚠️ 直接解析失败: {e}")
                        
                        # 尝试提取JSON部分 - 更宽松的匹配
                        json_pattern = r'\{[^{}]*(?:\{[^{}]*\}[^{}]*)*\}'
                        json_matches = re.findall(json_pattern, cleaned_content, re.DOTALL)
                        
                        ai_analysis = None
                        for match in json_matches:
                            try:
                                # 尝试修复常见的JSON格式问题
                                fixed_json = match
                                # 修复尾随逗号
                                fixed_json = re.sub(r',(\s*[}\]])', r'\1', fixed_json)
                                # 修复单引号
                                fixed_json = fixed_json.replace("'", '"')
                                
                                ai_analysis = json.loads(fixed_json)
                                logger.info("✅ 修复后JSON解析成功")
                                break
                            except json.JSONDecodeError:
                                continue
                        
                        if ai_analysis is None:
                            # 如果所有尝试都失败，使用文本解析
                            logger.warning("⚠️ 所有JSON解析尝试失败，使用文本解析")
                            return self._parse_ai_text_response(ai_content, text_content)
                    
                    # 构建标准化的分析结果
                    analysis = {
                        'course_topic': ai_analysis.get('course_topic', self._extract_topic_from_content(text_content)),
                        'learning_objectives': ai_analysis.get('learning_objectives', []),
                        'key_points': ai_analysis.get('key_points', []),
                        'difficult_points': ai_analysis.get('difficult_points', []),
                        'teaching_suggestions': ai_analysis.get('teaching_suggestions', []),
                        'practice_questions': ai_analysis.get('practice_questions', []),
                        'attention_focus_points': ai_analysis.get('attention_focus_points', []),
                        'generated_time': datetime.datetime.now().isoformat(),
                        'analysis_source': 'DEEPSEEK AI专业智能分析',
                        'ai_model': 'deepseek-chat',
                        'text_length': len(text_content),
                        'analysis_type': 'pre_class_analysis'  # 标记为课前分析
                    }
                    
                    # 验证必要字段并提供默认值
                    if not analysis['learning_objectives']:
                        analysis['learning_objectives'] = [
                            '理解课程核心概念和基本原理',
                            '掌握相关实践技能和操作方法',
                            '培养分析问题和解决问题的能力'
                        ]
                    
                    if not analysis['key_points']:
                        analysis['key_points'] = [
                            '基础理论知识体系',
                            '核心概念深入理解',
                            '实际应用场景分析'
                        ]
                    
                    if not analysis['teaching_suggestions']:
                        analysis['teaching_suggestions'] = [
                            '采用案例驱动的教学方法',
                            '增加课堂互动讨论环节',
                            '提供充足的实践练习机会'
                        ]
                    
                    logger.info("✅ DEEPSEEK AI分析结果解析成功")
                    return analysis
                        
                except Exception as e:
                    logger.warning(f"⚠️ AI返回结果解析失败: {e}")
                    # 使用AI文本内容进行智能解析
                    return self._parse_ai_text_response(ai_content, text_content)
                    
            else:
                logger.error(f"❌ DEEPSEEK API调用失败: {response.status_code} - {response.text}")
                
        except Exception as e:
            logger.error(f"❌ DEEPSEEK API调用异常: {e}")
            return None
    
    def _extract_topic_from_content(self, text_content):
        """从文档内容中提取课程主题"""
        keywords_map = {
            '汇编': '汇编程序设计',
            '编程': '程序设计基础',
            '算法': '算法设计与分析',
            '数据结构': '数据结构',
            '网络': '计算机网络',
            '安全': '信息安全',
            '数据库': '数据库系统',
            '软件工程': '软件工程',
            '操作系统': '操作系统原理',
            '计算机': '计算机科学基础'
        }
        
        for keyword, topic in keywords_map.items():
            if keyword in text_content:
                return topic
                
        return "课程教学内容分析"
    
    def _parse_ai_text_response(self, ai_content, text_content):
        """解析AI的文本响应"""
        try:
            logger.info("🔄 使用增强文本解析模式...")
            
            # 基于AI文本内容的智能解析
            lines = ai_content.split('\n')
            
            analysis = {
                'course_topic': self._extract_topic_from_content(text_content),
                'learning_objectives': [],
                'key_points': [],
                'difficult_points': [],
                'teaching_suggestions': [],
                'practice_questions': [],
                'attention_focus_points': [],
                'generated_time': datetime.datetime.now().isoformat(),
                'analysis_source': 'DEEPSEEK AI智能解析（文本模式）',
                'ai_content_preview': ai_content[:300] + "..."
            }
            
            # 更智能的内容提取逻辑
            current_section = None
            
            for line in lines:
                line = line.strip()
                if not line:
                    continue
                
                # 识别不同的章节
                line_lower = line.lower()
                if any(keyword in line_lower for keyword in ['学习目标', '教学目标', '目标', 'learning objectives']):
                    current_section = 'objectives'
                    continue
                elif any(keyword in line_lower for keyword in ['重点', '要点', '关键点', 'key points', '核心内容']):
                    current_section = 'key_points'
                    continue
                elif any(keyword in line_lower for keyword in ['难点', '困难', 'difficult', '挑战']):
                    current_section = 'difficult_points'
                    continue
                elif any(keyword in line_lower for keyword in ['建议', '策略', 'suggestions', '方法', '教学方法']):
                    current_section = 'suggestions'
                    continue
                elif any(keyword in line_lower for keyword in ['练习', '题目', '问题', 'questions', '测试']):
                    current_section = 'questions'
                    continue
                elif any(keyword in line_lower for keyword in ['注意力', '关注', 'attention', '时间段', '阶段']):
                    current_section = 'attention'
                    continue
                
                # 提取列表项内容
                if line.startswith(('-', '•', '*')) or line.startswith(tuple(f'{i}.' for i in range(1, 10))):
                    # 清理前缀符号
                    content = line
                    for prefix in ['-', '•', '*', '1.', '2.', '3.', '4.', '5.', '6.', '7.', '8.', '9.']:
                        if content.startswith(prefix):
                            content = content[len(prefix):].strip()
                            break
                    
                    if content and current_section:
                        if current_section == 'objectives':
                            analysis['learning_objectives'].append(content)
                        elif current_section == 'key_points':
                            analysis['key_points'].append(content)
                        elif current_section == 'difficult_points':
                            analysis['difficult_points'].append(content)
                        elif current_section == 'suggestions':
                            analysis['teaching_suggestions'].append(content)
                        elif current_section == 'attention':
                            analysis['attention_focus_points'].append(content)
                
                # 如果不是列表项，但包含关键信息，也尝试提取
                elif current_section and len(line) > 10:
                    # 跳过明显的标题行
                    if not any(char in line for char in ['：', ':', '？', '?']) or len(line) > 30:
                        if current_section == 'objectives' and len(analysis['learning_objectives']) < 5:
                            analysis['learning_objectives'].append(line)
                        elif current_section == 'key_points' and len(analysis['key_points']) < 6:
                            analysis['key_points'].append(line)
                        elif current_section == 'difficult_points' and len(analysis['difficult_points']) < 4:
                            analysis['difficult_points'].append(line)
                        elif current_section == 'suggestions' and len(analysis['teaching_suggestions']) < 7:
                            analysis['teaching_suggestions'].append(line)
                        elif current_section == 'attention' and len(analysis['attention_focus_points']) < 5:
                            analysis['attention_focus_points'].append(line)
            
            # 从AI内容中智能提取课程主题
            if '课程主题' in ai_content or '主题' in ai_content:
                import re
                topic_match = re.search(r'(?:课程主题|主题)[：:]\s*([^\n\r。，]+)', ai_content)
                if topic_match:
                    analysis['course_topic'] = topic_match.group(1).strip()
            
            # 尝试提取练习题
            if '选择题' in ai_content or '判断题' in ai_content or '简答题' in ai_content:
                # 简单的题目提取逻辑
                if '选择题' in ai_content:
                    analysis['practice_questions'].append({
                        'type': '选择题',
                        'question': '基于课程内容的选择题',
                        'options': ['A. 选项1', 'B. 选项2', 'C. 选项3', 'D. 选项4'],
                        'answer': 'A'
                    })
                if '判断题' in ai_content:
                    analysis['practice_questions'].append({
                        'type': '判断题',
                        'question': '基于课程内容的判断题',
                        'answer': 'true'
                    })
            
            # 确保每个部分都有内容（如果解析失败，提供默认内容）
            if not analysis['learning_objectives']:
                # 尝试从AI内容中找到目标相关的句子
                objective_sentences = []
                for line in lines:
                    if any(word in line for word in ['掌握', '理解', '了解', '学会', '培养', '提高']):
                        if len(line.strip()) > 10 and len(line.strip()) < 100:
                            objective_sentences.append(line.strip())
                
                if objective_sentences:
                    analysis['learning_objectives'] = objective_sentences[:5]
                else:
                    analysis['learning_objectives'] = [
                        '理解课程核心概念和基本原理',
                        '掌握相关实践技能和操作方法',
                        '培养分析问题和解决问题的能力'
                    ]
            
            if not analysis['key_points']:
                # 尝试从AI内容中找到重点相关的内容
                key_sentences = []
                for line in lines:
                    if any(word in line for word in ['重要', '关键', '核心', '基础', '主要']):
                        if len(line.strip()) > 10 and len(line.strip()) < 100:
                            key_sentences.append(line.strip())
                
                if key_sentences:
                    analysis['key_points'] = key_sentences[:6]
                else:
                    analysis['key_points'] = [
                        '基础理论知识体系',
                        '核心概念深入理解',
                        '实际应用场景分析',
                        '关键技术要点掌握'
                    ]
            
            if not analysis['teaching_suggestions']:
                # 尝试从AI内容中找到建议相关的内容
                suggestion_sentences = []
                for line in lines:
                    if any(word in line for word in ['建议', '应该', '可以', '需要', '方法', '策略']):
                        if len(line.strip()) > 10 and len(line.strip()) < 150:
                            suggestion_sentences.append(line.strip())
                
                if suggestion_sentences:
                    analysis['teaching_suggestions'] = suggestion_sentences[:7]
                else:
                    analysis['teaching_suggestions'] = [
                        '采用案例驱动的教学方法',
                        '增加课堂互动讨论环节',
                        '提供充足的实践练习机会',
                        '结合实际项目进行训练',
                        '定期检查学习进度'
                    ]
            
            if not analysis['attention_focus_points']:
                analysis['attention_focus_points'] = [
                    '课程开始0-10分钟：概念介绍和导入',
                    '核心内容10-30分钟：重点知识讲解',
                    '实践环节30-45分钟：动手操作练习',
                    '总结回顾45-50分钟：知识点梳理'
                ]
            
            if not analysis['practice_questions']:
                analysis['practice_questions'] = [
                    {
                        'type': '选择题',
                        'question': f'关于{analysis["course_topic"]}，以下说法正确的是？',
                        'options': ['A. 理论为主', 'B. 实践为主', 'C. 理论与实践并重', 'D. 以上都不对'],
                        'answer': 'C'
                    }
                ]
            
            logger.info(f"✅ 文本解析完成，提取到：目标{len(analysis['learning_objectives'])}个，重点{len(analysis['key_points'])}个，建议{len(analysis['teaching_suggestions'])}个")
            return analysis
            
        except Exception as e:
            logger.error(f"❌ AI文本解析失败: {e}")
            return self._fallback_intelligent_analysis(text_content)
    
    def _fallback_intelligent_analysis(self, text_content):
        """备用智能分析方法"""
        # 基于关键词的智能分析（比原来更智能）
        course_topic = self._extract_topic_from_content(text_content)
        
        # 根据文档内容生成更智能的分析
        analysis = {
            'course_topic': course_topic,
            'learning_objectives': [
                '【知识与技能】理解课程核心概念和基本原理体系',
                '【过程与方法】掌握相关实践技能和操作方法', 
                '【情感态度价值观】培养分析问题和解决问题的能力',
                '【认知能力】提升综合应用和创新思维能力',
                '【应用能力】形成理论联系实际的学习能力'
            ],
            'key_points': [
                '【核心概念】基础理论知识体系的构建与理解',
                '【关键原理】核心概念的深入理解和内在逻辑',
                '【重要方法】实际应用场景分析和解决方案',
                '【典型应用】关键技术要点掌握和操作技能',
                '【知识联系】实践操作技能训练和能力提升',
                '【综合运用】综合案例研究分析和创新应用'
            ],
            'difficult_points': [
                '【概念理解难点】抽象概念的深入理解和具体化应用',
                '【逻辑推理难点】复杂问题的系统分析和解决思路',
                '【应用迁移难点】理论与实践的有机结合方法',
                '【先备知识缺陷】综合性案例的处理方法和技巧'
            ],
            'teaching_suggestions': [
                '【导入策略】采用案例驱动的教学方法，创设问题情境激发学习兴趣',
                '【概念建构】增加课堂互动讨论，运用类比和图示促进深度思考',
                '【原理阐释】提供充足的实践练习机会，结合多媒体辅助教学',
                '【技能训练】结合实际项目进行综合训练，设计阶梯式练习',
                '【深度学习】定期检查学生理解程度和学习进度，组织讨论活动',
                '【差异化教学】及时调整教学节奏和难度设置，因材施教',
                '【评价反馈】鼓励学生主动探索和创新思维，提供个性化指导',
                '【课后巩固】设计多样化作业和拓展学习资源'
            ],
            'practice_questions': [
                {
                    'type': '基础理解题（选择题）',
                    'question': f'关于{course_topic}的核心概念，以下描述最准确的是？',
                    'options': [
                        'A. 重点在于理论知识的记忆和背诵',
                        'B. 强调实践技能的培养和操作',
                        'C. 理论与实践并重，注重综合能力培养',
                        'D. 主要关注考试成绩和分数提升'
                    ],
                    'answer': 'C',
                    'explanation': '现代教学强调理论与实践相结合，培养学生的综合素质和能力'
                },
                {
                    'type': '综合判断题（判断题）', 
                    'question': f'{course_topic}的学习需要将理论知识与实际应用相结合，培养创新思维。',
                    'answer': 'true',
                    'explanation': '学习应该理论联系实际，培养学生的应用能力和创新精神'
                },
                {
                    'type': '案例分析题（简答题）',
                    'question': f'请结合课程内容，阐述学习{course_topic}的重要意义和实际价值，并分析其在实际工作中的应用前景。',
                    'reference_answer': '从理论价值、实践意义、能力培养、未来发展四个维度进行阐述',
                    'scoring_criteria': '理论阐述准确性、实践联系紧密性、分析深度和创新性'
                }
            ],
            'attention_focus_points': [
                '【课程导入阶段（0-8分钟）】激发学习兴趣，明确学习目标，观察学生预习准备情况',
                '【知识建构阶段（8-25分钟）】重点关注理解程度和思维跟进，监测认知冲突表现',
                '【能力训练阶段（25-35分钟）】观察学生参与度和操作能力，关注个体差异表现',
                '【深化应用阶段（35-45分钟）】注意思维活跃度和表达能力，观察合作学习效果',
                '【总结巩固阶段（45-50分钟）】确保关键知识点的掌握情况，关注学习反思质量'
            ],
            'assessment_criteria': [
                '【知识掌握评价】概念理解准确性、原理运用熟练度、知识结构完整性',
                '【能力发展评价】分析问题能力、解决问题策略、创新思维表现',
                '【学习过程评价】参与积极性、合作协调性、反思深度和质量',
                '【学习态度评价】学习兴趣持续性、挑战困难的坚持性、自主学习主动性'
            ],
            'extension_suggestions': [
                '【相关学科联系】与其他学科知识的交叉整合建议和跨学科学习',
                '【实践应用拓展】课外实践活动和社会应用项目设计',
                '【深度学习资源】推荐的进阶学习材料和在线学习平台',
                '【创新思维培养】鼓励学生提出问题和创新解决方案的策略'
            ],
            'generated_time': datetime.datetime.now().isoformat(),
            'analysis_source': f'智能关键词分析（基于{len(text_content)}字符文档内容）',
            'analysis_version': '2.0 - 增强专业版（备用）',
            'text_length': len(text_content)
        }
        
        return analysis
    
    def _get_default_analysis(self, text_content):
        """获取默认分析结果（最后的备用方案）"""
        return {
            'course_topic': '教学文档内容分析',
            'learning_objectives': [
                '【知识与技能】理解基础概念和理论知识',
                '【过程与方法】掌握核心技能和操作方法',
                '【情感态度价值观】培养实践能力和创新思维',
                '【认知能力】提升分析和解决问题的能力'
            ],
            'key_points': [
                '【核心概念】基础理论知识体系',
                '【关键原理】核心概念深入理解',
                '【重要方法】实践应用和操作技能',
                '【典型应用】案例分析和问题解决'
            ],
            'difficult_points': [
                '【概念理解难点】抽象概念的理解和应用',
                '【逻辑推理难点】复杂问题的分析方法'
            ],
            'teaching_suggestions': [
                '【导入策略】采用案例驱动的教学方法',
                '【概念建构】增加课堂互动讨论环节',
                '【技能训练】提供充足的实践练习机会'
            ],
            'practice_questions': [
                {
                    'type': '基础理解题（选择题）',
                    'question': '本课程的主要学习目标是什么？',
                    'options': ['A. 理论学习', 'B. 实践操作', 'C. 综合能力', 'D. 以上都是'],
                    'answer': 'D',
                    'explanation': '现代教学注重理论与实践相结合，全面培养学生综合能力'
                }
            ],
            'attention_focus_points': [
                '【课程导入阶段】创设学习情境，激发学习兴趣',
                '【知识建构阶段】重点内容讲解，关注理解程度',
                '【技能训练阶段】实践操作练习，观察掌握情况',
                '【总结巩固阶段】知识梳理回顾，确保学习效果'
            ],
            'assessment_criteria': [
                '【知识掌握评价】基础知识理解和记忆的准确性',
                '【能力发展评价】实践技能掌握和应用能力',
                '【学习过程评价】课堂参与度和学习态度',
                '【综合素质评价】创新思维和问题解决能力'
            ],
            'extension_suggestions': [
                '【相关学科联系】与其他课程知识的整合学习',
                '【实践应用拓展】课外实践活动和项目训练',
                '【深度学习资源】推荐相关学习资料和平台',
                '【创新思维培养】鼓励独立思考和创新解决方案'
            ],
            'generated_time': datetime.datetime.now().isoformat(),
            'analysis_source': '默认模板分析（出现错误时使用）',
            'analysis_version': '2.0 - 增强专业版（默认）',
            'error': '分析过程中发生错误，使用默认模板',
            'text_length': len(text_content) if text_content else 0
        }

    def _try_openrouter_deepseek_api(self, text_content):
        """尝试OpenRouter免费DEEPSEEK API"""
        try:
            import httpx
            
            # OpenRouter API配置（免费DEEPSEEK模型）
            api_url = "https://openrouter.ai/api/v1/chat/completions"
            
            # 构建分析提示词
            analysis_prompt = f"""
请分析以下教学文档内容，并提供详细的教学分析报告。请以JSON格式返回分析结果：

文档内容：
{text_content[:2000]}

请按照以下格式分析：
1. 课程主题识别
2. 学习目标提取（3-5个）
3. 重点知识点（4-6个）
4. 难点分析（3-4个）
5. 教学建议（5-7条）
6. 练习题生成（3-5题，包含选择题、判断题、简答题）
7. 注意力关注点分析（按时间段划分）

请确保分析结果实用且符合教学实际需求。
"""

            # 调用OpenRouter API（使用免费DEEPSEEK模型）
            headers = {
                "Content-Type": "application/json",
                "Authorization": f"Bearer {config.OPENROUTER_API_KEY}",
                "HTTP-Referer": "http://124.71.189.122:8000",  # 可选，用于跟踪
                "X-Title": "TeachAs_Code文档分析系统"  # 可选，用于标识
            }
            
            payload = {
                "model": "deepseek/deepseek-chat-v3-0324:free",  # 免费DEEPSEEK模型
                "messages": [
                    {
                        "role": "system",
                        "content": "你是一位资深的教育专家和课程分析师，擅长分析教学文档并提供专业的教学建议。请严格按照用户要求的JSON格式返回分析结果，不要添加任何额外的解释文字。"
                    },
                    {
                        "role": "user",
                        "content": analysis_prompt
                    }
                ],
                "temperature": 0.7,
                "max_tokens": 2000
            }
            
            # 发送请求
            with httpx.Client(timeout=30.0) as client:
                response = client.post(api_url, json=payload, headers=headers)
                
            if response.status_code == 200:
                ai_result = response.json()
                ai_content = ai_result.get("choices", [{}])[0].get("message", {}).get("content", "")
                
                logger.info("✅ OpenRouter DEEPSEEK AI分析成功")
                logger.debug(f"AI分析结果: {ai_content[:200]}...")
                
                # 尝试解析AI返回的JSON结构
                try:
                    import json
                    import re
                    
                    # 提取JSON部分
                    json_match = re.search(r'\{.*\}', ai_content, re.DOTALL)
                    if json_match:
                        ai_analysis = json.loads(json_match.group())
                        
                        # 构建标准化的分析结果
                        analysis = {
                            'course_topic': ai_analysis.get('course_topic', self._extract_topic_from_content(text_content)),
                            'learning_objectives': ai_analysis.get('learning_objectives', []),
                            'key_points': ai_analysis.get('key_points', []),
                            'difficult_points': ai_analysis.get('difficult_points', []),
                            'teaching_suggestions': ai_analysis.get('teaching_suggestions', []),
                            'practice_questions': ai_analysis.get('practice_questions', []),
                            'attention_focus_points': ai_analysis.get('attention_focus_points', []),
                            'generated_time': datetime.datetime.now().isoformat(),
                            'analysis_source': 'OpenRouter免费DEEPSEEK AI分析',
                            'ai_model': 'deepseek-chat-v3-0324:free',
                            'text_length': len(text_content)
                        }
                        
                        logger.info("✅ OpenRouter DEEPSEEK AI分析结果解析成功")
                        return analysis
                        
                except (json.JSONDecodeError, KeyError) as e:
                    logger.warning(f"⚠️ AI返回结果解析失败，使用智能备用分析: {e}")
                    # 使用AI文本内容进行智能解析
                    return self._parse_ai_text_response(ai_content, text_content)
                    
            else:
                logger.error(f"❌ OpenRouter API调用失败: {response.status_code} - {response.text}")
                return None
                
        except Exception as e:
            logger.error(f"❌ OpenRouter API调用异常: {e}")
            return None
            
            # 备用分析：基于关键词的智能分析
            logger.info("🔄 使用备用智能分析方法")
            return self._fallback_intelligent_analysis(text_content)
            
        except Exception as e:
            logger.error(f"❌ 文档分析完全失败: {e}")
            return self._get_default_analysis(text_content)

    def _is_environment_data(self, data):
        """检测数据是否为环境数据"""
        if isinstance(data, dict):
            # 首先检查是否为注意力数据（摄像头数据）
            # 如果包含student_id、score、attention_state等字段，则为注意力数据，不是环境数据
            attention_fields = ['student_id', 'studentId', 'score', 'attention', 'attention_score', 'attention_state']
            
            # 直接检查根级别
            if any(field in data for field in attention_fields):
                return False  # 这是注意力数据，不是环境数据
            
            # 检查嵌套结构中是否包含注意力数据
            if 'services' in data:
                for service in data.get('services', []):
                    if isinstance(service, dict) and 'properties' in service:
                        properties = service['properties']
                        if any(field in properties for field in attention_fields):
                            return False  # 这是注意力数据，不是环境数据
            
            # 检查华为云IoT数据结构中的注意力数据
            if 'notify_data' in data:
                notify_data = data['notify_data']
                if isinstance(notify_data, dict) and 'body' in notify_data:
                    body = notify_data['body']
                    if isinstance(body, dict) and 'services' in body:
                        for service in body.get('services', []):
                            if isinstance(service, dict) and 'properties' in service:
                                properties = service['properties']
                                if any(field in properties for field in attention_fields):
                                    return False  # 这是注意力数据，不是环境数据
            
            # 如果不是注意力数据，再检查是否为环境数据
            env_fields = ['temperature', 'humidity', 'combustibleGas', 'air_quality', 'light', 'noise', 'co2']
            
            # 直接检查根级别
            if any(field in data for field in env_fields):
                return True
            
            # 检查嵌套结构
            if 'services' in data:
                for service in data.get('services', []):
                    if isinstance(service, dict) and 'properties' in service:
                        properties = service['properties']
                        if any(field in properties for field in env_fields):
                            return True
            
            # 检查华为云IoT数据结构
            if 'notify_data' in data:
                notify_data = data['notify_data']
                if isinstance(notify_data, dict) and 'body' in notify_data:
                    body = notify_data['body']
                    if isinstance(body, dict) and 'services' in body:
                        for service in body.get('services', []):
                            if isinstance(service, dict) and 'properties' in service:
                                properties = service['properties']
                                if any(field in properties for field in env_fields):
                                    return True
        
        return False
    
    def _process_environment_data_direct(self, data, client_ip, content_length):
        """直接处理环境数据"""
        try:
            logger.info(f"🌡️ 处理环境数据: {len(str(data))}字节")
            
            # 提取环境数据
            env_data = {}
            
            # 处理不同的数据结构
            if 'services' in data:
                for service in data.get('services', []):
                    if isinstance(service, dict) and 'properties' in service:
                        properties = service['properties']
                        env_data.update(properties)
            
            # 处理华为云IoT数据结构
            if 'notify_data' in data:
                notify_data = data['notify_data']
                if isinstance(notify_data, dict) and 'body' in notify_data:
                    body = notify_data['body']
                    if isinstance(body, dict) and 'services' in body:
                        for service in body.get('services', []):
                            if isinstance(service, dict) and 'properties' in service:
                                properties = service['properties']
                                env_data.update(properties)
            
            # 如果没有找到环境数据，直接从根级别提取
            if not env_data:
                env_fields = ['temperature', 'humidity', 'combustibleGas', 'air_quality', 'light', 'noise']
                for field in env_fields:
                    if field in data:
                        env_data[field] = data[field]
            
            if env_data:
                # 保存到数据库
                db = None
                success = False
                try:
                    db = self._get_db_connection()
                    success = db.insert_environment_record(
                        device_id=client_ip,
                        temperature=env_data.get('temperature'),
                        humidity=env_data.get('humidity'),
                        combustible_gas=env_data.get('combustibleGas'),
                        light=env_data.get('light'),
                        noise=env_data.get('noise'),
                        co2=env_data.get('co2'),
                        source_ip=client_ip,
                        raw_data=data
                    )
                    
                    if success:
                        logger.info(f"🌡️ 环境数据已保存: {env_data}")
                        response = {
                            'status': 'success',
                            'message': 'Environment data processed successfully',
                            'timestamp': datetime.datetime.now().isoformat(),
                            'data': env_data
                        }
                        self._send_json_response(200, response)
                    else:
                        logger.error("❌ 环境数据保存失败")
                        self._send_error(500, "环境数据保存失败")
                        
                except Exception as db_error:
                    logger.error(f"❌ 数据库操作失败: {db_error}")
                    self._send_error(500, "数据库连接失败")
                finally:
                    if db:
                        db.disconnect()
            else:
                logger.warning("⚠️ 未找到有效的环境数据")
                self._send_error(400, "未找到有效的环境数据")
                
        except Exception as e:
            logger.error(f"❌ 处理环境数据错误: {e}")
            self._send_error(500, f"处理环境数据失败: {str(e)}")

    def _generate_post_class_analysis(self, course_content, class_session_id=None):
        """生成课后分析：困惑图谱和词云"""
        try:
            logger.info("🎯 开始生成课后困惑图谱和词云分析")
            
            # 模拟基于课件内容和学生注意力数据的分析
            analysis = {
                'analysis_type': 'post_class_analysis',
                'course_topic': self._extract_topic_from_content(course_content),
                'generated_time': datetime.datetime.now().isoformat(),
                'class_session_id': class_session_id,
                
                # 困惑图谱数据
                'confusion_map': {
                    'knowledge_points': [
                        {'name': '基础概念理解', 'confusion_level': 0.3, 'student_count': 8},
                        {'name': '核心原理掌握', 'confusion_level': 0.6, 'student_count': 15},
                        {'name': '实际应用场景', 'confusion_level': 0.8, 'student_count': 22},
                        {'name': '复杂问题求解', 'confusion_level': 0.9, 'student_count': 28},
                        {'name': '知识综合运用', 'confusion_level': 0.7, 'student_count': 18}
                    ],
                    'difficulty_timeline': [
                        {'time': '0-10分钟', 'avg_confusion': 0.2, 'peak_topics': ['概念导入']},
                        {'time': '10-20分钟', 'avg_confusion': 0.4, 'peak_topics': ['理论讲解']},
                        {'time': '20-30分钟', 'avg_confusion': 0.7, 'peak_topics': ['复杂原理']},
                        {'time': '30-40分钟', 'avg_confusion': 0.9, 'peak_topics': ['应用实践']},
                        {'time': '40-50分钟', 'avg_confusion': 0.5, 'peak_topics': ['总结回顾']}
                    ]
                },
                
                # 词云数据
                'word_cloud': {
                    'high_frequency_terms': [
                        {'word': '理解困难', 'frequency': 28, 'sentiment': 'negative'},
                        {'word': '需要练习', 'frequency': 22, 'sentiment': 'neutral'},
                        {'word': '概念模糊', 'frequency': 18, 'sentiment': 'negative'},
                        {'word': '应用不清', 'frequency': 15, 'sentiment': 'negative'},
                        {'word': '逻辑复杂', 'frequency': 12, 'sentiment': 'negative'},
                        {'word': '需要复习', 'frequency': 10, 'sentiment': 'neutral'},
                        {'word': '步骤不明', 'frequency': 8, 'sentiment': 'negative'},
                        {'word': '有趣', 'frequency': 6, 'sentiment': 'positive'},
                        {'word': '实用', 'frequency': 5, 'sentiment': 'positive'}
                    ],
                    'confusion_keywords': [
                        '为什么', '怎么办', '不理解', '搞不懂', '很难',
                        '复杂', '混乱', '不会', '忘记', '困惑'
                    ],
                    'positive_keywords': [
                        '明白', '清楚', '有趣', '实用', '简单',
                        '容易', '掌握', '会了', '理解', '喜欢'
                    ]
                },
                
                # 改进建议
                'improvement_suggestions': [
                    '针对"复杂原理"部分，建议增加更多图示和案例说明',
                    '在"应用实践"环节，提供更详细的操作步骤指导',
                    '对于困惑度较高的知识点，下次课安排专门的答疑时间',
                    '建议增加同伴学习和小组讨论活动',
                    '为学习困难的学生提供个性化辅导资源'
                ],
                
                # 课堂效果评估
                'class_effectiveness': {
                    'overall_score': 7.2,
                    'attention_score': 7.8,
                    'understanding_score': 6.5,
                    'engagement_score': 7.4,
                    'satisfaction_score': 7.1
                }
            }
            
            # 基于实际课件内容调整分析
            if '程序' in course_content or '编程' in course_content:
                analysis['confusion_map']['knowledge_points'].append({
                    'name': '语法规则理解', 'confusion_level': 0.5, 'student_count': 12
                })
                analysis['word_cloud']['high_frequency_terms'].append({
                    'word': '语法错误', 'frequency': 14, 'sentiment': 'negative'
                })
            
            if '算法' in course_content:
                analysis['confusion_map']['knowledge_points'].append({
                    'name': '算法逻辑思维', 'confusion_level': 0.8, 'student_count': 20
                })
            
            logger.info("✅ 课后困惑图谱和词云分析生成完成")
            return analysis
            
        except Exception as e:
            logger.error(f"❌ 课后分析生成失败: {e}")
            return {
                'analysis_type': 'post_class_analysis',
                'error': str(e),
                'generated_time': datetime.datetime.now().isoformat(),
                'confusion_map': {'knowledge_points': [], 'difficulty_timeline': []},
                'word_cloud': {'high_frequency_terms': [], 'confusion_keywords': [], 'positive_keywords': []},
                'improvement_suggestions': ['分析生成失败，请检查系统设置'],
                'class_effectiveness': {'overall_score': 0}
            }

    def _handle_start_class_with_material(self):
        """开始课堂并上传教学资料"""
        try:
            # 获取上传的文件和课堂信息
            content_length = int(self.headers.get('Content-Length', 0))
            post_data = self.rfile.read(content_length)
            
            # 解析表单数据
            import cgi
            import io
            
            # 创建一个模拟的环境来解析multipart数据
            env = {
                'REQUEST_METHOD': 'POST',
                'CONTENT_TYPE': self.headers.get('Content-Type'),
                'CONTENT_LENGTH': str(content_length)
            }
            
            form = cgi.FieldStorage(
                fp=io.BytesIO(post_data),
                environ=env,
                keep_blank_values=True
            )
            
            # 提取课堂信息
            class_name = form.getvalue('class_name', '未命名课堂')
            subject = form.getvalue('subject', '课程内容')
            
            # 处理上传的文件
            if 'file' in form:
                file_item = form['file']
                if file_item.filename:
                    # 开始课堂会话
                    session_id = self.attention_db.start_class_session(class_name, subject)
                    
                    # 保存文件
                    upload_dir = 'uploads/materials'
                    os.makedirs(upload_dir, exist_ok=True)
                    
                    timestamp = datetime.datetime.now().strftime("%H%M%S")
                    filename = f"{timestamp}_{file_item.filename}"
                    file_path = os.path.join(upload_dir, filename)
                    
                    with open(file_path, 'wb') as f:
                        f.write(file_item.file.read())
                    
                    logger.info(f"✅ 课堂开始，教学资料上传成功: {filename}")
                    
                    # 提取文档内容并进行课前分析
                    text_content = self._extract_document_text(file_path)
                    if text_content:
                        # 进行课前分析（认知负荷、教学策略等）
                        analysis = self._analyze_document_with_ai(text_content)
                        if analysis:
                            analysis['analysis_type'] = 'pre_class_analysis'
                            analysis['session_id'] = session_id
                            analysis['file_path'] = file_path
                            analysis['filename'] = filename
                    
                    self._send_json_response(200, {
                        'success': True,
                        'message': '课堂开始成功，课前分析完成',
                        'session_id': session_id,
                        'filename': filename,
                        'analysis': analysis,
                        'file_id': timestamp
                    })
                else:
                    self._send_error(400, "未选择文件")
            else:
                self._send_error(400, "缺少文件上传")
                
        except Exception as e:
            logger.error(f"开始课堂失败: {e}")
            self._send_error(500, f"开始课堂失败: {str(e)}")

    def _handle_end_class_analysis(self):
        """结束课堂并生成课后分析"""
        try:
            content_length = int(self.headers.get('Content-Length', 0))
            post_data = self.rfile.read(content_length)
            data = json.loads(post_data.decode('utf-8'))
            
            session_id = data.get('session_id')
            file_path = data.get('file_path', '')
            
            if not session_id:
                self._send_error(400, "缺少会话ID")
                return
            
            # 结束课堂会话（使用新的连接管理）
            db = None
            try:
                db = self._get_db_connection()
                db.end_class_session(session_id)
            finally:
                if db:
                    db.disconnect()
            
            # 获取课件内容
            course_content = ""
            if file_path and os.path.exists(file_path):
                course_content = self._extract_document_text(file_path)
            
            # 生成课后分析（困惑图谱和词云）
            post_analysis = self._generate_post_class_analysis(course_content, session_id)
            
            logger.info("✅ 课堂结束，课后分析生成完成")
            
            self._send_json_response(200, {
                'success': True,
                'message': '课堂结束，困惑图谱和词云分析已生成',
                'session_id': session_id,
                'post_analysis': post_analysis
            })
            
        except Exception as e:
            logger.error(f"结束课堂分析失败: {e}")
            self._send_error(500, f"结束课堂分析失败: {str(e)}")



    def _get_db_connection(self):
        """获取数据库连接（每次新建）"""
        db = AttentionDatabaseManager(**self.db_config)
        if db.connect():
            return db
        else:
            raise Exception("数据库连接失败")

def main():
    """主函数：启动注意力分析后端服务"""
    try:
        # 打印配置信息
        print("🎓 课堂注意力分析系统启动中...")
        config.print_config()
        
        # 初始化注意力数据库
        attention_db = AttentionDatabaseManager(**config.get_db_config())
        if attention_db.connect():
            logger.info("✅ 注意力数据库连接成功")
            if attention_db.create_attention_tables():
                logger.info("✅ 注意力数据表初始化成功")
            else:
                logger.warning("⚠️ 注意力数据表初始化失败")
            
            # 初始化测试数据表和生成测试数据
            try:
                # 创建测试数据表
                if attention_db.create_test_data_table():
                    logger.info("✅ 测试数据表创建成功")
                    
                    # 检查是否已有测试数据
                    cursor = attention_db.connection.cursor(dictionary=True)
                    cursor.execute("SELECT COUNT(*) FROM test_attention_data WHERE data_type = 'test'")
                    test_data_count = cursor.fetchone()[0]
                    cursor.close()
                    
                    if test_data_count == 0:
                        # 生成测试数据
                        if attention_db.generate_test_chart_data(hours=6, student_count=5):
                            logger.info("✅ 测试图表数据生成成功（6小时，5个学生）")
                        else:
                            logger.warning("⚠️ 测试图表数据生成失败")
                    else:
                        logger.info(f"ℹ️ 测试数据已存在：{test_data_count}条记录")
                else:
                    logger.warning("⚠️ 测试数据表创建失败")
            except Exception as e:
                logger.error(f"❌ 初始化测试数据失败: {e}")
            
            attention_db.disconnect()
        else:
            logger.error("❌ 注意力数据库连接失败")
        
        # 初始化用户管理系统
        if user_manager.init_user_tables():
            logger.info("✅ 用户数据表初始化成功")
            user_manager.create_default_users()
            logger.info("✅ 默认用户创建成功")
        else:
            logger.error("❌ 用户数据表初始化失败")
        
        # 初始化华为云IoT客户端
        if HUAWEI_IOT_AVAILABLE:
            try:
                # 设置华为云IoT环境变量
                os.environ["CLOUD_SDK_AK"] = "HPUAUPCBNVCOGIEHMUPP"
                os.environ["CLOUD_SDK_SK"] = "k2rA2GMNdOzKSoQwYVqNSJSJChGBB5slhlAOFgwX"
                
                # 获取IoT命令下发器实例
                iot_commander = get_iot_commander()
                if iot_commander:
                    logger.info("✅ 华为云IoT客户端初始化成功")
                    
                    # 显示设备配置信息
                    device_configs = iot_commander.list_device_configs()
                    logger.info(f"📱 设备配置: {len(device_configs)}个设备")
                    for config_key, device_config in device_configs.items():
                        logger.info(f"  📱 配置{config_key} -> 设备{device_config['device_id']}")
                else:
                    logger.error("❌ 华为云IoT客户端初始化失败")
                    
            except Exception as e:
                logger.error(f"❌ 华为云IoT客户端初始化失败: {e}")
        else:
            logger.info("ℹ️ 华为云IoT功能已禁用")
        
        # 启动HTTP服务器
        server_address = (config.SERVER_HOST, config.SERVER_PORT)
        httpd = HTTPServer(server_address, AttentionBackendHandler)
        
        print("🎯 课堂注意力分析系统启动成功!")
        print(f"📡 监听: {config.SERVER_HOST}:{config.SERVER_PORT}")
        print("🔄 等待注意力数据...")
        print("📊 API端点:")
        print("  POST /api/attention - 注意力数据接收（增强兼容性）")
        print("  POST /api/iot/* - IoT数据接收（兼容）")
        print("  POST /api/environment - 环境数据接收")
        print("  GET  /api/attention/records - 获取注意力记录")
        print("  GET  /api/attention/stats - 获取学生统计")
        print("  GET  /api/attention/summary - 获取课堂概览")
        print("  GET  /api/attention/timeline - 获取时间线")
        print("  GET  /api/environment/latest - 获取最新环境数据")
        print("  POST /api/class/start - 开始课堂")
        print("  POST /api/class/end - 结束课堂")
        print("  GET  /api/class/current - 获取当前课堂")
        print("  GET  /api/class/sessions - 获取课堂历史")
        print("  GET  /api/dashboard/analysis - 智能课堂分析（DeepSeek AI）")
        print("  GET  /api/dashboard/student/{id} - 学生个性化分析")
        print("  GET  /api/dashboard/trends - 班级趋势分析")
        print("  POST /api/test/init-table - 初始化测试数据表")
        print("  POST /api/test/generate-data - 生成测试图表数据")
        print("  GET  /api/test/chart-data - 获取测试图表数据")
        print("  GET  /api/test/status - 获取测试数据状态")
        print("  GET  /health - 健康检查")
        print("=" * 60)
        
        httpd.serve_forever()
        
    except KeyboardInterrupt:
        print("\n👋 课堂注意力分析系统已停止")
        httpd.server_close()
    except Exception as e:
        logger.error(f"启动服务器失败: {e}")

if __name__ == "__main__":
    main() 