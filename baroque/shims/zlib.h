// What src/musicxml.cc names of zlib, for compressed scores (.mxl): the page unpacks those itself (page.html) and hands over the score inside.
#pragma once
typedef unsigned char Bytef;
typedef unsigned int uInt;
typedef unsigned long uLong;
struct z_stream { Bytef* next_in = nullptr; uInt avail_in = 0; uLong total_in = 0; Bytef* next_out = nullptr; uInt avail_out = 0; uLong total_out = 0; void* zalloc = nullptr; void* zfree = nullptr; void* opaque = nullptr; };
enum { Z_OK = 0, Z_STREAM_END = 1, Z_FINISH = 4, Z_NO_FLUSH = 0, Z_DATA_ERROR = -3, MAX_WBITS = 15 };
inline int inflateInit2(z_stream*, int) { return Z_DATA_ERROR; }
inline int inflateInit(z_stream*) { return Z_DATA_ERROR; }
inline int inflate(z_stream*, int) { return Z_DATA_ERROR; }
inline int inflateEnd(z_stream*) { return Z_OK; }
