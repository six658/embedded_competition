#include "../inc/command.h"

void FM1(void)
{
    send_command_to_server("FM1", "编队1", "1号海龟");
    send_command_to_server("FM1", "编队1", "2号海龟");
}

void FM2(void)
{
    send_command_to_server("FM2", "编队2", "1号海龟");
    send_command_to_server("FM2", "编队2", "2号海龟");
}

