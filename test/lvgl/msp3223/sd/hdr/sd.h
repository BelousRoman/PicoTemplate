#ifndef _MSP3223_SD_H
#define _MSP3223_SD_H

#include "ff_headers.h"
#include "ff_sddisk.h"
#include "ff_stdio.h"
#include "ff_utils.h"

#include "hw_config.h"

#include "msp3223_utils.h"

bool sd_init(struct msp3223_t *);

bool sd_test();

#endif /* _MSP3223_SD_H */