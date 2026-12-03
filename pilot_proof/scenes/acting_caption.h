/* Captions for acting scenes: text stays in a lower band, off the performers. */
#ifndef ACTING_CAPTION_H
#define ACTING_CAPTION_H
#include "tk.h"
#include <string.h>
static inline void fa_caption(const char *s,float t,float cue,float len) {
    if(t<cue||t>=cue+len)return;
    char lines[4][96]={{0}}; int row=0,used=0;
    while(*s&&row<4) {
        while(*s==' ')++s;
        const char *e=s;while(*e&&*e!=' ')++e;
        int n=(int)(e-s);if(!n)break;
        if(n>90)n=90;
        char test[96];int k=0;
        if(used){memcpy(test,lines[row],(size_t)used);k=used;test[k++]=' ';}
        if(k+n>=95){row++;used=0;if(row>=4)break;k=0;}
        memcpy(test+k,s,(size_t)n);test[k+n]=0;
        if(k&&tk_text_w(test,1)>224){row++;used=0;if(row>=4)break;memcpy(lines[row],s,(size_t)n);lines[row][n]=0;used=n;}
        else{strcpy(lines[row],test);used=k+n;}
        s=e;
    }
    int count=row<4?row+1:4,top=TH-count*9-4;
    tk_rect(0,top,TW,TH-top,PAL_PAINT(PAINT_NAVY,0));
    for(int i=0;i<count;i++)tk_text((TW-tk_text_w(lines[i],1))/2,top+2+i*9,lines[i],PAL_UI_CREAM,1);
}
#endif
