#include "../../include/menu/warrior_navigation.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    assert(zw_page_choice(0,0,1)==0);
    assert(zw_page_choice(4,7,1)==4);
    assert(zw_page_choice(2,23,1)==9);
    assert(zw_page_choice(9,23,-1)==2);
    assert(zw_page_choice(20,23,1)==22); /* short final page clamps */
    assert(zw_page_choice(22,23,1)==1); /* wraps to first page */
    assert(zw_page_choice(1,23,-1)==22);
    assert(zw_page_choice_rows(1,14,1,8)==9);
    assert(zw_page_choice_rows(13,14,1,8)==5);
    assert(zw_page_choice_rows(7,14,1,8)==13);
    for(int count=1;count<=252;count++)for(int row=0;row<count;row++)for(int dir=-1;dir<=1;dir++) {
        int next=zw_page_choice(row,count,dir);assert(next>=0 && next<count);
        int library=zw_page_choice_rows(row,count,dir,8);assert(library>=0 && library<count);
        if(!dir || count<=7)assert(next==row);
    }
    puts("PASS donor paging: page size, short last page, wrap and every position in lists up to 252 choices");
}
