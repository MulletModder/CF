// Makes the sockets of a PC act like a console that is slow to say "connected": gcc -shared -fPIC like3ds.c -o like3ds.so -ldl, then LD_PRELOAD.
// For the first 0.4 s after connect(), poll() reports a hang-up without any error and send() says "not connected". L3_ZERO=1: recv() also answers 0 now and then.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
static double T[1024];static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static int early(int s){return s>=0&&s<1024&&T[s]&&now()-T[s]<.4;}
int connect(int s,const struct sockaddr*a,socklen_t l){static int(*r)(int,const struct sockaddr*,socklen_t);if(!r)r=dlsym(RTLD_NEXT,"connect");if(a->sa_family==AF_INET&&s<1024){int ty=0;socklen_t n=4;getsockopt(s,SOL_SOCKET,SO_TYPE,&ty,&n);if(ty==SOCK_STREAM){if(early(s)){errno=EALREADY;return -1;}if(!T[s]){T[s]=now();r(s,a,l);errno=EINPROGRESS;return -1;}}}return r(s,a,l);}
int poll(struct pollfd*p,nfds_t n,int t){static int(*r)(struct pollfd*,nfds_t,int);if(!r)r=dlsym(RTLD_NEXT,"poll");if(n==1&&early(p->fd)){p->revents=POLLHUP|POLLOUT;return 1;}return r(p,n,t);}
ssize_t send(int s,const void*b,size_t l,int f){static ssize_t(*r)(int,const void*,size_t,int);if(!r)r=dlsym(RTLD_NEXT,"send");if(early(s)){errno=ENOTCONN;return -1;}return r(s,b,l,f);}
ssize_t recv(int s,void*b,size_t l,int f){static ssize_t(*r)(int,void*,size_t,int);static int k;if(!r)r=dlsym(RTLD_NEXT,"recv");if(early(s)){errno=ENOTCONN;return -1;}ssize_t v=r(s,b,l,f);if(v<0&&errno==EAGAIN&&getenv("L3_ZERO")&&k++%50==0)return 0;return v;}
int close(int s){static int(*r)(int);if(!r)r=dlsym(RTLD_NEXT,"close");if(s>=0&&s<1024)T[s]=0;return r(s);}
