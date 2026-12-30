// Online play. One console hosts and runs the match, the others send their buttons and get the state back.
#pragma once
#include "game.h"
enum { NET_OFF, NET_HOST, NET_GUEST };
enum { NS_IDLE, NS_START, NS_WAIT, NS_LOBBY, NS_GAME, NS_FAIL };   // NS_WAIT: a guest looking for the host
#define NPEER 7
#define NET_FAR 3   // guests that can come in over the internet; the rest of the seats are for the same Wi-Fi
typedef struct { uint8_t split,skill,per,first; } NetSetup;
extern int net_mode,net_state; extern char net_code[8],net_msg[96]; extern NetSetup net_setup;
void net_host(const Look*me,const uint8_t*paint);
void net_join(const char*code,const Look*me,const uint8_t*paint);
void net_close(const char*why);
void net_poll(float dt);                        // call once per frame, always
int  net_names(char out[8][12]);                // who is here; 0 is the host
int  net_meeting(void);                         // meeting points reached so far
void net_match(Game*g);                         // host: right after game_start, puts the friends into bot places
void net_lobby(void);                           // host: back to the lobby
void net_after(Game*g);                         // host: after the steps of a frame, with the frame's events in g->ev
void net_client(Game*g,Input*in,float dt);      // guest: replaces game_step
void net_buy(int item);
V3   net_smooth(void);
// platform
bool plat_net(bool on); uint32_t plat_ip(void); void plat_random(uint8_t*b,int n); bool plat_ask(char*buf,int max,const char*hint); const char*plat_netfile(void);
