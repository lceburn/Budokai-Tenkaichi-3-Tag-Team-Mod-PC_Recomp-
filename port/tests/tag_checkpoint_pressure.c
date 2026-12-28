#include "../include/tag_checkpoint_refresh.h"
#include <assert.h>
#include <stdio.h>
int main(void){TcRefreshPressure s={100,150,101,700,121,721,100},b;
 assert(TcRefresh_Pressure(&s));b=s;b.head=631;b.next=631;b.oldest=101;assert(TcRefresh_Pressure(&b));b.head=630;b.next=630;assert(!TcRefresh_Pressure(&b));
 b=s;b.read=700;assert(!TcRefresh_Pressure(&b));b=s;b.read=100;assert(!TcRefresh_Pressure(&b));b=s;b.ageMs=1001;assert(!TcRefresh_Pressure(&b));b=s;b.ageMs=1000;assert(TcRefresh_Pressure(&b));
 b=s;b.first=152;assert(!TcRefresh_Pressure(&b));b=s;b.next=158;assert(!TcRefresh_Pressure(&b));b.next=159;assert(TcRefresh_Pressure(&b));
 b=s;b.oldest=122;b.head=723;assert(!TcRefresh_Pressure(&b));b=s;b.next=722;assert(!TcRefresh_Pressure(&b));b=s;b.read=UINT64_MAX;assert(!TcRefresh_Pressure(&b));assert(!TcRefresh_Pressure(0));
 b=(TcRefreshPressure){100,350,223,358,1,358,100};assert(TcRefresh_CaughtUp(&b));b.head=359;assert(!TcRefresh_CaughtUp(&b));
 b=(TcRefreshPressure){100,350,223,351,1,351,100};assert(TcRefresh_CaughtUp(&b));b.ageMs=1001;assert(!TcRefresh_CaughtUp(&b));b.ageMs=1000;assert(TcRefresh_CaughtUp(&b));
 b.first=352;assert(!TcRefresh_CaughtUp(&b));b.first=223;b.next=352;assert(!TcRefresh_CaughtUp(&b));b.next=351;b.read=100;assert(!TcRefresh_CaughtUp(&b));assert(!TcRefresh_CaughtUp(0));
 puts("PASS measured checkpoint pressure and rearm hysteresis: gap boundary, recent watermark, cached safety reserve, caught-up/no-read refusal, malformed/overflow rejection");return 0;}
