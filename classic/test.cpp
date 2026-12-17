#define CLASSIC_TEST
#include "classic.cpp"
#include <cstdlib>
#define CHECK(x) do{if(!(x)){printf("FAILED %d\n",__LINE__);return 1;}}while(0)
static int calls;
int menuMock(void*){calls++;return 1;}
int playerMock(void*){return 1;}
int wmain(int argc, wchar_t** argv){
    CHECK(!supportedFile(executablePath()));
    if(argc>1) CHECK(supportedFile(argv[1]));
    if(argc>2) CHECK(!supportedFile(argv[2]));
    base=(uintptr_t)calloc(1,0xc00000); CHECK(base);
    origMenu=menuMock;origPlayer=playerMock;
    auto m=(void*)(base+0x1000);auto p=(void*)(base+0xbb89f0);
    at<unsigned>(0x3e64a0)=255;
    field<int>(m,0x11608)=19;field<int>(m,0x9450)=32;
    at<unsigned>(input)=256;
    menu(m);CHECK(calls==1&&!editing);
    at<u8>(practice)=1;menu(m);CHECK(editing&&calls==1);
    at<unsigned>(input)=128;menu(m);CHECK(values[0]==3);
    at<unsigned>(input)=32;menu(m);CHECK(row==1);
    at<unsigned>(input)=64;menu(m);CHECK(values[1]==2);
    at<unsigned>(input)=32;menu(m);CHECK(row==2);
    at<unsigned>(input)=64;menu(m);CHECK(values[2]==120);
    at<unsigned>(input)=512;menu(m);CHECK(!editing&&!pending);
    at<unsigned>(input)=256;menu(m);CHECK(editing);menu(m);CHECK(!editing&&pending&&calls==2);
    player(p);CHECK(!pending&&value(0)==3&&value(1)==2&&value(2)==120);
    at<u8>(practice)=0;
    flags=15;locked[0]=5;locked[1]=6;locked[2]=127;
    player(p);CHECK(value(0)==5&&value(1)==6&&value(2)==127&&field<u8>(p,0x73b8)==3);
    at<u8>(replay)=1;set(0,4);player(p);CHECK(value(0)==4&&!flags);
    at<u8>(replay)=0;at<u8>(demo)=1;flags=2;player(p);CHECK(value(0)==4&&!flags);
    expanded=true;visible=true;pending=true;player(p);
    CHECK(!expanded&&!visible&&!pending);
    at<u8>(demo)=0;
    at<u8>(practice)=1;
    at<unsigned>(input)=256;menu(m);CHECK(editing);
    values[0]=0;at<unsigned>(input)=64;menu(m);CHECK(values[0]==0);
    values[0]=limit[0];at<unsigned>(input)=128;menu(m);CHECK(values[0]==limit[0]);
    at<u8>(practice)=0;menu(m);CHECK(!editing&&!pending);
    free((void*)base);puts("PASS: file guards, menu, cancel, confirm, resources, invincibility, replay and demo");
}
