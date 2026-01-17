from django.http import StreamingHttpResponse, JsonResponse
from django.views.decorators.csrf import csrf_exempt
from django.core.exceptions import ValidationError
from channels.layers import get_channel_layer
from asgiref.sync import async_to_sync
from .models import Recording
from .services.audio_service import AudioService
from .services.ai_service import AIService
import json
import os
from uuid import uuid4

audio_service = AudioService()
ai_service = AIService()

# 内存存储对话上下文（生产环境应改用Redis）
chat_sessions = {}
@csrf_exempt
def ai_process(request, recording_id):
    """
    流式AI处理接口（带终端日志）
    POST /api/recordings/<uuid:recording_id>/ai/
    """
    try:
        # 解析请求数据
        data = json.loads(request.body)
        user_input = data.get('user_input', '')
        print(f"\n{'=' * 50}\n[新请求] 录音ID: {recording_id} | 用户输入: {user_input}")

        # 获取录音和转写文本
        recording = Recording.objects.get(id=recording_id)
        audio_text = audio_service.convert_to_text(recording.physical_path)
        print(f"[音频转文字结果]\n{audio_text}\n{'-' * 30}")

        # def event_stream():
        #     """生成SSE事件流"""
        #     stream_response = ai_service.generate_stream_response(audio_text, user_input)
        #
        #     for processed in ai_service.process_stream(stream_response):
        #         # 添加日志，确认chunk已发送到前端
        #         print(f"[发送到前端] Chunk: {processed['content'][:50]}... | Finished: {processed['finished']}")
        #         yield f"data: {json.dumps({
        #             'text': processed['content'],
        #             'finished': processed['finished']
        #         })}\n\n"
        #
        # return StreamingHttpResponse(
        #     event_stream(),
        #     content_type='text/event-stream',
        #     headers={'X-Accel-Buffering': 'no'}
        # )

        # 获取完整响应
        full_response = ai_service.generate_complete_response(audio_text, user_input)
        print(f"[完整响应]\n{full_response}")

        return JsonResponse({
            'response': full_response,
            'finished': True
        })

    except Exception as e:
        print(f"[处理出错] {str(e)}")
        return JsonResponse({'error': str(e)}, status=500)


@csrf_exempt
def delete_recording(request, recording_id):
    try:
        recording = Recording.objects.get(id=recording_id)
        recording.delete()  # 会触发模型的delete()方法
        return JsonResponse({'status': 'success'})
    except Recording.DoesNotExist:
        return JsonResponse({'error': 'Recording not found'}, status=404)


@csrf_exempt
def rename_recording(request, recording_id):
    try:
        data = json.loads(request.body)
        new_name = data.get('new_name')

        recording = Recording.objects.get(id=recording_id)
        recording.name = new_name
        recording.save()

        return JsonResponse({'status': 'success'})
    except Recording.DoesNotExist:
        return JsonResponse({'error': 'Recording not found'}, status=404)

@csrf_exempt
def recording_list(request):
    recordings = Recording.objects.all().values('id', 'name', 'file_path',  'duration')
    return JsonResponse({'recordings': list(recordings)})


@csrf_exempt
def init_recordings(request):
    from .file_watcher.watcher import RecordingEventHandler
    RecordingEventHandler()._sync_existing_files()
    return JsonResponse({'status': 'initialized'})


def notify_frontend(recording_id):
    """通知前端有新录音"""
    channel_layer = get_channel_layer()
    recording = Recording.objects.get(id=recording_id)
    async_to_sync(channel_layer.group_send)(
        "recordings",
        {
            "type": "recording.update",
            "data": {
                'id': str(recording.id),
                'name': recording.name,
                'duration': recording.duration,
                'filePath': recording.file_path
            }
        }
    )


@csrf_exempt
def convert_audio(request, recording_id):
    recording = Recording.objects.get(id=recording_id)
    try:
        text = audio_service.convert_to_text(recording.physical_path)
        return JsonResponse({'text': text})
    except Exception as e:
        return JsonResponse({'error': str(e)}, status=400)

