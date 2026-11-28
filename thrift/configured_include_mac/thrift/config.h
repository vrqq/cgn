#pragma once

#include "../../configured_include_rhel/thrift/config.h"

// Darwin provides POSIX strerror_r and has no glibc gethostbyname_r API.
#undef STRERROR_R_CHAR_P
#undef HAVE_GETHOSTBYNAME_R
