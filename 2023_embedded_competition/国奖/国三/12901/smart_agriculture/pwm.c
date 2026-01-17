#include <stdio.h>
#include <unistd.h>

#include "iot_gpio.h"
#include "iot_pwm.h"
#include "hi_io.h"
#include "iot_profile.h"
#include "iot_config.h"

#define PWM_FREQ_DIVITION 64000

void PWMLight(int i)
{
    IoTGpioInit(12); 
    hi_io_set_func(12, 5);
    IoTPwmInit(3);
    IoTPwmStart(3, i, PWM_FREQ_DIVITION);
    usleep(1000);
}

void PWMMotor(int i)
{
    IoTGpioInit(10); 
    hi_io_set_func(10, 5);
    IoTPwmInit(1);
    IoTPwmStart(1, i, PWM_FREQ_DIVITION);
    IoTProfileService service;
    IoTProfileKV property;

    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "motor";
    property.value = "ON ";
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property;

    OledShowString(50,5,property.value,1);

    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}


void PWMheater(int i)
{
    IoTGpioInit(2); 
    hi_io_set_func(2, 5);
    IoTPwmInit(2);
    IoTPwmStart(2, i, PWM_FREQ_DIVITION);

    IoTProfileService service;
    IoTProfileKV property;

    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "heater";
    property.value = "ON ";
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}


void Motorstop(void)
{
    IoTProfileService service;
    IoTProfileKV property;

    IoTPwmStop(1);
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "motor";
    property.value = "OFF";
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property;

    OledShowString(50,5,property.value,1);

    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}

void Lightstop(void)
{
    IoTProfileService service;
    IoTProfileKV property;

    IoTPwmStop(3);
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "light";
    property.value = "OFF";
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property;

    OledShowString(50,6,property.value,1);

    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}

void heaterstop(void)
{
    IoTProfileService service;
    IoTProfileKV property;

    IoTPwmStop(2);
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "heater";
    property.value = "OFF";
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}


