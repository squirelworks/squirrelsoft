#ifndef SQNTRIP_CREDENTIALS_H
#define SQNTRIP_CREDENTIALS_H

#include "sqntrip.h"
#include <stdio.h>

/* Desktop input: a nonempty username line followed by a password line. */
int sqnt_read_credentials(FILE *input, SqntRequest *req);

#endif
