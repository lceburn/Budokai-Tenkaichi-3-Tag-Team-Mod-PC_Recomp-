#ifndef MENU_WARRIOR_NAVIGATION_H
#define MENU_WARRIOR_NAVIGATION_H
/* Seven visible donors per page; keep the row when possible and clamp the
   short last page. Up/down retains its existing wrap behavior. */
static int zw_page_choice_rows(int current,int count,int direction,int rows) {
    int pages,page,row,next;
    if(count<=0)return 0;
    if(!direction || rows<1 || count<=rows)return current;
    pages=(count+rows-1)/rows;page=current/rows;row=current%rows;
    page=(page+(direction>0?1:pages-1))%pages;next=page*rows+row;
    return next<count?next:count-1;
}
static int zw_page_choice(int current,int count,int direction) {
    return zw_page_choice_rows(current,count,direction,7);
}
#endif
