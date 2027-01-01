// SPDX-License-Identifier: GPL-3.0-or-later
static const char fixture[]="tests/coast.bmp";
static void put(unsigned char *p,unsigned v) {
    for(int i=0;i<4;i++) p[i]=(unsigned char)(v>>(8*i));
}
static void cases(void) {
    const unsigned char data[][8]={{0x50},{0x11},{1,1,1},{3,1,0,1},
                                  {0,3,0x11,0x10,0,1},{0,3,1,1,1,0,0,1}};
    unsigned depths[]={1,4,8,8,4,8},modes[]={0,0,0,1,2,1};
    unsigned char b[128];
    unsigned w,h,*p=NULL;
    for (int i=0;i<6;++i) {
        memset(b,0,sizeof b);
        b[0]='B'; b[1]='M'; b[10]=62; b[14]=40; b[18]=i==0?4:i==1?2:3;
        b[22]=1; b[26]=1; b[28]=depths[i]; b[30]=modes[i]; b[46]=2;
        b[60]=255;
        memcpy(b+62,data[i],8);
        assert(read_picture(b,sizeof b,&p,&w,&h,0)==0 && h==1 && w==b[18]);
        assert(p[1]==0xffff0000u);
        if (!i) assert(p[0]==0xff000000u && p[3]==0xffff0000u);
        free(p);
        if(modes[i]) { b[62]=20; assert(read_picture(b,sizeof b,&p,&w,&h,0)!=0); }
    }
    b[18]=1; b[28]=16; b[30]=3; b[10]=66; b[46]=0;
    put(b+54,0xf800); put(b+58,0x07e0); put(b+62,31);
    put(b+66,0x07e0);
    assert(!read_picture(b,sizeof b,&p,&w,&h,0) && p[0]==0xff00ff00u);
    free(p);
    b[28]=32; b[14]=56; b[10]=70; put(b+22,0xfffffffe);
    put(b+54,0xff0000); put(b+58,0xff00); put(b+62,255); put(b+66,0xff000000);
    put(b+70,0x80123456); put(b+74,0x11223344);
    assert(!read_picture(b,sizeof b,&p,&w,&h,0) && p[0]==0x80123456 && p[1]==0x11223344);
    free(p);
    put(b+54,255);
    assert(read_picture(b,sizeof b,&p,&w,&h,0)!=0);
    b[14]=12; b[10]=26; put(b+18,0x10001); put(b+22,0x180001); put(b+26,0x00442211);
    assert(!read_picture(b,30,&p,&w,&h,0) && p[0]==0xff442211);
    free(p);
}
