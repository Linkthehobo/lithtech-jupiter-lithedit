#ifndef __SOCKET_H__
#define __SOCKET_H__

#ifndef  _WINSOCKAPI_
#include <winsock.h>
#endif //_WINSOCKAPI_

// lithedit: Winsock and the UCRT both define the POSIX error names.

typedef int socklen_t;

#endif __SOCKET_H__