from django.contrib import admin
from django.urls import path, include
from django.conf import settings
from django.conf.urls.static import static
from django.views.generic import TemplateView
from app01 import views

urlpatterns = [
    path('admin/', admin.site.urls),
    path('api/', include('app01.urls')),
    path('aichat/', TemplateView.as_view(template_name='ai_chat.html')),
    #path('sse/stream/', views.sse_stream, name='sse_stream'),
] + static(settings.MEDIA_URL, document_root=settings.MEDIA_ROOT)