// Online play. One console hosts and runs the match, the others send their buttons and get the state back.
#pragma once
#include "game.h"
enum { NET_OFF, NET_HOST, NET_GUEST, NET_FIND };   // NET_FIND: only reading the list of open rooms
enum { NS_IDLE, NS_START, NS_WAIT, NS_LOBBY, NS_GAME, NS_FAIL };   // NS_WAIT: a guest looking for the host
#define NPEER 7
#define NET_FAR 3   // guests that can come in over the internet; the rest of the seats are for the same Wi-Fi
typedef struct { uint8_t split,skill,per,first,map; } NetSetup;
extern bool net_public; // the room shows up in the public list; off for every new room
extern int net_mode,net_state; extern char net_code[8],net_msg[96]; extern NetSetup net_setup;
void net_host(const Look*me,const uint8_t*paint);
void net_join(const char*code,const Look*me,const uint8_t*paint);
typedef struct { uint32_t id; char code[8],name[12]; int ver,map,split,per,n,max,game; float at; } Room;
#define NROOM 40
#define NET_VERSION 5
extern Room net_rooms[NROOM]; extern int net_nrooms;
void net_find(void);                            // fills net_rooms until net_close
void net_close(const char*why);
void net_poll(float dt);                        // call once per frame, always
int  net_names(char out[8][12]);                // who is here; 0 is the host
bool net_diag(int i,char*o,int n);              // what relay i is doing, as text; false: no such relay
int  net_meeting(void);                         // meeting points reached so far
void net_match(Game*g);                         // host: right after game_start, puts the friends into bot places
void net_lobby(void);                           // host: back to the lobby
void net_after(Game*g);                         // host: after the steps of a frame, with the frame's events in g->ev
void net_client(Game*g,Input*in,float dt);      // guest: replaces game_step
void net_buy(int item);
V3   net_smooth(void);
// platform
bool plat_net(bool on); uint32_t plat_ip(void); void plat_random(uint8_t*b,int n); bool plat_ask(char*buf,int max,const char*hint); const char*plat_netfile(void);
#ifdef NETSTATS
typedef struct { int packets,gaps,hiccups,drops,rtt[300],rtts; float gap_sum,gap_max; } NetStats;   // rtt: button to answer, in steps of 10 ms
extern NetStats net_stats; extern int net_nolan;   // net_nolan: always go through the internet
int net_broker(int i,char*name,int max);   // -1 none, 0 no address found, 1 not connected, 2 ready
int net_far(void);                         // -1 nobody yet, 0 same Wi-Fi, else the number of the broker
#endif
