#ifndef MENU_WARRIOR_NAVIGATION_H
#define MENU_WARRIOR_NAVIGATION_H
/* Seven visible donors per page; keep the row when possible and clamp the
   short last page. Up/down retains its existing wrap behavior. */
static int zw_page_choice(int current,int count,int direction) {
    int pages,page,row,next;
    if(count<=0)return 0;
    if(!direction || count<=7)return current;
    pages=(count+6)/7;page=current/7;row=current%7;
    page=(page+(direction>0?1:pages-1))%pages;next=page*7+row;
    return next<count?next:count-1;
}
#endif
