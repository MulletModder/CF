// Lets src/net.c build for a web page: its sockets become secure WebSockets to the same relays. No local network in a browser.
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <emscripten.h>
#include </emsdk/upstream/emscripten/cache/sysroot/include/sys/socket.h>
#include </emsdk/upstream/emscripten/cache/sysroot/include/netinet/in.h>
#include </emsdk/upstream/emscripten/cache/sysroot/include/netinet/tcp.h>
#include </emsdk/upstream/emscripten/cache/sysroot/include/arpa/inet.h>
#include </emsdk/upstream/emscripten/cache/sysroot/include/netdb.h>
#include </emsdk/upstream/emscripten/cache/sysroot/include/poll.h>
static inline int w_socket(int t){return t==SOCK_STREAM?EM_ASM_INT({return self.S.make();}):1000;}
static inline int w_connect(int s,const struct sockaddr*a){EM_ASM({self.S.open($0,$1);},s,(int)((const struct sockaddr_in*)a)->sin_addr.s_addr);errno=EINPROGRESS;return -1;}
static inline int w_err(int r){if(r<0){errno=r==-1?ENOTCONN:r==-3?EAGAIN:ECONNRESET;return -1;}return r;}
static inline int w_send(int s,const void*b,int n){return w_err(EM_ASM_INT({return self.S.send($0,HEAPU8.slice($1,$1+$2));},s,b,n));}
static inline int w_recv(int s,void*b,int n){return w_err(EM_ASM_INT({return self.S.recv($0,HEAPU8,$1,$2);},s,b,n));}
static inline int w_close(int s){if(s<1000)EM_ASM({self.S.close($0);},s);return 0;}
static inline struct hostent*w_host(const char*h){static struct hostent e;static uint32_t ip;static char*l[2];ip=EM_ASM_INT({return self.S.find(UTF8ToString($0));},h);l[0]=(char*)&ip;e.h_addr_list=l;return ip?&e:0;}
#define socket(a,t,p) w_socket(t)
#define connect(s,a,l) w_connect(s,a)
#define send(s,b,n,f) w_send(s,b,n)
#define recv(s,b,n,f) w_recv(s,b,n)
#define close(s) w_close(s)
#define bind(s,a,l) 0
#define sendto(s,b,n,f,a,l) (n)
#define recvfrom(s,b,n,f,a,l) (-1)
#define setsockopt(s,a,b,c,d) 0
#define getsockopt(s,a,b,c,d) (-1)
#define fcntl(s,c,v) 0
#define poll(p,n,t) 0
#define getaddrinfo(a,b,c,d) (-1)
#define gethostbyname(h) w_host(h)
