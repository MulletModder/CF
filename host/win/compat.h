// Lets src/net.c, written for the sockets of the 3DS and Linux, build for Windows
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <errno.h>
#include <fcntl.h>
#undef near
#undef far
#define O_NONBLOCK 1
#define F_GETFL 0
#define F_SETFL 1
#undef EAGAIN
#undef EWOULDBLOCK
#undef EINPROGRESS
#undef EALREADY
#define EAGAIN WSAEWOULDBLOCK
#define EWOULDBLOCK WSAEWOULDBLOCK
#define EINPROGRESS WSAEINPROGRESS
#define EALREADY WSAEALREADY
#undef ENOTCONN
#undef EISCONN
#define ENOTCONN WSAENOTCONN
#define EISCONN WSAEISCONN
static int cf_err;static inline int*cf_errp(void){cf_err=WSAGetLastError();return &cf_err;}
#undef errno
#define errno (*cf_errp())
static inline int cf_fcntl(int s,int cmd,int v){if(cmd==F_SETFL){u_long on=1;return ioctlsocket(s,FIONBIO,&on);}return 0;}
static inline int inet_aton(const char*s,struct in_addr*a){return inet_pton(AF_INET,s,a)==1;}
#define fcntl(s,c,v) cf_fcntl(s,c,v)
#define close(s) closesocket(s)
#define poll(p,n,t) WSAPoll(p,n,t)
#define send(s,b,n,f) send(s,(const char*)(b),n,f)
#define recv(s,b,n,f) recv(s,(char*)(b),n,f)
#define sendto(s,b,n,f,a,l) sendto(s,(const char*)(b),n,f,a,l)
#define recvfrom(s,b,n,f,a,l) recvfrom(s,(char*)(b),n,f,a,l)
#define setsockopt(s,a,b,c,d) setsockopt(s,a,b,(const char*)(c),d)
#define getsockopt(s,a,b,c,d) getsockopt(s,a,b,(char*)(c),d)
