#ifndef _MY_HTTP_H_
#define _MY_HTTP_H_

#if __cplusplus
extern "C" {
#endif

#define MY_HTTP_DEFAULT_PORT 80

typedef struct {
    int status_code;//HTTP/1.1 '200' OK
    char content_type[128];//Content-Type: application/gzip
    long content_length;//Content-Length: 11683079
}resp_header_def;

typedef struct {
    unsigned long buf_len;
    char *buf;
}upload_buf;

int http_get(const char *url,char **content);
int http_post(const char *url,IMGFile *imagefile,JSONFile *json_info);

#ifdef __cplusplus
}
#endif

#endif
