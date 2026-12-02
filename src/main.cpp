#define WINVER 0x0601
#define _WIN32_WINNT 0x0601
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <commctrl.h>
#include <algorithm>
#include <string>
#include <vector>
#include <deque>
#include <atomic>
#include <functional>
#include <cwctype>
#include <cwchar>
#include <cstdio>
using std::min; using std::max;
#include <objbase.h>
#include <ole2.h>
#include <unknwn.h>
#include <gdiplus.h>
using namespace Gdiplus;
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"comdlg32.lib")
#pragma comment(lib,"dwmapi.lib")
#pragma comment(lib,"comctl32.lib")
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")
#pragma comment(lib,"ole32.lib")
typedef std::wstring W;
#define IDI_APP 101
enum{ID_INSTALL=1,ID_PLAY,ID_HOMEI,ID_HOMEP,ID_BROWSE,ID_CLRQ,ID_CLRL,ID_AUTO,ID_R,ID_G,ID_D,
ID_REFRESH,ID_SWITCH,ID_START,ID_STOP,ID_RESTART,ID_DOCK,ID_FS,ID_FSEXIT,ID_BACK,ID_HOMEK,ID_APPS,
ID_POWER,ID_VUP,ID_VDN,ID_ROT,ID_SHOT,ID_QUAL,ID_AUDIO,ID_AWAKE,ID_SAFEMODE,ID_FIXADB,ID_DRIVERS};
enum{WM_LOG=WM_APP+1,WM_DEVS,WM_DONE,WM_STAT,WM_SDK,WM_MEND};
static W u2w(const std::string&s){ if(s.empty())return W(); int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),0,0); W w(n,0); MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),&w[0],n); return w; }
static std::string w2u(const W&w){ if(w.empty())return std::string(); int n=WideCharToMultiByte(CP_UTF8,0,w.data(),(int)w.size(),0,0,0,0); std::string s(n,0); WideCharToMultiByte(CP_UTF8,0,w.data(),(int)w.size(),&s[0],n,0,0); return s; }
static W trim(W s){ size_t a=0,b=s.size(); while(a<b&&iswspace(s[a]))a++; while(b>a&&iswspace(s[b-1]))b--; return s.substr(a,b-a); }
static W low(W s){ for(auto&c:s)c=(wchar_t)towlower(c); return s; }
static W base(W p){ size_t k=p.find_last_of(L"\\/"); return k==W::npos?p:p.substr(k+1); }
static W dirOf(W p){ size_t k=p.find_last_of(L"\\/"); return k==W::npos?W():p.substr(0,k); }
static W ext(W p){ size_t k=p.find_last_of(L'.'); return k==W::npos?W():low(p.substr(k)); }
static W exeDir(){ wchar_t b[4096]; GetModuleFileNameW(0,b,4096); return dirOf(b); }
static W join(W a,W b){ return a.empty()?b:a+L"\\"+b; }
static bool fexists(W p){ DWORD a=GetFileAttributesW(p.c_str()); return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY); }
static bool dexists(W p){ DWORD a=GetFileAttributesW(p.c_str()); return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY); }
static W qt(W s){ return L"\""+s+L"\""; }
static W Pad2(int v){ W r=std::to_wstring(v); if(r.size()<2) r=L"0"+r; return r; }
static W StampName(const SYSTEMTIME&t){ return L"VEmu_"+std::to_wstring(t.wYear)+Pad2(t.wMonth)+Pad2(t.wDay)+L"_"+Pad2(t.wHour)+Pad2(t.wMinute)+Pad2(t.wSecond)+L".png"; }

static void mkdirs(W p){ W c; for(size_t i=0;i<p.size();i++){ c+=p[i]; if((p[i]==L'\\'||i+1==p.size())&&c.size()>3&&!dexists(c)) CreateDirectoryW(c.c_str(),0); } }
static std::vector<W> findApks(W d,int depth){ std::vector<W> o; if(depth<0)return o;
  WIN32_FIND_DATAW fd{}; HANDLE h=FindFirstFileW((d+L"\\*").c_str(),&fd); if(h==INVALID_HANDLE_VALUE)return o;
  do{ W n=fd.cFileName; if(n==L"."||n==L"..")continue; W f=join(d,n);
    if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){ auto s=findApks(f,depth-1); o.insert(o.end(),s.begin(),s.end()); }
    else if(ext(n)==L".apk") o.push_back(f);
  }while(FindNextFileW(h,&fd));
  FindClose(h); std::sort(o.begin(),o.end()); return o; }
static int Run(const W&cmd,const W&dir,const std::function<void(const W&)>&out=nullptr,int timeout=0,std::atomic<bool>*cancel=nullptr){
  SECURITY_ATTRIBUTES sa{sizeof(sa),0,TRUE}; HANDLE r,w;
  if(!CreatePipe(&r,&w,&sa,0))return -1;
  SetHandleInformation(r,HANDLE_FLAG_INHERIT,0);
  STARTUPINFOW si{}; si.cb=sizeof(si); si.dwFlags=STARTF_USESTDHANDLES; si.hStdOutput=w; si.hStdError=w;
  PROCESS_INFORMATION pi{}; std::vector<wchar_t> buf(cmd.begin(),cmd.end()); buf.push_back(0);
  BOOL ok=CreateProcessW(0,buf.data(),0,0,TRUE,CREATE_NO_WINDOW,0,dir.empty()?0:dir.c_str(),&si,&pi);
  CloseHandle(w); if(!ok){CloseHandle(r);return -1;}
  std::string acc; char b[4096]; DWORD t0=GetTickCount();
  for(;;){ DWORD av=0;
    if(!PeekNamedPipe(r,0,0,0,&av,0)){ DWORD n; while(ReadFile(r,b,sizeof b,&n,0)&&n) acc.append(b,n); break; }
    if(av){ DWORD n,want=min<DWORD>(av,(DWORD)sizeof b); if(!ReadFile(r,b,want,&n,0)||!n)break; acc.append(b,n);
      size_t k; while((k=acc.find_first_of("\r\n"))!=std::string::npos){ std::string l=acc.substr(0,k); acc.erase(0,k+1); if(!l.empty()&&out)out(u2w(l)); } continue; }
    if(WaitForSingleObject(pi.hProcess,15)==WAIT_OBJECT_0){ DWORD a2=0; if(PeekNamedPipe(r,0,0,0,&a2,0)&&a2)continue; break; }
    if(cancel&&cancel->load()){TerminateProcess(pi.hProcess,1);break;}
    if(timeout&&GetTickCount()-t0>timeout){TerminateProcess(pi.hProcess,1);break;} }
  if(!acc.empty()&&out)out(u2w(acc));
  WaitForSingleObject(pi.hProcess,3000); DWORD c=0; GetExitCodeProcess(pi.hProcess,&c);
  CloseHandle(r); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return (int)c; }
typedef LONG (WINAPI *RtlGV)(OSVERSIONINFOW*);
static void OSVer(DWORD&mj,DWORD&mn){ mj=6;mn=1; HMODULE n=GetModuleHandleW(L"ntdll.dll");
  if(n){ RtlGV f=(RtlGV)GetProcAddress(n,"RtlGetVersion");
    if(f){ OSVERSIONINFOW o{}; o.dwOSVersionInfoSize=sizeof(o); if(f(&o)==0){mj=o.dwMajorVersion;mn=o.dwMinorVersion;} } } }

struct Dev{W serial,state,model;}; struct Item{W path,name;int st;}; struct Log{W t;int k;}; struct Hit{RECT r;int id;W tip;};
static HWND hwnd=0,host=0; static float SC=1,LW=1200,LH=800; static int view=0; static bool fs=false;
static W adbPath,binDir,ptDir,scrcpyPath,status=L"Install your phone USB driver, enable USB debugging, then connect.",tip,mTitle;
static bool adbOk=false,scrcpyOk=false,legacy=false;
static std::vector<Dev> devs; static int cur=0,sdk=30;
static std::vector<Item> q; static int installing=-1,qScroll=0;
static std::deque<Log> logs; static int lScroll=0;
static std::vector<Hit> hits; static int hover=0,press=0;
static bool safeMode=false;
static bool autoInst=true,optR=true,optG=true,optD=false,audio=true,awake=true,safeTried=false,tracked=false;
static int quality=1,rot=0;
static std::atomic<bool> stop{false},cancel{false},polling{false},mCancel{false},mirrorOn{false};
static std::atomic<int> nwork{0},mGen{0};
static HWND video=0; static bool embedded=false,autoEmbed=true; static DWORD mT0=0; static DWORD mStartTick=0; static bool mTimeoutNoted=false;
static Font *fBig,*fH,*fN,*fB,*fBtn,*fS,*fT,*fM; static Bitmap* logo=0;
static HDC mdc=0; static HBITMAP mbmp=0; static HGDIOBJ mold=0; static int mw=0,mh=0;
static RectF rSide,rHead,rCont,rStat,rDrop,rOpt,rQ,rLog,rVid,rRow1,rRow2;
static void Redraw(){ if(hwnd)InvalidateRect(hwnd,0,FALSE); }
static void Post(int k,const W&t){ if(stop)return; Log*p=new Log{t,k}; if(!PostMessageW(hwnd,WM_LOG,0,(LPARAM)p))delete p; }
static void Stat(const W&s){ if(stop)return; W*p=new W(s); if(!PostMessageW(hwnd,WM_STAT,0,(LPARAM)p))delete p; }
struct WorkData{ std::function<void()> f; };
static DWORD WINAPI WorkProc(LPVOID p){ WorkData* d=(WorkData*)p; d->f(); delete d; nwork--; return 0; }
static void Work(std::function<void()>f){ nwork++; WorkData* d=new WorkData{f}; HANDLE h=CreateThread(0,0,WorkProc,d,0,0); if(h)CloseHandle(h); else { delete d; nwork--; } }

static W AdbCmd(const W&a,const W&s){ W c=qt(adbPath); if(!s.empty())c+=L" -s "+qt(s); return c+L" "+a; }
static int prof=0; static W profName=L"win10";
static const wchar_t* PROFS[3]={L"win10",L"win8",L"win7"};
static W ProfDir(int p){ return join(join(exeDir(),L"bin"),PROFS[p]); }
static bool ProfReady(int p){ W d=ProfDir(p);
  return fexists(join(d,L"adb.exe"))&&fexists(join(d,L"scrcpy.exe"))&&fexists(join(d,L"scrcpy-server")); }
static void UseProfile(int p){
  if(p<0)p=0; if(p>2)p=2;
  prof=p; profName=PROFS[p]; legacy=(p>=2);
  binDir=ProfDir(p); ptDir=join(binDir,L"platform-tools");
  adbPath=join(binDir,L"adb.exe"); scrcpyPath=join(binDir,L"scrcpy.exe");
  adbOk=fexists(adbPath); scrcpyOk=fexists(scrcpyPath);
  SetEnvironmentVariableW(L"ADB",adbPath.c_str()); }
static void NextProfile(){ for(int p=prof+1;p<=2;p++){ if(ProfReady(p)){ UseProfile(p); return; } } }
static void SetPaths(bool lg){ UseProfile(lg?2:0); }
static void InitAdb(){ DWORD mj,mn; OSVer(mj,mn); int p;
  if(mj>6) p=0; else if(mj==6&&mn>=3) p=1; else p=2;
  while(p<2&&!ProfReady(p)) p++;
  UseProfile(p); }
static W Serial(){ if(devs.empty())return W(); if(cur<0||cur>=(int)devs.size())cur=0; return devs[cur].state==L"device"?devs[cur].serial:W(); }
static void Anim(){ if(installing>=0||(mirrorOn&&!embedded))SetTimer(hwnd,3,60,0); else KillTimer(hwnd,3); }
static void GetSdk(){ W s=Serial(); if(s.empty())return; Work([s]{ W o; Run(AdbCmd(L"shell getprop ro.build.version.sdk",s),binDir,[&o](const W&l){o+=l;},8000);
  int v=30; try{v=std::stoi(trim(o));}catch(...){} PostMessageW(hwnd,WM_SDK,v,0); }); }
static void Poll(){ if(stop||polling.exchange(true))return;
  Work([]{ auto*d=new std::vector<Dev>(); W out; Run(AdbCmd(L"devices -l",L""),binDir,[&out](const W&l){out+=l+L"\n";},9000);
    size_t pos=0; while(pos<out.size()){ size_t e=out.find(L'\n',pos); W ln=trim(out.substr(pos,e==W::npos?W::npos:e-pos)); pos=e==W::npos?out.size():e+1;
      if(ln.empty()||ln.find(L"List of devices")!=W::npos||ln.find(L"daemon")!=W::npos)continue;
      std::vector<W> tk; W c; for(wchar_t ch:ln){ if(ch==L' '||ch==L'\t'){ if(!c.empty()){tk.push_back(c);c.clear();} } else c+=ch; } if(!c.empty())tk.push_back(c);
      if(tk.size()<2)continue; Dev dv; dv.serial=tk[0]; dv.state=tk[1]; dv.model=tk[0];
      for(size_t i=2;i<tk.size();i++) if(tk[i].rfind(L"model:",0)==0){ dv.model=tk[i].substr(6); for(auto&ch:dv.model) if(ch==L'_')ch=L' '; }
      d->push_back(dv); }
    if(!PostMessageW(hwnd,WM_DEVS,0,(LPARAM)d))delete d; polling=false; }); }
static void Next();
static void Enqueue(std::vector<W> ps){ int n=0;
  for(auto&p:ps){ W e=ext(p); if(e==L".apk"||e==L".apks"||e==L".xapk"){ Item it{p,base(p),0}; q.push_back(it); n++; } else Post(2,L"Skipped: "+p); }
  if(n){ Post(4,L"Queued "+std::to_wstring(n)+L" package(s)."); qScroll=max(0,(int)q.size()-4); }
  view=1; if(autoInst)Next(); Redraw(); }
static void Browse(){ wchar_t f[32768]; f[0]=0; wchar_t fl[]=L"Android packages\0*.apk;*.apks;*.xapk\0All files\0*.*\0";
  OPENFILENAMEW o{}; o.lStructSize=sizeof(o); o.hwndOwner=hwnd; o.lpstrFilter=fl; o.lpstrFile=f; o.nMaxFile=32768;
  o.Flags=OFN_ALLOWMULTISELECT|OFN_EXPLORER|OFN_FILEMUSTEXIST; if(!GetOpenFileNameW(&o))return;
  std::vector<W> out; wchar_t*p=f; W d=p; p+=d.size()+1;
  if(!*p)out.push_back(d); else while(*p){ out.push_back(join(d,p)); p+=wcslen(p)+1; } Enqueue(out); }
static void Next(){ if(installing>=0||stop)return; W s=Serial();
  if(s.empty()){ status=L"No phone detected - install its USB driver and enable USB debugging."; return; }
  for(size_t i=0;i<q.size();i++){ if(q[i].st)continue;
    installing=(int)i; q[i].st=1; int idx=(int)i; W path=q[i].path; bool r=optR,gg=optG,d=optD;
    Work([idx,path,s,r,gg,d]{ if(stop)return;
      W e=ext(path),args=L"install",extra;
      if(e==L".apks"||e==L".xapk"){ Post(1,L"Extracting split package "+base(path));
        wchar_t tb[2048]; DWORD n=GetTempPathW(2048,tb); W tmp=join(W(tb,n),L"vemu_"+std::to_wstring(GetTickCount64())); mkdirs(tmp);
        W esc=path; for(size_t k=0;k<esc.size();k++) if(esc[k]==L'\''){esc.insert(k,1,L'\'');k++;}
        Run(L"powershell -NoProfile -Command \"Expand-Archive -LiteralPath '"+esc+L"' -DestinationPath '"+tmp+L"' -Force\"",L"",nullptr,180000);
        auto apks=findApks(tmp,3);
        if(apks.empty()){ Post(3,L"No APKs found inside package."); PostMessageW(hwnd,WM_DONE,idx,9001); return; }
        args=L"install-multiple"; for(auto&a:apks)extra+=L" "+qt(a);
      } else extra=L" "+qt(path);
      if(r)args+=L" -r"; if(d)args+=L" -d"; if(gg)args+=L" -g";
      W cmd=AdbCmd(args+extra,s); Post(5,L"> "+cmd); bool bad=false;
      int c=Run(cmd,binDir,[&bad](const W&l){ W lw=low(l); if(lw.find(L"failure")!=W::npos||lw.find(L"error")!=W::npos)bad=true; Post(bad?3:1,l); },0,&cancel);
      if(!c&&bad)c=1; PostMessageW(hwnd,WM_DONE,idx,c); });
    break; }
  Anim(); }
#ifndef PROCESS_QUERY_LIMITED_INFORMATION
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000
#endif
struct EnumData{ HWND found; DWORD self; };
typedef BOOL (WINAPI *QFPINW)(HANDLE,DWORD,LPWSTR,PDWORD);
static BOOL CALLBACK EnumScrcpy(HWND h,LPARAM lp){
  EnumData*d=(EnumData*)lp;
  if(!IsWindowVisible(h))return TRUE;
  DWORD pid=0; GetWindowThreadProcessId(h,&pid);
  if(pid==0||pid==d->self)return TRUE;
  wchar_t cls[64]; GetClassNameW(h,cls,64); W c=low(cls);
  bool maybe = c.find(L"sdl")!=W::npos;
  if(!maybe){ wchar_t t[512]; t[0]=0; GetWindowTextW(h,t,512); if(W(t).find(mTitle)==W::npos)return TRUE; }
  HANDLE pr=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid); if(!pr)return TRUE;
  HMODULE k=GetModuleHandleW(L"kernel32.dll"); QFPINW q=(QFPINW)GetProcAddress(k,"QueryFullProcessImageNameW");
  if(q){ wchar_t exe[1024]; DWORD sz=1024; if(q(pr,0,exe,&sz)){ W p=low(exe); if(p.find(L"scrcpy.exe")!=W::npos){ d->found=h; CloseHandle(pr); return FALSE; } } }
  CloseHandle(pr); return TRUE;
}

static bool overlay=false;
static HWND mirrorHwnd=0;
static DWORD mirrorPid=0;
static HANDLE mirrorProcess=0;

static void PositionMirror(){
  if(!mirrorHwnd||!IsWindow(mirrorHwnd))return;
  if(view!=2&&!fs)return;
  RECT pr; GetWindowRect(host,&pr);
  SetWindowPos(mirrorHwnd,HWND_TOPMOST,pr.left,pr.top,pr.right-pr.left,pr.bottom-pr.top,SWP_SHOWWINDOW|SWP_NOACTIVATE);
}

static void FindMirrorWindow(){
  if(mirrorHwnd&&IsWindow(mirrorHwnd))return;
  EnumWindows([](HWND h,LPARAM lp)->BOOL{
    DWORD pid=0; GetWindowThreadProcessId(h,&pid);
    if(pid==mirrorPid){
      wchar_t cls[64]; GetClassNameW(h,cls,64);
      if(wcsstr(cls,L"SDL")||wcsstr(cls,L"sdl")){
        mirrorHwnd=h;
        return FALSE;
      }
    }
    return TRUE;
  },0);
}

static void HideMirror(){
  if(mirrorHwnd&&IsWindow(mirrorHwnd)){
    ShowWindow(mirrorHwnd,SW_HIDE);
  }
}

static void StopMirror(){
  if(mirrorProcess){
    TerminateProcess(mirrorProcess,0);
    CloseHandle(mirrorProcess);
    mirrorProcess=0;
    mirrorPid=0;
    mirrorHwnd=0;
    mirrorOn=false;
    Post(1,L"Mirror stopped.");
  }
}

static void StartMirror(bool safe){
  W s=Serial();
  if(s.empty()){ Post(2,L"No device - enable USB debugging and connect phone."); return; }
  if(!scrcpyOk){ Post(3,L"scrcpy.exe missing"); return; }
  
  StopMirror();
  
  RECT pr; GetWindowRect(host,&pr);
  int x=pr.left, y=pr.top, w=pr.right-pr.left, h=pr.bottom-pr.top;
  
  W cmd=qt(scrcpyPath)+L" -s "+qt(s)+L" --always-on-top --window-borderless --window-x "+std::to_wstring(x)+L" --window-y "+std::to_wstring(y)+L" --window-width "+std::to_wstring(w)+L" --window-height "+std::to_wstring(h);
  if(safe||quality==0)cmd+=L" --max-size=1024 --bit-rate=2M";
  else if(quality==1)cmd+=L" --max-size=1280 --bit-rate=8M";
  if(!audio||safe)cmd+=L" --no-audio";
  if(awake)cmd+=L" --stay-awake";
  
  Post(5,L"> "+cmd);
  
  STARTUPINFOW si{}; si.cb=sizeof(si);
  PROCESS_INFORMATION pi{};
  std::vector<wchar_t> buf(cmd.begin(),cmd.end()); buf.push_back(0);
  if(!CreateProcessW(0,buf.data(),0,0,FALSE,0,0,binDir.c_str(),&si,&pi)){
    Post(3,L"Failed to start scrcpy");
    return;
  }
  
  mirrorProcess=pi.hProcess;
  mirrorPid=pi.dwProcessId;
  CloseHandle(pi.hThread);
  mirrorOn=true;
  
  Post(4,L"Mirror starting...");
  
  Work([pid=mirrorPid]{
    Sleep(1500);
    FindMirrorWindow();
    if(mirrorHwnd){
      PositionMirror();
      Post(4,L"Mirror ready!");
    }else{
      Post(2,L"Mirror window not found - check ADB OUTPUT for errors");
    }
  });
}

static void MirrorTick(){
  if(!mirrorOn)return;
  FindMirrorWindow();
  PositionMirror();
  if(mirrorProcess&&WaitForSingleObject(mirrorProcess,0)==WAIT_OBJECT_0){
    StopMirror();
    Post(1,L"Mirror closed.");
  }
}

static LRESULT CALLBACK HostProc(HWND h,UINT m,WPARAM w,LPARAM l){
  if(m==WM_ERASEBKGND){ RECT r; GetClientRect(h,&r); HBRUSH b=CreateSolidBrush(0); FillRect((HDC)w,&r,b); DeleteObject(b); return 1; }
  if(m==WM_LBUTTONDOWN||m==WM_MOUSEACTIVATE){ HWND k=GetWindow(h,GW_CHILD); if(k)SetFocus(k); if(m==WM_MOUSEACTIVATE)return MA_ACTIVATE; }
  return DefWindowProcW(h,m,w,l); }
static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l){ switch(m){
  case WM_CREATE: hwnd=h; return 0;
  case WM_ERASEBKGND: return 1;
  case WM_PAINT: Paint(); return 0;
  case WM_MOVE: Place(); return 0;
  case WM_SIZE: Place(); PositionMirror(); return 0;
  case WM_MOVE: PositionMirror(); return 0;
  case WM_GETMINMAXINFO:{ MINMAXINFO*i=(MINMAXINFO*)l; i->ptMinTrackSize.x=(LONG)(920*SC); i->ptMinTrackSize.y=(LONG)(580*SC); return 0; }
  case WM_MOUSEMOVE:{ POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; int id=HitAt(p);
    if(!tracked){ TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,h,0}; TrackMouseEvent(&t); tracked=true; }
    if(id!=hover){ hover=id; tip.clear(); for(auto&x:hits)if(x.id==id){tip=x.tip;break;} Redraw(); } return 0; }
  case WM_MOUSELEAVE: tracked=false; if(hover){hover=0;tip.clear();Redraw();} return 0;
  case WM_SETCURSOR: if(LOWORD(l)==HTCLIENT){ POINT p; GetCursorPos(&p); ScreenToClient(h,&p); SetCursor(LoadCursorW(0,HitAt(p)?IDC_HAND:IDC_ARROW)); return TRUE; } break;
  case WM_LBUTTONDOWN:{ POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; if(embedded&&video&&view==2){ RECT vr=Px(rVid); if(p.x>=vr.left&&p.x<vr.right&&p.y>=vr.top&&p.y<vr.bottom) SetFocus(video); } press=HitAt(p); if(press){SetCapture(h);Redraw();} return 0; }
  case WM_LBUTTONUP:{ POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; int id=HitAt(p); if(GetCapture()==h)ReleaseCapture();
    int old=press; press=0; if(old&&old==id)Cmd(old); Redraw(); return 0; }
  case WM_MOUSEWHEEL:{ POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; ScreenToClient(h,&p); int d=GET_WHEEL_DELTA_WPARAM(w)/120;
    RECT a=Px(rQ),b=Px(rLog);
    if(view==1&&p.x>=a.left&&p.x<a.right&&p.y>=a.top&&p.y<a.bottom){qScroll=max(0,qScroll-d);Redraw();}
    else if(view==1&&p.x>=b.left&&p.x<b.right&&p.y>=b.top&&p.y<b.bottom){lScroll=max(0,lScroll+d);Redraw();} return 0; }
  case WM_TIMER: if(w==1)Poll(); else if(w==2){ if(mirrorOn){Embed();Place();Anim();FindMirrorWindow();PositionMirror();} } else Redraw(); return 0;
  case WM_DROPFILES:{ HDROP hd=(HDROP)w; UINT n=DragQueryFileW(hd,0xFFFFFFFF,0,0); std::vector<W> v;
    for(UINT i=0;i<n;i++){ wchar_t b[4096]; UINT len=DragQueryFileW(hd,i,b,4096); W p(b,len);
      if(dexists(p)){ auto a=findApks(p,3); v.insert(v.end(),a.begin(),a.end()); } else v.push_back(p); }
    DragFinish(hd); if(!v.empty())Enqueue(v); SetForegroundWindow(h); return 0; }
  case WM_LOG:{ Log*p=(Log*)l; if(p){logs.push_back(*p);delete p;} while(logs.size()>2000)logs.pop_front(); Redraw(); return 0; }
  case WM_STAT:{ W*p=(W*)l; if(p){status=*p;delete p;Redraw();} return 0; }
  case WM_DEVS:{ auto*d=(std::vector<Dev>*)l; W old=Serial(); devs=*d; delete d; if(cur>=(int)devs.size())cur=0;
    W nw=Serial(); if(nw!=old&&!nw.empty()){ GetSdk(); Stat(L"Device ready: "+nw); if(autoInst)Next(); } Redraw(); return 0; }
  case WM_DONE:{ int i=(int)w,c=(int)l; if(i>=0&&i<(int)q.size()){ q[i].st=c?3:2; Post(c?3:4,q[i].name+(c?L" -> FAILED":L" -> INSTALLED")); }
    installing=-1; Anim(); Next(); Redraw(); return 0; }
  case WM_SDK: sdk=(int)w; if(sdk<30)audio=false; Redraw(); return 0;
  case WM_MEND:{ int c=(int)w; DWORD up=GetTickCount()-mT0; embedded=false; video=0;
    Post(c?3:1,L"Mirror stopped (exit "+std::to_wstring(c)+L")."); Place(); Anim();
    if(c&&up<12000){ if(!safeTried){ safeTried=true; Post(2,L"Retrying with safe settings..."); StartMirror(true); }
      else if(!legacy){ Post(2,L"Switching to an older bundled profile..."); NextProfile(); safeTried=false; Poll(); StartMirror(true); } }
    return 0; }
  case WM_SETFOCUS: if(embedded&&(view==2||fs)&&video)SetFocus(video); return 0;
  case WM_KEYDOWN:
    if(w==VK_ESCAPE){ if(fs){fs=false;Place();} else {view=0;Place();} return 0; }
    if(w==VK_F11){ if(fs){fs=false;Place();} else if(mirrorOn){fs=true;Place();} return 0; }
    if(w==VK_F5){ Poll(); return 0; }
    if(w=='O'&&GetKeyState(VK_CONTROL)<0){ Browse(); return 0; } break;
  case WM_CLOSE: MirrorStop(); DestroyWindow(h); return 0;
  case WM_DESTROY: stop=true; cancel=true; mCancel=true; KillTimer(h,1); KillTimer(h,2); KillTimer(h,3); PostQuitMessage(0); return 0; }
  return DefWindowProcW(h,m,w,l); }
static Font* MF(const wchar_t*f,float px,int st){ FontFamily ff(f); if(ff.GetLastStatus()!=Ok)return new Font(FontFamily::GenericSansSerif(),px,st,UnitPixel); return new Font(&ff,px,st,UnitPixel); }
int APIENTRY wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR cl,int){
  InitAdb();
  if(cl&&wcsstr(cl,L"--selftest")){
    bool a=fexists(adbPath),s=fexists(scrcpyPath),v=fexists(join(binDir,L"scrcpy-server")),p=dexists(ptDir),g=ProfReady(0)&&ProfReady(1)&&ProfReady(2);
    W r=W(L"V Emulator self-test\r\nbin: ")+binDir+L"\r\nadb: "+(a?L"OK":L"MISSING")+L"\r\nscrcpy: "+(s?L"OK":L"MISSING")
      +L"\r\nserver: "+(v?L"OK":L"MISSING")+L"\r\nplatform-tools: "+(p?L"OK":L"MISSING")+L"\r\nprofiles: "+(g?L"OK":L"MISSING")+L"\r\n";
    bool ok=a&&s&&v&&p; r+=ok?L"RESULT: PASS\r\n":L"RESULT: FAIL\r\n"; std::string u=w2u(r);
    HANDLE f=CreateFileW(join(exeDir(),L"selftest.txt").c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(f!=INVALID_HANDLE_VALUE){ DWORD n; WriteFile(f,u.data(),(DWORD)u.size(),&n,0); CloseHandle(f); } return ok?0:1; }
  HANDLE mx=CreateMutexW(0,TRUE,L"VEmulator.Single");
  if(mx&&GetLastError()==ERROR_ALREADY_EXISTS){ HWND p=FindWindowW(L"VEmuMain",0); if(p){ShowWindow(p,SW_RESTORE);SetForegroundWindow(p);} return 0; }
  InitCommonControls();
  SetProcessDPIAware(); ULONG_PTR gt; GdiplusStartupInput gi; GdiplusStartup(&gt,&gi,0);
  fBig=MF(L"Segoe UI",28,FontStyleBold); fH=MF(L"Segoe UI",18,FontStyleBold); fN=MF(L"Segoe UI",14,FontStyleBold);
  fB=MF(L"Segoe UI",12.5f,FontStyleRegular); fBtn=MF(L"Segoe UI",12,FontStyleBold); fS=MF(L"Segoe UI",11,FontStyleRegular);
  fT=MF(L"Segoe UI",9.5f,FontStyleRegular); fM=MF(L"Consolas",11,FontStyleRegular);
  W lp=join(join(exeDir(),L"assets"),L"logo.png");
  if(fexists(lp)){ Bitmap*b=Bitmap::FromFile(lp.c_str()); if(b&&b->GetLastStatus()==Ok)logo=b; else delete b; }
  WNDCLASSEXW wc{}; wc.cbSize=sizeof(wc); wc.style=CS_HREDRAW|CS_VREDRAW|CS_DBLCLKS; wc.lpfnWndProc=WndProc; wc.hInstance=hi;
  wc.hCursor=LoadCursorW(0,IDC_ARROW); wc.lpszClassName=L"VEmuMain"; wc.hIcon=LoadIconW(hi,MAKEINTRESOURCEW(IDI_APP));
  wc.hIconSm=(HICON)LoadImageW(hi,MAKEINTRESOURCEW(IDI_APP),IMAGE_ICON,16,16,LR_DEFAULTCOLOR); RegisterClassExW(&wc);
  WNDCLASSEXW hc{}; hc.cbSize=sizeof(hc); hc.lpfnWndProc=HostProc; hc.hInstance=hi; hc.hCursor=LoadCursorW(0,IDC_ARROW);
  hc.hbrBackground=CreateSolidBrush(0); hc.lpszClassName=L"VEmuHost"; RegisterClassExW(&hc);
  RECT wa{}; SystemParametersInfoW(SPI_GETWORKAREA,0,&wa,0); int aw=wa.right-wa.left,ah=wa.bottom-wa.top;
  HDC sdc=GetDC(0); SC=GetDeviceCaps(sdc,LOGPIXELSX)/96.f; ReleaseDC(0,sdc); if(SC<1)SC=1;
  int cw=min(1180,aw-60),chh=min(810,ah-60); if(cw<900)cw=min(900,aw); if(chh<580)chh=min(580,ah);
  hwnd=CreateWindowExW(0,L"VEmuMain",L"V Emulator",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,wa.left+(aw-cw)/2,wa.top+(ah-chh)/2,cw,chh,0,0,hi,0);
  if(!hwnd)return 1;
  int sw=min((int)(cw*SC),aw),sh=min((int)(chh*SC),ah);
  SetWindowPos(hwnd,0,wa.left+(aw-sw)/2,wa.top+(ah-sh)/2,sw,sh,SWP_NOZORDER);
  BOOL dk=TRUE; DwmSetWindowAttribute(hwnd,20,&dk,sizeof dk);
  COLORREF cap=RGB(13,16,22); DwmSetWindowAttribute(hwnd,35,&cap,sizeof cap);
  COLORREF tc=RGB(232,237,245); DwmSetWindowAttribute(hwnd,36,&tc,sizeof tc);
  DWORD cn=2; DwmSetWindowAttribute(hwnd,33,&cn,sizeof cn);
  host=CreateWindowExW(0,L"VEmuHost",L"",WS_CHILD|WS_CLIPCHILDREN,0,0,10,10,hwnd,0,hi,0);
  DragAcceptFiles(hwnd,TRUE); SetTimer(hwnd,1,2500,0); SetTimer(hwnd,2,100,0);
  Place(); ShowWindow(hwnd,SW_SHOW); UpdateWindow(hwnd);
  Post(1,W(L"Bundled tools: ")+binDir+(L"  ["+profName+L"]"));
  Work([]{ W o; int c=Run(AdbCmd(L"version",L""),binDir,[&o](const W&l){o+=l+L"\n";},15000);
    if(c!=0&&!legacy){ NextProfile(); Post(2,L"Selected tools failed here - switched to an older bundled profile."); }
    else { size_t k=o.find(L'\n'); Post(1,L"Platform-tools: "+trim(k==W::npos?o:o.substr(0,k))); { size_t v=o.find(L"Version "); if(v!=W::npos){ size_t e=o.find(L'\n',v); Post(1,L"adb "+trim(o.substr(v,e==W::npos?W::npos:e-v))); } } }
    Run(AdbCmd(L"start-server",L""),binDir,nullptr,25000);
    Stat(L"ADB server started (bundled). Install your phone driver if it is not detected."); Poll(); });
  Poll();
  MSG msg; while(GetMessageW(&msg,0,0,0)>0){ TranslateMessage(&msg); DispatchMessageW(&msg); }
  MirrorStop(); stop=true; cancel=true; mCancel=true;
  for(int i=0;i<200&&nwork.load()>0;i++)Sleep(20);
  if(mdc){SelectObject(mdc,mold);DeleteDC(mdc);} if(mbmp)DeleteObject(mbmp);
  delete fBig; delete fH; delete fN; delete fB; delete fBtn; delete fS; delete fT; delete fM; delete logo;
  GdiplusShutdown(gt); if(mx)CloseHandle(mx); return (int)msg.wParam; }
