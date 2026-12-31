#pragma once
#include "dc/maple/controller.h"

#define MAPLE_FUNC_CONTROLLER 0x01000000

typedef struct tc_maple_device maple_device_t;
maple_device_t *maple_enum_type(int index, int func);
void *maple_dev_status(maple_device_t *dev);
