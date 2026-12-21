#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <commctrl.h>
#include <gdiplus.h>
#include <strsafe.h>
#include "actions.h"

using namespace cleaner;
namespace {
namespace gd = Gdiplus;
namespace api = Gdiplus::DllExports;
constexpr int W=1000,H=660;
constexpr wchar_t title[]=L"vorkernft Cleaner";
struct Button { int id,x,y,w,h; const wchar_t* text; };
constexpr Button buttons[]={
    {Full,51,389,226,60,L"Полная проверка"},
    {Quick,289,389,163,60,L"Быстрая проверка"},
    {Update,35,523,302,105,L"Обновить базы"},
    {History,349,523,302,105,L"Журнал защиты"},
    {Cleanup,663,523,302,105,L"Очистка диска"}
};
int dpi=96;
HFONT body,large;
HANDLE process=nullptr;
int task=0;
ULONGLONG started=0;
bool launching=false,warning=false,keyboard=false;
wchar_t headline[128]={},detail[192]={};
int px(int n){return MulDiv(n,dpi,96);}
RECT box(int x,int y,int w,int h){return {px(x),px(y),px(x+w),px(y+h)};}
HFONT font(int size,int weight){
    return CreateFontW(-px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
}
struct Picture {
    IStream* stream=nullptr;
    gd::GpImage* image=nullptr;
    bool load(int id){
        auto res=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
        auto ptr=res?LockResource(LoadResource(nullptr,res)):nullptr;
        if(!ptr)return false;
        stream=SHCreateMemStream((const BYTE*)ptr,SizeofResource(nullptr,res));
        return stream&&api::GdipLoadImageFromStream(stream,&image)==gd::Ok;
    }
    void release(){
        if(image)api::GdipDisposeImage(image);
        if(stream)stream->Release();
    }
    void draw(HDC target,int x,int y,int width,int height,int sx,int sy,int sw,int sh){
        gd::GpGraphics* g=nullptr;
        if(api::GdipCreateFromHDC(target,&g)!=gd::Ok)return;
        api::GdipSetInterpolationMode(g,gd::InterpolationModeHighQualityBicubic);
        api::GdipSetPixelOffsetMode(g,gd::PixelOffsetModeHalf);
        api::GdipDrawImageRectRectI(g,image,x,y,width,height,sx*2,sy*2,sw*2,sh*2,
            gd::UnitPixel,nullptr,nullptr,nullptr);
        api::GdipDeleteGraphics(g);
    }
} base,intro,sprites;
struct Surface {
    HDC dc=nullptr;
    HBITMAP buffer=nullptr;
    HGDIOBJ original=nullptr;
    bool make(HDC ref,int w,int h){
        dc=CreateCompatibleDC(ref);buffer=CreateCompatibleBitmap(ref,w,h);
        if(!dc||!buffer)return false;
        original=SelectObject(dc,buffer);
        return original!=nullptr;
    }
    ~Surface(){
        if(original)SelectObject(dc,original);
        if(buffer)DeleteObject(buffer);
        if(dc)DeleteDC(dc);
    }
};
HDC background=nullptr;
HWND hovered=nullptr;
void status(HWND w,LPCWSTR head,LPCWSTR hint,bool warn=false){
    bool changed=lstrcmpW(headline,head)!=0;
    StringCchCopyW(headline,128,head);StringCchCopyW(detail,192,hint);warning=warn;
    RECT rect=box(0,108,500,266);InvalidateRect(w,&rect,FALSE);
    wchar_t caption[352]={};
    StringCchPrintfW(caption,352,L"%ls  —  %ls",title,head);
    if(changed)SetWindowTextW(w,caption);
}
void paintProgress(HDC dc){
    int offset=int((GetTickCount64()/6)%620);
    if(offset>310)offset=620-offset;
    RECT rail=box(52,360,398,5),bar=box(52+offset,360,88,5);
    auto brush=(HBRUSH)GetStockObject(DC_BRUSH);
    SetDCBrushColor(dc,RGB(227,211,198));FillRect(dc,&rail,brush);
    SetDCBrushColor(dc,RGB(238,69,13));FillRect(dc,&bar,brush);
}
void paint(HDC target){
    Surface buffer;
    if(!buffer.make(target,px(W),px(H)))return;
    HDC dc=buffer.dc;
    BitBlt(dc,0,0,px(W),px(H),background,0,0,SRCCOPY);
    if(!*headline){
        intro.draw(dc,0,px(116),px(500),px(245),0,0,500,245);
    }else{
        SetBkMode(dc,TRANSPARENT);
        RECT header=box(49,121,438,135),text=box(52,258,429,103);
        auto old=SelectObject(dc,large);
        SetTextColor(dc,warning?RGB(175,48,8):RGB(32,28,25));
        DrawTextW(dc,headline,-1,&header,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
        SelectObject(dc,body);SetTextColor(dc,RGB(81,70,62));
        DrawTextW(dc,detail,-1,&text,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
        SelectObject(dc,old);
        if(process)paintProgress(dc);
    }
    BitBlt(target,0,0,px(W),px(H),dc,0,0,SRCCOPY);
}
void drawButton(DRAWITEMSTRUCT* item){
    if(item->CtlID<Full||item->CtlID>Cleanup)return;
    const Button& b=buttons[item->CtlID-Full];
    bool disabled=item->itemState&ODS_DISABLED;
    int state=disabled?0:((item->itemState&ODS_SELECTED)?2:(hovered==item->hwndItem?1:0));
    int width=item->rcItem.right,height=item->rcItem.bottom;
    Surface buffer;if(!buffer.make(item->hDC,width,height))return;
    HDC dc=buffer.dc;
    BitBlt(dc,0,0,width,height,background,px(b.x),px(b.y),SRCCOPY);
    sprites.draw(dc,0,0,width,height,b.x,b.y-380+state*260,b.w,b.h);
    if(disabled){
        BLENDFUNCTION blend={AC_SRC_OVER,0,152,0};
        AlphaBlend(dc,0,0,width,height,background,px(b.x),px(b.y),width,height,blend);
    }
    if(keyboard&&(item->itemState&ODS_FOCUS)){
        RECT q=item->rcItem;InflateRect(&q,-px(12),-px(8));DrawFocusRect(dc,&q);
    }
    BitBlt(item->hDC,0,0,width,height,dc,0,0,SRCCOPY);
}
LRESULT CALLBACK mouse(HWND w,UINT m,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
    if(m==WM_MOUSEMOVE&&hovered!=w){
        HWND prev=hovered;hovered=w;
        TRACKMOUSEEVENT t={sizeof(t),TME_LEAVE,w,0};TrackMouseEvent(&t);
        if(prev)InvalidateRect(prev,nullptr,FALSE);
        InvalidateRect(w,nullptr,FALSE);
    }else if(m==WM_MOUSELEAVE&&hovered==w){
        hovered=nullptr;InvalidateRect(w,nullptr,FALSE);
    }else if(m==WM_SETCURSOR&&IsWindowEnabled(w)){
        SetCursor(LoadCursorW(nullptr,IDC_HAND));return TRUE;
    }else if(m==WM_LBUTTONDOWN)keyboard=false;
    else if(m==WM_NCDESTROY)RemoveWindowSubclass(w,mouse,id);
    return DefSubclassProc(w,m,wp,lp);
}
void openHistory(HWND w){
    auto ok=[&](LPCWSTR uri){
        return (INT_PTR)ShellExecuteW(w,L"open",uri,nullptr,nullptr,SW_SHOWNORMAL)>32;
    };
    if(!ok(L"windowsdefender://history/")&&!ok(L"windowsdefender:"))
        MessageBoxW(w,L"Откройте «Безопасность Windows» через меню «Пуск». Выберите «Защита от вирусов и угроз» и «Журнал защиты».",title,MB_ICONINFORMATION);
}
void diskCleanup(HWND w){
    wchar_t dir[MAX_PATH]={},file[MAX_PATH]={};
    UINT n=GetSystemDirectoryW(dir,MAX_PATH);
    if(n && n<MAX_PATH && SUCCEEDED(StringCchPrintfW(file,MAX_PATH,L"%ls\\cleanmgr.exe",dir))
        && GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES
        && (INT_PTR)ShellExecuteW(w,L"open",file,nullptr,dir,SW_SHOWNORMAL)>32)return;
    MessageBoxW(w,L"Не удалось открыть «Очистку диска». Откройте «Параметры» → «Система» → «Память» → «Временные файлы».",title,MB_ICONINFORMATION);
}
void controls(HWND w,bool enabled){
    for(auto& b:buttons)if(b.id!=History)EnableWindow(GetDlgItem(w,b.id),enabled);
    SetFocus(GetDlgItem(w,enabled?Full:History));
}
void elapsed(HWND w){
    ULONGLONG seconds=(GetTickCount64()-started)/1000;
    wchar_t line[160]={};
    StringCchPrintfW(line,160,L"Прошло %02lu:%02lu:%02lu\n%ls",(DWORD)(seconds/3600),
        (DWORD)((seconds/60)%60),(DWORD)(seconds%60),
        task==Update?L"Получаем антивирусные базы.":L"Дождитесь результата Microsoft Defender.");
    status(w,task==Update?L"Обновление баз":task==Full?L"Идёт полная проверка":L"Идёт быстрая проверка",line);
}
void begin(HWND w,int id){
    LPCWSTR args=arguments(id);
    if(process||launching||!args)return;
    // Use the documented Program Files location, never PATH or a user-supplied executable.
    wchar_t base[MAX_PATH]={},folder[MAX_PATH]={},file[MAX_PATH]={};
    if(FAILED(SHGetFolderPathW(nullptr,CSIDL_PROGRAM_FILES,nullptr,SHGFP_TYPE_CURRENT,base))||
       FAILED(StringCchPrintfW(folder,MAX_PATH,L"%ls\\Windows Defender",base))||
       FAILED(StringCchPrintfW(file,MAX_PATH,L"%ls\\MpCmdRun.exe",folder))||
       GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES){
        status(w,L"Defender не найден",L"Откройте «Безопасность Windows» и проверьте активный антивирус.",true);
        return;
    }
    if(!SetTimer(w,1,1000,nullptr)){
        status(w,L"Ошибка таймера",L"Перезапустите программу или запустите проверку в Windows.",true);return;
    }
    launching=true;
    SHELLEXECUTEINFOW cmd={};
    cmd.cbSize=sizeof(cmd);cmd.hwnd=w;
    cmd.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_NOASYNC|SEE_MASK_FLAG_NO_UI;
    cmd.lpVerb=L"runas";cmd.lpFile=file;cmd.lpParameters=args;cmd.lpDirectory=folder;
    cmd.nShow=SW_SHOWMINNOACTIVE;
    BOOL ok=ShellExecuteExW(&cmd);DWORD err=ok?0:GetLastError();
    launching=false;
    if(!ok||!cmd.hProcess){
        KillTimer(w,1);
        if(err==ERROR_CANCELLED)status(w,L"Запуск отменён",L"Задача не запущена. Можно выбрать действие ещё раз.");
        else if(ok)status(w,L"Статус недоступен",L"Проверьте ход задачи в приложении «Безопасность Windows».",true);
        else{
            wchar_t line[140]={};StringCchPrintfW(line,140,L"Код %lu. Проверьте доступность Microsoft Defender в Windows.",err);
            status(w,L"Ошибка запуска",line,true);
        }
        return;
    }
    process=cmd.hProcess;task=id;started=GetTickCount64();
    controls(w,false);elapsed(w);SetTimer(w,2,40,nullptr);
}
void poll(HWND w){
    if(!process)return;
    DWORD result=WaitForSingleObject(process,0);
    if(result==WAIT_TIMEOUT){elapsed(w);return;}
    DWORD code=0;
    bool known=result==WAIT_OBJECT_0 && GetExitCodeProcess(process,&code);
    CloseHandle(process);process=nullptr;KillTimer(w,1);KillTimer(w,2);controls(w,true);
    if(!known){status(w,L"Результат недоступен",L"Проверьте состояние защиты в приложении «Безопасность Windows».",true);return;}
    switch(classify(task,code)){
        case Outcome::Updated:
            status(w,L"Базы обновлены",L"Теперь можно запустить полную или быструю проверку.");break;
        case Outcome::ScanComplete:
            status(w,L"Проверка завершена",L"Угрозы не найдены или устранены. Подробности — в журнале защиты.");break;
        case Outcome::NeedsReview:
            status(w,L"Проверьте журнал защиты",L"Код 2. Возможны необработанные угрозы или ошибка проверки.",true);break;
        case Outcome::Failed:{
            wchar_t line[160]={};
            StringCchPrintfW(line,160,L"Код 0x%08lX. Откройте «Безопасность Windows» для диагностики.",code);
            status(w,task==Update?L"Сбой обновления":L"Сбой проверки",line,true);break;
        }
    }
}
LRESULT CALLBACK windowProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    switch(m){
        case WM_CREATE:
            for(auto& b:buttons){
                RECT r=box(b.x,b.y,b.w,b.h);
                HWND child=CreateWindowExW(0,L"BUTTON",b.text,WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,
                    r.left,r.top,r.right-r.left,r.bottom-r.top,w,(HMENU)(INT_PTR)b.id,GetModuleHandleW(nullptr),nullptr);
                if(!child)return -1;
                SetWindowSubclass(child,mouse,1,0);
            }
            return 0;
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{
            PAINTSTRUCT ps={};HDC target=BeginPaint(w,&ps);
            paint(target);EndPaint(w,&ps);return 0;
        }
        case WM_DRAWITEM:drawButton((DRAWITEMSTRUCT*)lp);return TRUE;
        case WM_COMMAND:
            if(HIWORD(wp)==BN_CLICKED && !launching){
                int id=LOWORD(wp);
                if(id==History)openHistory(w);
                else if(id==Cleanup){if(!process)diskCleanup(w);}
                else begin(w,id);
            }
            return 0;
        case WM_TIMER:
            if(wp==1)poll(w);
            if(wp==2&&process&&!IsIconic(w)){
                HDC dc=GetDC(w);
                if(dc){paintProgress(dc);ReleaseDC(w,dc);}
            }
            return 0;
        case WM_CLOSE:
            if(launching)return 0;
            if(process&&MessageBoxW(w,L"Закрытие окна не остановит Microsoft Defender. Результат можно посмотреть в «Безопасности Windows». Закрыть программу?",title,MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return 0;
            DestroyWindow(w);return 0;
        case WM_DESTROY:if(process)CloseHandle(process);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,m,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    HRESULT init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
    HDC screen=GetDC(nullptr);dpi=GetDeviceCaps(screen,LOGPIXELSX);ReleaseDC(nullptr,screen);
    RECT work={};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    if(work.right>work.left&&work.bottom>work.top){
        int fitX=MulDiv(work.right-work.left-20,96,W),fitY=MulDiv(work.bottom-work.top-66,96,H);
        if(dpi>fitX)dpi=fitX;
        if(dpi>fitY)dpi=fitY;
    }
    if(dpi<68)dpi=68;
    ULONG_PTR token=0;gd::GdiplusStartupInput config;
    if(gd::GdiplusStartup(&token,&config,nullptr)!=gd::Ok)return 3;
    if(!base.load(201)||!intro.load(202)||!sprites.load(203)){
        MessageBoxW(nullptr,L"Ошибка загрузки графики. Проверьте целостность EXE.",title,MB_ICONERROR);
        return 4;
    }
    Surface cache;
    screen=GetDC(nullptr);bool cached=cache.make(screen,px(W),px(H));ReleaseDC(nullptr,screen);
    if(!cached)return 5;
    background=cache.dc;
    base.draw(background,0,0,px(W),px(H),0,0,W,H);
    base.release();
    body=font(19,400);large=font(40,700);
    WNDCLASSEXW wc={};wc.cbSize=sizeof(wc);wc.lpfnWndProc=windowProc;wc.hInstance=instance;
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));wc.hIconSm=wc.hIcon;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"vorkernftCleaner";
    if(!RegisterClassExW(&wc))return 1;
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    RECT r=box(0,0,W,H);AdjustWindowRectEx(&r,style,FALSE,0);
    int width=r.right-r.left,height=r.bottom-r.top;
    HWND w=CreateWindowExW(0,wc.lpszClassName,title,style,(work.left+work.right-width)/2,
        (work.top+work.bottom-height)/2,width,height,nullptr,nullptr,instance,nullptr);
    if(!w)return 2;
    ShowWindow(w,SW_SHOWNORMAL);UpdateWindow(w);SetFocus(GetDlgItem(w,Full));
    MSG msg={};
    while(GetMessageW(&msg,nullptr,0,0)>0){
        if(msg.message==WM_KEYDOWN&&msg.wParam==VK_TAB){
            keyboard=true;
            HWND next=GetNextDlgTabItem(w,GetFocus(),(GetKeyState(VK_SHIFT)&0x8000)!=0);
            if(next)SetFocus(next);
        }else if(msg.message==WM_KEYDOWN&&msg.wParam==VK_RETURN&&GetParent(GetFocus())==w)
            SendMessageW(GetFocus(),BM_CLICK,0,0);
        else{TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    DeleteObject(body);DeleteObject(large);
    sprites.release();intro.release();gd::GdiplusShutdown(token);
    if(SUCCEEDED(init))CoUninitialize();
    return (int)msg.wParam;
}
