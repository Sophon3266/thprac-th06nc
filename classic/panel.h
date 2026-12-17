#pragma once
bool expanded=false;
HWND panel{},infoPanel{};
void hidePanel(){
    if(infoPanel && IsWindowVisible(infoPanel))ShowWindow(infoPanel,SW_HIDE);
    if(panel && IsWindowVisible(panel))ShowWindow(panel,SW_HIDE);
}
void drawPanel(){
    if(!visible||!foreground()){hidePanel();return;}
    HWND owner=GetForegroundWindow();
    RECT r{}; POINT pt{};
    if(!GetClientRect(owner,&r)||!ClientToScreen(owner,&pt)||r.bottom<160 || r.right<292){hidePanel();return;}
    static ULONGLONG last=0;
    static unsigned previousMask=~0u;
    unsigned mask=flags|(expanded?256:0);
    if(IsWindowVisible(panel)&&previousMask==mask&&GetTickCount64()-last<50)return;
    last=GetTickCount64();previousMask=mask;
    auto paint=[&](HWND& panel,bool info,POINT pt){
    if(!IsWindow(panel)||GetWindow(panel,GW_OWNER)!=owner){
        if(IsWindow(panel))DestroyWindow(panel);
        panel=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TRANSPARENT,
            L"STATIC",L"",WS_POPUP,0,0,1,1,owner,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!panel)return;
    }
    int em=std::clamp(int(r.bottom)/34,13,32),lh=em*10/7,pad=em*4/7;
    SIZE size{info?em*9:em*10,lh*(info?2:7)+2*pad};
    pt.x+=info?r.right-size.cx-2*pad:em*3/4;
    pt.y+=info?r.bottom*2/5:em*3/4;
    auto screen=GetDC(nullptr);auto dc=CreateCompatibleDC(screen);
    if(!screen||!dc){
        if(dc)DeleteDC(dc);
        if(screen)ReleaseDC(nullptr,screen);
        return;
    }
    auto bmp=CreateCompatibleBitmap(screen,size.cx,size.cy);
    if(!bmp){DeleteDC(dc);ReleaseDC(nullptr,screen);return;}
    auto old=SelectObject(dc,bmp);
    auto font=CreateFontW(-em,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");
    auto was=SelectObject(dc,font);
    RECT box{0,0,size.cx,size.cy};
    SetDCBrushColor(dc,RGB(0,0,0));FillRect(dc,&box,(HBRUSH)GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc,RGB(140,140,140));FrameRect(dc,&box,(HBRUSH)GetStockObject(DC_BRUSH));
    SetBkMode(dc,TRANSPARENT);
    int y=pad;
    auto rowText=[&](const wchar_t* text,COLORREF color){
        SetTextColor(dc,color);TextOutW(dc,pad,y,text,(int)wcslen(text));y+=lh;
    };
    wchar_t buf[64];
    if(info){
        const int counts[]={at<int>(0x3ed010),at<int>(0x3ed014)};
        RECT divider{em*6,pad,em*6+1,size.cy-pad};
        FillRect(dc,&divider,(HBRUSH)GetStockObject(DC_BRUSH));
        for(int i=0;i<2;i++){
            swprintf_s(buf,L"%d",counts[i]);
            SetTextColor(dc,RGB(245,245,245));
            SIZE extent{};
            GetTextExtentPoint32W(dc,buf,(int)wcslen(buf),&extent);
            TextOutW(dc,size.cx-pad-extent.cx,y,buf,(int)wcslen(buf));
            rowText(i?L"已用 Bomb":L"Miss",RGB(245,245,245));
        }
    }else{
        const wchar_t* labels[]={L"F1: 无敌",L"F2: 锁残机",L"F3: 锁Bomb",L"F4: 锁火力",L"F6: 自动B",L"F8: 重置",L"F10: 更多游戏信息"};
        for(int i=0;i<7;i++){
            bool on=i==6?expanded:i<5 && (flags&(i==4?32:1<<i));
            swprintf_s(buf,on?L"[%ls]":L"%ls",labels[i]);
            rowText(buf,on?RGB(0,255,0):RGB(245,245,245));
        }
    }
    POINT zero{};BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(info?210:170),0};
    if(UpdateLayeredWindow(panel,screen,&pt,&size,dc,&zero,0,&blend,ULW_ALPHA)&&!IsWindowVisible(panel))
        ShowWindow(panel,SW_SHOWNOACTIVATE);
    SelectObject(dc,was);SelectObject(dc,old);DeleteObject(font);DeleteObject(bmp);
    DeleteDC(dc);ReleaseDC(nullptr,screen);
    };
    paint(panel,false,pt);
    if(expanded)paint(infoPanel,true,pt);
    else if(infoPanel && IsWindowVisible(infoPanel))ShowWindow(infoPanel,SW_HIDE);
}
