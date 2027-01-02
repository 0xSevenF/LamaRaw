// SPDX-License-Identifier: LGPL-2.1-or-later
// Public LibRaw API check only: expected unsupported headerless file.
#include <libraw/libraw.h>
#include <cstdio>
int main(int argc,char**argv){if(argc!=2)return 2;LibRaw r;r.imgdata.rawparams.use_rawspeed=0;int rc=r.open_file(argv[1]);std::printf("LibRaw %s open_rc=%d\n",LibRaw::version(),rc);return rc==LIBRAW_FILE_UNSUPPORTED?0:1;}
