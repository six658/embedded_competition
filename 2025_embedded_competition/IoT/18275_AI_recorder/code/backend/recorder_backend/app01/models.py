import os
import uuid
import wave
import contextlib
from django.db import models
from django.conf import settings
import filelock
from django.core.exceptions import ValidationError
from django.db import transaction  # 新增导入


class RecordingManager(models.Manager):
    def get_available_id(self):
        """获取最小可用ID（线程安全版）"""
        lock_path = os.path.join(settings.MEDIA_ROOT, 'id_lock.lock')
        with filelock.FileLock(lock_path):
            used_ids = set(self.values_list('id_int', flat=True))
            if not used_ids:
                return 1
            max_id = max(used_ids)
            for i in range(1, max_id + 1):
                if i not in used_ids:
                    return i
            return max_id + 1


class Recording(models.Model):
    id = models.UUIDField(primary_key=True, default=uuid.uuid4, editable=False)
    id_int = models.IntegerField(unique=True, editable=False,default=0)
    name = models.CharField(max_length=255)
    file_path = models.CharField(max_length=500)  # 存储如 'recordings/新录音01.wav'
    duration = models.CharField(max_length=20, default="00:00")
    created_at = models.DateTimeField(auto_now_add=True)

    objects = RecordingManager()

    class Meta:
        ordering = ['id_int']
        verbose_name = '录音文件'
        verbose_name_plural = '录音文件'

    def clean(self):
        """验证文件名格式"""
        if not self.file_path.startswith('recordings/新录音') or not self.file_path.endswith('.wav'):
            raise ValidationError("文件名格式必须为 'recordings/新录音XX.wav'")

    @property
    def file_url(self):
        """前端可直接访问的URL"""
        return f"{settings.MEDIA_URL}{self.file_path}"

    @property
    def physical_path(self):
        """物理文件绝对路径"""
        return os.path.join(settings.MEDIA_ROOT, self.file_path)

    @classmethod
    def calculate_duration(cls, filepath):
        """计算音频时长"""
        try:
            with contextlib.closing(wave.open(filepath, 'r')) as f:
                frames = f.getnframes()
                rate = f.getframerate()
                seconds = frames / float(rate)
                return f"{int(seconds // 60):02d}:{int(seconds % 60):02d}"
        except:
            return "00:00"

    @classmethod
    def create_from_file(cls, filepath):
        """
        从物理文件创建记录（完整线程安全版）
        返回: (recording_obj, created)
        """
        lock_path = filepath + '.lock'
        with filelock.FileLock(lock_path):
            # 检查文件有效性
            if not os.path.exists(filepath):
                raise FileNotFoundError(f"文件不存在: {filepath}")
            if not filepath.endswith('.wav'):
                raise ValueError("只支持WAV文件")

            # 获取下一个可用ID
            new_id = cls.objects.get_available_id()
            new_filename = f"新录音{new_id:02d}.wav"
            relative_path = os.path.join('recordings', new_filename)
            absolute_path = os.path.join(settings.MEDIA_ROOT, relative_path)

            # 如果目标文件已存在（罕见情况）
            if os.path.exists(absolute_path):
                raise FileExistsError(f"目标文件已存在: {absolute_path}")

            # 重命名文件
            os.rename(filepath, absolute_path)

            # 使用事务确保数据库写入后再返回
            with transaction.atomic():
                recording, created = cls.objects.get_or_create(
                    id_int=new_id,
                    defaults={
                        'name': f"新录音{new_id:02d}",
                        'file_path': relative_path,
                        'duration': cls.calculate_duration(absolute_path)
                    }
                )
            return recording, created

    def delete(self, *args, **kwargs):
        """删除时同时删除物理文件"""
        if os.path.exists(self.physical_path):
            os.remove(self.physical_path)
        super().delete(*args, **kwargs)