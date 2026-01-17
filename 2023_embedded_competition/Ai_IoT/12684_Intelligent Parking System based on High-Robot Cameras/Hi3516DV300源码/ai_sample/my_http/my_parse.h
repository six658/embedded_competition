#ifndef _MY_PARSE_H_
#define _MY_PARSE_H_

#if __cplusplus
extern "C" {
#endif

int Info_Parse(char *json_str);
int Info_Create(JSONFile *json_str, char *name, ParkingObject *obj);

#ifdef __cplusplus
}
#endif

#endif
