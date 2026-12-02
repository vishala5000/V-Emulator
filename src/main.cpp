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
static void Overlay(){
  if(!video||!IsWindow(video))return;
  autoEmbed=false; embedded=false; overlay=true;
  SetParent(video,0);
  LONG_PTR st=GetWindowLongPtrW(video,GWL_STYLE);
  st&=~(WS_CAPTION|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX);
  st|=WS_POPUP|WS_VISIBLE;
  SetWindowLongPtrW(video,GWL_STYLE,st);
  SetWindowLongPtrW(video,GWL_EXSTYLE,GetWindowLongPtrW(video,GWL_EXSTYLE)&~(WS_EX_TOPMOST));
  SetWindowLongPtrW(video,GWL_HWNDPARENT,(LONG_PTR)hwnd);
  RECT r; GetClientRect(host,&r); POINT p{0,0}; MapWindowPoints(host,0,&p,1);
  SetWindowPos(video,HWND_TOP,p.x,p.y,r.right,r.bottom,SWP_SHOWWINDOW|SWP_FRAMECHANGED);
  Post(4,L"Mirror overlay mode active.");
}

static void Embed(){
  if(!mirrorOn||!autoEmbed||overlay)return;
  if(embedded){ if(!IsWindow(video)){embedded=false;video=0;} return; }
  if(!video){
    video=FindWindowW(0,mTitle.c_str());
    if(!video){ EnumData d{0,GetCurrentProcessId()}; EnumWindows(EnumScrcpy,(LPARAM)&d); video=d.found; }
  }
  if(!video||!IsWindow(video))return;
  LONG_PTR st=GetWindowLongPtrW(video,GWL_STYLE);
  st&=~(WS_POPUP|WS_CAPTION|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_BORDER|WS_DLGFRAME);
  st|=WS_CHILD|WS_VISIBLE;
  SetWindowLongPtrW(video,GWL_STYLE,st);
  SetWindowLongPtrW(video,GWL_EXSTYLE,GetWindowLongPtrW(video,GWL_EXSTYLE)&~(WS_EX_APPWINDOW|WS_EX_WINDOWEDGE|WS_EX_CLIENTEDGE|WS_EX_DLGMODALFRAME|WS_EX_TOPMOST));
  SetWindowLongPtrW(video,GWL_HWNDPARENT,0);
  SetLastError(0);
  HWND prev=SetParent(video,host);
  if(!prev && GetLastError()!=0){ Post(3,L"Dock failed - switching to overlay."); Overlay(); return; }
  SetWindowPos(video,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_FRAMECHANGED|SWP_SHOWWINDOW);
  embedded=true; overlay=false;
  Post(4,L"Mirror docked into panel.");
  if(view==2)SetFocus(video);
}


static void Undock(){ if(!video||!IsWindow(video))return; autoEmbed=false; overlay=false; SetParent(video,0);
  LONG_PTR st=GetWindowLongPtrW(video,GWL_STYLE); st&=~WS_CHILD; st|=WS_POPUP|WS_CAPTION|WS_THICKFRAME|WS_SYSMENU;
  SetWindowLongPtrW(video,GWL_STYLE,st); SetWindowPos(video,0,200,100,420,840,SWP_FRAMECHANGED|SWP_SHOWWINDOW|SWP_NOZORDER); embedded=false; }
static void MirrorStop(){ if(!mirrorOn)return; mCancel=true;
  if(video&&IsWindow(video))PostMessageW(video,WM_CLOSE,0,0);
  for(int i=0;i<40&&mirrorOn;i++)Sleep(50); mirrorOn=false; embedded=false; overlay=false; video=0;
  Work([]{ Post(1,L"Stopping ADB server..."); Run(AdbCmd(L"kill-server",L""),binDir,nullptr,5000); Post(4,L"ADB server stopped."); }); }
static void StartMirror(bool safe){ W s=Serial();
  if(s.empty()){ Post(2,L"No authorized device - accept the USB debugging prompt on the phone."); return; }
  if(!scrcpyOk){ Post(3,L"scrcpy.exe missing in "+binDir); return; }
  MirrorStop(); mTitle=L"VEmuMirror_"+std::to_wstring(GetTickCount64());
  int bit=safe?4:(quality==0?4:(quality==1?8:16)), mx=safe?1024:(quality==0?1024:(quality==1?1280:0)), fps=safe?30:(quality==0?30:60);
  W cmd=qt(scrcpyPath)+L" -s "+qt(s)+L" --window-title "+qt(mTitle)+L" --window-borderless -b "+std::to_wstring(bit)+L"M --max-fps "+std::to_wstring(fps);
  if(mx)cmd+=L" --max-size "+std::to_wstring(mx);
  if(!legacy&&(!audio||safe||sdk<30))cmd+=L" --no-audio";
  if(awake)cmd+=L" --stay-awake";
  if(safe)cmd+=L" --render-driver=software";
  mCancel=false; mirrorOn=true; embedded=false; autoEmbed=true; video=0; mT0=GetTickCount(); mStartTick=GetTickCount(); mTimeoutNoted=false; Post(5,L"> "+cmd);
  int g=++mGen; W bin=dirOf(scrcpyPath);
  Work([cmd,bin,g]{ int c=Run(cmd,bin,[](const W&l){Post(1,l);},0,&mCancel); if(g==mGen){ mirrorOn=false; PostMessageW(hwnd,WM_MEND,(WPARAM)c,0); } });
  view=2; Post(4,W(L"Mirror starting (")+ profName +L" tools)..."); Anim(); }
static void Key(int k){ W s=Serial(); if(s.empty())return; Work([s,k]{ Run(AdbCmd(L"shell input keyevent "+std::to_wstring(k),s),binDir); }); }
static void Rotate(){ W s=Serial(); if(s.empty())return; rot=(rot+1)%4; int r=rot;
  Work([s,r]{ Run(AdbCmd(L"shell settings put system accelerometer_rotation 0",s),binDir);
    Run(AdbCmd(L"shell settings put system user_rotation "+std::to_wstring(r),s),binDir); Stat(L"Rotation "+std::to_wstring(r*90)+L" deg"); }); }
static void Shot(){ W s=Serial(); if(s.empty())return;
  Work([s]{ wchar_t up[2048]; DWORD n=GetEnvironmentVariableW(L"USERPROFILE",up,2048);
    W d=join(join(n?W(up,n):exeDir(),L"Pictures"),L"VEmulator"); mkdirs(d);
    SYSTEMTIME t; GetLocalTime(&t); W nb=StampName(t);
    W f=join(d,nb), cmd=L"cmd /c \"\""+adbPath+L"\" -s "+s+L" exec-out screencap -p > \""+f+L"\"\"";
    int c=Run(cmd,binDir,nullptr,25000);
    if(c==0&&fexists(f)){ Post(4,L"Screenshot: "+f); Stat(L"Saved to "+d); } else Post(3,L"Screenshot failed."); }); }

static Color C(int rgb,int a=255){ return Color((BYTE)a,(BYTE)(rgb>>16),(BYTE)((rgb>>8)&255),(BYTE)(rgb&255)); }
static RECT Px(const RectF&r){ RECT o; o.left=(LONG)(r.X*SC+.5f); o.top=(LONG)(r.Y*SC+.5f); o.right=(LONG)((r.X+r.Width)*SC+.5f); o.bottom=(LONG)((r.Y+r.Height)*SC+.5f); return o; }
static void RP(GraphicsPath&p,const RectF&r,float k){ float d=min(k*2,min(r.Width,r.Height));
  if(d<1){p.AddRectangle(r);p.CloseFigure();return;}
  p.AddArc(r.X,r.Y,d,d,180,90); p.AddArc(r.GetRight()-d,r.Y,d,d,270,90);
  p.AddArc(r.GetRight()-d,r.GetBottom()-d,d,d,0,90); p.AddArc(r.X,r.GetBottom()-d,d,d,90,90); p.CloseFigure(); }
static void FR(Graphics&g,const RectF&r,float k,const Color&c){ if(r.Width<=0||r.Height<=0)return; GraphicsPath p; RP(p,r,k); SolidBrush b(c); g.FillPath(&b,&p); }
static void SR(Graphics&g,const RectF&r,float k,const Color&c,float w=1.f){ if(r.Width<=0||r.Height<=0)return; GraphicsPath p; RP(p,r,k); Pen pen(c,w); g.DrawPath(&pen,&p); }
static void GR(Graphics&g,const RectF&r,float k,const Color&a,const Color&b){ if(r.Width<=0||r.Height<=0)return; GraphicsPath p; RP(p,r,k); LinearGradientBrush br(r,a,b,LinearGradientModeForwardDiagonal); g.FillPath(&br,&p); }
static void TX(Graphics&g,const W&s,Font&f,const Color&c,float x,float y,float mw=0,bool el=false){ if(s.empty())return;
  SolidBrush b(c); StringFormat sf(StringFormat::GenericTypographic()); sf.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsNoClip);
  if(el)sf.SetTrimming(StringTrimmingEllipsisCharacter); RectF box(x,y,mw>0?mw:100000.f,10000.f); g.DrawString(s.c_str(),(INT)s.size(),&f,box,&sf,&b); }
static SizeF MS(Graphics&g,const W&s,Font&f){ StringFormat sf(StringFormat::GenericTypographic()); sf.SetFormatFlags(StringFormatFlagsNoWrap);
  RectF b(0,0,100000.f,10000.f),o; g.MeasureString(s.c_str(),(INT)s.size(),&f,b,&sf,&o); return SizeF(o.Width,o.Height); }
static void TC(Graphics&g,const W&s,Font&f,const Color&c,const RectF&r){ SizeF z=MS(g,s,f); TX(g,s,f,c,r.X+(r.Width-z.Width)/2,r.Y+(r.Height-z.Height)/2); }
static void AddHit(const RectF&r,int id,const W&t){ Hit h; h.r=Px(r); h.id=id; h.tip=t; hits.push_back(h); }
static int HitAt(POINT p){ for(size_t i=hits.size();i>0;--i){ Hit&h=hits[i-1]; if(p.x>=h.r.left&&p.x<h.r.right&&p.y>=h.r.top&&p.y<h.r.bottom)return h.id; } return 0; }
static void Button(Graphics&g,const RectF&r,const W&l,int id,int st=0,bool en=true){
  bool hv=en&&hover==id,pr=en&&press==id; Color t=C(0xE8EDF5);
  if(st==1){ if(en){GR(g,r,9,C(hv?0x8A6BFF:0x6D4BFF),C(hv?0xA98CFF:0x8B5CFF));t=C(0xFFFFFF);} else {FR(g,r,9,C(0x1C222C));t=C(0x8C97A8);} }
  else if(st==3){ FR(g,r,9,C(hv?0x3A2028:0x2A1A20)); SR(g,r,9,C(0x5B2A34)); t=en?C(0xFF9AA3):C(0x8C97A8); }
  else if(st==2){ if(hv)FR(g,r,8,C(0x1C222C)); t=hv?C(0xE8EDF5):C(0x8C97A8); }
  else { FR(g,r,9,C(hv?0x232B38:0x1C222C)); SR(g,r,9,C(hv?0x46536B:0x2A3342)); t=en?C(0xE8EDF5):C(0x8C97A8); }
  if(pr)FR(g,r,9,Color(35,0,0,0));
  TC(g,l,*fBtn,t,r); if(en)AddHit(r,id,l); }
static float Check(Graphics&g,float x,float y,const W&l,int id,bool v){ float tw=MS(g,l,*fS).Width; RectF b(x,y,16,16);
  if(v){ GR(g,b,4,C(0x7C5CFF),C(0x22D3EE)); Pen p(C(0x0B0E13),2.f); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
    g.DrawLine(&p,PointF(x+4,y+8.5f),PointF(x+6.8f,y+11.4f)); g.DrawLine(&p,PointF(x+6.8f,y+11.4f),PointF(x+12,y+4.8f)); }
  else { FR(g,b,4,C(0x1C222C)); SR(g,b,4,hover==id?C(0x7C5CFF):C(0x2A3342),1.2f); }
  TX(g,l,*fS,v?C(0xE8EDF5):C(0x8C97A8),x+24,y+1); AddHit(RectF(x-2,y-4,26+tw,24),id,L"Toggle "+l); return 24+tw+18; }
static void Pill(Graphics&g,const RectF&r,const W&s,const Color&c){ FR(g,r,r.Height/2,Color(38,c.GetR(),c.GetG(),c.GetB()));
  SR(g,r,r.Height/2,Color(95,c.GetR(),c.GetG(),c.GetB())); TC(g,s,*fT,c,r); }
static void Glyph(Graphics&g,const RectF&b,int k,const Color&c){ Pen p(c,1.9f); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); SolidBrush sb(c);
  float x=b.X,y=b.Y,w=b.Width,h=b.Height;
  if(k==0){ g.DrawLine(&p,PointF(x+w*.5f,y+h*.08f),PointF(x+w*.5f,y+h*.62f));
    g.DrawLine(&p,PointF(x+w*.26f,y+h*.4f),PointF(x+w*.5f,y+h*.64f)); g.DrawLine(&p,PointF(x+w*.74f,y+h*.4f),PointF(x+w*.5f,y+h*.64f));
    g.DrawLine(&p,PointF(x+w*.14f,y+h*.7f),PointF(x+w*.14f,y+h*.88f)); g.DrawLine(&p,PointF(x+w*.86f,y+h*.7f),PointF(x+w*.86f,y+h*.88f));
    g.DrawLine(&p,PointF(x+w*.14f,y+h*.88f),PointF(x+w*.86f,y+h*.88f)); }
  else if(k==1){ PointF t[3]={PointF(x+w*.28f,y+h*.14f),PointF(x+w*.88f,y+h*.5f),PointF(x+w*.28f,y+h*.86f)}; g.FillPolygon(&sb,t,3); }
  else SR(g,RectF(x+w*.24f,y+h*.04f,w*.52f,h*.92f),3.5f,c,1.9f); }
static void Logo(Graphics&g,const RectF&r){ if(logo){g.DrawImage(logo,r);return;} GR(g,r,r.Width*.24f,C(0x7C5CFF),C(0x22D3EE)); TC(g,L"V",*fBig,C(0x0B0E13),r); }
static void Spin(Graphics&g,float x,float y,float s){ Pen p(C(0x22D3EE),2.3f); p.SetStartCap(LineCapRound); g.DrawArc(&p,x,y,s,s,(float)((GetTickCount()/4)%360),110.f); }
static void Layout(){ if(!hwnd)return; RECT rc; GetClientRect(hwnd,&rc); LW=rc.right/SC; LH=rc.bottom/SC;
  if(fs){ rVid=RectF(0,40,LW,max(60.f,LH-40)); rCont=rVid; rSide=rHead=rStat=RectF(0,0,0,0); return; }
  rSide=RectF(0,0,230,LH); rHead=RectF(230,0,max(0.f,LW-230),74); rStat=RectF(230,LH-26,max(0.f,LW-230),26);
  float x=252,y=86,w=max(200.f,LW-276),h=max(160.f,LH-124); rCont=RectF(x,y,w,h);
  if(view==1){ rDrop=RectF(x,y,w,124); rOpt=RectF(x,y+132,w,24);
    float lg=min(160.f,max(90.f,h*.28f)),qy=y+166,qh=max(80.f,h-166-10-lg-10);
    rQ=RectF(x,qy,w,qh); rLog=RectF(x,qy+qh+10,w,lg); rVid=rCont; }
  else if(view==2){ rRow1=RectF(x,y,w,30); rRow2=RectF(x,y+36,w,26); rVid=RectF(x,y+70,w,max(120.f,h-70)); }
  else rVid=rCont; }
static void Place(){
  Layout(); if(!host)return; RECT v=Px(rVid);
  MoveWindow(host,v.left,v.top,v.right-v.left,v.bottom-v.top,TRUE);
  bool show=mirrorOn&&embedded&&(view==2||fs); ShowWindow(host,show?SW_SHOW:SW_HIDE);
  if(show&&video&&IsWindow(video)){
    RECT hr; GetClientRect(host,&hr);
    MoveWindow(video,hr.left,hr.top,hr.right-hr.left,hr.bottom-hr.top,TRUE);
    InvalidateRect(host,0,TRUE);
  }
  if(overlay&&video&&IsWindow(video)){
    if(view==2||fs){ RECT hr; GetClientRect(host,&hr); POINT pt{0,0}; MapWindowPoints(host,0,&pt,1);
      SetWindowPos(video,HWND_TOP,pt.x,pt.y,hr.right-hr.left,hr.bottom-hr.top,SWP_SHOWWINDOW); }
    else ShowWindow(video,SW_HIDE);
  }
  Redraw();
}


static void DrawSide(Graphics&g){ SolidBrush b(C(0x11151C)); g.FillRectangle(&b,rSide);
  Pen sp(C(0x2A3342),1.f); g.DrawLine(&sp,229.5f,0.f,229.5f,LH);
  Logo(g,RectF(18,18,42,42)); TX(g,L"V Emulator",*fN,C(0xE8EDF5),70,22); TX(g,L"install + mirror",*fT,C(0x8C97A8),70,42);
  struct N{int id;const wchar_t*t;const wchar_t*s;int gl;}; N ns[2]={{ID_INSTALL,L"Install",L"Drag & drop APKs",0},{ID_PLAY,L"Play",L"Control your phone",1}};
  for(int i=0;i<2;i++){ RectF r(18,(float)(84+i*70),194,62); bool act=(view==i+1),hv=hover==ns[i].id;
    FR(g,r,12,C(act?0x1E2340:(hv?0x1C222C:0x161B23))); SR(g,r,12,C(act?0x4C3FA8:(hv?0x3A4557:0x2A3342)),1.2f);
    if(act)FR(g,RectF(r.X+4,r.Y+14,3,r.Height-28),2,C(0x22D3EE));
    FR(g,RectF(r.X+14,r.Y+15,32,32),9,C(act?0x2A2F55:0x1C2230));
    Glyph(g,RectF(r.X+21,r.Y+22,18,18),ns[i].gl,act?C(0x22D3EE):C(0x8C97A8));
    TX(g,ns[i].t,*fN,C(0xE8EDF5),r.X+56,r.Y+14); TX(g,ns[i].s,*fT,C(0x8C97A8),r.X+56,r.Y+34,r.Width-66,true);
    AddHit(r,ns[i].id,ns[i].t); }
  RectF d(18,232,194,128); FR(g,d,12,C(0x1C222C)); SR(g,d,12,C(0x2A3342));
  TX(g,L"DEVICE",*fT,C(0x8C97A8),d.X+12,d.Y+10);
  bool ok=!Serial().empty(); SolidBrush db(devs.empty()?C(0xEF4444):(ok?C(0x22C55E):C(0xF59E0B)));
  g.FillEllipse(&db,d.X+12,d.Y+38,8.f,8.f);
  W nm=devs.empty()?L"Not connected":devs[min(cur,(int)devs.size()-1)].model;
  W sb=devs.empty()?L"USB driver + USB debugging":(ok?devs[cur].serial:L"Unauthorized - check phone");
  TX(g,nm,*fB,C(0xE8EDF5),d.X+28,d.Y+34,152,true); TX(g,sb,*fT,C(0x8C97A8),d.X+12,d.Y+54,170,true);
  Button(g,RectF(d.X+12,d.Y+70,82,22),L"Refresh",ID_REFRESH,2);
  Button(g,RectF(d.X+100,d.Y+70,82,22),L"Switch",ID_SWITCH,2,devs.size()>1);
  Button(g,RectF(d.X+12,d.Y+96,82,22),L"Fix ADB",ID_FIXADB,2);
  Button(g,RectF(d.X+100,d.Y+96,82,22),L"Drivers",ID_DRIVERS,2);
  RectF ch(18,LH-52,194,24); FR(g,ch,8,C(0x161B23));
  Pill(g,RectF(ch.X+6,ch.Y+4,56,16),adbOk?L"adb OK":L"adb ?",adbOk?C(0x22C55E):C(0xF59E0B));
  Pill(g,RectF(ch.X+68,ch.Y+4,74,16),scrcpyOk?L"scrcpy OK":L"scrcpy ?",scrcpyOk?C(0x22C55E):C(0xF59E0B));
  TX(g,(profName+L" profile tools"),*fT,C(0x5B6880),18,LH-22); }
static void DrawHead(Graphics&g){ W t=view==1?L"Install":(view==2?L"Play":L"Welcome");
  W s=view==1?L"Drop APK files below - they install to your phone automatically."
     :(view==2?L"Phone screen in this panel - mouse, wheel and keyboard work inside it."
              :L"Two buttons: Install apps, or Play your phone on this PC.");
  TX(g,t,*fH,C(0xE8EDF5),252,16); TX(g,s,*fS,C(0x8C97A8),252,44,max(60.f,rHead.Width-300),true);
  float rx=rHead.X+rHead.Width-24;
  if(view==1){ Button(g,RectF(rx-112,20,112,32),L"Add APKs...",ID_BROWSE,1);
    Button(g,RectF(rx-206,20,88,32),L"Clear",ID_CLRQ,0,installing<0&&!q.empty()); }
  if(view==2)Button(g,RectF(rx-118,20,118,32),mirrorOn?L"Stop mirror":L"Start mirror",mirrorOn?ID_STOP:ID_START,mirrorOn?3:1);
  Pen sp(C(0x2A3342),1.f); g.DrawLine(&sp,rHead.X,73.5f,rHead.X+rHead.Width,73.5f); }
static void DrawHome(Graphics&g){ float cx=rCont.X,cw=rCont.Width,cy=rCont.Y,ch=rCont.Height,top=cy+max(4.f,(ch-430)/2);
  Logo(g,RectF(cx+cw/2-34,top,68,68));
  TC(g,L"V Emulator",*fBig,C(0xE8EDF5),RectF(cx,top+80,cw,40));
  TC(g,L"Install APKs and control your Android phone - all tools bundled.",*fB,C(0x8C97A8),RectF(cx,top+122,cw,22));
  float w=min(290.f,(cw-20)/2),sx=cx+(cw-(w*2+20))/2,y=top+164;
  for(int i=0;i<2;i++){ RectF r(sx+i*(w+20),y,w,164); bool hv=hover==(i?ID_HOMEP:ID_HOMEI);
    FR(g,r,16,C(hv?0x232B38:0x1C222C)); SR(g,r,16,hv?C(0x7C5CFF):C(0x2A3342),hv?1.6f:1.f);
    FR(g,RectF(r.X+20,r.Y+20,42,42),12,C(0x24284A)); Glyph(g,RectF(r.X+30,r.Y+30,22,22),i,hv?C(0x22D3EE):C(0xB9C4D6));
    TX(g,i?L"Play":L"Install",*fH,C(0xE8EDF5),r.X+20,r.Y+76);
    TX(g,i?L"Mirror the phone screen here.":L"Drag & drop APK / APKS / XAPK.",*fS,C(0x8C97A8),r.X+20,r.Y+108,w-40,true);
    TX(g,i?L"Full mouse + keyboard control.":L"Auto adb install with live log.",*fS,C(0x8C97A8),r.X+20,r.Y+126,w-40,true);
    AddHit(r,i?ID_HOMEP:ID_HOMEI,i?L"Open Play panel":L"Open Install panel"); }
  TC(g,L"1) Install your phone USB driver   2) Enable USB debugging + accept prompt   3) Press Install or Play",*fS,C(0x8C97A8),RectF(cx,y+186,cw,22)); }
static void DrawInstall(Graphics&g){ FR(g,rDrop,14,C(0x161B23));
  GraphicsPath p; RP(p,rDrop,14); Pen dp(hover==ID_BROWSE?C(0x22D3EE):C(0x3C4A63),1.6f); dp.SetDashStyle(DashStyleDash); g.DrawPath(&dp,&p);
  float mx=rDrop.X+rDrop.Width/2; Glyph(g,RectF(mx-17,rDrop.Y+18,34,34),0,C(0x22D3EE));
  TC(g,L"Drag & drop APK files here",*fN,C(0xE8EDF5),RectF(rDrop.X,rDrop.Y+58,rDrop.Width,22));
  TC(g,L"or click to browse - .apk / .apks / .xapk - multiple files",*fS,C(0x8C97A8),RectF(rDrop.X,rDrop.Y+84,rDrop.Width,20));
  AddHit(rDrop,ID_BROWSE,L"Click to browse APK files");
  float x=rOpt.X; x+=Check(g,x,rOpt.Y+3,L"Auto-install",ID_AUTO,autoInst); x+=Check(g,x,rOpt.Y+3,L"Keep data (-r)",ID_R,optR);
  x+=Check(g,x,rOpt.Y+3,L"Permissions (-g)",ID_G,optG); x+=Check(g,x,rOpt.Y+3,L"Downgrade (-d)",ID_D,optD);
  FR(g,rQ,12,C(0x161B23)); SR(g,rQ,12,C(0x2A3342));
  TX(g,L"QUEUE",*fT,C(0x8C97A8),rQ.X+12,rQ.Y+9);
  TX(g,std::to_wstring(q.size())+L" file(s)",*fT,C(0x8C97A8),rQ.X+rQ.Width-66,rQ.Y+9);
  GraphicsState s1=g.Save(); g.SetClip(RectF(rQ.X+6,rQ.Y+26,rQ.Width-12,rQ.Height-32));
  float rh=40; int vis=max(1,(int)((rQ.Height-32)/rh)); qScroll=max(0,min(qScroll,max(0,(int)q.size()-vis)));
  if(q.empty())TC(g,L"Nothing queued yet.",*fS,C(0x8C97A8),RectF(rQ.X,rQ.Y+26,rQ.Width,rQ.Height-32));
  for(int i=qScroll;i<(int)q.size()&&i<qScroll+vis;i++){ RectF r(rQ.X+8,rQ.Y+28+(i-qScroll)*rh,rQ.Width-16,rh-4);
    if(q[i].st==1)FR(g,r,8,C(0x1C222C));
    TX(g,q[i].name,*fB,C(0xE8EDF5),r.X+10,r.Y+4,r.Width-180,true);
    TX(g,dirOf(q[i].path),*fT,C(0x8C97A8),r.X+10,r.Y+20,r.Width-180,true);
    int st=q[i].st; Color c=st==2?C(0x22C55E):(st==3?C(0xEF4444):(st==1?C(0x22D3EE):C(0x8C97A8)));
    Pill(g,RectF(r.X+r.Width-112,r.Y+7,102,20),st==2?L"INSTALLED":(st==3?L"FAILED":(st==1?L"INSTALLING":L"QUEUED")),c);
    if(st==1)Spin(g,r.X+r.Width-136,r.Y+9,16); }
  g.Restore(s1);
  FR(g,rLog,12,C(0x0A0D12)); SR(g,rLog,12,C(0x2A3342));
  TX(g,L"ADB OUTPUT",*fT,C(0x8C97A8),rLog.X+12,rLog.Y+8);
  Button(g,RectF(rLog.X+rLog.Width-66,rLog.Y+3,56,20),L"Clear",ID_CLRL,2);
  GraphicsState s2=g.Save(); RectF in(rLog.X+10,rLog.Y+26,rLog.Width-20,rLog.Height-34); g.SetClip(in);
  int nv=max(1,(int)(in.Height/14)),tot=(int)logs.size(); lScroll=max(0,min(lScroll,max(0,tot-nv))); int st=max(0,tot-nv-lScroll);
  for(int i=st;i<tot&&i<st+nv;i++){ int k=logs[i].k;
    Color c=k==3?C(0xEF4444):(k==2?C(0xF59E0B):(k==4?C(0x22C55E):(k==5?C(0x22D3EE):C(0xB6C1D1))));
    TX(g,logs[i].t,*fM,c,in.X,in.Y+(i-st)*14,in.Width,true); }
  if(!tot)TX(g,L"Live adb / scrcpy output appears here.",*fM,C(0x63708A),in.X,in.Y);
  g.Restore(s2); }
static void DrawPlay(Graphics&g){ bool ok=!Serial().empty(); float x=rRow1.X;
  struct K{const wchar_t*l;int id;}; K ks[6]={{L"Back",ID_BACK},{L"Home",ID_HOMEK},{L"Apps",ID_APPS},{L"Power",ID_POWER},{L"Vol -",ID_VDN},{L"Vol +",ID_VUP}};
  for(auto&k:ks){ Button(g,RectF(x,rRow1.Y,60,30),k.l,k.id,0,ok); x+=66; }
  Button(g,RectF(x+4,rRow1.Y,80,30),L"Rotate",ID_ROT,0,ok); Button(g,RectF(x+90,rRow1.Y,100,30),L"Screenshot",ID_SHOT,0,ok);
  float rx=rRow1.X+rRow1.Width;
  Button(g,RectF(rx-100,rRow1.Y,100,30),L"Fullscreen",ID_FS,0,mirrorOn);
  Button(g,RectF(rx-196,rRow1.Y,90,30),embedded?L"Overlay":L"Dock",ID_DOCK,0,mirrorOn);
  float ox=rRow2.X; ox+=Check(g,ox,rRow2.Y+4,L"Audio",ID_AUDIO,audio&&!legacy); ox+=Check(g,ox,rRow2.Y+4,L"Stay awake",ID_AWAKE,awake); ox+=Check(g,ox,rRow2.Y+4,L"Safe mode (fixes GPU crash)",ID_SAFEMODE,safeMode);
  Button(g,RectF(ox,rRow2.Y,140,24),L"Quality: "+(quality==0?W(L"Light"):(quality==1?W(L"Balanced"):W(L"Max"))),ID_QUAL,2);
  Button(g,RectF(rx-90,rRow2.Y-2,90,26),mirrorOn?L"Stop":L"Start",mirrorOn?ID_STOP:ID_START,mirrorOn?3:1);
  Button(g,RectF(rx-180,rRow2.Y-2,84,26),L"Restart",ID_RESTART,0,mirrorOn);
  FR(g,rVid,12,C(0x05070A)); SR(g,rVid,12,C(0x2A3342));
  float mx=rVid.X+rVid.Width/2,my=rVid.Y+rVid.Height/2;
  if(!mirrorOn){ Glyph(g,RectF(mx-22,my-96,44,44),2,C(0x46536B));
    TC(g,L"Mirror is off",*fH,C(0xE8EDF5),RectF(rVid.X,my-42,rVid.Width,26));
    TC(g,ok?L"Press Start, then click the screen and use mouse + keyboard.":L"Connect your phone, then press Start.",*fS,C(0x8C97A8),RectF(rVid.X,my-12,rVid.Width,20));
    Button(g,RectF(mx-85,my+20,170,42),L"Start mirror",ID_START,1,ok);
    TC(g,L"Right-click = Back   |   middle-click = Home   |   wheel = scroll",*fT,C(0x5B6880),RectF(rVid.X,my+74,rVid.Width,18)); }
  else if(!embedded){ if(autoEmbed){ Spin(g,mx-15,my-50,30); TC(g,L"Starting mirror...",*fN,C(0xE8EDF5),RectF(rVid.X,my-8,rVid.Width,24)); }
    else { TC(g,L"Mirror running in its own window",*fN,C(0xE8EDF5),RectF(rVid.X,my-28,rVid.Width,24)); Button(g,RectF(mx-85,my+6,170,36),L"Dock into panel",ID_DOCK,1); } } }
static void DrawStat(Graphics&g){ SolidBrush b(C(0x11151C)); g.FillRectangle(&b,rStat);
  TX(g,tip.empty()?status:tip,*fS,C(0x8C97A8),rStat.X+22,rStat.Y+6,max(60.f,rStat.Width-380),true);
  W r=L"device: "+(devs.empty()?W(L"none"):Serial())+L"  |  mirror: "+(mirrorOn?L"on":L"off")+L"  |  queue: "+std::to_wstring(q.size());
  float w=MS(g,r,*fS).Width; TX(g,r,*fS,C(0x6C7A91),rStat.X+rStat.Width-22-w,rStat.Y+6); }
static void DrawFs(Graphics&g){ RectF bar(0,0,LW,40); SolidBrush b(C(0x11151C)); g.FillRectangle(&b,bar);
  Button(g,RectF(8,6,58,28),L"Back",ID_BACK,0,!Serial().empty()); Button(g,RectF(72,6,58,28),L"Home",ID_HOMEK,0,!Serial().empty());
  Button(g,RectF(136,6,58,28),L"Apps",ID_APPS,0,!Serial().empty());
  TC(g,L"V Emulator - Esc to exit fullscreen",*fS,C(0x8C97A8),bar);
  Button(g,RectF(LW-124,6,116,28),L"Exit fullscreen",ID_FSEXIT,1);
  SolidBrush k(C(0x05070A)); g.FillRectangle(&k,rVid);
  if(!mirrorOn){ TC(g,L"Mirror stopped",*fH,C(0xE8EDF5),RectF(0,LH/2-40,LW,28)); Button(g,RectF(LW/2-85,LH/2,170,38),L"Restart",ID_START,1,!Serial().empty()); } }
static void Draw(Graphics&g){ hits.clear(); g.Clear(C(0x0D1016));
  if(fs){ DrawFs(g); return; }
  DrawSide(g); DrawHead(g);
  GraphicsState s=g.Save(); g.SetClip(rCont);
  if(view==0)DrawHome(g); else if(view==1)DrawInstall(g); else DrawPlay(g);
  g.Restore(s); DrawStat(g); }
static void Paint(){ PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd,&ps); RECT rc; GetClientRect(hwnd,&rc); int W_=rc.right,H_=rc.bottom;
  if(W_>0&&H_>0){ if(!mdc||mw!=W_||mh!=H_){ if(mdc){SelectObject(mdc,mold);DeleteDC(mdc);mdc=0;} if(mbmp){DeleteObject(mbmp);mbmp=0;}
      BITMAPINFO bi{}; bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth=W_; bi.bmiHeader.biHeight=-H_;
      bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; bi.bmiHeader.biCompression=BI_RGB; void*bits=0;
      mbmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,0,0); mdc=CreateCompatibleDC(dc); mold=SelectObject(mdc,mbmp); mw=W_; mh=H_; }
    Layout();
    { Graphics g(mdc); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
      g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPageUnit(UnitPixel); g.ScaleTransform(SC,SC); Draw(g); }
    BitBlt(dc,0,0,W_,H_,mdc,0,0,SRCCOPY); }
  EndPaint(hwnd,&ps); }
static void Cmd(int id){ switch(id){
  case ID_INSTALL: case ID_HOMEI: view=1; Place(); break;
  case ID_PLAY: case ID_HOMEP: view=2; Place(); break;
  case ID_BROWSE: Browse(); break;
  case ID_CLRQ: if(installing<0){q.clear();qScroll=0;} break;
  case ID_CLRL: logs.clear(); lScroll=0; break;
  case ID_AUTO: autoInst=!autoInst; if(autoInst)Next(); break;
  case ID_R: optR=!optR; break; case ID_G: optG=!optG; break; case ID_D: optD=!optD; break;
  case ID_REFRESH: Poll(); Stat(L"Refreshing devices..."); break;
  case ID_SWITCH: if(devs.size()>1){cur=(cur+1)%(int)devs.size(); GetSdk(); if(autoInst)Next();} break;
  case ID_FIXADB: Work([]{ Post(1,L"Restarting bundled ADB server..."); Run(AdbCmd(L"kill-server",L""),binDir,nullptr,15000);
      Run(AdbCmd(L"start-server",L""),binDir,nullptr,25000); Stat(L"ADB server restarted."); Poll(); }); break;
  case ID_DRIVERS: ShellExecuteW(hwnd,L"open",L"mmc.exe",L"devmgmt.msc",0,SW_SHOW);
    Stat(L"Install your phone USB/ADB driver here, then press Refresh."); break;
  case ID_START: safeTried=false; StartMirror(false); break;
  case ID_STOP: MirrorStop(); Place(); Post(1,L"Mirror stopped."); break;
  case ID_RESTART: safeTried=false; StartMirror(false); break;
  case ID_DOCK: if(embedded){ Overlay(); } else { overlay=false; autoEmbed=true; mTimeoutNoted=false; mStartTick=GetTickCount(); Embed(); if(!embedded&&video&&IsWindow(video))Overlay(); } Place(); break;
  case ID_FS: if(mirrorOn){fs=true;Place();} break;
  case ID_FSEXIT: fs=false; Place(); break;
  case ID_BACK: Key(4); break; case ID_HOMEK: Key(3); break; case ID_APPS: Key(187); break;
  case ID_POWER: Key(26); break; case ID_VUP: Key(24); break; case ID_VDN: Key(25); break;
  case ID_ROT: Rotate(); break; case ID_SHOT: Shot(); break;
  case ID_QUAL: quality=(quality+1)%3; Stat(L"Quality changed - restart mirror to apply."); break;
  case ID_SAFEMODE: safeMode=!safeMode; break;
  case ID_AUDIO: audio=!audio; break; case ID_AWAKE: awake=!awake; break; }
  Redraw(); }
static void MirrorTick2(){
  Embed(); Place(); Anim();
  if(!embedded&&!overlay&&!mTimeoutNoted&&GetTickCount()-mStartTick>12000){
    mTimeoutNoted=true;
    if(video&&IsWindow(video)){ Overlay(); Post(2,L"Auto-dock timeout - using overlay mode."); }
    else Post(2,L"Mirror window not found - run Test-Mirror-*.bat inside VEmulator-Portable for diagnosis.");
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
  case WM_SIZE: Place(); return 0;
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
  case WM_TIMER: if(w==1)Poll(); else if(w==2){ if(mirrorOn){MirrorTick2();} } else Redraw(); return 0;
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
